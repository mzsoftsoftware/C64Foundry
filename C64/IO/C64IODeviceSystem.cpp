#include "C64IODeviceSystem.h"

#include "C64/C64Machine.h"
#include "C64IODevice.h"
#include "C64IODeviceManager.h"
#include "C64IODeviceConfigurationValidator.h"
#include "FoundryControl.h"
#include "FoundryControlConfiguration.h"
#include "GeoRAMConfiguration.h"
#include "C64IODeviceRequest.h"
#include "C64IODeviceSystemRequest.h"


C64IODeviceSystem::C64IODeviceSystem(C64Machine* ptrMachine, FoundryControl* ptrFoundryControl, C64IODevice* ptrGeoRAM)
    : m_ptrMachine(ptrMachine)
    , m_ptrFoundryControl(ptrFoundryControl)
    , m_ptrGeoRAM(ptrGeoRAM)
{
    m_configurations.append(ConfigurationPtr(new FoundryControlConfiguration()));
    m_configurations.append(ConfigurationPtr(new GeoRAMConfiguration()));
}


QList<C64IODeviceSystem::ConfigurationPtr> C64IODeviceSystem::configurations() const
{
    QList<ConfigurationPtr> result;

    for (const ConfigurationPtr& ptrConfiguration : m_configurations)
    {
        if (ptrConfiguration.isNull())
        {
            result.append(ConfigurationPtr());
            continue;
        }

        result.append(ConfigurationPtr(ptrConfiguration->clone()));
    }

    return result;
}


C64IODevice* C64IODeviceSystem::device(Emulator::IODevice deviceType) const
{
    switch (deviceType)
    {
    case Emulator::IODevice::FoundryControl:
        return m_ptrFoundryControl;

    case Emulator::IODevice::GeoRAM:
        return m_ptrGeoRAM;
    }

    return nullptr;
}


C64IODeviceSystem::ConfigurationPtr C64IODeviceSystem::configuration(Emulator::IODevice deviceType) const
{
    C64IODeviceType type;

    switch (deviceType)
    {
    case Emulator::IODevice::FoundryControl:
        type = C64IODeviceType::FoundryControl;
        break;

    case Emulator::IODevice::GeoRAM:
        type = C64IODeviceType::GeoRAM;
        break;

    default:
        return {};
    }

    for (const ConfigurationPtr& ptrConfiguration : m_configurations)
    {
        if (!ptrConfiguration.isNull() && ptrConfiguration->type() == type)
            return ptrConfiguration;
    }

    return {};
}

bool C64IODeviceSystem::applyDeviceState(Emulator::IODevice deviceType, bool enabled)
{
    if (m_ptrMachine == nullptr)
        return false;

    C64IODevice* ptrDevice = device(deviceType);

    if (ptrDevice == nullptr)
        return !enabled;

    const bool registered = m_ptrMachine->isIODeviceRegistered(ptrDevice);

    if (registered == enabled)
        return true;

    if (enabled)
    {
        const C64IODeviceManager::RegistrationResult result =
            m_ptrMachine->registerIODevice(ptrDevice);

        return result == C64IODeviceManager::RegistrationResult::Success;
    }

    return m_ptrMachine->unregisterIODevice(ptrDevice);
}


C64IODeviceResponse::Result C64IODeviceSystem::setEnabled(Emulator::IODevice deviceType, bool enabled)
{
    ConfigurationPtr ptrConfiguration = configuration(deviceType);

    if (ptrConfiguration.isNull())
        return C64IODeviceResponse::Result::InvalidParameter;

    C64IODevice* ptrDevice = device(deviceType);

    //
    // A not-yet-implemented device can be switched off in the stored
    // configuration, but cannot be activated.
    //
    if (ptrDevice == nullptr)
    {
        if (enabled)
            return C64IODeviceResponse::Result::DeviceUnavailable;

        ptrConfiguration->setEnabled(false);
        return C64IODeviceResponse::Result::Success;
    }

    if (ptrDevice == m_ptrFoundryControl)
    {
        const FoundryControlConfiguration* ptrFoundryConfiguration =
            dynamic_cast<const FoundryControlConfiguration*>(ptrConfiguration.data());

        if (ptrFoundryConfiguration == nullptr)
            return C64IODeviceResponse::Result::InvalidParameter;
    }

    if (!applyDeviceState(deviceType, enabled))
        return C64IODeviceResponse::Result::RegistrationFailed;

    ptrConfiguration->setEnabled(enabled);

    return C64IODeviceResponse::Result::Success;
}



