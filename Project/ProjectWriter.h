#pragma once

#include <QString>
#include <QStringList>

class Project;


class ProjectWriter
{
public:
    ProjectWriter();

    bool writeFile(const QString &fileName, const Project &project);
    QString writeText(const Project &project);

    const QString &errorMessage() const;

private:
    bool writeProject(QString &text, const Project &project);
    bool writeSource(QString &text, const Project &project, const QString &name);
    bool writeExecutable(QString &text, const Project &project, const QString &name, QStringList &definedSources);
    bool writeDisk(QString &text, const Project &project, const QString &name, const QStringList &definedExecutables);
    bool writeRun(QString &text, const Project &project, const QString &name);

    bool appendComments(QString &text, const QStringList &comments);
    bool isValidIdentifier(const QString &value) const;
    QString quotedValue(const QString &value) const;

    void setError(const QString &message);

    QString m_errorMessage;
};
