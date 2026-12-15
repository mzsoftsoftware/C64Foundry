#include "ProjectReplacementFileParser.h"

#include <QFile>
#include <QFileInfo>


bool ProjectReplacementFileParser::parseFile(const QString &filePath, QList<ProjectReplacement> &replacements, QString &errorMessage, int &errorLine, int &errorColumn)
{
    replacements.clear();
    errorMessage.clear();
    errorLine = 0;
    errorColumn = 0;

    QFile file(filePath);

    if (!file.open(QIODevice::ReadOnly))
    {
        errorMessage = QString("Could not open replacement file '%1': %2").arg(filePath, file.errorString());
        return false;
    }

    const QString content = QString::fromUtf8(file.readAll());

    if (file.error() != QFileDevice::NoError)
    {
        errorMessage = QString("Could not read replacement file '%1': %2").arg(filePath, file.errorString());
        return false;
    }

    const QStringList lines = content.split(QLatin1Char('\n'), Qt::KeepEmptyParts);

    for (int lineIndex = 0; lineIndex < lines.size(); ++lineIndex)
    {
        QString line = lines.at(lineIndex);

        if (line.endsWith(QLatin1Char('\r')))
            line.chop(1);

        const QString trimmedLine = line.trimmed();

        if (trimmedLine.isEmpty())
            continue;

        if (trimmedLine.startsWith(QStringLiteral("//")))
            continue;

        if (trimmedLine.startsWith(QChar('#')) && trimmedLine.indexOf(QChar('#'), 1) < 0)
            continue;

        const int equalsPosition = line.indexOf(QLatin1Char('='));

        if (equalsPosition < 0)
        {
            errorMessage = QString("Expected '=' in replacement definition.");
            errorLine = lineIndex + 1;
            errorColumn = line.length() + 1;
            return false;
        }

        const QString placeholder = line.left(equalsPosition).trimmed();

        if (placeholder.length() < 3)
        {
            errorMessage = QString("Invalid replacement placeholder '%1'.").arg(placeholder);
            errorLine = lineIndex + 1;
            errorColumn = 1;
            return false;
        }

        const QChar delimiter = placeholder.at(0);

        if ((delimiter != QChar(0x00A7) && delimiter != QChar('#'))
            || placeholder.at(placeholder.length() - 1) != delimiter)
        {
            errorMessage = QString("Replacement placeholder '%1' must use matching §...§ or #...# delimiters.").arg(placeholder);
            errorLine = lineIndex + 1;
            errorColumn = 1;
            return false;
        }

        const QString placeholderName = placeholder.mid(1, placeholder.length() - 2);

        if (placeholderName.isEmpty() || placeholderName.contains(delimiter))
        {
            errorMessage = QString("Invalid replacement placeholder '%1'.").arg(placeholder);
            errorLine = lineIndex + 1;
            errorColumn = 1;
            return false;
        }

        int valueStart = equalsPosition + 1;

        if (valueStart >= line.length() || !line.at(valueStart).isSpace())
        {
            errorMessage = QString("At least one whitespace character must follow '='.");
            errorLine = lineIndex + 1;
            errorColumn = equalsPosition + 2;
            return false;
        }

        while (valueStart < line.length() && line.at(valueStart).isSpace())
            ++valueStart;

        const QString value = line.mid(valueStart);

        if (delimiter == QChar('#'))
        {
            if (value.isEmpty())
            {
                errorMessage = QString("The replacement value for '%1' must be a number between 0 and 63999.").arg(placeholder);
                errorLine = lineIndex + 1;
                errorColumn = valueStart + 1;
                return false;
            }

            for (int characterIndex = 0; characterIndex < value.length(); ++characterIndex)
            {
                if (value.at(characterIndex) < QChar('0') || value.at(characterIndex) > QChar('9'))
                {
                    errorMessage = QString("The replacement value for '%1' must contain decimal digits only and be between 0 and 63999.").arg(placeholder);
                    errorLine = lineIndex + 1;
                    errorColumn = valueStart + characterIndex + 1;
                    return false;
                }
            }

            bool conversionOk = false;
            const int number = value.toInt(&conversionOk);

            if (!conversionOk || number < 0 || number > 63999)
            {
                errorMessage = QString("The replacement value for '%1' must be between 0 and 63999.").arg(placeholder);
                errorLine = lineIndex + 1;
                errorColumn = valueStart + 1;
                return false;
            }
        }

        ProjectReplacement replacement;
        replacement.placeholder = placeholder;
        replacement.value = value;
        replacement.filePath = QFileInfo(filePath).absoluteFilePath();
        replacement.line = lineIndex + 1;

        replacements.append(replacement);
    }

    return true;
}
