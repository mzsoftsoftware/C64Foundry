#include "BasicSyntaxHighlighter.h"

#include <QColor>
#include <QTextDocument>


BasicSyntaxHighlighter::BasicSyntaxHighlighter(const QString &dialectId, QTextDocument *document)
    : QSyntaxHighlighter(document)
    , m_dialectId(dialectId)
{
    m_keywords = QStringList{
        QStringLiteral("END"),
        QStringLiteral("FOR"),
        QStringLiteral("NEXT"),
        QStringLiteral("DATA"),
        QStringLiteral("INPUT"),
        QStringLiteral("DIM"),
        QStringLiteral("READ"),
        QStringLiteral("LET"),
        QStringLiteral("GOTO"),
        QStringLiteral("RUN"),
        QStringLiteral("IF"),
        QStringLiteral("RESTORE"),
        QStringLiteral("GOSUB"),
        QStringLiteral("RETURN"),
        QStringLiteral("REM"),
        QStringLiteral("STOP"),
        QStringLiteral("ON"),
        QStringLiteral("WAIT"),
        QStringLiteral("LOAD"),
        QStringLiteral("SAVE"),
        QStringLiteral("VERIFY"),
        QStringLiteral("DEF"),
        QStringLiteral("POKE"),
        QStringLiteral("PRINT"),
        QStringLiteral("CONT"),
        QStringLiteral("LIST"),
        QStringLiteral("CLR"),
        QStringLiteral("CMD"),
        QStringLiteral("SYS"),
        QStringLiteral("OPEN"),
        QStringLiteral("CLOSE"),
        QStringLiteral("GET"),
        QStringLiteral("NEW"),
        QStringLiteral("TO"),
        QStringLiteral("FN"),
        QStringLiteral("SPC"),
        QStringLiteral("TAB"),
        QStringLiteral("THEN"),
        QStringLiteral("NOT"),
        QStringLiteral("STEP"),
        QStringLiteral("AND"),
        QStringLiteral("OR")
    };

    m_functions = QStringList{
        QStringLiteral("SGN"),
        QStringLiteral("INT"),
        QStringLiteral("ABS"),
        QStringLiteral("USR"),
        QStringLiteral("FRE"),
        QStringLiteral("POS"),
        QStringLiteral("SQR"),
        QStringLiteral("RND"),
        QStringLiteral("LOG"),
        QStringLiteral("EXP"),
        QStringLiteral("COS"),
        QStringLiteral("SIN"),
        QStringLiteral("TAN"),
        QStringLiteral("ATN"),
        QStringLiteral("PEEK"),
        QStringLiteral("LEN"),
        QStringLiteral("STR$"),
        QStringLiteral("VAL"),
        QStringLiteral("ASC"),
        QStringLiteral("CHR$"),
        QStringLiteral("LEFT$"),
        QStringLiteral("RIGHT$"),
        QStringLiteral("MID$")
    };

    m_lineNumberFormat.setForeground(QColor(100, 130, 160));

    m_keywordFormat.setForeground(QColor(45, 125, 210));
    m_keywordFormat.setFontWeight(QFont::Bold);

    m_functionFormat.setForeground(QColor(150, 90, 190));

    m_stringFormat.setForeground(QColor(70, 150, 90));

    m_commentFormat.setForeground(QColor(120, 120, 120));
    m_commentFormat.setFontItalic(true);

    m_numberFormat.setForeground(QColor(180, 120, 45));

    m_operatorFormat.setForeground(QColor(190, 100, 60));
}


void BasicSyntaxHighlighter::highlightBlock(const QString &text)
{
    int index = 0;
    const int textLength = text.length();
    const QString upperText = text.toUpper();

    bool dataMode = false;

    // BASIC line number at the beginning of the line.
    if (!text.isEmpty() && text.at(0).isDigit())
    {
        while (index < textLength && text.at(index).isDigit())
            ++index;

        if (index < textLength && text.at(index).isSpace())
            setFormat(0, index, m_lineNumberFormat);
        else
            index = 0;
    }

    while (index < textLength)
    {
        const QChar character = text.at(index);

        if (character.isSpace())
        {
            ++index;
            continue;
        }

        // Strings are handled before DATA and normal token processing.
        if (character == QLatin1Char('"'))
        {
            const int start = index;
            ++index;

            while (index < textLength)
            {
                if (text.at(index) != QLatin1Char('"'))
                {
                    ++index;
                    continue;
                }

                if (index + 1 < textLength && text.at(index + 1) == QLatin1Char('"'))
                {
                    index += 2;
                    continue;
                }

                ++index;
                break;
            }

            setFormat(start, index - start, m_stringFormat);
            continue;
        }

        // DATA contents are not interpreted as BASIC statements.
        if (dataMode)
        {
            if (character == QLatin1Char(':'))
            {
                setFormat(index, 1, m_operatorFormat);
                dataMode = false;
            }

            ++index;
            continue;
        }

        // A REM statement comments out the rest of the line.
        if (character.isLetter() || character == QLatin1Char('_'))
        {
            const int start = index;

            while (index < textLength)
            {
                const QChar tokenCharacter = text.at(index);

                if (!tokenCharacter.isLetterOrNumber() && tokenCharacter != QLatin1Char('_'))
                    break;

                ++index;
            }

            if (index < textLength && (text.at(index) == QLatin1Char('$') || text.at(index) == QLatin1Char('%')))
                ++index;

            const QString token = upperText.mid(start, index - start);

            if (token == QStringLiteral("REM"))
            {
                setFormat(start, textLength - start, m_commentFormat);
                return;
            }

            if (m_keywords.contains(token))
            {
                setFormat(start, index - start, m_keywordFormat);

                if (token == QStringLiteral("DATA"))
                    dataMode = true;

                continue;
            }

            if (m_functions.contains(token))
            {
                setFormat(start, index - start, m_functionFormat);
                continue;
            }

            continue;
        }

        // Numeric literals.
        if (character.isDigit())
        {
            const int start = index;

            while (index < textLength && text.at(index).isDigit())
                ++index;

            if (index + 1 < textLength && text.at(index) == QLatin1Char('.') && text.at(index + 1).isDigit())
            {
                ++index;

                while (index < textLength && text.at(index).isDigit())
                    ++index;
            }

            setFormat(start, index - start, m_numberFormat);
            continue;
        }

        // BASIC operators and separators.
        if (QStringLiteral("+-*/^=<>():;,?").contains(character))
        {
            setFormat(index, 1, m_operatorFormat);
            ++index;
            continue;
        }

        ++index;
    }
}
