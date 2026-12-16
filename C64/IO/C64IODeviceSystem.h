#pragma once

#include <QList>
#include <QSharedPointer>
#include <QStringList>

#include "C64IODeviceConfiguration.h"
#include "C64IODeviceResponse.h"
#include "Emulator/EmulatorTypes.h"

class C64Machine;
class C64IODevice;
class C64IODeviceRequest;

class FoundryControl;
class GeoRAM;


class C64IODeviceSystem
{
public:
    using ConfigurationPtr = QSharedPointer<C64IODeviceConfiguration>;

    explicit C64IODeviceSystem(C64Machine* ptrMachine, FoundryControl* ptrFoundryControl, GeoRAM* ptrGeoRAM = nullptr);
    ~C64IODeviceSystem() = default;

    C64IODeviceSystem(const C64IODeviceSystem&) = delete;
    C64IODeviceSystem& operator=(const C64IODeviceSystem&) = delete;

    QList<ConfigurationPtr> configurations() const;
    C64IODeviceResponse::Result setConfiguration(const C64IODeviceConfiguration& configuration);

    bool restoreConfigurations(const QList<ConfigurationPtr>& configurations);
    C64IODeviceResponse::Result setEnabled(Emulator::IODevice device, bool enabled);

    C64IODeviceResponse::Result processRequest(const C64IODeviceRequest& request, C64IODeviceResponse& response);
    QList<quint8> takeFoundryControlStatusChanges();

private:
    C64IODevice* device(Emulator::IODevice device) const;
    ConfigurationPtr configuration(Emulator::IODevice device) const;
    bool applyDeviceState(Emulator::IODevice device, bool enabled);

private:
    C64Machine* m_ptrMachine = nullptr;

    FoundryControl* m_ptrFoundryControl = nullptr;
    GeoRAM* m_ptrGeoRAM = nullptr;

    QList<ConfigurationPtr> m_configurations;
};
