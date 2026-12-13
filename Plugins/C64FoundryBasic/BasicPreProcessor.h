#pragma once

#include <QList>
#include <QString>

#include "Language/LanguagePlugin.h"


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
};
