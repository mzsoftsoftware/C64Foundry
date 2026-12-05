#pragma once

#include "C64IODeviceConfiguration.h"

#include <QList>
#include <QSharedPointer>
#include <QStringList>


class C64IODeviceConfigurationValidator
{
public:
    static bool validate(
        const QList<QSharedPointer<C64IODeviceConfiguration>>& configurations,
        QStringList* errors = nullptr);
};
