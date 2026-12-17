#include "BasicPreProcessor.h"

#include <QFile>
#include <QDir>
#include <QSet>

#include "Project/Project.h"
#include "Project/ProjectExecutable.h"
#include "Project/ProjectSource.h"
#include "Project/ProjectReplacementFileParser.h"
#include "BasicLanguageDefinition.h"


void BasicPreProcessor::appendDiagnostic(BasicPreProcessorResult &result, const QString &message, const QString &filePath, int line, int column)
{
    LanguageDiagnostic diagnostic;
    diagnostic.severity = LanguageDiagnosticSeverity::Error;
    diagnostic.message = message;
    diagnostic.filePath = filePath;
    diagnostic.line = line;
    diagnostic.column = column;

    result.diagnostics.append(diagnostic);
}


bool BasicPreProcessor::removeRemStatement(QString &line)
{
    int numberEnd = 0;

    while (numberEnd < line.length() && line.at(numberEnd) >= QLatin1Char('0') && line.at(numberEnd) <= QLatin1Char('9'))
        ++numberEnd;

    int statementStart = numberEnd;

    while (statementStart < line.length() && line.at(statementStart).isSpace())
        ++statementStart;

    int index = statementStart;
    bool insideString = false;
    bool dataMode = false;

    while (index < line.length())
    {
        const QChar character = line.at(index);

        if (character == QLatin1Char('"'))
        {
            if (insideString && index + 1 < line.length() && line.at(index + 1) == QLatin1Char('"'))
            {
                index += 2;
                continue;
            }

            insideString = !insideString;
            ++index;
            continue;
        }

        if (insideString)
        {
            ++index;
            continue;
        }

        if (character == QLatin1Char(':'))
        {
            dataMode = false;
            ++index;
            continue;
        }

        if (!character.isLetter() && character != QLatin1Char('_'))
        {
            ++index;
            continue;
        }

        const int tokenStart = index;

        while (index < line.length() && (line.at(index).isLetterOrNumber() || line.at(index) == QLatin1Char('_')))
            ++index;

        const QString token = line.mid(tokenStart, index - tokenStart).toUpper();

        if (index < line.length() && (line.at(index) == QLatin1Char('$') || line.at(index) == QLatin1Char('%')))
        {
            ++index;
            continue;
        }

        if (dataMode)
            continue;

        if (token == QStringLiteral("DATA"))
        {
            dataMode = true;
            continue;
        }

        if (token == QStringLiteral("REM"))
        {
            if (tokenStart == statementStart)
            {
                line.clear();
                return true;
            }

            line.truncate(tokenStart);
            return false;
        }
    }

    return false;
}