bool C64IODeviceSystem::restoreConfigurations(const QList<ConfigurationPtr>& configurations)
{
    if (m_ptrMachine == nullptr)
        return false;

    QList<ConfigurationPtr> stagedConfigurations;

    for (const ConfigurationPtr& ptrConfiguration : configurations)
    {
        if (ptrConfiguration.isNull())
            return false;

        stagedConfigurations.append(ConfigurationPtr(ptrConfiguration->clone()));
    }

    QStringList errors;

    if (!C64IODeviceConfigurationValidator::validate(stagedConfigurations, &errors))
        return false;

    bool hasFoundryControl = false;
    bool hasGeoRAM = false;
    bool foundryControlEnabled = false;
    bool geoRAMEnabled = false;

    for (const ConfigurationPtr& ptrConfiguration : stagedConfigurations)
    {
        if (ptrConfiguration->type() == C64IODeviceType::FoundryControl)
        {
            hasFoundryControl = true;
            foundryControlEnabled = ptrConfiguration->enabled();
        }
        else if (ptrConfiguration->type() == C64IODeviceType::GeoRAM)
        {
            hasGeoRAM = true;
            geoRAMEnabled = ptrConfiguration->enabled();
        }
    }

    if (!hasFoundryControl || !hasGeoRAM)
        return false;

    const bool foundryControlWasRegistered =
        m_ptrFoundryControl != nullptr &&
        m_ptrMachine->isIODeviceRegistered(m_ptrFoundryControl);

    const bool geoRAMWasRegistered =
        m_ptrGeoRAM != nullptr &&
        m_ptrMachine->isIODeviceRegistered(m_ptrGeoRAM);

    if (foundryControlWasRegistered != foundryControlEnabled)
    {
        if (!applyDeviceState(Emulator::IODevice::FoundryControl, foundryControlEnabled))
            return false;
    }

    if (m_ptrGeoRAM != nullptr && geoRAMWasRegistered != geoRAMEnabled)
    {
        if (!applyDeviceState(Emulator::IODevice::GeoRAM, geoRAMEnabled))
        {
            if (foundryControlWasRegistered != foundryControlEnabled)
                applyDeviceState(Emulator::IODevice::FoundryControl, foundryControlWasRegistered);

            return false;
        }
    }

    //
    // GeoRAM is not yet implemented. Its configuration, including its
    // enabled state, is deliberately retained without runtime registration.
    //
    m_configurations.swap(stagedConfigurations);

    return true;
}


C64IODeviceResponse::Result C64IODeviceSystem::processRequest(const C64IODeviceRequest& request, C64IODeviceResponse& response)
{
    const C64IODeviceSystemRequest* ptrSystemRequest =
        dynamic_cast<const C64IODeviceSystemRequest*>(&request);

    if (ptrSystemRequest == nullptr)
        return C64IODeviceResponse::Result::InvalidParameter;

    C64IODeviceSystemResponse* ptrSystemResponse =
        dynamic_cast<C64IODeviceSystemResponse*>(&response);

    if (ptrSystemResponse == nullptr)
        return C64IODeviceResponse::Result::InvalidParameter;

    if (!ptrSystemRequest->execute(*this, *ptrSystemResponse))
        return ptrSystemResponse->result();

    return C64IODeviceResponse::Result::Success;
}

C64IODeviceResponse::Result C64IODeviceSystem::setConfiguration(
    const C64IODeviceConfiguration& configuration)
{
    ConfigurationPtr ptrCurrentConfiguration =
        this->configuration(
            configuration.type() == C64IODeviceType::FoundryControl
                ? Emulator::IODevice::FoundryControl
                : Emulator::IODevice::GeoRAM);

    if (ptrCurrentConfiguration.isNull())
        return C64IODeviceResponse::Result::InvalidParameter;

    // Einstellungen dürfen nur geändert werden, wenn das Gerät ausgeschaltet ist.
    if (ptrCurrentConfiguration->enabled())
        return C64IODeviceResponse::Result::InvalidState;

    ConfigurationPtr ptrNewConfiguration(configuration.clone());

    if (ptrNewConfiguration.isNull())
        return C64IODeviceResponse::Result::Failed;

    QList<ConfigurationPtr> stagedConfigurations;

    bool configurationReplaced = false;

    for (const ConfigurationPtr& ptrExistingConfiguration : m_configurations)
    {
        if (ptrExistingConfiguration.isNull())
            return C64IODeviceResponse::Result::Failed;

        if (ptrExistingConfiguration->type() == configuration.type())
        {
            stagedConfigurations.append(ptrNewConfiguration);
            configurationReplaced = true;
        }
        else
        {
            stagedConfigurations.append(
                ConfigurationPtr(ptrExistingConfiguration->clone()));
        }
    }

    if (!configurationReplaced)
        return C64IODeviceResponse::Result::InvalidParameter;

    // Die Geräteeinstellung darf den Aktivierungszustand nicht verändern.
    if (ptrNewConfiguration->enabled())
        return C64IODeviceResponse::Result::InvalidParameter;

    QStringList errors;

    if (!C64IODeviceConfigurationValidator::validate(
            stagedConfigurations, &errors))
    {
        return C64IODeviceResponse::Result::InvalidParameter;
    }

    m_configurations.swap(stagedConfigurations);

    return C64IODeviceResponse::Result::Success;
}
