#pragma once

#include <QList>
#include <QSharedPointer>

#include "C64IODeviceRequest.h"
#include "C64IODeviceSystemResponse.h"


class C64IODeviceSystem;


class C64IODeviceSystemRequest : public C64IODeviceRequest
{
public:
    virtual bool execute(C64IODeviceSystem& system, C64IODeviceSystemResponse& response) const = 0;

protected:
    C64IODeviceSystemRequest() = default;
};


class C64IODeviceGetConfigurationsRequest : public C64IODeviceSystemRequest
{
public:
    QSharedPointer<C64IODeviceResponse> createResponse() const override
    {
        return QSharedPointer<C64IODeviceResponse>(
            new C64IODeviceGetConfigurationsResponse(id()));
    }

    bool execute(C64IODeviceSystem& system, C64IODeviceSystemResponse& response) const override;
};


class C64IODeviceRestoreConfigurationsRequest : public C64IODeviceSystemRequest
{
public:
    using ConfigurationPtr = QSharedPointer<C64IODeviceConfiguration>;

    explicit C64IODeviceRestoreConfigurationsRequest(const QList<ConfigurationPtr>& configurations)
    {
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

    const QList<ConfigurationPtr>& configurations() const
    {
        return m_configurations;
    }

    QSharedPointer<C64IODeviceResponse> createResponse() const override
    {
        return QSharedPointer<C64IODeviceResponse>(
            new C64IODeviceRestoreConfigurationsResponse(id()));
    }

    bool execute(C64IODeviceSystem& system, C64IODeviceSystemResponse& response) const override;

private:
    QList<ConfigurationPtr> m_configurations;
};


class C64IODeviceSetEnabledRequest : public C64IODeviceSystemRequest
{
public:
    C64IODeviceSetEnabledRequest(Emulator::IODevice device, bool enabled)
        : m_device(device)
        , m_enabled(enabled)
    {
    }

    Emulator::IODevice device() const { return m_device; }
    bool enabled() const { return m_enabled; }

    QSharedPointer<C64IODeviceResponse> createResponse() const override
    {
        C64IODeviceSetEnabledResponse* ptrResponse =
            new C64IODeviceSetEnabledResponse(id());

        ptrResponse->setDevice(m_device);
        ptrResponse->setEnabled(m_enabled);

        return QSharedPointer<C64IODeviceResponse>(ptrResponse);
    }

    bool execute(C64IODeviceSystem& system, C64IODeviceSystemResponse& response) const override;

private:
    Emulator::IODevice m_device;
    bool m_enabled;
};

class C64IODeviceSetConfigurationRequest : public C64IODeviceSystemRequest
{
public:
    explicit C64IODeviceSetConfigurationRequest(const C64IODeviceConfiguration& configuration)
        : m_ptrConfiguration(configuration.clone())
    {
    }

    C64IODeviceType type() const
    {
        return m_ptrConfiguration.isNull()
        ? C64IODeviceType::GeoRAM
        : m_ptrConfiguration->type();
    }

    QSharedPointer<C64IODeviceResponse> createResponse() const override
    {
        C64IODeviceSetConfigurationResponse* ptrResponse =
            new C64IODeviceSetConfigurationResponse(id());

        ptrResponse->setType(type());

        return QSharedPointer<C64IODeviceResponse>(ptrResponse);
    }

    bool execute(C64IODeviceSystem& system, C64IODeviceSystemResponse& response) const override;

private:
    QSharedPointer<C64IODeviceConfiguration> m_ptrConfiguration;
};
