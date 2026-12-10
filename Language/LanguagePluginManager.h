#pragma once

#include <QObject>
#include <QHash>
#include <QList>
#include <QStringList>

class LanguagePlugin;
class QPluginLoader;


class LanguagePluginManager : public QObject
{
public:
    explicit LanguagePluginManager(QObject *parent = nullptr);
    ~LanguagePluginManager() override;

    bool loadPlugins(const QString &directoryPath, QStringList *errors = nullptr);

    LanguagePlugin *plugin(const QString &languageId) const;
    QStringList languageIds() const;

private:
    QHash<QString, LanguagePlugin *> m_plugins;
    QList<QPluginLoader *> m_loaders;
};
