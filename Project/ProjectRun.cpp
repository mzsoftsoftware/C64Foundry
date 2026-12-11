#include "ProjectRun.h"


ProjectRun::ProjectRun(const QString &name)
    : m_name(name)
{
}

const QString &ProjectRun::name() const
{
    return m_name;
}

const QList<ProjectRunStep> &ProjectRun::steps() const
{
    return m_steps;
}

const QStringList &ProjectRun::comments() const
{
    return m_comments;
}

void ProjectRun::setName(const QString &name)
{
    m_name = name;
}

void ProjectRun::setSteps(const QList<ProjectRunStep> &steps)
{
    m_steps = steps;
}

void ProjectRun::setComments(const QStringList &comments)
{
    m_comments = comments;
}

void ProjectRun::addStep(const ProjectRunStep &step)
{
    m_steps.append(step);
}

void ProjectRun::addComment(const QString &comment)
{
    m_comments.append(comment);
}
