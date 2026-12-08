#include "GeoRAM.h"


GeoRAM::GeoRAM()
{
    for (quint16 address = MemoryWindowFirst; address <= MemoryWindowLast; ++address)
        m_ioAddresses.append(address);

    for (quint16 address = RegisterFirst; address <= RegisterLast; ++address)
        m_ioAddresses.append(address);

    setSizeKB(m_sizeKB);
}


const QList<quint16>& GeoRAM::ioAddresses() const
{
    return m_ioAddresses;
}


quint8 GeoRAM::read(const quint16 address)
{
    if (address < MemoryWindowFirst || address > MemoryWindowLast)
        return 0xFF;

    const quint32 offset = memoryOffset(address);

    if (offset >= static_cast<quint32>(m_memory.size()))
        return 0xFF;

    return static_cast<quint8>(m_memory.constData()[offset]);
}


void GeoRAM::write(const quint16 address, const quint8 value)
{
    if (address >= MemoryWindowFirst && address <= MemoryWindowLast)
    {
        const quint32 offset = memoryOffset(address);

        if (offset < static_cast<quint32>(m_memory.size()))
            m_memory.data()[offset] = static_cast<char>(value);

        return;
    }

    if (address < RegisterFirst || address > RegisterLast)
        return;

    if ((address & 0x0001) == 0)
        m_pageRegister = value & 0x3F;
    else
        m_blockRegister = value;

    recordActivity(Activity::PageSet);
}


void GeoRAM::initialize()
{
    resetRegisters();
}


void GeoRAM::reset()
{
    resetRegisters();
}


quint32 GeoRAM::sizeKB() const
{
    return m_sizeKB;
}


bool GeoRAM::setSizeKB(const quint32 sizeKB)
{
    if (!GeoRAMConfiguration::isValidSize(sizeKB))
        return false;

    m_sizeKB = sizeKB;
    m_memory.resize(static_cast<qsizetype>(sizeKB * 1024));
    m_memory.fill('\0');

    resetRegisters();

    return true;
}


void GeoRAM::resetRegisters()
{
    m_pageRegister = 0;
    m_blockRegister = 0;
}


quint32 GeoRAM::memoryOffset(const quint16 address) const
{
    const quint32 blockCount = (m_sizeKB * 1024) / BlockSize;
    const quint32 blockMask = blockCount - 1;

    const quint32 block = static_cast<quint32>(m_blockRegister) & blockMask;
    const quint32 page = static_cast<quint32>(m_pageRegister);

    const quint32 offset =
        (block * PagesPerBlock + page) * PageSize +
        (address - MemoryWindowFirst);

    return offset;
}
