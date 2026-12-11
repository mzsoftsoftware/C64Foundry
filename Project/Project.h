#pragma once

#include "ProjectDeclaration.h"
#include "ProjectDisk.h"
#include "ProjectExecutable.h"
#include "ProjectSource.h"

#include <QList>
#include <QString>
#include <QStringList>


class Project
{
public:
    Project();

    const QString &name() const;
    const QString &version() const;
    const QStringList &comments() const;

    const QString &projectFilePath() const;
    QString projectDirectory() const;

    const QList<ProjectSource> &sources() const;
    const QList<ProjectExecutable> &executables() const;
    const QList<ProjectDisk> &disks() const;
    const QList<ProjectDeclaration> &declarations() const;

    void setName(const QString &name);
    void setVersion(const QString &version);
    void setComments(const QStringList &comments);
    void setProjectFilePath(const QString &projectFilePath);

    bool addSource(const ProjectSource &source);
    bool addSourceFile(const QString &sourceName, const QString &filePath);
    bool addExecutable(const ProjectExecutable &executable);
    bool addDisk(const ProjectDisk &disk);

    const ProjectSource *source(const QString &name) const;
    const ProjectExecutable *executable(const QString &name) const;
    const ProjectDisk *disk(const QString &name) const;

    bool renameSource(const QString &oldName, const QString &newName);
    bool renameExecutable(const QString &oldName, const QString &newName);
    bool renameDisk(const QString &oldName, const QString &newName);

    bool removeSource(const QString &name, bool removeFromExecutables = false);
    bool removeExecutable(const QString &name);
    bool removeDisk(const QString &name);

    QStringList requiredLanguageIds() const;
    QStringList requiredLanguageIds(const QString &executableName) const;

private:
    QString m_name;
    QString m_version;
    QStringList m_comments;
    QString m_projectFilePath;

    QList<ProjectSource> m_sources;
    QList<ProjectExecutable> m_executables;
    QList<ProjectDisk> m_disks;
    QList<ProjectDeclaration> m_declarations;
};
