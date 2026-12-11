#pragma once

#include "ProjectRunStep.h"

#include <QList>
#include <QString>
#include <QStringList>


class ProjectRun
{
public:
    explicit ProjectRun(const QString &name);

    const QString &name() const;
    const QList<ProjectRunStep> &steps() const;
    const QStringList &comments() const;

    void setName(const QString &name);
    void setSteps(const QList<ProjectRunStep> &steps);
    void setComments(const QStringList &comments);

    void addStep(const ProjectRunStep &step);
    void addComment(const QString &comment);

private:
    QString m_name;
    QList<ProjectRunStep> m_steps;
    QStringList m_comments;
};
