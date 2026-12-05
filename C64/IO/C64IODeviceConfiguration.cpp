#include "C64IODeviceConfiguration.h"


C64IODeviceConfiguration::C64IODeviceConfiguration(const C64IODeviceType type)
    : m_type(type)
{
}


C64IODeviceType C64IODeviceConfiguration::type() const
{
    return m_type;
}


bool C64IODeviceConfiguration::enabled() const
{
    return m_enabled;
}


void C64IODeviceConfiguration::setEnabled(const bool enabled)
{
    m_enabled = enabled;
}


bool C64IODeviceConfiguration::operator==(const C64IODeviceConfiguration& other) const
{
    return m_type == other.m_type &&
           m_enabled == other.m_enabled &&
           equals(other);
}


bool C64IODeviceConfiguration::operator!=(const C64IODeviceConfiguration& other) const
{
    return !(*this == other);
}
