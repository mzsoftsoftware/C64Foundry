#include "LanguagePluginManager.h"

#include "LanguagePlugin.h"

#include <QDir>
#include <QFileInfo>
#include <QJsonObject>
#include <QPluginLoader>


LanguagePluginManager::LanguagePluginManager(QObject *parent)
    : QObject(parent)
{
}


LanguagePluginManager::~LanguagePluginManager()
{
    for (int i = 0; i < m_loaders.size(); ++i)
        delete m_loaders.at(i);

    m_loaders.clear();
    m_plugins.clear();
}


bool LanguagePluginManager::loadPlugins(const QString &directoryPath, QStringList *errors)
{
    QStringList localErrors;
    QStringList *errorList = errors != nullptr ? errors : &localErrors;

    errorList->clear();

    QDir pluginDirectory(directoryPath);

    if (!pluginDirectory.exists())
        return true;

    const QFileInfoList pluginFiles = pluginDirectory.entryInfoList(
        QDir::Files | QDir::Readable,
        QDir::Name);

    for (int i = 0; i < pluginFiles.size(); ++i)
    {
        const QFileInfo &pluginFile = pluginFiles.at(i);

        QPluginLoader *loader = new QPluginLoader(pluginFile.absoluteFilePath());

        if (loader->metaData().value(QStringLiteral("IID")).toString() !=
            QString::fromLatin1(C64FOUNDRY_LANGUAGE_PLUGIN_IID))
        {
            delete loader;
            continue;
        }

        QObject *pluginObject = loader->instance();

        if (pluginObject == nullptr)
        {
            errorList->append(
                QString("Could not load language plugin '%1': %2")
                    .arg(pluginFile.fileName(), loader->errorString()));

            delete loader;
            continue;
        }

        LanguagePlugin *languagePlugin = qobject_cast<LanguagePlugin *>(pluginObject);

        if (languagePlugin == nullptr)
        {
            errorList->append(
                QString("Language plugin '%1' does not implement the required interface.")
                    .arg(pluginFile.fileName()));

            delete loader;
            continue;
        }

        const QString languageId = languagePlugin->languageId().trimmed();

        if (languageId.isEmpty())
        {
            errorList->append(
                QString("Language plugin '%1' has no language ID.")
                    .arg(pluginFile.fileName()));

            delete loader;
            continue;
        }

        if (m_plugins.contains(languageId))
        {
            errorList->append(
                QString("Language plugin '%1' is already registered.")
                    .arg(languageId));

            delete loader;
            continue;
        }

        const QList<LanguageDialect> dialects = languagePlugin->dialects();
        QStringList dialectIds;
        bool validDialects = true;

        for (int j = 0; j < dialects.size(); ++j)
        {
            const QString dialectId = dialects.at(j).id.trimmed();

            if (dialectId.isEmpty() || dialectIds.contains(dialectId))
            {
                validDialects = false;
                break;
            }

            dialectIds.append(dialectId);
        }

        if (!validDialects || dialectIds.isEmpty())
        {
            errorList->append(
                QString("Language plugin '%1' has invalid or duplicate dialect IDs.")
                    .arg(languageId));

            delete loader;
            continue;
        }

        m_plugins.insert(languageId, languagePlugin);
        m_loaders.append(loader);
    }

    return errorList->isEmpty();
}


LanguagePlugin *LanguagePluginManager::plugin(const QString &languageId) const
{
    return m_plugins.value(languageId, nullptr);
}


QStringList LanguagePluginManager::languageIds() const
{
    QStringList ids = m_plugins.keys();
    ids.sort();

    return ids;
}
