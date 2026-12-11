#pragma once

#include <QString>


enum class ProjectRunStepType
{
    LoadPRG
};


class ProjectRunStep
{
public:
    ProjectRunStep(ProjectRunStepType type, const QString &value);

    ProjectRunStepType type() const;
    const QString &value() const;

    void setValue(const QString &value);

private:
    ProjectRunStepType m_type;
    QString m_value;
};
