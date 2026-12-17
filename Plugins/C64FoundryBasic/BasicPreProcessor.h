#pragma once

#include <QList>
#include <QString>

#include "Language/LanguagePlugin.h"
#include "Project/ProjectReplacementFileParser.h"

class Project;

struct BasicSourceLine
{
    QString text;
    QString sourceName;
    QString dialectId;
    QString filePath;
    int physicalLine = 0;
};

struct BasicPreProcessorResult
{
    bool success = false;
    QList<BasicSourceLine> lines;
    QList<LanguageDiagnostic> diagnostics;
};

class BasicPreProcessor
{
public:
    BasicPreProcessorResult process(const Project &project, const QString &executableName) const;

private:
    static void appendDiagnostic(BasicPreProcessorResult &result, const QString &message, const QString &filePath, int line, int column);
    static bool removeRemStatement(QString &line);
    static void applyReplacements(QString &line, const QList<ProjectReplacement> &replacements);
    static bool findUnresolvedPlaceholder(const QString &line, int &searchPosition, QString &placeholder, int &column);
};
