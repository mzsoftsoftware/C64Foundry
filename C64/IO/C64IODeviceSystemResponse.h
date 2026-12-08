#pragma once

#include <QList>
#include <QSharedPointer>

#include "C64IODeviceResponse.h"
#include "C64IODeviceConfiguration.h"
#include "Emulator/EmulatorTypes.h"


class C64IODeviceSystemResponse : public C64IODeviceResponse
{
public:
    explicit C64IODeviceSystemResponse(RequestId requestId)
        : C64IODeviceResponse(requestId)
    {
    }
};


class C64IODeviceGetConfigurationsResponse : public C64IODeviceSystemResponse
{
public:
    using ConfigurationPtr = QSharedPointer<C64IODeviceConfiguration>;

    explicit C64IODeviceGetConfigurationsResponse(RequestId requestId)
        : C64IODeviceSystemResponse(requestId)
    {
    }

    const QList<ConfigurationPtr>& configurations() const
    {
        return m_configurations;
    }

    void setConfigurations(const QList<ConfigurationPtr>& configurations)
    {
        m_configurations.clear();

        for (const ConfigurationPtr& ptrConfiguration : configurations)
        {
            if (ptrConfiguration.isNull())
            {
                m_configurations.append(ConfigurationPtr());
                continue;
            }

            m_configurations.append(ConfigurationPtr(ptrConfiguration->clone()));
        }
    }

private:
    QList<ConfigurationPtr> m_configurations;
};


class C64IODeviceRestoreConfigurationsResponse : public C64IODeviceSystemResponse
{
public:
    explicit C64IODeviceRestoreConfigurationsResponse(RequestId requestId)
        : C64IODeviceSystemResponse(requestId)
    {
    }
};


class C64IODeviceSetEnabledResponse : public C64IODeviceSystemResponse
{
public:
    explicit C64IODeviceSetEnabledResponse(RequestId requestId)
        : C64IODeviceSystemResponse(requestId)
    {
    }

    Emulator::IODevice device() const { return m_device; }
    void setDevice(Emulator::IODevice device) { m_device = device; }

    bool enabled() const { return m_enabled; }
    void setEnabled(bool enabled) { m_enabled = enabled; }

private:
    Emulator::IODevice m_device = Emulator::IODevice::FoundryControl;
    bool m_enabled = false;
};

class C64IODeviceSetConfigurationResponse : public C64IODeviceSystemResponse
{
public:
    explicit C64IODeviceSetConfigurationResponse(RequestId requestId)
        : C64IODeviceSystemResponse(requestId)
    {
    }

    C64IODeviceType type() const { return m_type; }
    void setType(C64IODeviceType type) { m_type = type; }

private:
    C64IODeviceType m_type = C64IODeviceType::GeoRAM;
};
