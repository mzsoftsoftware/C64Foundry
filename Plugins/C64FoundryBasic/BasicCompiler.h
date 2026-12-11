#pragma once

#include "Language/LanguagePlugin.h"


class Project;


class BasicCompiler
{
public:
    LanguageBuildResult compile(const Project &project, const QString &executableName) const;
};
