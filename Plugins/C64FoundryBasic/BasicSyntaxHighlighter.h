#pragma once

#include <QSyntaxHighlighter>
#include <QStringList>
#include <QTextCharFormat>


class BasicSyntaxHighlighter : public QSyntaxHighlighter
{
public:
    explicit BasicSyntaxHighlighter(const QString &dialectId, QTextDocument *document);

protected:
    void highlightBlock(const QString &text) override;

private:
    QString m_dialectId;

    QStringList m_keywords;
    QStringList m_functions;

    QTextCharFormat m_lineNumberFormat;
    QTextCharFormat m_keywordFormat;
    QTextCharFormat m_functionFormat;
    QTextCharFormat m_stringFormat;
    QTextCharFormat m_commentFormat;
    QTextCharFormat m_numberFormat;
    QTextCharFormat m_operatorFormat;
};
