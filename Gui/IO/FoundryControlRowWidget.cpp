#include "FoundryControlRowWidget.h"
#include "ui_FoundryControlRowWidget.h"

#include <QSignalBlocker>

#include "C64/IO/FoundryControlConfiguration.h"


FoundryControlRowWidget::FoundryControlRowWidget(QWidget* parent)
    : IODeviceRowWidget(Emulator::IODevice::FoundryControl, parent)
    , ui(new Ui::FoundryControlRowWidget)
{
    ui->setupUi(this);

    ui->widget_LEDRead->setLEDCount(1);
    ui->widget_LEDWrite->setLEDCount(1);

    ui->widget_LEDRead->setLEDColor(0, QColor(55, 190, 90));
    ui->widget_LEDWrite->setLEDColor(0, QColor(235, 175, 45));

    setControlsEnabled(false);
}


FoundryControlRowWidget::~FoundryControlRowWidget()
{
    delete ui;
}


void FoundryControlRowWidget::applyConfiguration(
    const C64IODeviceConfiguration& configuration)
{
    if (configuration.type() != C64IODeviceType::FoundryControl)
        return;

    const FoundryControlConfiguration* ptrFoundryConfiguration =
        dynamic_cast<const FoundryControlConfiguration*>(&configuration);

    if (ptrFoundryConfiguration == nullptr)
        return;

    ui->label_DeviceName->setText(tr("FoundryControl"));
    setPowerButtonChecked(ptrFoundryConfiguration->enabled());
}


void FoundryControlRowWidget::setPowerButtonChecked(bool checked)
{
    const QSignalBlocker blocker(ui->toolButton_Power);
    ui->toolButton_Power->setChecked(checked);
}


void FoundryControlRowWidget::setControlsEnabled(bool enabled)
{
    ui->toolButton_Power->setEnabled(enabled);
}


void FoundryControlRowWidget::setOperationState(
    IECOperationStatusWidget::State state, const QString& message)
{
    ui->widget_OperationStatus->setState(state, message);
}


void FoundryControlRowWidget::applyActivityEvent(
    const EmulatorIODeviceEvent& event)
{
    if (event.readActivity)
        ui->widget_LEDRead->triggerActivity();

    if (event.writeActivity)
        ui->widget_LEDWrite->triggerActivity();
}


void FoundryControlRowWidget::on_toolButton_Power_toggled(bool checked)
{
    requestPowerChange(checked);
}
