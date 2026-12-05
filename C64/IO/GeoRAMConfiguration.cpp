#include "GeoRAMConfiguration.h"


GeoRAMConfiguration::GeoRAMConfiguration()
    : C64IODeviceConfiguration(C64IODeviceType::GeoRAM)
{
}


quint32 GeoRAMConfiguration::sizeKB() const
{
    return m_sizeKB;
}


void GeoRAMConfiguration::setSizeKB(const quint32 sizeKB)
{
    if (isValidSize(sizeKB))
        m_sizeKB = sizeKB;
}


bool GeoRAMConfiguration::isValidSize(const quint32 sizeKB)
{
    return sizeKB == Size512KB ||
           sizeKB == Size1MB ||
           sizeKB == Size2MB ||
           sizeKB == Size4MB;
}


C64IODeviceConfiguration* GeoRAMConfiguration::clone() const
{
    return new GeoRAMConfiguration(*this);
}


bool GeoRAMConfiguration::equals(const C64IODeviceConfiguration& other) const
{
    const GeoRAMConfiguration* ptrOther =
        dynamic_cast<const GeoRAMConfiguration*>(&other);

    if (ptrOther == nullptr)
        return false;

    return m_sizeKB == ptrOther->m_sizeKB;
}
