#pragma once

#include <QList>
#include <QString>

#include "Language/LanguagePlugin.h"


struct BasicSourceLine;


enum class BasicTokenType
{
    Whitespace,
    Word,
    Number,
    String,
    Symbol,
    Comment,
    Data
};


struct BasicToken
{
    BasicTokenType type = BasicTokenType::Symbol;
    QString text;
    QString normalizedText;
    int start = 0;
    int length = 0;
};


struct BasicTokenizationResult
{
    bool success = false;
    int lineNumber = 0;
    int lineNumberLength = 0;
    QList<BasicToken> tokens;
    QList<LanguageDiagnostic> diagnostics;
};


class BasicTokenizer
{
public:
    BasicTokenizationResult tokenize(const BasicSourceLine &sourceLine) const;

private:
    static bool isDigit(QChar character);
    static bool isWordStart(QChar character);
    static bool isWordCharacter(QChar character);
    static bool isKnownWord(const QString &word, const QString &dialectId);
    static bool splitCommandAndNumber(const QString &word, const QString &dialectId, QString &command, QString &number);
    static void appendToken(BasicTokenizationResult &result, BasicTokenType type, const QString &text, int start);
    static void appendDiagnostic(BasicTokenizationResult &result, const QString &message, const BasicSourceLine &sourceLine, int column);
};
