#include "Config.h"
#include "Log.h"

#include <sys/stat.h>
#include <fstream>
#include <sstream>
#include <mod/amlmod.h>

static std::string g_ConfigFolder;
// Default 1247 = bribegold 3D star pickup (good shape for USSS TXD replace)
static int g_LogoModelId = 1247;

void SSConfig::MakePaths()
{
    g_ConfigFolder = std::string(aml->GetConfigPath()) + "/SecretService";
    mkdir(g_ConfigFolder.c_str(), 0777);

    // Logo lives here at runtime: .../SecretService/assets/ss_logo.png
    std::string assets = g_ConfigFolder + "/assets";
    mkdir(assets.c_str(), 0777);

    Log::Info("Config folder: " + g_ConfigFolder);
    Log::Info("Assets folder: " + assets);
}

void SSConfig::Load()
{
    Log::Info("SSConfig::Load()");

    std::string path = g_ConfigFolder + "/settings.ini";
    std::ifstream f(path);
    if (!f.is_open())
    {
        Log::Info("No settings.ini — default LogoModelId=1247 (star pickup)");
        return;
    }

    std::string line;
    while (std::getline(f, line))
    {
        if (line.empty() || line[0] == '#' || line[0] == ';') continue;
        auto eq = line.find('=');
        if (eq == std::string::npos) continue;
        std::string key = line.substr(0, eq);
        std::string val = line.substr(eq + 1);
        while (!key.empty() && (key.back() == ' ' || key.back() == '\t')) key.pop_back();
        while (!val.empty() && (val.front() == ' ' || val.front() == '\t')) val.erase(val.begin());

        if (key == "LogoModelId")
        {
            try { g_LogoModelId = std::stoi(val); }
            catch (...) {}
            Log::Info("LogoModelId from settings: " + std::to_string(g_LogoModelId));
        }
    }
}

void SSConfig::Save()
{
}

std::string SSConfig::GetConfigFolder()
{
    return g_ConfigFolder;
}

int SSConfig::GetLogoModelId()
{
    return g_LogoModelId;
}
