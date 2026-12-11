#include "ProjectRunStep.h"


ProjectRunStep::ProjectRunStep(ProjectRunStepType type, const QString &value)
    : m_type(type),
    m_value(value)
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

void ProjectRunStep::setValue(const QString &value)
{
    m_value = value;
}
