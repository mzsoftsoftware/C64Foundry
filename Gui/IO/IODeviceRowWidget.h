#pragma once

#include <QSharedPointer>
#include <QWidget>

#include "Emulator/EmulatorTypes.h"
#include "Emulator/EmulatorIODeviceEvent.h"
#include "C64/IO/C64IODeviceConfiguration.h"
#include "C64/IO/C64IODeviceRequest.h"
#include "C64/IO/C64IODeviceResponse.h"
#include "Gui/IEC/IECOperationStatusWidget.h"

class IODeviceRowWidget : public QWidget
{
    Q_OBJECT

public:
    explicit IODeviceRowWidget(Emulator::IODevice device, QWidget* parent = nullptr);
    virtual ~IODeviceRowWidget();

    void setConfiguration(const C64IODeviceConfiguration& configuration);
    void processActivityEvent(const EmulatorIODeviceEvent& event);
    void handleResponse(QSharedPointer<C64IODeviceResponse> response);
    void setRequestId(C64IODeviceRequest::RequestId requestId);
    void requestSubmissionFailed();
    void setBusy(bool busy);
    void setOperationStatus(IECOperationStatusWidget::State state, const QString& message = QString());

    Emulator::IODevice device() const;
    bool isEnabled() const;
    const C64IODeviceConfiguration* configuration() const;

signals:
    void powerRequestRequested(Emulator::IODevice device, bool enabled);
    void enabledChanged(Emulator::IODevice device, bool enabled);

protected:
    bool isBusy() const                     { return m_bBusy; }
    void requestPowerChange(bool enabled);

    virtual void setOperationState(IECOperationStatusWidget::State state, const QString& message = QString()) = 0;
    virtual void applyConfiguration(const C64IODeviceConfiguration& configuration) = 0;
    virtual void setPowerButtonChecked(bool checked) = 0;
    virtual void setControlsEnabled(bool enabled) = 0;
    virtual void applyActivityEvent(const EmulatorIODeviceEvent& event) = 0;

private:
    void finishRequest();
    QString resultMessage(C64IODeviceResponse::Result result) const;

    Emulator::IODevice m_device;
    QSharedPointer<C64IODeviceConfiguration> m_ptrConfiguration;

    C64IODeviceRequest::RequestId m_requestId = 0;
    bool m_bBusy = false;
};
