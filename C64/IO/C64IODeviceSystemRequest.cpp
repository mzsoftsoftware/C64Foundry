#include "C64IODeviceSystemRequest.h"

#include "C64IODeviceSystem.h"


bool C64IODeviceGetConfigurationsRequest::execute(C64IODeviceSystem& system, C64IODeviceSystemResponse& response) const
{
    C64IODeviceGetConfigurationsResponse* ptrResponse =
        dynamic_cast<C64IODeviceGetConfigurationsResponse*>(&response);

    if (ptrResponse == nullptr)
        return false;

    ptrResponse->setConfigurations(system.configurations());

    return true;
}


bool C64IODeviceRestoreConfigurationsRequest::execute(C64IODeviceSystem& system, C64IODeviceSystemResponse& response) const
{
    if (dynamic_cast<C64IODeviceRestoreConfigurationsResponse*>(&response) == nullptr)
        return false;

    return system.restoreConfigurations(configurations());
}


bool C64IODeviceSetEnabledRequest::execute(C64IODeviceSystem& system, C64IODeviceSystemResponse& response) const
{
    C64IODeviceSetEnabledResponse* ptrResponse =
        dynamic_cast<C64IODeviceSetEnabledResponse*>(&response);

    if (ptrResponse == nullptr)
        return false;

    const C64IODeviceResponse::Result result =
        system.setEnabled(device(), enabled());

    ptrResponse->setResult(result);

    return result == C64IODeviceResponse::Result::Success;
}

bool C64IODeviceSetConfigurationRequest::execute(
    C64IODeviceSystem& system,
    C64IODeviceSystemResponse& response) const
{
    C64IODeviceSetConfigurationResponse* ptrResponse =
        dynamic_cast<C64IODeviceSetConfigurationResponse*>(&response);

    if (ptrResponse == nullptr || m_ptrConfiguration.isNull())
        return false;

    const C64IODeviceResponse::Result result =
        system.setConfiguration(*m_ptrConfiguration);

    ptrResponse->setResult(result);

    return result == C64IODeviceResponse::Result::Success;
}
