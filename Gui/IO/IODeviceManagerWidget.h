#pragma once

#include <QList>
#include <QSharedPointer>
#include <QWidget>

#include "Emulator/EmulatorTypes.h"
#include "C64/IO/C64IODeviceConfiguration.h"

namespace Ui {
class IODeviceManagerWidget;
}

class EmulatorController;
class IODeviceRowWidget;


class IODeviceManagerWidget : public QWidget
{
    Q_OBJECT

public:
    explicit IODeviceManagerWidget(QWidget* parent = nullptr);
    virtual ~IODeviceManagerWidget();

    void setController(EmulatorController* ptrController);

    void setConfigurations(
        const QList<QSharedPointer<C64IODeviceConfiguration>>& configurations);

    QList<QSharedPointer<C64IODeviceConfiguration>> configurations() const;

signals:
    void configurationsChanged();
    void geoRAMSettingsRequested();

private slots:
    void on_toolButton_Refresh_clicked();
    void onDeviceEnabledChanged(Emulator::IODevice device, bool enabled);
    void onGeoRAMSettingsRequested();

private:
    void refreshDeviceRows();
    void clearDeviceRows();
    IODeviceRowWidget* createDeviceRow(Emulator::IODevice device);
    const C64IODeviceConfiguration* findConfiguration(C64IODeviceType type) const;
    void updateConfiguration(Emulator::IODevice device, bool enabled);

private:
    Ui::IODeviceManagerWidget* ui = nullptr;
    EmulatorController* m_ptrController = nullptr;

    QList<QSharedPointer<C64IODeviceConfiguration>> m_configurations;
};
