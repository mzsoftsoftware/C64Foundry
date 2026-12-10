#pragma once

#include "ProjectTypes.h"

#include <QString>


class ProjectDeclaration
{
public:
    ProjectDeclaration(ProjectDeclarationType type, const QString &name);

    ProjectDeclarationType type() const;
    const QString &name() const;

    void setName(const QString &name);

private:
    ProjectDeclarationType m_type;
    QString m_name;
};