BasicPreProcessorResult BasicPreProcessor::process(const Project &project, const QString &executableName) const
{
    BasicPreProcessorResult result;

    const ProjectExecutable *projectExecutable = project.executable(executableName);

    if (projectExecutable == nullptr)
    {
        appendDiagnostic(result, QStringLiteral("The executable '%1' does not exist in the project.").arg(executableName), project.projectFilePath(), 0, 0);
        return result;
    }

    QList<ProjectReplacement> replacements;
    QSet<QString> definedPlaceholders;

    for (int fileIndex = 0; fileIndex < projectExecutable->replacementFiles().size(); ++fileIndex)
    {
        const QString replacementFileName = projectExecutable->replacementFiles().at(fileIndex);
        const QString replacementFilePath = QDir(project.projectDirectory()).absoluteFilePath(replacementFileName);

        QList<ProjectReplacement> fileReplacements;
        QString errorMessage;
        int errorLine = 0;
        int errorColumn = 0;

        if (!ProjectReplacementFileParser::parseFile(replacementFilePath, fileReplacements, errorMessage, errorLine, errorColumn))
        {
            appendDiagnostic(result, QString("%1 (line %2, column %3)").arg(errorMessage).arg(errorLine).arg(errorColumn), replacementFilePath, errorLine, errorColumn);
            return result;
        }

        for (int replacementIndex = 0; replacementIndex < fileReplacements.size(); ++replacementIndex)
        {
            const ProjectReplacement &replacement = fileReplacements.at(replacementIndex);

            if (definedPlaceholders.contains(replacement.placeholder))
            {
                appendDiagnostic(result, QString("Duplicate replacement placeholder '%1'.").arg(replacement.placeholder), replacement.filePath, replacement.line, 1);
                return result;
            }

            definedPlaceholders.insert(replacement.placeholder);
            replacements.append(replacement);
        }
    }

    for (int sourceIndex = 0; sourceIndex < projectExecutable->sources().size(); ++sourceIndex)
    {
        const QString sourceName = projectExecutable->sources().at(sourceIndex);
        const ProjectSource *projectSource = project.source(sourceName);

        if (projectSource == nullptr)
        {
            appendDiagnostic(result, QStringLiteral("The source group '%1' referenced by executable '%2' does not exist.").arg(sourceName, executableName), project.projectFilePath(), 0, 0);
            continue;
        }

        if (projectSource->languageId() != QStringLiteral("BASIC"))
        {
            appendDiagnostic(result, QStringLiteral("The source group '%1' does not belong to the BASIC language plugin.").arg(sourceName), project.projectFilePath(), 0, 0);
            continue;
        }

        if (!BasicLanguageDefinition::supportsDialect(projectSource->dialectId()))
        {
            appendDiagnostic(result, QStringLiteral("The BASIC dialect '%1' used by source group '%2' is not supported.").arg(projectSource->dialectId(), sourceName), project.projectFilePath(), 0, 0);
            continue;
        }

        for (int fileIndex = 0; fileIndex < projectSource->files().size(); ++fileIndex)
        {
            const QString fileName = projectSource->files().at(fileIndex);
            const QString filePath = project.sourceFilePath(sourceName, fileName);

            if (filePath.isEmpty())
            {
                appendDiagnostic(result, QStringLiteral("Could not resolve the path of source file '%1' in source group '%2'.").arg(fileName, sourceName), project.projectFilePath(), 0, 0);
                continue;
            }

            QFile file(filePath);

            if (!file.open(QIODevice::ReadOnly))
            {
                appendDiagnostic(result, QStringLiteral("Could not open source file '%1': %2").arg(filePath, file.errorString()), filePath, 0, 0);
                continue;
            }

            const QString sourceText = QString::fromUtf8(file.readAll());

            if (file.error() != QFileDevice::NoError)
            {
                appendDiagnostic(result, QStringLiteral("Could not read source file '%1': %2").arg(filePath, file.errorString()), filePath, 0, 0);
                continue;
            }

            const QStringList sourceLines = sourceText.split(QLatin1Char('\n'), Qt::KeepEmptyParts);

            for (int lineIndex = 0; lineIndex < sourceLines.size(); ++lineIndex)
            {
                QString sourceLine = sourceLines.at(lineIndex);

                if (sourceLine.endsWith(QLatin1Char('\r')))
                    sourceLine.chop(1);

                applyReplacements(sourceLine, replacements);

                if (projectExecutable->removeRem() && removeRemStatement(sourceLine))
                    continue;

                int searchPosition = 0;
                QString unresolvedPlaceholder;
                int unresolvedColumn = 0;

                while (findUnresolvedPlaceholder(sourceLine, searchPosition, unresolvedPlaceholder, unresolvedColumn))
                {
                    appendDiagnostic(
                        result,
                        QString("Unresolved replacement placeholder '%1'.").arg(unresolvedPlaceholder),
                        filePath,
                        lineIndex + 1,
                        unresolvedColumn);
                }

                BasicSourceLine processedLine;
                processedLine.text = sourceLine;
                processedLine.sourceName = sourceName;
                processedLine.dialectId = projectSource->dialectId();
                processedLine.filePath = filePath;
                processedLine.physicalLine = lineIndex + 1;

                result.lines.append(processedLine);
            }
        }
    }

    result.success = result.diagnostics.isEmpty();

    return result;
}

void BasicPreProcessor::applyReplacements(QString &line, const QList<ProjectReplacement> &replacements)
{
    QString result;
    result.reserve(line.length());

    int position = 0;

    while (position < line.length())
    {
        bool replacementFound = false;

        for (int replacementIndex = 0; replacementIndex < replacements.size(); ++replacementIndex)
        {
            const ProjectReplacement &replacement = replacements.at(replacementIndex);

            if (line.indexOf(replacement.placeholder, position, Qt::CaseSensitive) == position)
            {
                result.append(replacement.value);
                position += replacement.placeholder.length();
                replacementFound = true;
                break;
            }
        }

        if (!replacementFound)
        {
            result.append(line.at(position));
            ++position;
        }
    }

    line = result;
}

bool BasicPreProcessor::findUnresolvedPlaceholder(const QString &line, int &searchPosition, QString &placeholder, int &column)
{
    while (searchPosition < line.length())
    {
        const QChar delimiter = line.at(searchPosition);

        if (delimiter != QChar(0x00A7) && delimiter != QLatin1Char('#'))
        {
            ++searchPosition;
            continue;
        }

        const int closingPosition = line.indexOf(delimiter, searchPosition + 1);

        if (closingPosition < 0)
        {
            ++searchPosition;
            continue;
        }

        if (closingPosition == searchPosition + 1)
        {
            searchPosition = closingPosition + 1;
            continue;
        }

        placeholder = line.mid(searchPosition, closingPosition - searchPosition + 1);
        column = searchPosition + 1;
        searchPosition = closingPosition + 1;

        return true;
    }

    return false;
}
