#pragma once

#include <QSharedPointer>
#include <QWidget>

#include "Emulator/EmulatorTypes.h"
#include "Emulator/EmulatorIODeviceEvent.h"
#include "Emulator/EmulatorRequest.h"
#include "Emulator/EmulatorResponse.h"
#include "Gui/IEC/IECOperationStatusWidget.h"
#include "C64/IO/C64IODeviceConfiguration.h"

class EmulatorController;
class EmulatorResponse;


class IODeviceRowWidget : public QWidget
{
    Q_OBJECT

public:
    explicit IODeviceRowWidget(Emulator::IODevice device, QWidget* parent = nullptr);
    virtual ~IODeviceRowWidget();

    void setController(EmulatorController* ptrController);
    void setConfiguration(const C64IODeviceConfiguration& configuration);
    void processActivityEvent(const EmulatorIODeviceEvent& event);

    Emulator::IODevice device() const;
    bool isEnabled() const;
    const C64IODeviceConfiguration* configuration() const;

signals:
    void enabledChanged(Emulator::IODevice device, bool enabled);

protected:
    virtual void onControllerSet();
    void requestPowerChange(bool enabled);
    void setBusy(bool busy);

    virtual void setOperationState(IECOperationStatusWidget::State state, const QString& message = QString()) = 0;
    virtual void applyConfiguration(const C64IODeviceConfiguration& configuration) = 0;
    virtual void setPowerButtonChecked(bool checked) = 0;
    virtual void setControlsEnabled(bool enabled) = 0;
    virtual void applyActivityEvent(const EmulatorIODeviceEvent& event) = 0;

private slots:
    void onRequestDone(QSharedPointer<EmulatorResponse> response);
    void onIODeviceEventsChanged(EmulatorIODeviceEventList events);

protected:
    EmulatorController* m_ptrController = nullptr;
    bool m_bBusy = false;

private:
    bool submitRequest(bool enabled);
    void finishRequest();
    QString resultMessage(EmulatorResponse::Result result) const;

    Emulator::IODevice m_device;
    QSharedPointer<C64IODeviceConfiguration> m_ptrConfiguration;

    EmulatorRequest::RequestId m_requestId = 0;
    bool m_bPendingEnabled = false;
};
