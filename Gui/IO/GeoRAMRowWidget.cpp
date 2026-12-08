#include "GeoRAMRowWidget.h"
#include "ui_GeoRAMRowWidget.h"

#include <QSignalBlocker>

#include "C64/IO/GeoRAMConfiguration.h"


GeoRAMRowWidget::GeoRAMRowWidget(QWidget* parent)
    : IODeviceRowWidget(Emulator::IODevice::GeoRAM, parent)
    , ui(new Ui::GeoRAMRowWidget)
{
    ui->setupUi(this);

    ui->widget_LEDRead->setLEDCount(1);
    ui->widget_LEDWrite->setLEDCount(1);
    ui->widget_LEDPageSet->setLEDCount(1);

    ui->widget_LEDRead->setLEDColor(0, QColor(55, 190, 90));
    ui->widget_LEDWrite->setLEDColor(0, QColor(235, 175, 45));
    ui->widget_LEDPageSet->setLEDColor(0, QColor(70, 145, 230));

    setControlsEnabled(false);
}


GeoRAMRowWidget::~GeoRAMRowWidget()
{
    delete ui;
}


void GeoRAMRowWidget::applyConfiguration(
    const C64IODeviceConfiguration& configuration)
{
    if (configuration.type() != C64IODeviceType::GeoRAM)
        return;

    const GeoRAMConfiguration* ptrGeoRAMConfiguration =
        dynamic_cast<const GeoRAMConfiguration*>(&configuration);

    if (ptrGeoRAMConfiguration == nullptr)
        return;

    ui->label_DeviceName->setText(
        tr("GeoRAM (%1 KB)").arg(ptrGeoRAMConfiguration->sizeKB()));

    setPowerButtonChecked(ptrGeoRAMConfiguration->enabled());
}


void GeoRAMRowWidget::setPowerButtonChecked(bool checked)
{
    const QSignalBlocker blocker(ui->toolButton_Power);
    ui->toolButton_Power->setChecked(checked);
}


void GeoRAMRowWidget::setControlsEnabled(bool enabled)
{
    ui->toolButton_Power->setEnabled(enabled);
    ui->toolButton_Settings->setEnabled(enabled && !isEnabled());
}


void GeoRAMRowWidget::setOperationState(
    IECOperationStatusWidget::State state, const QString& message)
{
    ui->widget_OperationStatus->setState(state, message);
}


void GeoRAMRowWidget::applyActivityEvent(const EmulatorIODeviceEvent& event)
{
    if (event.readActivity)
        ui->widget_LEDRead->triggerActivity();

    if (event.writeActivity)
        ui->widget_LEDWrite->triggerActivity();

    if (event.pageSetActivity)
        ui->widget_LEDPageSet->triggerActivity();
}


void GeoRAMRowWidget::on_toolButton_Power_toggled(bool checked)
{
    requestPowerChange(checked);
}


void GeoRAMRowWidget::on_toolButton_Settings_clicked()
{
    if (isEnabled() || m_bBusy)
        return;

    emit settingsRequested();
}
