#pragma once

#include "IODeviceRowWidget.h"

namespace Ui {
class FoundryControlRowWidget;
}


class FoundryControlRowWidget : public IODeviceRowWidget
{
    Q_OBJECT

public:
    explicit FoundryControlRowWidget(QWidget* parent = nullptr);
    virtual ~FoundryControlRowWidget();

protected:
    void setOperationState(IECOperationStatusWidget::State state, const QString& message = QString()) override;
    void applyConfiguration(const C64IODeviceConfiguration& configuration) override;
    void setPowerButtonChecked(bool checked) override;
    void setControlsEnabled(bool enabled) override;
    void applyActivityEvent(const EmulatorIODeviceEvent& event) override;

private slots:
    void on_toolButton_Power_toggled(bool checked);

private:
    Ui::FoundryControlRowWidget* ui = nullptr;
};
