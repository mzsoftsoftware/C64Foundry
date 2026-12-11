#include "C64FoundryBasicPlugin.h"

#include <QFont>
#include <QPainter>
#include <QPixmap>

#include "BasicSyntaxHighlighter.h"
#include "BasicPreProcessor.h"
#include "BasicSyntaxChecker.h"
#include "BasicCompiler.h"


QString C64FoundryBasicPlugin::languageId() const
{
    return QStringLiteral("BASIC");
}


QString C64FoundryBasicPlugin::displayName() const
{
    return QStringLiteral("Commodore BASIC");
}


QList<LanguageDialect> C64FoundryBasicPlugin::dialects() const
{
    QList<LanguageDialect> result;

    LanguageDialect basicV2;
    basicV2.id = QStringLiteral("V2");
    basicV2.displayName = QStringLiteral("BASIC V2");
    basicV2.fileExtensions.append(QStringLiteral(".bas"));

    result.append(basicV2);

    LanguageDialect basicHare;
    basicHare.id = QStringLiteral("HARE");
    basicHare.displayName = QStringLiteral("BASIC HARE");
    basicHare.fileExtensions.append(QStringLiteral(".bas"));

    result.append(basicHare);

    return result;
}


bool C64FoundryBasicPlugin::supportsDialect(const QString &dialectId) const
{
    return dialectId == QStringLiteral("V2") || dialectId == QStringLiteral("HARE");
}


QColor C64FoundryBasicPlugin::dialectColor(const QString &dialectId) const
{
    if (dialectId == QStringLiteral("V2"))
        return QColor(45, 125, 210);

    if (dialectId == QStringLiteral("HARE"))
        return QColor(220, 125, 35);

    return QColor();
}


QIcon C64FoundryBasicPlugin::sourceGroupIcon(const QString &dialectId) const
{
    return createDialectIcon(dialectId);
}


QIcon C64FoundryBasicPlugin::sourceFileIcon(const QString &dialectId) const
{
    return createDialectIcon(dialectId);
}


QIcon C64FoundryBasicPlugin::editorTabIcon(const QString &dialectId) const
{
    return createDialectIcon(dialectId);
}


QSyntaxHighlighter *C64FoundryBasicPlugin::createSyntaxHighlighter(const QString &dialectId, QTextDocument *document) const
{
    if (!supportsDialect(dialectId) || document == nullptr)
        return nullptr;

    return new BasicSyntaxHighlighter(dialectId, document);
}



LanguageBuildResult C64FoundryBasicPlugin::build(const Project &project, const QString &executableName) const
{
    LanguageBuildResult result;

    BasicPreProcessor preProcessor;
    LanguageBuildResult preProcessorResult = preProcessor.process(project, executableName);

    result.diagnostics.append(preProcessorResult.diagnostics);

    if (!preProcessorResult.success)
        return result;

    BasicSyntaxChecker syntaxChecker;
    LanguageBuildResult syntaxResult = syntaxChecker.check(project, executableName);

    result.diagnostics.append(syntaxResult.diagnostics);

    if (!syntaxResult.success)
        return result;

    BasicCompiler compiler;
    LanguageBuildResult compileResult = compiler.compile(project, executableName);

    result.diagnostics.append(compileResult.diagnostics);
    result.outputFiles = compileResult.outputFiles;
    result.success = compileResult.success;

    return result;
}

QIcon C64FoundryBasicPlugin::createDialectIcon(const QString &dialectId) const
{
    const QColor color = dialectColor(dialectId);

    if (!color.isValid())
        return QIcon();

    QPixmap pixmap(16, 16);
    pixmap.fill(Qt::transparent);

    QPainter painter(&pixmap);
    painter.setRenderHint(QPainter::Antialiasing, true);

    painter.setPen(Qt::NoPen);
    painter.setBrush(color);
    painter.drawRoundedRect(QRectF(0.5, 0.5, 15.0, 15.0), 3.0, 3.0);

    QFont font;
    font.setBold(true);
    font.setPixelSize(11);

    painter.setFont(font);
    painter.setPen(Qt::white);
    painter.drawText(pixmap.rect(), Qt::AlignCenter, QStringLiteral("B"));

    return QIcon(pixmap);
}
