#include "C64Machine.h"

#include <QDebug>

#include "C64ROMSet.h"
#include "Bus/C64Bus.h"
#include "UserPort/UserPortBus.h"
#include "Memory/C64Memory.h"
#include "CPU/MOS6510.h"
#include "VIC-II/VIC-II.h"
#include "CIA/MOS6526.h"
#include "IO/C64IODevice.h"


C64Machine::C64Machine()
{
    m_ptrIODeviceManager = new C64IODeviceManager();

    m_ptrBus = new C64Bus();
    m_ptrBus->setIODeviceManager(m_ptrIODeviceManager);

    m_ptrMemory = new C64Memory();
    m_ptrBus->setMemory(m_ptrMemory);

    m_ptrVICII = new VICII();
    m_ptrVICII->setBus(m_ptrBus);
    m_ptrVICII->setTiming(m_timing);
    m_ptrBus->setVICII(m_ptrVICII);

    m_ptrCIA1 = new MOS6526();
    m_ptrBus->setCIA1(m_ptrCIA1);

    m_ptrCIA2 = new MOS6526();
    m_ptrBus->setCIA2(m_ptrCIA2);

    m_ptrCpu = new MOS6510();
    m_ptrCpu->setBus(m_ptrBus);

    m_ptrKeyboard = new C64Keyboard();
    m_ptrCIA1Port = new C64CIA1Port();
    m_ptrCIA1Port->setKeyboard(m_ptrKeyboard);

    m_ptrCIA2Port = new C64CIA2Port();

    m_ptrCIA1->setPort(m_ptrCIA1Port);
    m_ptrCIA2->setPort(m_ptrCIA2Port);
}
C64Machine::~C64Machine()
{
    delete m_ptrCIA2Port;
    delete m_ptrCIA1Port;
    delete m_ptrKeyboard;

    delete m_ptrCpu;
    delete m_ptrCIA2;
    delete m_ptrCIA1;
    delete m_ptrVICII;
    delete m_ptrMemory;
    delete m_ptrBus;
    delete m_ptrIODeviceManager;
}

const quint8* C64Machine::acquireVideoFrame()
{
    return m_ptrVICII->acquireReadyFrame();
}

void C64Machine::setIECBus(IECBus* ptrIECBus)
{
    if (m_ptrIECBus == ptrIECBus)
        return;

    if (m_bPoweredOn)
        m_ptrCIA2Port->setIECBus(nullptr);

    m_ptrIECBus = ptrIECBus;

    if (m_bPoweredOn && m_ptrIECBus)
        m_ptrCIA2Port->setIECBus(m_ptrIECBus);
}
void C64Machine::setUserPortBus(UserPortBus* ptrUserPortBus)
{
    if (m_ptrUserPortBus == ptrUserPortBus)
        return;

    if (m_bPoweredOn)
        m_ptrCIA2Port->setUserPortBus(nullptr);

    m_ptrUserPortBus = ptrUserPortBus;

    if (m_bPoweredOn && m_ptrUserPortBus != nullptr)
        m_ptrCIA2Port->setUserPortBus(m_ptrUserPortBus);
}
bool C64Machine::loadROMSet(const C64ROMSet& romSet)
{
    //
    // Validate the complete ROM set before changing the machine state.
    //
    if (!romSet.isValid())
        return false;
    if (!m_ptrMemory->loadBasicROM(romSet.basicROMFileName))
        return false;
    if (!m_ptrMemory->loadKernalROM(romSet.kernalROMFileName))
        return false;
    if (!m_ptrMemory->loadCharacterROM(romSet.characterROMFileName))
        return false;
    return true;
}
bool C64Machine::loadProgram(const quint16 address, const QByteArray& data)
{
    if (data.size() > (0x10000 - address))
        return false;
    for (qsizetype index = 0; index < data.size(); ++index)
    {
        m_ptrMemory->writeRAM(static_cast<quint16>(address + index), static_cast<quint8>(data.at(index)));
    }
    return true;
}

