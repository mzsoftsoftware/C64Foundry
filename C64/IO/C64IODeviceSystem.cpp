#include "C64IODeviceSystem.h"

#include "C64/C64Machine.h"
#include "C64IODevice.h"
#include "C64IODeviceManager.h"
#include "C64IODeviceConfigurationValidator.h"
#include "C64IODeviceRequest.h"
#include "C64IODeviceSystemRequest.h"

#include "FoundryControl.h"
#include "FoundryControlConfiguration.h"

#include "GeoRAM.h"
#include "GeoRAMConfiguration.h"


C64IODeviceSystem::C64IODeviceSystem(C64Machine* ptrMachine, FoundryControl* ptrFoundryControl, GeoRAM* ptrGeoRAM)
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

    const FoundryControlConfiguration* ptrFoundryConfiguration = nullptr;
    const GeoRAMConfiguration* ptrGeoRAMConfiguration = nullptr;

    for (const ConfigurationPtr& ptrConfiguration : stagedConfigurations)
    {
        if (ptrConfiguration->type() == C64IODeviceType::FoundryControl)
            ptrFoundryConfiguration = dynamic_cast<const FoundryControlConfiguration*>(ptrConfiguration.data());
        else if (ptrConfiguration->type() == C64IODeviceType::GeoRAM)
            ptrGeoRAMConfiguration = dynamic_cast<const GeoRAMConfiguration*>(ptrConfiguration.data());
    }

    if (ptrFoundryConfiguration == nullptr || ptrGeoRAMConfiguration == nullptr)
        return false;

    const bool foundryControlEnabled = ptrFoundryConfiguration->enabled();
    const bool geoRAMEnabled = ptrGeoRAMConfiguration->enabled();

    const bool foundryControlWasRegistered =
        m_ptrFoundryControl != nullptr &&
        m_ptrMachine->isIODeviceRegistered(m_ptrFoundryControl);

    const bool geoRAMWasRegistered =
        m_ptrGeoRAM != nullptr &&
        m_ptrMachine->isIODeviceRegistered(m_ptrGeoRAM);

    const quint32 previousGeoRAMSize =
        m_ptrGeoRAM != nullptr ? m_ptrGeoRAM->sizeKB() : 0;

    if (m_ptrGeoRAM != nullptr)
    {
        if (geoRAMWasRegistered && m_ptrGeoRAM->sizeKB() != ptrGeoRAMConfiguration->sizeKB())
            return false;

        if (m_ptrGeoRAM->sizeKB() != ptrGeoRAMConfiguration->sizeKB())
        {
            if (!m_ptrGeoRAM->setSizeKB(ptrGeoRAMConfiguration->sizeKB()))
                return false;
        }
    }
    if (foundryControlWasRegistered != foundryControlEnabled)
    {
        if (!applyDeviceState(Emulator::IODevice::FoundryControl, foundryControlEnabled))
        {
            if (m_ptrGeoRAM != nullptr && previousGeoRAMSize != 0)
                m_ptrGeoRAM->setSizeKB(previousGeoRAMSize);

            return false;
        }
    }

    if (m_ptrGeoRAM != nullptr && geoRAMWasRegistered != geoRAMEnabled)
    {
        if (!applyDeviceState(Emulator::IODevice::GeoRAM, geoRAMEnabled))
        {
            if (foundryControlWasRegistered != foundryControlEnabled)
                applyDeviceState(Emulator::IODevice::FoundryControl, foundryControlWasRegistered);

            if (previousGeoRAMSize != 0)
                m_ptrGeoRAM->setSizeKB(previousGeoRAMSize);

            return false;
        }
    }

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
    Emulator::IODevice deviceType;

    switch (configuration.type())
    {
    case C64IODeviceType::FoundryControl:
        deviceType = Emulator::IODevice::FoundryControl;
        break;

    case C64IODeviceType::GeoRAM:
        deviceType = Emulator::IODevice::GeoRAM;
        break;

    default:
        return C64IODeviceResponse::Result::InvalidParameter;
    }

    ConfigurationPtr ptrCurrentConfiguration = this->configuration(deviceType);

    if (ptrCurrentConfiguration.isNull())
        return C64IODeviceResponse::Result::InvalidParameter;

    ConfigurationPtr ptrNewConfiguration(configuration.clone());

    if (ptrNewConfiguration.isNull())
        return C64IODeviceResponse::Result::Failed;

    // Eine Konfigurationsänderung darf den Power-Zustand
    // des Gerätes nicht verändern.
    if (ptrNewConfiguration->enabled() != ptrCurrentConfiguration->enabled())
        return C64IODeviceResponse::Result::InvalidParameter;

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

    QStringList errors;

    if (!C64IODeviceConfigurationValidator::validate(stagedConfigurations, &errors))
        return C64IODeviceResponse::Result::InvalidParameter;

    if (configuration.type() == C64IODeviceType::GeoRAM)
    {
        if (m_ptrGeoRAM == nullptr)
            return C64IODeviceResponse::Result::DeviceUnavailable;

        const GeoRAMConfiguration* ptrGeoRAMConfiguration =
            dynamic_cast<const GeoRAMConfiguration*>(ptrNewConfiguration.data());

        if (ptrGeoRAMConfiguration == nullptr)
            return C64IODeviceResponse::Result::InvalidParameter;

        if (m_ptrGeoRAM->sizeKB() != ptrGeoRAMConfiguration->sizeKB())
        {
            if (!m_ptrGeoRAM->setSizeKB(ptrGeoRAMConfiguration->sizeKB()))
                return C64IODeviceResponse::Result::InvalidParameter;

            // Die Speichergröße wurde geändert.
            // Der C64 wird vollständig soft zurückgesetzt.
            if (m_ptrMachine != nullptr)
                m_ptrMachine->softReset();
        }
    }

    m_configurations.swap(stagedConfigurations);

    return C64IODeviceResponse::Result::Success;
}

QList<quint8> C64IODeviceSystem::takeFoundryControlStatusChanges()
{
    if (m_ptrFoundryControl == nullptr)
        return QList<quint8>();

    return m_ptrFoundryControl->takeStatusChanges();
}
