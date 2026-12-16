#include "ProjectRunStep.h"


ProjectRunStep::ProjectRunStep(ProjectRunStepType type, const QString &value, quint8 deviceNumber, const QString &fileName, const QString &path)
    : m_type(type)
    , m_value(value)
    , m_deviceNumber(deviceNumber)
    , m_fileName(fileName)
    , m_path(path)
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

const QString &ProjectRunStep::fileName() const
{
    return m_fileName;
}

const QString &ProjectRunStep::path() const
{
    return m_path;
}

void ProjectRunStep::setValue(const QString &value)
{
    m_value = value;
}

void ProjectRunStep::setDeviceNumber(quint8 deviceNumber)
{
    m_deviceNumber = deviceNumber;
}

void ProjectRunStep::setFileName(const QString &fileName)
{
    m_fileName = fileName;
}

void ProjectRunStep::setPath(const QString &path)
{
    m_path = path;
}
