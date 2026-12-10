#include "ProjectDeclaration.h"


ProjectDeclaration::ProjectDeclaration(ProjectDeclarationType type, const QString &name)
    : m_type(type),
    m_name(name)
{
}

ProjectDeclarationType ProjectDeclaration::type() const
{
    return m_type;
}

const QString &ProjectDeclaration::name() const
{
    return m_name;
}

void ProjectDeclaration::setName(const QString &name)
{
    m_name = name;
}
