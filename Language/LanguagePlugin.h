#pragma once

#include <QColor>
#include <QIcon>
#include <QList>
#include <QString>
#include <QStringList>
#include <QVariantMap>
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


struct LanguageBuildSource
{
    QString name;
    QString dialectId;
    QStringList files;
};


struct LanguageBuildRequest
{
    QString executableName;
    QString projectDirectory;
    QString outputFilePath;

    QList<LanguageBuildSource> sources;

    QVariantMap executableOptions;
};


struct LanguageBuildResult
{
    bool success = false;
    QStringList outputFiles;
    QList<LanguageDiagnostic> diagnostics;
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

    virtual LanguageBuildResult build(const LanguageBuildRequest &request) const = 0;
};


#define C64FOUNDRY_LANGUAGE_PLUGIN_IID "com.mzsoftsoftware.C64Foundry.LanguagePlugin/2.0"

Q_DECLARE_INTERFACE(LanguagePlugin, C64FOUNDRY_LANGUAGE_PLUGIN_IID)