void C64Machine::setBasicProgramEnd(const quint16 endAddress)
{
    // TXTTAB: Start of BASIC program.
    m_ptrMemory->writeRAM(0x002B, 0x01);
    m_ptrMemory->writeRAM(0x002C, 0x08);

    // VARTAB: Start of BASIC variables.
    m_ptrMemory->writeRAM(0x002D, static_cast<quint8>(endAddress & 0xFF));
    m_ptrMemory->writeRAM(0x002E, static_cast<quint8>(endAddress >> 8));

    // ARYTAB: Start of BASIC arrays.
    m_ptrMemory->writeRAM(0x002F, static_cast<quint8>(endAddress & 0xFF));
    m_ptrMemory->writeRAM(0x0030, static_cast<quint8>(endAddress >> 8));

    // STREND: End of BASIC arrays.
    m_ptrMemory->writeRAM(0x0031, static_cast<quint8>(endAddress & 0xFF));
    m_ptrMemory->writeRAM(0x0032, static_cast<quint8>(endAddress >> 8));

    // KERNAL end address for LOAD, VERIFY and SAVE.
    m_ptrMemory->writeRAM(0x00AE, static_cast<quint8>(endAddress & 0xFF));
    m_ptrMemory->writeRAM(0x00AF, static_cast<quint8>(endAddress >> 8));
}

void C64Machine::powerOn()
{
    if (m_bPoweredOn)
        return;

    m_ptrMemory->initialize();
    m_ptrVICII->initialize();

    m_ptrCIA1->initialize();
    m_ptrCIA2->initialize();

    m_ptrCpu->initialize();

    m_ptrIODeviceManager->initialize();

    m_cycles = 0;
    m_restorePressed = false;

    if (m_ptrIECBus)
        m_ptrCIA2Port->setIECBus(m_ptrIECBus);

    if (m_ptrUserPortBus)
        m_ptrCIA2Port->setUserPortBus(m_ptrUserPortBus);

    m_bPoweredOn = true;
}
void C64Machine::powerOff()
{
    if (!m_bPoweredOn)
        return;

    m_ptrCIA2Port->setIECBus(nullptr);
    m_ptrCIA2Port->setUserPortBus(nullptr);

    m_bPoweredOn = false;
}
void C64Machine::softReset()
{
    if (!m_bPoweredOn)
        return;

    m_ptrMemory->reset();
    m_ptrVICII->reset();

    m_ptrCIA1->reset();
    m_ptrCIA2->reset();

    m_ptrCpu->reset();

    m_ptrIODeviceManager->reset();

    m_restorePressed = false;

    while (m_ptrCpu->resetInProgress())
        clock();
}
void C64Machine::hardReset()
{
    if (!m_bPoweredOn)
        return;

    m_ptrMemory->initialize();
    m_ptrVICII->initialize();

    m_ptrCIA1->initialize();
    m_ptrCIA2->initialize();

    m_ptrCpu->initialize();

    m_ptrIODeviceManager->initialize();

    m_restorePressed = false;

    while (m_ptrCpu->resetInProgress())
        clock();
}

void C64Machine::clock()
{
    if (!m_bPoweredOn)
        return;

    ++m_cycles;

    m_ptrBus->clock();

    m_ptrVICII->clock();
    m_ptrCIA1->clock();
    m_ptrCIA2->clock();

    //
    // The VIC-II controls which chip owns the system bus.
    //
    m_ptrBus->setAEC(m_ptrVICII->aec());

    //
    // The VIC-II and CIA1 drives the CPU IRQ line.
    //
    m_ptrCpu->setIrqLine(m_ptrVICII->irq() || m_ptrCIA1->irq());

    //
    // RESTORE and CIA2 drive the CPU NMI line.
    //
    m_ptrCpu->setNmiLine(m_restorePressed || m_ptrCIA2->irq());

    //
    // BA low warns the CPU that the VIC-II needs the bus.
    // CPU read cycles are stalled while write cycles may
    // still complete.
    //
    if (m_ptrVICII->ba())
        m_ptrCpu->clock();
    else
        m_ptrCpu->clockReadyLow();
}

void C64Machine::runCycles(const quint64 cycles)
{
    for (quint64 cycle = 0; cycle < cycles; ++cycle)
        clock();
}

void C64Machine::keyPress(C64Key key)
{
    if (key == C64Key::Restore)
    {
        m_restorePressed = true;
        m_ptrCpu->setNmiLine(m_restorePressed || m_ptrCIA2->irq());
        return;
    }
    m_ptrKeyboard->press(key);
}
void C64Machine::keyRelease(C64Key key)
{
    if (key == C64Key::Restore)
    {
        m_restorePressed = false;
        m_ptrCpu->setNmiLine(m_restorePressed || m_ptrCIA2->irq());
        return;
    }
    m_ptrKeyboard->release(key);
}

void C64Machine::setTiming(const C64::Timing& timing)
{
    m_timing = timing;
    m_ptrVICII->setTiming(timing);
}
void C64Machine::writeVICIIRegister(const quint8 address, const quint8 value)
{
    m_ptrVICII->writeRegister(address, value);
}
void C64Machine::writeCIA1Register(const quint8 address, const quint8 value)
{
    m_ptrCIA1->writeRegister(address, value);
}

