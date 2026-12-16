#include "ProjectRunStep.h"


ProjectRunStep::ProjectRunStep(ProjectRunStepType type, const QString &value, quint8 deviceNumber, const QString &fileName, const QString &path, bool enter, int timeoutSeconds)
    : m_type(type)
    , m_value(value)
    , m_deviceNumber(deviceNumber)
    , m_fileName(fileName)
    , m_path(path)
    , m_enter(enter)
    , m_timeoutSeconds(timeoutSeconds)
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

bool ProjectRunStep::enter() const
{
    return m_enter;
}

int ProjectRunStep::timeoutSeconds() const
{
    return m_timeoutSeconds;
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

void ProjectRunStep::setEnter(bool enter)
{
    m_enter = enter;
}

void ProjectRunStep::setTimeoutSeconds(int timeoutSeconds)
{
    m_timeoutSeconds = timeoutSeconds;
}
