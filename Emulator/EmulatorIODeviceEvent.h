#pragma once

#include <QList>
#include <QMetaType>

#include "EmulatorTypes.h"


struct EmulatorIODeviceEvent
{
    Emulator::IODevice device = Emulator::IODevice::FoundryControl;

    bool readActivity = false;
    bool writeActivity = false;
    bool pageSetActivity = false;
};


using EmulatorIODeviceEventList = QList<EmulatorIODeviceEvent>;

Q_DECLARE_METATYPE(EmulatorIODeviceEventList)
