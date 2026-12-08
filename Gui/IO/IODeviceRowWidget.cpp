#include "IODeviceRowWidget.h"

#include "Emulator/EmulatorController.h"
#include "Emulator/EmulatorRequest.h"
#include "Emulator/EmulatorResponse.h"

#include <QSignalBlocker>


IODeviceRowWidget::IODeviceRowWidget(Emulator::IODevice device, QWidget* parent)
    : QWidget(parent)
    , m_device(device)
{
}


IODeviceRowWidget::~IODeviceRowWidget()
{
}


void IODeviceRowWidget::setController(EmulatorController* ptrController)
{
    if (m_ptrController == ptrController)
        return;

    if (m_ptrController != nullptr)
        disconnect(m_ptrController, nullptr, this, nullptr);

    m_ptrController = ptrController;

    m_requestId = 0;
    m_bBusy = false;

    if (m_ptrController == nullptr)
    {
        setControlsEnabled(false);
        return;
    }

    connect(m_ptrController, &EmulatorController::requestDone,
            this, &IODeviceRowWidget::onRequestDone);
    connect(m_ptrController, &EmulatorController::ioDeviceEventsChanged,
            this, &IODeviceRowWidget::onIODeviceEventsChanged);

    onControllerSet();
    setControlsEnabled(true);
}


void IODeviceRowWidget::setConfiguration(
    const C64IODeviceConfiguration& configuration)
{
    m_ptrConfiguration.reset(configuration.clone());

    if (m_ptrConfiguration.isNull())
        return;

    applyConfiguration(*m_ptrConfiguration);
    setControlsEnabled(m_ptrController != nullptr && !m_bBusy);
}


void IODeviceRowWidget::processActivityEvent(const EmulatorIODeviceEvent& event)
{
    if (event.device != m_device)
        return;

    applyActivityEvent(event);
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


void IODeviceRowWidget::onControllerSet()
{
}


void IODeviceRowWidget::requestPowerChange(bool enabled)
{
    if (m_ptrController == nullptr || m_ptrConfiguration.isNull() || m_bBusy)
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
    submitRequest(enabled);
}

bool IODeviceRowWidget::submitRequest(bool enabled)
{
    if (m_ptrController == nullptr || m_bBusy)
        return false;

    m_bPendingEnabled = enabled;
    m_bBusy = true;

    setControlsEnabled(false);
    setOperationState(IECOperationStatusWidget::State::Pending);

    m_requestId = m_ptrController->request(
        new EmulatorRequestSetIODeviceEnabled(m_device, enabled));

    if (m_requestId != 0)
        return true;

    m_requestId = 0;
    m_bBusy = false;

    setPowerButtonChecked(isEnabled());
    setControlsEnabled(true);
    setOperationState(IECOperationStatusWidget::State::Failed,
                      tr("Could not submit I/O device request"));

    return false;
}


void IODeviceRowWidget::setBusy(bool busy)
{
    if (m_bBusy == busy)
        return;

    m_bBusy = busy;
    setControlsEnabled(!busy && m_ptrController != nullptr);
}


void IODeviceRowWidget::finishRequest()
{
    m_requestId = 0;
    m_bBusy = false;
    setControlsEnabled(m_ptrController != nullptr);
}


void IODeviceRowWidget::onRequestDone(QSharedPointer<EmulatorResponse> response)
{
    if (response.isNull() || m_requestId == 0 ||
        response->id() != m_requestId)
    {
        return;
    }

    if (response->type() != EmulatorRequest::Type::SetIODeviceEnabled)
        return;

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

    m_ptrConfiguration->setEnabled(m_bPendingEnabled);

    finishRequest();

    setPowerButtonChecked(m_bPendingEnabled);
    setOperationState(IECOperationStatusWidget::State::Success);

    emit enabledChanged(m_device, m_bPendingEnabled);
}


QString IODeviceRowWidget::resultMessage(EmulatorResponse::Result result) const
{
    switch (result)
    {
    case EmulatorResponse::Result::Success:
        return tr("Operation successful");

    case EmulatorResponse::Result::Failed:
        return tr("I/O device operation failed");

    case EmulatorResponse::Result::InvalidState:
        return tr("The emulator is in an invalid state");

    case EmulatorResponse::Result::InvalidParameter:
        return tr("Invalid I/O device parameter");

    case EmulatorResponse::Result::Cancelled:
        return tr("Operation cancelled");

    case EmulatorResponse::Result::IODeviceNullDevice:
        return tr("I/O device instance is null");

    case EmulatorResponse::Result::IODeviceAlreadyRegistered:
        return tr("I/O device is already registered");

    case EmulatorResponse::Result::IODeviceNotRegistered:
        return tr("I/O device is not registered");

    case EmulatorResponse::Result::IODeviceNoAddresses:
        return tr("I/O device has no registered addresses");

    case EmulatorResponse::Result::IODeviceInvalidAddress:
        return tr("I/O device contains an invalid address");

    case EmulatorResponse::Result::IODeviceDuplicateAddress:
        return tr("I/O device contains duplicate addresses");

    case EmulatorResponse::Result::IODeviceAddressConflict:
        return tr("I/O address conflict with another device");

    case EmulatorResponse::Result::IODeviceUnavailable:
        return tr("I/O device is not available in this version");
    }

    return tr("Unknown I/O device error");
}

void IODeviceRowWidget::onIODeviceEventsChanged(EmulatorIODeviceEventList events)
{
    for (const EmulatorIODeviceEvent& event : events)
        processActivityEvent(event);
}