void C64Machine::writeCIA2Register(const quint8 address, const quint8 value)
{
    m_ptrCIA2->writeRegister(address, value);
}

quint8 C64Machine::readRAM(const quint16 address) const
{
    return m_ptrMemory->readRAM(address);
}
quint8 C64Machine::readColorRAM(const quint16 address) const
{
    return m_ptrMemory->readColorRAM(address);
}
bool C64Machine::viciiBA() const
{
    return m_ptrVICII->ba();
}
bool C64Machine::viciiAEC() const
{
    return m_ptrVICII->aec();
}
bool C64Machine::viciiBadLine() const
{
    return m_ptrVICII->badLine();
}
quint16 C64Machine::viciiVideoMatrixBaseAddress() const
{
    return m_ptrVICII->videoMatrixBaseAddress();
}
quint16 C64Machine::viciiVideoCounter() const
{
    return m_ptrVICII->videoCounter();
}
quint16 C64Machine::viciiVideoCounterBase() const
{
    return m_ptrVICII->videoCounterBase();
}
quint16 C64Machine::viciiRasterLine() const
{
    return m_ptrVICII->rasterLine();
}
quint8 C64Machine::viciiRasterCycle() const
{
    return m_ptrVICII->rasterCycle();
}
quint8 C64Machine::viciiVideoMatrixLine(const quint8 position) const
{
    return m_ptrVICII->videoMatrixLine(position);
}
quint8 C64Machine::viciiColorLine(const quint8 position) const
{
    return m_ptrVICII->colorLine(position);
}
quint8 C64Machine::readCIA1Register(const quint8 address) const
{
    return m_ptrCIA1->readRegister(address);
}
quint8 C64Machine::readCIA2Register(const quint8 address) const
{
    return m_ptrCIA2->readRegister(address);
}
quint16 C64Machine::cpuProgramCounter() const
{
    return m_ptrCpu->programCounter();
}
quint64 C64Machine::cpuCycles() const
{
    return m_ptrCpu->cycles();
}
bool C64Machine::cpuNmiLine() const
{
    return m_ptrCpu->nmiLine();
}
bool C64Machine::busAEC() const
{
    return m_ptrBus->aec();
}
quint8 C64Machine::busAccessCount() const
{
    return m_ptrBus->accessCount();
}
bool C64Machine::busLastAccessWasRead() const
{
    return m_ptrBus->lastAccessType() == C64Bus::AccessType::Read;
}
bool C64Machine::busLastAccessWasWrite() const
{
    return m_ptrBus->lastAccessType() == C64Bus::AccessType::Write;
}
bool C64Machine::busLastAccessWasVICII() const
{
    return m_ptrBus->lastAccessSource() == C64Bus::AccessSource::VICII;
}
quint16 C64Machine::busLastAccessAddress() const
{
    return m_ptrBus->lastAccessAddress();
}
quint8 C64Machine::busLastAccessValue() const
{
    return m_ptrBus->lastAccessValue();
}

const quint8* C64Machine::peekVideoFrame() const
{
    return m_ptrVICII->peekReadyFrame();
}
quint16 C64Machine::videoFrameWidth() const
{
    return m_ptrVICII->frameWidth();
}
quint16 C64Machine::videoFrameHeight() const
{
    return m_ptrVICII->frameHeight();
}
bool C64Machine::cia2SerialDataOutput() const
{
    return m_ptrCIA2Port->serialDataOutput();
}

bool C64Machine::cia2SerialClockOutput() const
{
    return m_ptrCIA2Port->serialClockOutput();
}

C64IODeviceManager::RegistrationResult C64Machine::registerIODevice(C64IODevice* ptrDevice)
{
    const C64IODeviceManager::RegistrationResult result = m_ptrIODeviceManager->registerDevice(ptrDevice);

    if (result == C64IODeviceManager::RegistrationResult::Success && m_bPoweredOn)
        softReset();

    return result;
}


bool C64Machine::unregisterIODevice(C64IODevice* ptrDevice)
{
    if (!m_ptrIODeviceManager->unregisterDevice(ptrDevice))
        return false;

    if (m_bPoweredOn)
        softReset();

    return true;
}

bool C64Machine::isIODeviceRegistered(C64IODevice* ptrDevice) const
{
    return m_ptrIODeviceManager->isRegistered(ptrDevice);
}

QList<C64IODeviceActivityEvent> C64Machine::takeIODeviceActivityEvents()
{
    return m_ptrIODeviceManager->takeActivityEvents();
}
