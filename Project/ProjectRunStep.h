#pragma once

#include <QString>
#include <QtGlobal>


enum class ProjectRunStepType
{
    ResetHard,
    ResetSoft,
    LoadDisk,
    EjectDisk,
    ExtractDisk,
    LoadPRG,
    Run
};


class ProjectRunStep
{
public:
    ProjectRunStep(ProjectRunStepType type, const QString &value = QString(), quint8 deviceNumber = 0, const QString &fileName = QString(), const QString &path = QString());

    ProjectRunStepType type() const;
    const QString &value() const;
    quint8 deviceNumber() const;
    const QString &fileName() const;
    const QString &path() const;

    void setValue(const QString &value);
    void setDeviceNumber(quint8 deviceNumber);
    void setFileName(const QString &fileName);
    void setPath(const QString &path);

private:
    ProjectRunStepType m_type;
    QString m_value;
    quint8 m_deviceNumber = 0;
    QString m_fileName;
    QString m_path;
};
