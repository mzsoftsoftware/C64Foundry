#pragma once

#include <QtGlobal>


enum class C64IODeviceType
{
    FoundryControl,
    GeoRAM
};


class C64IODeviceConfiguration
{
public:
    explicit C64IODeviceConfiguration(C64IODeviceType type);
    virtual ~C64IODeviceConfiguration() = default;

    C64IODeviceConfiguration(const C64IODeviceConfiguration&) = default;
    C64IODeviceConfiguration& operator=(const C64IODeviceConfiguration&) = default;

    C64IODeviceType type() const;
    bool enabled() const;

    void setEnabled(bool enabled);

    virtual C64IODeviceConfiguration* clone() const = 0;

    bool operator==(const C64IODeviceConfiguration& other) const;
    bool operator!=(const C64IODeviceConfiguration& other) const;

protected:
    virtual bool equals(const C64IODeviceConfiguration& other) const = 0;

private:
    C64IODeviceType m_type;
    bool m_enabled = false;
};
