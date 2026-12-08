#pragma once

#include <QList>
#include <QSharedPointer>
#include <QWidget>

#include "C64/IO/C64IODeviceConfiguration.h"

namespace Ui {
class IODeviceManagerWidget;
}

class EmulatorController;


class IODeviceManagerWidget : public QWidget
{
    Q_OBJECT

public:
    explicit IODeviceManagerWidget(QWidget* parent = nullptr);
    virtual ~IODeviceManagerWidget();

    void setController(EmulatorController* ptrController);
    void setConfigurations(const QList<QSharedPointer<C64IODeviceConfiguration>>& configurations);

    QList<QSharedPointer<C64IODeviceConfiguration>> configurations() const;

signals:
    void configurationsChanged();
    void geoRAMSettingsRequested();

private slots:
    void onDeviceEnabledChanged(Emulator::IODevice device, bool enabled);
    void onGeoRAMSettingsRequested();

private:
    void updateConfiguration(Emulator::IODevice device, bool enabled);

private:
    Ui::IODeviceManagerWidget* ui = nullptr;
    EmulatorController* m_ptrController = nullptr;

    QList<QSharedPointer<C64IODeviceConfiguration>> m_configurations;
};
