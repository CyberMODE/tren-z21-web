#include "z21.hpp"

#include <cstdio>
#include <cstring>
#include <initializer_list>

using namespace z21;

#define CHECK(expr)                                                         \
    do {                                                                    \
        if (!(expr)) {                                                      \
            std::fprintf(stderr, "%s:%d: fallo en %s\n",                    \
                         __FILE__, __LINE__, #expr);                         \
            ++failures;                                                     \
        }                                                                   \
    } while (false)

namespace {

using Bytes = std::initializer_list<uint8_t>;
using S = SpeedSteps;
using A = FunctionAction;
using E = EventType;

bool equals(const Packet& packet, Bytes expected) {
    return packet.size == expected.size()
        && packet.size <= sizeof(packet.data)
        && std::memcmp(packet.data, expected.begin(), expected.size()) == 0;
}

Event decodeOne(const uint8_t* data, size_t size, E expected, int& failures) {
    Decoder decoder(data, size);
    Event event{};

    CHECK(decoder.next(event));
    CHECK(event.type == expected);
    CHECK(!decoder.error());

    Event extra{};
    CHECK(!decoder.next(extra));
    CHECK(!decoder.error());

    return event;
}

Event decodeOne(Bytes bytes, E expected, int& failures) {
    return decodeOne(bytes.begin(), bytes.size(), expected, failures);
}

void finishXor(uint8_t* data, size_t size) {
    uint8_t value = 0;

    for (size_t i = 4; i + 1 < size; ++i) {
        value ^= data[i];
    }

    data[size - 1] = value;
}

void testRequests(int& failures) {
    CHECK(kPort == 21105);
    CHECK(kFlagDriving == 0x00000001u);
    CHECK(kFlagRBus == 0x00000002u);
    CHECK(kFlagSystemState == 0x00000100u);

    CHECK(equals(getSerialNumber(),
                 {0x04,0x00,0x10,0x00}));

    CHECK(equals(getHardwareInfo(),
                 {0x04,0x00,0x1A,0x00}));

    CHECK(equals(getStatus(),
                 {0x07,0x00,0x40,0x00,0x21,0x24,0x05}));

    CHECK(equals(getSystemState(),
                 {0x04,0x00,0x85,0x00}));

    CHECK(equals(getFirmwareVersion(),
                 {0x07,0x00,0x40,0x00,0xF1,0x0A,0xFB}));

    CHECK(equals(getBroadcastFlags(),
                 {0x04,0x00,0x51,0x00}));

    CHECK(equals(logoff(),
                 {0x04,0x00,0x30,0x00}));

    CHECK(equals(trackPowerOff(),
                 {0x07,0x00,0x40,0x00,0x21,0x80,0xA1}));

    CHECK(equals(trackPowerOn(),
                 {0x07,0x00,0x40,0x00,0x21,0x81,0xA0}));

    CHECK(equals(emergencyStopAll(),
                 {0x06,0x00,0x40,0x00,0x80,0x80}));

    CHECK(equals(setBroadcastFlags(0x101),
                 {0x08,0x00,0x50,0x00,0x01,0x01,0x00,0x00}));

    CHECK(equals(setBroadcastFlags(0x89ABCDEFu),
                 {0x08,0x00,0x50,0x00,0xEF,0xCD,0xAB,0x89}));

    CHECK(equals(setBroadcastFlags(0),
                 {0x08,0x00,0x50,0x00,0x00,0x00,0x00,0x00}));

    CHECK(equals(getLocoInfo(3),
                 {0x09,0,0x40,0,0xE3,0xF0,0x00,0x03,0x10}));

    CHECK(equals(getLocoInfo(127),
                 {0x09,0,0x40,0,0xE3,0xF0,0x00,0x7F,0x6C}));

    CHECK(equals(getLocoInfo(128),
                 {0x09,0,0x40,0,0xE3,0xF0,0xC0,0x80,0x53}));

    CHECK(equals(getLocoInfo(9999),
                 {0x09,0,0x40,0,0xE3,0xF0,0xE7,0x0F,0xFB}));

    CHECK(equals(setLocoDrive(3,S::k128,50,true),
                 {0x0A,0,0x40,0,0xE4,0x13,0,3,0xB3,0x47}));

    CHECK(equals(setLocoDrive(127,S::k128,50,true),
                 {0x0A,0,0x40,0,0xE4,0x13,0,0x7F,0xB3,0x3B}));

    CHECK(equals(setLocoDrive(128,S::k128,50,true),
                 {0x0A,0,0x40,0,0xE4,0x13,0xC0,0x80,0xB3,0x04}));

    CHECK(equals(setLocoDrive(9999,S::k128,50,true),
                 {0x0A,0,0x40,0,0xE4,0x13,0xE7,0x0F,0xB3,0xAC}));

    CHECK(equals(setLocoDrive(3,S::k14,0,false),
                 {0x0A,0,0x40,0,0xE4,0x10,0,3,0x00,0xF7}));

    CHECK(equals(setLocoDrive(3,S::k14,14,true),
                 {0x0A,0,0x40,0,0xE4,0x10,0,3,0x8F,0x78}));

    CHECK(equals(setLocoDrive(3,S::k28,1,false),
                 {0x0A,0,0x40,0,0xE4,0x12,0,3,0x02,0xF7}));

    CHECK(equals(setLocoDrive(3,S::k28,2,false),
                 {0x0A,0,0x40,0,0xE4,0x12,0,3,0x12,0xE7}));

    CHECK(equals(setLocoDrive(3,S::k28,28,true),
                 {0x0A,0,0x40,0,0xE4,0x12,0,3,0x9F,0x6A}));

    CHECK(equals(setLocoDrive(3,S::k128,126,true),
                 {0x0A,0,0x40,0,0xE4,0x13,0,3,0xFF,0x0B}));

    CHECK(equals(locoEmergencyStop(3,S::k28,true),
                 {0x0A,0,0x40,0,0xE4,0x12,0,3,0x81,0x74}));

    CHECK(equals(locoEmergencyStop(127,S::k28,true),
                 {0x0A,0,0x40,0,0xE4,0x12,0,0x7F,0x81,0x08}));

    CHECK(equals(locoEmergencyStop(128,S::k28,true),
                 {0x0A,0,0x40,0,0xE4,0x12,0xC0,0x80,0x81,0x37}));

    CHECK(equals(locoEmergencyStop(9999,S::k28,true),
                 {0x0A,0,0x40,0,0xE4,0x12,0xE7,0x0F,0x81,0x9F}));

    CHECK(equals(locoEmergencyStop(3,S::k14,false),
                 {0x0A,0,0x40,0,0xE4,0x10,0,3,1,0xF6}));

    CHECK(equals(locoEmergencyStop(3,S::k128,false),
                 {0x0A,0,0x40,0,0xE4,0x13,0,3,1,0xF5}));

    CHECK(equals(setLocoFunction(3,31,A::toggle),
                 {0x0A,0,0x40,0,0xE4,0xF8,0,3,0x9F,0x80}));

    CHECK(equals(setLocoFunction(127,31,A::toggle),
                 {0x0A,0,0x40,0,0xE4,0xF8,0,0x7F,0x9F,0xFC}));

    CHECK(equals(setLocoFunction(128,31,A::toggle),
                 {0x0A,0,0x40,0,0xE4,0xF8,0xC0,0x80,0x9F,0xC3}));

    CHECK(equals(setLocoFunction(9999,31,A::toggle),
                 {0x0A,0,0x40,0,0xE4,0xF8,0xE7,0x0F,0x9F,0x6B}));

    CHECK(equals(setLocoFunction(3,0,A::off),
                 {0x0A,0,0x40,0,0xE4,0xF8,0,3,0,0x1F}));

    CHECK(equals(setLocoFunction(3,5,A::on),
                 {0x0A,0,0x40,0,0xE4,0xF8,0,3,0x45,0x5A}));

    CHECK(equals(getTurnoutInfo(0),
                 {8,0,0x40,0,0x43,0,0,0x43}));

    CHECK(equals(getTurnoutInfo(3),
                 {8,0,0x40,0,0x43,0,3,0x40}));

    CHECK(equals(getTurnoutInfo(127),
                 {8,0,0x40,0,0x43,0,0x7F,0x3C}));

    CHECK(equals(getTurnoutInfo(128),
                 {8,0,0x40,0,0x43,0,0x80,0xC3}));

    CHECK(equals(getTurnoutInfo(9999),
                 {8,0,0x40,0,0x43,0x27,0x0F,0x6B}));

    CHECK(equals(setTurnout(0,0,false,false),
                 {9,0,0x40,0,0x53,0,0,0x80,0xD3}));

    CHECK(equals(setTurnout(3,1,true,true),
                 {9,0,0x40,0,0x53,0,3,0xA9,0xF9}));

    CHECK(equals(setTurnout(127,1,true,true),
                 {9,0,0x40,0,0x53,0,0x7F,0xA9,0x85}));

    CHECK(equals(setTurnout(128,1,true,true),
                 {9,0,0x40,0,0x53,0,0x80,0xA9,0x7A}));

    CHECK(equals(setTurnout(9999,1,true,true),
                 {9,0,0x40,0,0x53,0x27,0x0F,0xA9,0xD2}));

    CHECK(equals(setTurnout(6,1,true,false),
                 {9,0,0x40,0,0x53,0,6,0x89,0xDC}));

    CHECK(equals(setTurnout(6,1,false,false),
                 {9,0,0x40,0,0x53,0,6,0x81,0xD4}));

    CHECK(equals(setTurnout(24,1,false,true),
                 {9,0,0x40,0,0x53,0,0x18,0xA1,0xEA}));

    CHECK(equals(setTurnout(4,0,true,true),
                 {9,0,0x40,0,0x53,0,4,0xA8,0xFF}));

    CHECK(equals(readCv(1),
                 {9,0,0x40,0,0x23,0x11,0,0,0x32}));

    CHECK(equals(readCv(256),
                 {9,0,0x40,0,0x23,0x11,0,0xFF,0xCD}));

    CHECK(equals(readCv(257),
                 {9,0,0x40,0,0x23,0x11,1,0,0x33}));

    CHECK(equals(readCv(1024),
                 {9,0,0x40,0,0x23,0x11,3,0xFF,0xCE}));

    CHECK(equals(writeCv(1,3),
                 {10,0,0x40,0,0x24,0x12,0,0,3,0x35}));

    CHECK(equals(writeCv(257,0xA5),
                 {10,0,0x40,0,0x24,0x12,1,0,0xA5,0x92}));

    CHECK(equals(writeCv(1024,0xFF),
                 {10,0,0x40,0,0x24,0x12,3,0xFF,0xFF,0x35}));

    CHECK(equals(pomReadCvByte(3,1024),
                 {12,0,0x40,0,0xE6,0x30,0,3,0xE7,0xFF,0,0xCD}));

    CHECK(equals(pomReadCvByte(127,1024),
                 {12,0,0x40,0,0xE6,0x30,0,0x7F,0xE7,0xFF,0,0xB1}));

    CHECK(equals(pomReadCvByte(128,1024),
                 {12,0,0x40,0,0xE6,0x30,0xC0,0x80,0xE7,0xFF,0,0x8E}));

    CHECK(equals(pomReadCvByte(9999,1024),
                 {12,0,0x40,0,0xE6,0x30,0xE7,0x0F,0xE7,0xFF,0,0x26}));

    CHECK(equals(pomReadCvByte(3,1),
                 {12,0,0x40,0,0xE6,0x30,0,3,0xE4,0,0,0x31}));

    CHECK(equals(pomWriteCvByte(3,257,0xA5),
                 {12,0,0x40,0,0xE6,0x30,0,3,0xED,0,0xA5,0x9D}));

    CHECK(equals(pomWriteCvByte(127,257,0xA5),
                 {12,0,0x40,0,0xE6,0x30,0,0x7F,0xED,0,0xA5,0xE1}));

    CHECK(equals(pomWriteCvByte(128,257,0xA5),
                 {12,0,0x40,0,0xE6,0x30,0xC0,0x80,0xED,0,0xA5,0xDE}));

    CHECK(equals(pomWriteCvByte(9999,257,0xA5),
                 {12,0,0x40,0,0xE6,0x30,0xE7,0x0F,0xED,0,0xA5,0x76}));

    CHECK(equals(pomWriteCvByte(3,1,0),
                 {12,0,0x40,0,0xE6,0x30,0,3,0xEC,0,0,0x39}));

    CHECK(equals(pomWriteCvByte(3,1024,0xFF),
                 {12,0,0x40,0,0xE6,0x30,0,3,0xEF,0xFF,0xFF,0x3A}));
}

void testInvalidArguments(int& failures) {
    const uint16_t addresses[] = {0, 10000, 16383, 65535};

    for (uint16_t address : addresses) {
        CHECK(getLocoInfo(address).size == 0);
        CHECK(setLocoDrive(address,S::k14,1,true).size == 0);
        CHECK(locoEmergencyStop(address,S::k28,false).size == 0);
        CHECK(setLocoFunction(address,0,A::on).size == 0);
        CHECK(pomReadCvByte(address,1).size == 0);
        CHECK(pomWriteCvByte(address,1,0).size == 0);
    }

    const uint16_t cvs[] = {0, 1025, 65535};

    for (uint16_t cv : cvs) {
        CHECK(readCv(cv).size == 0);
        CHECK(writeCv(cv,0).size == 0);
        CHECK(pomReadCvByte(3,cv).size == 0);
        CHECK(pomWriteCvByte(3,cv,0).size == 0);
    }

    CHECK(setLocoDrive(3,S::k14,15,true).size == 0);
    CHECK(setLocoDrive(3,S::k28,29,true).size == 0);
    CHECK(setLocoDrive(3,S::k128,127,true).size == 0);
    CHECK(setLocoDrive(3,S::k128,255,false).size == 0);
    CHECK(setLocoDrive(3,static_cast<S>(3),0,false).size == 0);
    CHECK(locoEmergencyStop(3,static_cast<S>(255),true).size == 0);

    CHECK(setLocoFunction(3,32,A::off).size == 0);
    CHECK(setLocoFunction(3,255,A::on).size == 0);
    CHECK(setLocoFunction(3,1,static_cast<A>(3)).size == 0);
    CHECK(setLocoFunction(3,1,static_cast<A>(255)).size == 0);

    CHECK(setTurnout(0,2,true,true).size == 0);
    CHECK(setTurnout(0,255,false,false).size == 0);

    CHECK(getLocoInfo(1).size == 9);
    CHECK(setLocoFunction(1,31,A::on).size == 10);
}

void testSpeeds(int& failures) {
    struct Mode {
        S steps;
        uint8_t driveCode;
        uint8_t infoCode;
        uint8_t maximum;
    };

    const Mode modes[] = {
        {S::k14,  0x10, 0, 14},
        {S::k28,  0x12, 2, 28},
        {S::k128, 0x13, 4, 126}
    };

    // Tabla independiente de §4.2.
    const uint8_t speed28[] = {
        0x00,
        0x02,0x12,0x03,0x13,0x04,0x14,0x05,0x15,
        0x06,0x16,0x07,0x17,0x08,0x18,0x09,0x19,
        0x0A,0x1A,0x0B,0x1B,0x0C,0x1C,0x0D,0x1D,
        0x0E,0x1E,0x0F,0x1F
    };

    const uint16_t addresses[] = {3,127,128,9999};

    for (const Mode& mode : modes) {
        for (uint16_t address : addresses) {
            for (bool forward : {false,true}) {
                for (uint8_t step = 0; step <= mode.maximum; ++step) {
                    const Packet packet =
                        setLocoDrive(address,mode.steps,step,forward);

                    CHECK(packet.size == 10);
                    CHECK(packet.data[4] == 0xE4);
                    CHECK(packet.data[5] == mode.driveCode);

                    const uint8_t expected =
                        mode.steps == S::k28
                            ? speed28[step]
                            : static_cast<uint8_t>(step == 0 ? 0 : step + 1);

                    CHECK(packet.data[8] ==
                          (expected | (forward ? 0x80 : 0)));

                    uint8_t reply[] = {
                        14,0,0x40,0,0xEF,
                        packet.data[6],packet.data[7],
                        mode.infoCode,packet.data[8],
                        0,0,0,0,0
                    };

                    finishXor(reply,sizeof(reply));

                    const Event event = decodeOne(
                        reply,sizeof(reply),E::locoInfo,failures);

                    CHECK(event.loco.address == address);
                    CHECK(event.loco.steps == mode.steps);
                    CHECK(event.loco.step == step);
                    CHECK(event.loco.forward == forward);
                    CHECK(!event.loco.emergencyStop);
                    CHECK(!event.loco.busy);
                    CHECK(event.loco.functions == 0);
                }

                const Packet stop =
                    locoEmergencyStop(address,mode.steps,forward);

                CHECK(stop.size == 10);
                CHECK(stop.data[5] == mode.driveCode);
                CHECK(stop.data[8] == (forward ? 0x81 : 0x01));

                uint8_t reply[] = {
                    14,0,0x40,0,0xEF,
                    stop.data[6],stop.data[7],
                    mode.infoCode,stop.data[8],
                    0,0,0,0,0
                };

                finishXor(reply,sizeof(reply));

                const Event event = decodeOne(
                    reply,sizeof(reply),E::locoInfo,failures);

                CHECK(event.loco.emergencyStop);
                CHECK(event.loco.step == 0);
                CHECK(event.loco.forward == forward);
                CHECK(event.loco.steps == mode.steps);
            }
        }
    }

    for (uint8_t raw : {0x10,0x11,0x90,0x91}) {
        uint8_t reply[] = {
            14,0,0x40,0,0xEF,0,3,2,raw,0,0,0,0,0
        };

        finishXor(reply,sizeof(reply));

        const Event event = decodeOne(
            reply,sizeof(reply),E::locoInfo,failures);

        CHECK(event.loco.step == 0);
        CHECK(event.loco.emergencyStop == ((raw & 1) != 0));
        CHECK(event.loco.forward == ((raw & 0x80) != 0));
    }
}

void testEvents(int& failures) {
    Event event = decodeOne(
        {8,0,0x10,0,0x78,0x56,0x34,0xF2},
        E::serialNumber,failures);

    CHECK(event.serialNumber == 0xF2345678u);

    event = decodeOne(
        {12,0,0x1A,0,0,2,0,0,0x20,1,0,0},
        E::hardwareInfo,failures);

    CHECK(event.hardwareType == 0x200);
    CHECK(event.firmwareBcd == 0x0120);

    event = decodeOne(
        {9,0,0x40,0,0xF3,0x0A,0x01,0x23,0xDB},
        E::firmwareVersion,failures);

    CHECK(event.firmwareVersion == 0x0123);

    event = decodeOne(
        {8,0,0x51,0,0x03,0x01,0x04,0x80},
        E::broadcastFlags,failures);

    CHECK(event.broadcastFlags == 0x80040103u);

    event = decodeOne(
        {20,0,0x84,0,
         0x9C,0xFF,0x00,0x80,0xD2,0x04,0xFB,0xFF,
         0x50,0x46,0x80,0x3E,0x22,0x24,0,0x7B},
        E::systemState,failures);

    CHECK(event.system.mainCurrentmA == -100);
    CHECK(event.system.progCurrentmA == -32768);
    CHECK(event.system.filteredMainCurrentmA == 1234);
    CHECK(event.system.temperatureC == -5);
    CHECK(event.system.supplyVoltagemV == 18000);
    CHECK(event.system.trackVoltagemV == 16000);
    CHECK(event.system.centralState == 0x22);
    CHECK(event.system.centralStateEx == 0x24);

    event = decodeOne(
        {8,0,0x40,0,0x62,0x22,0x25,0x65},
        E::status,failures);

    CHECK(event.status == 0x25);

    decodeOne({7,0,0x40,0,0x61,0,0x61},E::trackPowerOff,failures);
    decodeOne({7,0,0x40,0,0x61,1,0x60},E::trackPowerOn,failures);
    decodeOne({7,0,0x40,0,0x61,2,0x63},E::programmingMode,failures);
    decodeOne({7,0,0x40,0,0x61,8,0x69},E::shortCircuit,failures);
    decodeOne({7,0,0x40,0,0x81,0,0x81},E::stopped,failures);
    decodeOne({7,0,0x40,0,0x61,0x82,0xE3},E::unknownCommand,failures);
    decodeOne({7,0,0x40,0,0x61,0x13,0x72},E::cvNack,failures);
    decodeOne({7,0,0x40,0,0x61,0x12,0x73},E::cvNackShortCircuit,failures);

    event = decodeOne(
        {10,0,0x40,0,0x64,0x14,0x03,0xFF,0xA5,0x29},
        E::cvResult,failures);

    CHECK(event.cv.cv == 1024);
    CHECK(event.cv.value == 0xA5);

    event = decodeOne(
        {10,0,0x40,0,0x64,0x14,0,0,3,0x73},
        E::cvResult,failures);

    CHECK(event.cv.cv == 1);
    CHECK(event.cv.value == 3);

    for (uint8_t state = 0; state < 4; ++state) {
        uint8_t reply[] = {
            9,0,0x40,0,0x43,0x12,0x34,state,0
        };

        finishXor(reply,sizeof(reply));
        event = decodeOne(reply,sizeof(reply),E::turnoutInfo,failures);

        CHECK(event.turnout.address == 0x1234);
        CHECK(event.turnout.state == state);
    }

    event = decodeOne(
        {15,0,0x80,0,1,1,0,0xC5,0,0,0,0,0,0,0x80},
        E::rbusData,failures);

    CHECK(event.rbus.group == 1);
    CHECK(event.rbus.occupancy[0] == 1);
    CHECK(event.rbus.occupancy[2] == 0xC5);
    CHECK(event.rbus.occupancy[9] == 0x80);

    decodeOne({4,0,0xFF,0xFF},E::unknown,failures);
    decodeOne({4,0,0x10,1},E::unknown,failures);
    decodeOne({6,0,0x40,0,0x99,0x99},E::unknown,failures);
    decodeOne({7,0,0x40,0,0x61,0xFF,0x9E},E::unknown,failures);
}

void testLocoInfo(int& failures) {
    uint8_t oldReply[] = {
        14,0,0x40,0,0xEF,
        0xC0,0x03,0x0C,0xB3,
        0x79,0x81,0x81,0x81,0
    };

    finishXor(oldReply,sizeof(oldReply));

    Event event = decodeOne(
        oldReply,sizeof(oldReply),E::locoInfo,failures);

    CHECK(event.loco.address == 3);
    CHECK(event.loco.busy);
    CHECK(event.loco.steps == S::k128);
    CHECK(event.loco.step == 50);
    CHECK(event.loco.forward);
    CHECK(!event.loco.emergencyStop);

    const uint32_t expected =
        (uint32_t(1) << 0) | (uint32_t(1) << 1) |
        (uint32_t(1) << 4) | (uint32_t(1) << 5) |
        (uint32_t(1) << 12) | (uint32_t(1) << 13) |
        (uint32_t(1) << 20) | (uint32_t(1) << 21) |
        (uint32_t(1) << 28);

    CHECK(event.loco.functions == expected);

    uint8_t newReply[] = {
        15,0,0x40,0,0xEF,
        0xE7,0x0F,0x12,0x1F,
        0x1F,0xFF,0xFF,0xFF,0xFF,0
    };

    finishXor(newReply,sizeof(newReply));

    event = decodeOne(newReply,sizeof(newReply),E::locoInfo,failures);

    CHECK(event.loco.address == 9999);
    CHECK(!event.loco.busy);
    CHECK(event.loco.steps == S::k28);
    CHECK(event.loco.step == 28);
    CHECK(!event.loco.forward);
    CHECK(event.loco.functions == 0xFFFFFFFFu);

    // Cada función debe ocupar exactamente su bit.
    for (unsigned function = 0; function < 32; ++function) {
        uint8_t reply[] = {
            15,0,0x40,0,0xEF,
            0,3,0,2,0,0,0,0,0,0
        };

        if (function == 0) {
            reply[9] = 0x10;
        } else if (function <= 4) {
            reply[9] = static_cast<uint8_t>(1u << (function - 1));
        } else {
            reply[10 + (function - 5) / 8] =
                static_cast<uint8_t>(1u << ((function - 5) % 8));
        }

        finishXor(reply,sizeof(reply));

        event = decodeOne(reply,sizeof(reply),E::locoInfo,failures);
        CHECK(event.loco.functions == (uint32_t(1) << function));
    }

    // Extensiones posteriores a DB8.
    for (size_t length = 15; length <= 21; ++length) {
        uint8_t reply[21] = {
            0,0,0x40,0,0xEF,
            0xC0,0x80,4,0xFF,
            0,0,0,0,5,0xAA,0xBB,0xCC,0xDD,0xEE,0xFF,0
        };

        reply[0] = static_cast<uint8_t>(length);
        finishXor(reply,length);

        event = decodeOne(reply,length,E::locoInfo,failures);

        CHECK(event.loco.address == 128);
        CHECK(event.loco.step == 126);
        CHECK(event.loco.functions == 0xA0000000u);
    }
}

void testCombined(int& failures) {
    const uint8_t data[] = {
        8,0,0x10,0,0x78,0x56,0x34,0x12,
        7,0,0x40,0,0x61,1,0x60,
        8,0,0x51,0,3,1,0,0
    };

    Decoder decoder(data,sizeof(data));
    Event event{};

    CHECK(decoder.next(event));
    CHECK(event.type == E::serialNumber);
    CHECK(event.serialNumber == 0x12345678u);

    CHECK(decoder.next(event));
    CHECK(event.type == E::trackPowerOn);
    CHECK(event.serialNumber == 0);

    CHECK(decoder.next(event));
    CHECK(event.type == E::broadcastFlags);
    CHECK(event.broadcastFlags == 0x103);

    CHECK(!decoder.next(event));
    CHECK(!decoder.next(event));
    CHECK(!decoder.error());

    const uint8_t mixed[] = {
        7,0,0x40,0,0x61,1,0xFF,
        4,0,0xFE,0xCA,
        7,0,0x40,0,0x62,0x22,0x40,
        7,0,0x40,0,0x61,0,0x61
    };

    Decoder other(mixed,sizeof(mixed));

    for (int i = 0; i < 3; ++i) {
        CHECK(other.next(event));
        CHECK(event.type == E::unknown);
        CHECK(!other.error());
    }

    CHECK(other.next(event));
    CHECK(event.type == E::trackPowerOff);
    CHECK(!other.next(event));
    CHECK(!other.error());

    // Longitud de 16 bits y cabecera desconocida.
    uint8_t large[263]{};
    large[0] = 0;
    large[1] = 1;
    large[2] = 0xFF;
    large[3] = 0xFF;

    const uint8_t last[] = {7,0,0x40,0,0x61,1,0x60};
    std::memcpy(large + 256,last,sizeof(last));

    Decoder big(large,sizeof(large));

    CHECK(big.next(event));
    CHECK(event.type == E::unknown);
    CHECK(big.next(event));
    CHECK(event.type == E::trackPowerOn);
    CHECK(!big.next(event));
    CHECK(!big.error());
}

void testMalformed(int& failures) {
    Event event{};

    Decoder empty(nullptr,0);
    CHECK(!empty.next(event));
    CHECK(!empty.error());

    Decoder nullBuffer(nullptr,4);
    CHECK(!nullBuffer.next(event));
    CHECK(nullBuffer.error());

    for (uint8_t length = 0; length < 4; ++length) {
        const uint8_t data[] = {length,0,0x40,0};

        Decoder decoder(data,sizeof(data));
        CHECK(!decoder.next(event));
        CHECK(decoder.error());
        CHECK(!decoder.next(event));
        CHECK(decoder.error());
    }

    const uint8_t complete[] = {7,0,0x40,0,0x61,1,0x60};

    for (size_t size = 1; size < sizeof(complete); ++size) {
        Decoder decoder(complete,size);
        CHECK(!decoder.next(event));
        CHECK(decoder.error());
        CHECK(!decoder.next(event));
    }

    const uint8_t truncated[] = {
        7,0,0x40,0,0x61,1,0x60,
        8,0,0x10,0,1,2
    };

    Decoder decoder(truncated,sizeof(truncated));

    CHECK(decoder.next(event));
    CHECK(event.type == E::trackPowerOn);
    CHECK(!decoder.error());
    CHECK(!decoder.next(event));
    CHECK(decoder.error());

    const uint8_t impossible[] = {0xFF,0xFF,0,0};

    Decoder oversized(impossible,sizeof(impossible));
    CHECK(!oversized.next(event));
    CHECK(oversized.error());

    decodeOne({4,0,0x40,0},E::unknown,failures);
    decodeOne({5,0,0x40,0,0},E::unknown,failures);
    decodeOne({6,0,0x40,0,0x61,0x61},E::unknown,failures);
    decodeOne({7,0,0x40,0,0x61,1,0x61},E::unknown,failures);
    decodeOne({7,0,0x40,0,0x62,0x22,0x40},E::unknown,failures);
    decodeOne({8,0,0x40,0,0x43,0,3,0x40},E::unknown,failures);
    decodeOne({8,0,0x40,0,0xF3,0x0A,1,0xF8},E::unknown,failures);
    decodeOne({9,0,0x40,0,0x64,0x14,0,0,0x70},E::unknown,failures);
    decodeOne({10,0,0x40,0,0x64,0x14,4,0,0,0x74},E::unknown,failures);

    struct Minimum {
        uint8_t header;
        uint8_t length;
    };

    const Minimum minimums[] = {
        {0x10,8},
        {0x1A,12},
        {0x51,8},
        {0x80,15},
        {0x84,20}
    };

    for (const Minimum& minimum : minimums) {
        for (uint8_t size = 4; size < minimum.length; ++size) {
            uint8_t data[20]{};
            data[0] = size;
            data[2] = minimum.header;
            decodeOne(data,size,E::unknown,failures);
        }
    }

    for (uint8_t size = 6; size < 14; ++size) {
        uint8_t data[14] = {0,0,0x40,0,0xEF,0,3,4,2};
        data[0] = size;
        finishXor(data,size);
        decodeOne(data,size,E::unknown,failures);
    }

    for (uint8_t mode : {1,3,5,6,7}) {
        uint8_t data[] = {
            14,0,0x40,0,0xEF,0,3,mode,2,0,0,0,0,0
        };

        finishXor(data,sizeof(data));
        decodeOne(data,sizeof(data),E::unknown,failures);
    }

    uint8_t badLoco[] = {
        14,0,0x40,0,0xEF,0,0,4,2,0,0,0,0,0
    };

    finishXor(badLoco,sizeof(badLoco));
    decodeOne(badLoco,sizeof(badLoco),E::unknown,failures);

    badLoco[6] = 3;
    badLoco[7] = 0;
    badLoco[8] = 0x10;
    finishXor(badLoco,sizeof(badLoco));
    decodeOne(badLoco,sizeof(badLoco),E::unknown,failures);
}

uint32_t nextRandom(uint32_t& state) {
    state ^= state << 13;
    state ^= state >> 17;
    state ^= state << 5;
    return state;
}

void testRandom(int& failures) {
    uint32_t seed = 0x21C0FFEEu;

    const uint8_t headers[] = {
        0x10,0x1A,0x40,0x51,0x80,0x84,0xFF
    };

    const uint8_t xheaders[] = {
        0x43,0x61,0x62,0x64,0x81,0xEF,0xF3,0xFF
    };

    for (unsigned iteration = 0; iteration < 100000; ++iteration) {
        uint8_t storage[64]{};
        const size_t size = nextRandom(seed) % 65;

        // El final del datagrama coincide con el final del búfer.
        uint8_t* data = storage + sizeof(storage) - size;

        for (size_t i = 0; i < size; ++i) {
            data[i] = static_cast<uint8_t>(nextRandom(seed));
        }

        // Alterna ruido y registros con estructura válida.
        if ((iteration & 1u) != 0) {
            size_t offset = 0;

            while (size - offset >= 4) {
                const size_t available = size - offset;
                const size_t length =
                    4 + nextRandom(seed) % (available - 3);

                uint8_t* record = data + offset;

                record[0] = static_cast<uint8_t>(length);
                record[1] = 0;
                record[2] = headers[nextRandom(seed) % sizeof(headers)];
                record[3] = 0;

                if (record[2] == 0x40 && length >= 6) {
                    record[4] =
                        xheaders[nextRandom(seed) % sizeof(xheaders)];

                    if ((nextRandom(seed) & 3u) != 0) {
                        finishXor(record,length);
                    }
                }

                offset += length;

                if ((nextRandom(seed) & 7u) == 0) {
                    break;
                }
            }
        }

        Decoder decoder(data,size);
        Event event{};
        size_t count = 0;

        while (decoder.next(event)) {
            ++count;

            if (count > size / 4) {
                CHECK(count <= size / 4);
                break;
            }

            CHECK(!decoder.error());

            if (event.type == E::locoInfo) {
                CHECK(event.loco.address >= 1);
                CHECK(event.loco.address <= 9999);

                switch (event.loco.steps) {
                    case S::k14:
                        CHECK(event.loco.step <= 14);
                        break;
                    case S::k28:
                        CHECK(event.loco.step <= 28);
                        break;
                    case S::k128:
                        CHECK(event.loco.step <= 126);
                        break;
                }

                CHECK(!event.loco.emergencyStop || event.loco.step == 0);
            }

            if (event.type == E::cvResult) {
                CHECK(event.cv.cv >= 1 && event.cv.cv <= 1024);
            }

            if (event.type == E::turnoutInfo) {
                CHECK(event.turnout.state <= 3);
            }
        }

        const bool error = decoder.error();
        CHECK(!decoder.next(event));
        CHECK(decoder.error() == error);
    }
}

} // namespace

int main() {
    int failures = 0;

    testRequests(failures);
    testInvalidArguments(failures);
    testSpeeds(failures);
    testEvents(failures);
    testLocoInfo(failures);
    testCombined(failures);
    testMalformed(failures);
    testRandom(failures);

    if (failures != 0) {
        std::fprintf(stderr, "%d fallos\n",failures);
        return 1;
    }

    std::puts("Todas las pruebas superadas.");
    return 0;
}
