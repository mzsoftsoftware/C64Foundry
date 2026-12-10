#pragma once

#include <QObject>

#include "Language/LanguagePlugin.h"


class C64FoundryBasicPlugin : public QObject, public LanguagePlugin
{
    Q_OBJECT
    Q_PLUGIN_METADATA(IID C64FOUNDRY_LANGUAGE_PLUGIN_IID)
    Q_INTERFACES(LanguagePlugin)

public:
    QString languageId() const override;
    QString displayName() const override;

    QList<LanguageDialect> dialects() const override;
    bool supportsDialect(const QString &dialectId) const override;

    QColor dialectColor(const QString &dialectId) const override;

    QIcon sourceGroupIcon(const QString &dialectId) const override;
    QIcon sourceFileIcon(const QString &dialectId) const override;
    QIcon editorTabIcon(const QString &dialectId) const override;

    QSyntaxHighlighter *createSyntaxHighlighter(const QString &dialectId, QTextDocument *document) const override;

    QList<LanguageDiagnostic> checkSyntax(const QString &dialectId, const LanguageSyntaxCheckRequest &request) const override;

    LanguageCompiler *createCompiler(const QString &dialectId) const override;

private:
    QIcon createDialectIcon(const QString &dialectId) const;
};
