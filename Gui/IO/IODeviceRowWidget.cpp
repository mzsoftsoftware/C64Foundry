#include "IODeviceRowWidget.h"

#include "C64/IO/C64IODeviceSystemResponse.h"


IODeviceRowWidget::IODeviceRowWidget(Emulator::IODevice device, QWidget* parent)
    : QWidget(parent)
    , m_device(device)
{
}


IODeviceRowWidget::~IODeviceRowWidget()
{
}


void IODeviceRowWidget::setConfiguration(
    const C64IODeviceConfiguration& configuration)
{
    m_ptrConfiguration.reset(configuration.clone());

    if (m_ptrConfiguration.isNull())
        return;

    applyConfiguration(*m_ptrConfiguration);
    setControlsEnabled(!m_bBusy);
}


void IODeviceRowWidget::processActivityEvent(const EmulatorIODeviceEvent& event)
{
    if (event.device != m_device)
        return;

    applyActivityEvent(event);
}


void IODeviceRowWidget::handleResponse(
    QSharedPointer<C64IODeviceResponse> response)
{
    if (response.isNull() || m_requestId == 0 ||
        response->requestId() != m_requestId)
    {
        return;
    }

    const C64IODeviceSetEnabledResponse* ptrSetResponse =
        dynamic_cast<const C64IODeviceSetEnabledResponse*>(response.data());

    if (ptrSetResponse == nullptr)
    {
        finishRequest();
        setPowerButtonChecked(isEnabled());
        setOperationState(IECOperationStatusWidget::State::Failed,
                          tr("Invalid I/O device response"));
        return;
    }

    if (!response->success())
    {
        const QString message = resultMessage(response->result());

        finishRequest();
        setPowerButtonChecked(isEnabled());
        setOperationState(IECOperationStatusWidget::State::Failed, message);
        return;
    }

    if (m_ptrConfiguration.isNull())
    {
        finishRequest();
        setOperationState(IECOperationStatusWidget::State::Failed,
                          tr("I/O device configuration is missing"));
        return;
    }

    m_ptrConfiguration->setEnabled(ptrSetResponse->enabled());

    finishRequest();

    applyConfiguration(*m_ptrConfiguration);
    setPowerButtonChecked(ptrSetResponse->enabled());
    setOperationState(IECOperationStatusWidget::State::Success);

    emit enabledChanged(m_device, ptrSetResponse->enabled());
}


void IODeviceRowWidget::setRequestId(
    C64IODeviceRequest::RequestId requestId)
{
    m_requestId = requestId;
}


void IODeviceRowWidget::requestSubmissionFailed()
{
    finishRequest();
    setPowerButtonChecked(isEnabled());
    setOperationState(IECOperationStatusWidget::State::Failed,
                      tr("Could not submit I/O device request"));
}


Emulator::IODevice IODeviceRowWidget::device() const
{
    return m_device;
}


bool IODeviceRowWidget::isEnabled() const
{
    return !m_ptrConfiguration.isNull() && m_ptrConfiguration->enabled();
}


const C64IODeviceConfiguration* IODeviceRowWidget::configuration() const
{
    return m_ptrConfiguration.data();
}


void IODeviceRowWidget::requestPowerChange(bool enabled)
{
    if (m_ptrConfiguration.isNull() || m_bBusy)
    {
        setPowerButtonChecked(isEnabled());
        return;
    }

    if (enabled == isEnabled())
    {
        setPowerButtonChecked(isEnabled());
        return;
    }

    setPowerButtonChecked(isEnabled());

    m_bBusy = true;
    setControlsEnabled(false);
    setOperationState(IECOperationStatusWidget::State::Pending);

    emit powerRequestRequested(m_device, enabled);
}


void IODeviceRowWidget::finishRequest()
{
    m_requestId = 0;
    m_bBusy = false;
    setControlsEnabled(true);
}


QString IODeviceRowWidget::resultMessage(C64IODeviceResponse::Result result) const
{
    switch (result)
    {
    case C64IODeviceResponse::Result::Success:
        return tr("Operation successful");

    case C64IODeviceResponse::Result::Failed:
        return tr("I/O device operation failed");

    case C64IODeviceResponse::Result::InvalidParameter:
        return tr("Invalid I/O device parameter");

    case C64IODeviceResponse::Result::DeviceUnavailable:
        return tr("I/O device is not available in this version");

    case C64IODeviceResponse::Result::RegistrationFailed:
        return tr("I/O device registration failed");

    case C64IODeviceResponse::Result::Cancelled:
        return tr("Operation cancelled");
    }

    return tr("Unknown I/O device error");
}

void IODeviceRowWidget::setBusy(bool busy)
{
    m_bBusy = busy;
    setControlsEnabled(!m_bBusy);
}


void IODeviceRowWidget::setOperationStatus(
    IECOperationStatusWidget::State state, const QString& message)
{
    setOperationState(state, message);
}
