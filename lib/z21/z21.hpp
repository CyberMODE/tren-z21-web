#pragma once

#include <stddef.h>
#include <stdint.h>

namespace z21 {

constexpr uint16_t kPort = 21105;

struct Packet {
    uint8_t data[32];
    uint8_t size = 0;
};

constexpr uint32_t kFlagDriving = 0x00000001;
constexpr uint32_t kFlagRBus = 0x00000002;
constexpr uint32_t kFlagSystemState = 0x00000100;
constexpr uint32_t kFlagCanDetector = 0x00080000;  // desde el firmware 1.30
constexpr uint16_t kAllCanDetectors = 0xD000;

Packet getSerialNumber();
Packet getHardwareInfo();
Packet getStatus();
Packet getSystemState();
Packet getFirmwareVersion();
Packet getBroadcastFlags();
Packet logoff();
Packet trackPowerOn();
Packet trackPowerOff();
Packet emergencyStopAll();
Packet setBroadcastFlags(uint32_t flags);

enum class SpeedSteps : uint8_t {
    k14,
    k28,
    k128
};

Packet getLocoInfo(uint16_t address);
Packet setLocoDrive(uint16_t address, SpeedSteps steps, uint8_t step,
                    bool forward);
Packet locoEmergencyStop(uint16_t address, SpeedSteps steps, bool forward);

enum class FunctionAction : uint8_t {
    off = 0,
    on = 1,
    toggle = 2
};

Packet setLocoFunction(uint16_t address, uint8_t function,
                       FunctionAction action);

Packet getTurnoutInfo(uint16_t address);
Packet setTurnout(uint16_t address, uint8_t output, bool activate, bool queue);

// Solo consultan: piden el estado de los detectores de vía.
Packet getRBus(uint8_t group);
Packet getCanDetector(uint16_t networkId = kAllCanDetectors);

Packet readCv(uint16_t cv);
Packet writeCv(uint16_t cv, uint8_t value);
Packet pomReadCvByte(uint16_t address, uint16_t cv);
Packet pomWriteCvByte(uint16_t address, uint16_t cv, uint8_t value);

enum class EventType : uint8_t {
    unknown,
    serialNumber,
    hardwareInfo,
    firmwareVersion,
    broadcastFlags,
    systemState,
    status,
    trackPowerOff,
    trackPowerOn,
    programmingMode,
    shortCircuit,
    stopped,
    unknownCommand,
    locoInfo,
    turnoutInfo,
    cvResult,
    cvNack,
    cvNackShortCircuit,
    rbusData,
    canDetector
};

struct SystemState {
    int16_t mainCurrentmA;
    int16_t progCurrentmA;
    int16_t filteredMainCurrentmA;
    int16_t temperatureC;
    uint16_t supplyVoltagemV;
    uint16_t trackVoltagemV;
    uint8_t centralState;
    uint8_t centralStateEx;
};

struct LocoInfo {
    uint16_t address;
    bool busy;
    SpeedSteps steps;
    uint8_t step;
    bool emergencyStop;
    bool forward;
    uint32_t functions;
};

struct TurnoutInfo {
    uint16_t address;
    uint8_t state;
};

struct CvResult {
    uint16_t cv;
    uint8_t value;
};

struct RBusData {
    uint8_t group;
    uint8_t occupancy[10];
};

struct CanDetector {
    uint16_t networkId;
    uint16_t address;
    uint8_t port;      // 0 a 7
    uint8_t type;      // 0x01 ocupación; 0x11 a 0x1F, locomotoras por RailCom
    uint16_t value1;
    uint16_t value2;
};

struct Event {
    EventType type;
    uint32_t serialNumber;
    uint32_t hardwareType;
    uint32_t firmwareBcd;
    uint16_t firmwareVersion;
    uint32_t broadcastFlags;
    uint8_t status;
    SystemState system;
    LocoInfo loco;
    TurnoutInfo turnout;
    CvResult cv;
    RBusData rbus;
    CanDetector can;
};

class Decoder {
public:
    // El búfer debe permanecer válido durante la lectura.
    Decoder(const uint8_t* datagram, size_t size);
    bool next(Event& out);
    bool error() const;

private:
    const uint8_t* current_;
    size_t remaining_;
    bool error_;
};

} // namespace z21
