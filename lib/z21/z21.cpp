#include "z21.hpp"

#include <initializer_list>

namespace z21 {
namespace {

uint8_t lo(uint16_t value) {
    return static_cast<uint8_t>(value);
}

uint8_t hi(uint16_t value) {
    return static_cast<uint8_t>(value >> 8);
}

uint16_t readLE16(const uint8_t* p) {
    return static_cast<uint16_t>(
        uint16_t(p[0]) | (uint16_t(p[1]) << 8));
}

int16_t readSignedLE16(const uint8_t* p) {
    const int32_t value = readLE16(p);
    return static_cast<int16_t>(
        value >= 0x8000 ? value - 0x10000 : value);
}

uint32_t readLE32(const uint8_t* p) {
    return uint32_t(p[0])
         | (uint32_t(p[1]) << 8)
         | (uint32_t(p[2]) << 16)
         | (uint32_t(p[3]) << 24);
}

uint16_t readBE16(const uint8_t* p) {
    return static_cast<uint16_t>(
        (uint16_t(p[0]) << 8) | uint16_t(p[1]));
}

bool validAddress(uint16_t address) {
    return address >= 1 && address <= 9999;
}

bool validCv(uint16_t cv) {
    return cv >= 1 && cv <= 1024;
}

uint8_t locoHigh(uint16_t address) {
    return static_cast<uint8_t>(
        hi(address) | (address >= 128 ? 0xC0 : 0));
}

uint8_t checksum(const uint8_t* data, size_t size) {
    uint8_t result = 0;
    for (size_t i = 0; i < size; ++i) {
        result ^= data[i];
    }
    return result;
}

Packet lan(uint16_t header, std::initializer_list<uint8_t> data = {}) {
    Packet packet{};

    if (data.size() > sizeof(packet.data) - 4) {
        return packet;
    }

    packet.size = static_cast<uint8_t>(4 + data.size());
    packet.data[0] = packet.size;
    packet.data[1] = 0;
    packet.data[2] = lo(header);
    packet.data[3] = hi(header);

    size_t i = 4;
    for (uint8_t byte : data) {
        packet.data[i++] = byte;
    }

    return packet;
}

Packet xbus(std::initializer_list<uint8_t> data) {
    Packet packet = lan(0x0040, data);

    if (packet.size == 0 || packet.size >= sizeof(packet.data)) {
        return {};
    }

    packet.data[packet.size] = checksum(packet.data + 4, data.size());
    ++packet.size;
    packet.data[0] = packet.size;

    return packet;
}

Packet drive(uint16_t address, SpeedSteps steps, uint8_t step,
             bool forward, bool emergency) {
    if (!validAddress(address)) {
        return {};
    }

    uint8_t mode = 0;
    uint8_t speed = 0;

    switch (steps) {
        case SpeedSteps::k14:
            if (step > 14) {
                return {};
            }
            mode = 0x10;
            speed = step == 0 ? 0 : static_cast<uint8_t>(step + 1);
            break;

        case SpeedSteps::k28:
            if (step > 28) {
                return {};
            }
            mode = 0x12;
            if (step != 0) {
                // El bit intermedio ocupa el bit 4.
                speed = static_cast<uint8_t>(
                    ((step - 1) / 2 + 2) | ((step & 1) ? 0 : 0x10));
            }
            break;

        case SpeedSteps::k128:
            if (step > 126) {
                return {};
            }
            mode = 0x13;
            speed = step == 0 ? 0 : static_cast<uint8_t>(step + 1);
            break;

        default:
            return {};
    }

    if (emergency) {
        speed = 0x01;
    }

    if (forward) {
        speed |= 0x80;
    }

    return xbus({0xE4, mode, locoHigh(address), lo(address), speed});
}

Packet pom(uint16_t address, uint16_t cv, uint8_t option, uint8_t value) {
    if (!validAddress(address) || !validCv(cv)) {
        return {};
    }

    const uint16_t index = static_cast<uint16_t>(cv - 1);

    return xbus({
        0xE6, 0x30, locoHigh(address), lo(address),
        static_cast<uint8_t>(option | hi(index)), lo(index), value
    });
}

bool decodeSpeed(uint8_t mode, uint8_t raw, LocoInfo& loco) {
    loco.forward = (raw & 0x80) != 0;
    loco.step = 0;
    loco.emergencyStop = false;

    const uint8_t speed = raw & 0x7F;

    switch (mode & 0x07) {
        case 0:
            loco.steps = SpeedSteps::k14;
            if (speed > 0x0F) {
                return false;
            }
            break;

        case 2: {
            loco.steps = SpeedSteps::k28;
            if (speed > 0x1F) {
                return false;
            }

            const uint8_t base = speed & 0x0F;

            // También se admiten las variantes 0x10 y 0x11.
            loco.emergencyStop = base == 1;
            if (base >= 2) {
                loco.step = static_cast<uint8_t>(
                    (base - 2) * 2 + 1 + ((speed >> 4) & 1));
            }
            return true;
        }

        case 4:
            // NOTA: en LOCO_INFO KKK=4, en SET_LOCO_DRIVE S=3.
            loco.steps = SpeedSteps::k128;
            break;

        default:
            return false;
    }

    loco.emergencyStop = speed == 1;
    if (speed >= 2) {
        loco.step = static_cast<uint8_t>(speed - 1);
    }

    return true;
}

void decodeLoco(const uint8_t* db, size_t count, Event& out) {
    // DB0..DB7 obligatorios. DB8 y siguientes opcionales.
    if (count < 8) {
        return;
    }

    LocoInfo loco{};
    loco.address = static_cast<uint16_t>(readBE16(db) & 0x3FFF);
    loco.busy = (db[2] & 0x08) != 0;

    if (!validAddress(loco.address) ||
        !decodeSpeed(db[2], db[3], loco)) {
        return;
    }

    loco.functions = uint32_t((db[4] >> 4) & 1)
                   | (uint32_t(db[4] & 0x0F) << 1)
                   | (uint32_t(db[5]) << 5)
                   | (uint32_t(db[6]) << 13)
                   | (uint32_t(db[7]) << 21);

    if (count >= 9) {
        loco.functions |= uint32_t(db[8] & 0x07) << 29;
    }

    out.loco = loco;
    out.type = EventType::locoInfo;
}

EventType decodeBroadcast(uint8_t code) {
    switch (code) {
        case 0x00: return EventType::trackPowerOff;
        case 0x01: return EventType::trackPowerOn;
        case 0x02: return EventType::programmingMode;
        case 0x08: return EventType::shortCircuit;
        case 0x12: return EventType::cvNackShortCircuit;
        case 0x13: return EventType::cvNack;
        case 0x82: return EventType::unknownCommand;
        default:   return EventType::unknown;
    }
}

void decodeXbus(const uint8_t* data, size_t size, Event& out) {
    if (size < 2 || checksum(data, size) != 0) {
        return;
    }

    const uint8_t* db = data + 1;
    const size_t count = size - 2;

    switch (data[0]) {
        case 0x61:
            if (count >= 1) {
                out.type = decodeBroadcast(db[0]);
            }
            break;

        case 0x62:
            if (count >= 2 && db[0] == 0x22) {
                out.type = EventType::status;
                out.status = db[1];
            }
            break;

        case 0x81:
            if (count >= 1 && db[0] == 0x00) {
                out.type = EventType::stopped;
            }
            break;

        case 0xF3:
            if (count >= 3 && db[0] == 0x0A) {
                out.type = EventType::firmwareVersion;
                out.firmwareVersion = readBE16(db + 1);
            }
            break;

        case 0xEF:
            decodeLoco(db, count, out);
            break;

        case 0x43:
            if (count >= 3) {
                out.type = EventType::turnoutInfo;
                out.turnout.address = readBE16(db);
                out.turnout.state = db[2] & 0x03;
            }
            break;

        case 0x64:
            if (count >= 4 && db[0] == 0x14) {
                const uint16_t index = readBE16(db + 1);
                if (index < 1024) {
                    out.type = EventType::cvResult;
                    out.cv.cv = static_cast<uint16_t>(index + 1);
                    out.cv.value = db[3];
                }
            }
            break;

        default:
            break;
    }
}

void decodeRecord(uint16_t header, const uint8_t* data,
                  size_t size, Event& out) {
    switch (header) {
        case 0x0010:
            if (size >= 4) {
                out.type = EventType::serialNumber;
                out.serialNumber = readLE32(data);
            }
            break;

        case 0x001A:
            if (size >= 8) {
                out.type = EventType::hardwareInfo;
                out.hardwareType = readLE32(data);
                out.firmwareBcd = readLE32(data + 4);
            }
            break;

        case 0x0040:
            decodeXbus(data, size, out);
            break;

        case 0x0051:
            if (size >= 4) {
                out.type = EventType::broadcastFlags;
                out.broadcastFlags = readLE32(data);
            }
            break;

        case 0x0080:
            if (size >= 11) {
                out.type = EventType::rbusData;
                out.rbus.group = data[0];
                for (size_t i = 0; i < 10; ++i) {
                    out.rbus.occupancy[i] = data[i + 1];
                }
            }
            break;

        case 0x0084:
            if (size >= 16) {
                out.type = EventType::systemState;
                out.system.mainCurrentmA = readSignedLE16(data);
                out.system.progCurrentmA = readSignedLE16(data + 2);
                out.system.filteredMainCurrentmA = readSignedLE16(data + 4);
                out.system.temperatureC = readSignedLE16(data + 6);
                out.system.supplyVoltagemV = readLE16(data + 8);
                out.system.trackVoltagemV = readLE16(data + 10);
                out.system.centralState = data[12];
                out.system.centralStateEx = data[13];
            }
            break;

        case 0x00C4:
            if (size >= 10) {
                out.type = EventType::canDetector;
                out.can.networkId = readLE16(data);
                out.can.address = readLE16(data + 2);
                out.can.port = data[4];
                out.can.type = data[5];
                out.can.value1 = readLE16(data + 6);
                out.can.value2 = readLE16(data + 8);
            }
            break;

        default:
            break;
    }
}

} // namespace

Packet getSerialNumber() {
    return lan(0x0010);
}

Packet getHardwareInfo() {
    return lan(0x001A);
}

Packet getStatus() {
    return xbus({0x21, 0x24});
}

Packet getSystemState() {
    return lan(0x0085);
}

Packet getFirmwareVersion() {
    return xbus({0xF1, 0x0A});
}

Packet getBroadcastFlags() {
    return lan(0x0051);
}

Packet logoff() {
    return lan(0x0030);
}

Packet trackPowerOn() {
    return xbus({0x21, 0x81});
}

Packet trackPowerOff() {
    return xbus({0x21, 0x80});
}

Packet emergencyStopAll() {
    return xbus({0x80});
}

Packet setBroadcastFlags(uint32_t flags) {
    return lan(0x0050, {
        static_cast<uint8_t>(flags),
        static_cast<uint8_t>(flags >> 8),
        static_cast<uint8_t>(flags >> 16),
        static_cast<uint8_t>(flags >> 24)
    });
}

Packet getRBus(uint8_t group) {
    if (group > 1) {
        return {};
    }

    return lan(0x0081, {group});
}

Packet getCanDetector(uint16_t networkId) {
    return lan(0x00C4, {0x00, lo(networkId),
                        static_cast<uint8_t>(networkId >> 8)});
}

Packet getLocoInfo(uint16_t address) {
    if (!validAddress(address)) {
        return {};
    }

    return xbus({0xE3, 0xF0, locoHigh(address), lo(address)});
}

Packet setLocoDrive(uint16_t address, SpeedSteps steps, uint8_t step,
                    bool forward) {
    return drive(address, steps, step, forward, false);
}

Packet locoEmergencyStop(uint16_t address, SpeedSteps steps, bool forward) {
    // E-Stop de §4.2 conserva el modo y el sentido solicitados.
    // El comando 0x92 de §4.5 solo admite la dirección.
    return drive(address, steps, 0, forward, true);
}

Packet setLocoFunction(uint16_t address, uint8_t function,
                       FunctionAction action) {
    const uint8_t command = static_cast<uint8_t>(action);

    if (!validAddress(address) || function > 31 || command > 2) {
        return {};
    }

    return xbus({
        0xE4, 0xF8, locoHigh(address), lo(address),
        static_cast<uint8_t>((command << 6) | function)
    });
}

Packet getTurnoutInfo(uint16_t address) {
    return xbus({0x43, hi(address), lo(address)});
}

Packet setTurnout(uint16_t address, uint8_t output, bool activate, bool queue) {
    if (output > 1) {
        return {};
    }

    const uint8_t command = static_cast<uint8_t>(
        0x80 | (queue ? 0x20 : 0) | (activate ? 0x08 : 0) | output);

    return xbus({0x53, hi(address), lo(address), command});
}

Packet readCv(uint16_t cv) {
    if (!validCv(cv)) {
        return {};
    }

    const uint16_t index = static_cast<uint16_t>(cv - 1);
    return xbus({0x23, 0x11, hi(index), lo(index)});
}

Packet writeCv(uint16_t cv, uint8_t value) {
    if (!validCv(cv)) {
        return {};
    }

    const uint16_t index = static_cast<uint16_t>(cv - 1);
    return xbus({0x24, 0x12, hi(index), lo(index), value});
}

Packet pomReadCvByte(uint16_t address, uint16_t cv) {
    return pom(address, cv, 0xE4, 0);
}

Packet pomWriteCvByte(uint16_t address, uint16_t cv, uint8_t value) {
    return pom(address, cv, 0xEC, value);
}

Decoder::Decoder(const uint8_t* datagram, size_t size)
    : current_(datagram),
      remaining_(size),
      error_(datagram == nullptr && size != 0) {}

bool Decoder::next(Event& out) {
    if (error_ || remaining_ == 0) {
        return false;
    }

    if (remaining_ < 4) {
        error_ = true;
        return false;
    }

    const size_t length = readLE16(current_);

    if (length < 4 || length > remaining_) {
        error_ = true;
        return false;
    }

    const uint16_t header = readLE16(current_ + 2);

    out = Event{};
    decodeRecord(header, current_ + 4, length - 4, out);

    current_ += length;
    remaining_ -= length;

    return true;
}

bool Decoder::error() const {
    return error_;
}

} // namespace z21
