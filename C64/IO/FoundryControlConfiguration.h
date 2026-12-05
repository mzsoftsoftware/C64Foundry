
#pragma once

#include "C64IODeviceConfiguration.h"


class FoundryControlConfiguration : public C64IODeviceConfiguration
{
public:
    FoundryControlConfiguration();

    C64IODeviceConfiguration* clone() const override;

protected:
    bool equals(const C64IODeviceConfiguration& other) const override;
};
