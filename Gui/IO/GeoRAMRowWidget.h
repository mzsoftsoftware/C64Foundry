#pragma once

#include "IODeviceRowWidget.h"

namespace Ui {
class GeoRAMRowWidget;
}


class GeoRAMRowWidget : public IODeviceRowWidget
{
    Q_OBJECT

public:
    explicit GeoRAMRowWidget(QWidget* parent = nullptr);
    virtual ~GeoRAMRowWidget();

signals:
    void settingsRequested();

protected:
    void setOperationState(IECOperationStatusWidget::State state, const QString& message = QString()) override;
    void applyConfiguration(const C64IODeviceConfiguration& configuration) override;
    void setPowerButtonChecked(bool checked) override;
    void setControlsEnabled(bool enabled) override;
    void applyActivityEvent(const EmulatorIODeviceEvent& event) override;

private slots:
    void on_toolButton_Power_toggled(bool checked);
    void on_toolButton_Settings_clicked();

private:
    Ui::GeoRAMRowWidget* ui = nullptr;
};
