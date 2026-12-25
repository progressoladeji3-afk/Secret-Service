#include "Config.h"
#include "Log.h"

#include <sys/stat.h>
#include <mod/amlmod.h>

static std::string g_ConfigFolder;

void SSConfig::MakePaths()
{
    g_ConfigFolder = std::string(aml->GetConfigPath()) + "/SecretService";

    // Create directory if it doesn't exist
    mkdir(g_ConfigFolder.c_str(), 0777);

    Log::Info("Config folder: " + g_ConfigFolder);
}

void SSConfig::Load()
{
    // Future: load settings.ini
    Log::Info("SSConfig::Load()");
}

void SSConfig::Save()
{
    // Future: save settings.ini
}

std::string SSConfig::GetConfigFolder()
{
    return g_ConfigFolder;
}
