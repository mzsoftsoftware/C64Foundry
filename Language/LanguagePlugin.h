#pragma once

#include <QByteArray>
#include <QColor>
#include <QIcon>
#include <QList>
#include <QString>
#include <QStringList>
#include <QtPlugin>

class QSyntaxHighlighter;
class QTextDocument;


enum class LanguageDiagnosticSeverity
{
    Information,
    Warning,
    Error
};


struct LanguageDiagnostic
{
    LanguageDiagnosticSeverity severity = LanguageDiagnosticSeverity::Information;
    QString message;
    QString filePath;
    int line = 0;
    int column = 0;
};


struct LanguageDialect
{
    QString id;
    QString displayName;
    QStringList fileExtensions;
};


struct LanguageSyntaxCheckRequest
{
    QString sourceFilePath;
    QString sourceText;
};


struct LanguageCompileRequest
{
    QString sourceFilePath;
    QString sourceText;
    QStringList includePaths;
    QStringList options;
};


struct LanguageCompileResult
{
    bool success = false;
    QByteArray output;
    QList<LanguageDiagnostic> diagnostics;
};


class LanguageCompiler
{
public:
    virtual ~LanguageCompiler() = default;

    virtual LanguageCompileResult compile(const LanguageCompileRequest &request) = 0;
};


class LanguagePlugin
{
public:
    virtual ~LanguagePlugin() = default;

    virtual QString languageId() const = 0;
    virtual QString displayName() const = 0;

    virtual QList<LanguageDialect> dialects() const = 0;
    virtual bool supportsDialect(const QString &dialectId) const = 0;

    virtual QColor dialectColor(const QString &dialectId) const = 0;

    virtual QIcon sourceGroupIcon(const QString &dialectId) const = 0;
    virtual QIcon sourceFileIcon(const QString &dialectId) const = 0;
    virtual QIcon editorTabIcon(const QString &dialectId) const = 0;

    virtual QSyntaxHighlighter *createSyntaxHighlighter(const QString &dialectId, QTextDocument *document) const = 0;

    virtual QList<LanguageDiagnostic> checkSyntax(const QString &dialectId, const LanguageSyntaxCheckRequest &request) const = 0;

    // The returned compiler is owned by the caller.
    // The plugin must remain loaded for the compiler's entire lifetime.
    virtual LanguageCompiler *createCompiler(const QString &dialectId) const = 0;
};


#define C64FOUNDRY_LANGUAGE_PLUGIN_IID "com.mzsoftsoftware.C64Foundry.LanguagePlugin/1.0"

Q_DECLARE_INTERFACE(LanguagePlugin, C64FOUNDRY_LANGUAGE_PLUGIN_IID)
