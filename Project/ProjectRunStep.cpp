#include "ProjectRunStep.h"


ProjectRunStep::ProjectRunStep(ProjectRunStepType type, const QString &value, quint8 deviceNumber)
    : m_type(type)
    , m_value(value)
    , m_deviceNumber(deviceNumber)
{
}

ProjectRunStepType ProjectRunStep::type() const
{
    return m_type;
}

const QString &ProjectRunStep::value() const
{
    return m_value;
}

quint8 ProjectRunStep::deviceNumber() const
{
    return m_deviceNumber;
}

void ProjectRunStep::setValue(const QString &value)
{
    m_value = value;
}

void ProjectRunStep::setDeviceNumber(quint8 deviceNumber)
{
    m_deviceNumber = deviceNumber;
}
