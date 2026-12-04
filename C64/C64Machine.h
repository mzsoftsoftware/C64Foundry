#pragma once

#include <QtGlobal>

class C64ROMSet;
class C64Memory;
class C64Bus;
class UserPortBus;
class MOS6510;
class VICII;
class MOS6526;
class C64IODevice;

#include "C64/VideoFrameSource.h"

#include "C64/C64Timing.h"
#include "CIA/C64CIA1Port.h"
#include "CIA/C64CIA2Port.h"
#include "Input/C64Keyboard.h"
#include "IEC/IECBus.h"
#include "IO/C64IODeviceManager.h"


class C64Machine : public VideoFrameSource
{
public:
    explicit C64Machine();
    virtual ~C64Machine();

    const C64::Timing& timing() const override { return m_timing; }
    const quint8* acquireVideoFrame() override;

    // Operations
    void setIECBus(IECBus* ptrIECBus);
    void setUserPortBus(UserPortBus* ptrUserPortBus);

    C64IODeviceManager::RegistrationResult registerIODevice(C64IODevice* ptrDevice);
    bool unregisterIODevice(C64IODevice* ptrDevice);
    bool isIODeviceRegistered(C64IODevice* ptrDevice) const;
    QList<C64IODeviceActivityEvent> takeIODeviceActivityEvents();

    bool loadROMSet(const C64ROMSet& romSet);
    bool loadProgram(quint16 address, const QByteArray& data);
    void setBasicProgramEnd(quint16 endAddress);

    void powerOn();
    void powerOff();
    void softReset();
    void hardReset();

    void clock();
    void runCycles(quint64 cycles);

    void keyPress(C64Key key);
    void keyRelease(C64Key key);

    // Setter
    void setTiming(const C64::Timing& timing);
    void writeVICIIRegister(quint8 address, quint8 value);
    void writeCIA1Register(quint8 address, quint8 value);
    void writeCIA2Register(quint8 address, quint8 value);

    // Getter
    quint8 readRAM(quint16 address) const;
    quint8 readColorRAM(quint16 address) const;

    bool viciiBA() const;
    bool viciiAEC() const;
    bool viciiBadLine() const;
    quint16 viciiVideoMatrixBaseAddress() const;
    quint16 viciiVideoCounter() const;
    quint16 viciiVideoCounterBase() const;
    quint16 viciiRasterLine() const;
    quint8 viciiRasterCycle() const;
    quint8 viciiVideoMatrixLine(quint8 position) const;
    quint8 viciiColorLine(quint8 position) const;

    quint8 readCIA1Register(quint8 address) const;
    quint8 readCIA2Register(quint8 address) const;

    quint16 cpuProgramCounter() const;
    quint64 cpuCycles() const;
    bool cpuNmiLine() const;

    bool busAEC() const;
    quint8 busAccessCount() const;
    bool busLastAccessWasRead() const;
    bool busLastAccessWasWrite() const;
    bool busLastAccessWasVICII() const;
    quint16 busLastAccessAddress() const;
    quint8 busLastAccessValue() const;

    quint64 cycles() const          { return m_cycles; }
    quint64 cyclesPerFrame() const  { return m_timing.cyclesPerFrame; }
    quint64 cyclesPerLine() const   { return m_timing.cyclesPerLine;  }

    const quint8* peekVideoFrame() const;
    quint16 videoFrameWidth() const;
    quint16 videoFrameHeight() const;

    bool cia2SerialDataOutput() const;
    bool cia2SerialClockOutput() const;


private:
    C64::Timing     m_timing = C64::PALTiming;
    quint64         m_cycles = 0;

    C64Memory*      m_ptrMemory = nullptr;
    C64Bus*         m_ptrBus = nullptr;
    UserPortBus*    m_ptrUserPortBus = nullptr;

    MOS6510*        m_ptrCpu = nullptr;
    VICII*          m_ptrVICII = nullptr;

    MOS6526*        m_ptrCIA1 = nullptr;
    C64CIA1Port*    m_ptrCIA1Port = nullptr;

    MOS6526*        m_ptrCIA2 = nullptr;
    C64CIA2Port*    m_ptrCIA2Port = nullptr;

    // SID

    C64Keyboard*    m_ptrKeyboard = nullptr;
    bool            m_restorePressed = false;

    IECBus*         m_ptrIECBus = nullptr;
    bool            m_bPoweredOn = false;

    C64IODeviceManager* m_ptrIODeviceManager = nullptr;
};
