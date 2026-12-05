#include "FoundryControlConfiguration.h"


FoundryControlConfiguration::FoundryControlConfiguration()
    : C64IODeviceConfiguration(C64IODeviceType::FoundryControl)
{
}


C64IODeviceConfiguration* FoundryControlConfiguration::clone() const
{
    return new FoundryControlConfiguration(*this);
}


bool FoundryControlConfiguration::equals(const C64IODeviceConfiguration& other) const
{
    return dynamic_cast<const FoundryControlConfiguration*>(&other) != nullptr;
}
