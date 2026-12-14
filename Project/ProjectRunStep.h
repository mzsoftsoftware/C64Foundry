#pragma once

#include <QString>
#include <QtGlobal>


enum class ProjectRunStepType
{
    ResetHard,
    ResetSoft,
    LoadDisk,
    LoadPRG,
    Run
};


class ProjectRunStep
{
public:
    ProjectRunStep(ProjectRunStepType type, const QString &value = QString(), quint8 deviceNumber = 0);

    ProjectRunStepType type() const;
    const QString &value() const;
    quint8 deviceNumber() const;

    void setValue(const QString &value);
    void setDeviceNumber(quint8 deviceNumber);

private:
    ProjectRunStepType m_type;
    QString m_value;
    quint8 m_deviceNumber = 0;
};
