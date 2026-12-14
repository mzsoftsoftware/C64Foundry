#pragma once

#include <QByteArray>
#include <QString>

#include "Language/LanguagePlugin.h"
#include "BasicPreProcessor.h"


class BasicCompiler
{
public:
    LanguageBuildResult compile(const Project &project, const QString &executableName) const;

private:
    static void appendDiagnostic(LanguageBuildResult &result, const QString &message, const QString &filePath, int line, int column);
    static bool appendCharacter(QByteArray &output, QChar character, LanguageBuildResult &result, const BasicSourceLine &sourceLine, int column);
    static bool appendText(QByteArray &output, const QString &text, LanguageBuildResult &result, const BasicSourceLine &sourceLine, int column);
    static bool tokenizeLine(const BasicSourceLine &sourceLine, QByteArray &tokens, int &lineNumber, LanguageBuildResult &result);
    static void appendWordToken(QByteArray &tokens, int tokenValue);
};
