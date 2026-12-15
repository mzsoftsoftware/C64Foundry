#pragma once

#include <QString>
#include <QVector>
#include <QStringList>

class Project;


class ProjectParser
{
public:
    ProjectParser();

    bool parseFile(const QString &fileName, Project *project);
    bool parseText(const QString &text, Project *project);

    const QString &errorMessage() const;
    int errorLine() const;
    int errorColumn() const;

private:
    enum class TokenType
    {
        Identifier,
        String,
        LeftParenthesis,
        RightParenthesis,
        Comment,
        End
    };

    struct Token
    {
        TokenType type;
        QString value;
        int line;
        int column;
    };

    bool tokenize(const QString &text);
    bool parseProject(Project &project);
    bool parseSource(Project &project);
    bool parseExecutable(Project &project);
    bool parseDisk(Project &project);
    bool parseRun(Project &project);
    bool validateReplacementFiles(const Project &project);

    bool skipComments(QStringList &comments);
    bool readValue(QString &value);
    bool expectIdentifier(const QString &value);
    bool expectToken(TokenType type, const QString &description);

    Token currentToken() const;
    void setError(const QString &message, const Token &token);

    QVector<Token> m_tokens;
    int m_position;
    int m_endLine;
    int m_endColumn;

    QString m_errorMessage;
    int m_errorLine;
    int m_errorColumn;
};
