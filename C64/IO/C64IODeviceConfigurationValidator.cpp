#include "C64IODeviceConfigurationValidator.h"

#include "FoundryControlConfiguration.h"
#include "GeoRAMConfiguration.h"

#include <QSet>


namespace
{

void appendError(QStringList* errors, const QString& error)
{
    if (errors != nullptr)
        errors->append(error);
}

}


bool C64IODeviceConfigurationValidator::validate(
    const QList<QSharedPointer<C64IODeviceConfiguration>>& configurations,
    QStringList* errors)
{
    if (errors != nullptr)
        errors->clear();

    bool valid = true;
    QSet<int> usedTypes;

    for (const QSharedPointer<C64IODeviceConfiguration>& ptrConfiguration : configurations)
    {
        if (ptrConfiguration.isNull())
        {
            appendError(errors, QStringLiteral("I/O device configuration is null."));
            valid = false;
            continue;
        }

        const C64IODeviceConfiguration& configuration = *ptrConfiguration;
        const int type = static_cast<int>(configuration.type());

        if (usedTypes.contains(type))
        {
            appendError(errors, QStringLiteral("I/O device type %1 is configured more than once.").arg(type));
            valid = false;
            continue;
        }

        usedTypes.insert(type);

        switch (configuration.type())
        {
        case C64IODeviceType::FoundryControl:
        {
            const FoundryControlConfiguration* ptrFoundryControlConfiguration =
                dynamic_cast<const FoundryControlConfiguration*>(&configuration);

            if (ptrFoundryControlConfiguration == nullptr)
            {
                appendError(errors, QStringLiteral("FoundryControl has an invalid configuration type."));
                valid = false;
            }

            break;
        }

        case C64IODeviceType::GeoRAM:
        {
            const GeoRAMConfiguration* ptrGeoRAMConfiguration =
                dynamic_cast<const GeoRAMConfiguration*>(&configuration);

            if (ptrGeoRAMConfiguration == nullptr)
            {
                appendError(errors, QStringLiteral("GeoRAM has an invalid configuration type."));
                valid = false;
                break;
            }

            if (!GeoRAMConfiguration::isValidSize(ptrGeoRAMConfiguration->sizeKB()))
            {
                appendError(errors, QStringLiteral("GeoRAM has an invalid memory size."));
                valid = false;
            }

            break;
        }

        default:
            appendError(errors, QStringLiteral("Unknown I/O device type."));
            valid = false;
            break;
        }
    }

    return valid;
}
