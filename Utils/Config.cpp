#include "Config.h"
#include "Log.h"

#include <sys/stat.h>
#include <fstream>
#include <sstream>
#include <mod/amlmod.h>

static std::string g_ConfigFolder;
static int g_LogoModelId = 1247;
static float g_FloatLogoX = 40.0f;
static float g_FloatLogoY = 160.0f;

static float g_PanelX = 280.0f;
static float g_PanelY = 20.0f;
static float g_PanelW = 520.0f;
static float g_PanelH = 500.0f;
static bool g_HasPanelPos = false;

void SSConfig::MakePaths()
{
    g_ConfigFolder = std::string(aml->GetConfigPath()) + "/SecretService";
    mkdir(g_ConfigFolder.c_str(), 0777);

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
        Log::Info("No settings.ini — defaults");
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

        try
        {
            if (key == "LogoModelId")
                g_LogoModelId = std::stoi(val);
            else if (key == "FloatLogoX")
                g_FloatLogoX = std::stof(val);
            else if (key == "FloatLogoY")
                g_FloatLogoY = std::stof(val);
            else if (key == "PanelX")
                { g_PanelX = std::stof(val); g_HasPanelPos = true; }
            else if (key == "PanelY")
                { g_PanelY = std::stof(val); g_HasPanelPos = true; }
            else if (key == "PanelW")
                { g_PanelW = std::stof(val); g_HasPanelPos = true; }
            else if (key == "PanelH")
                { g_PanelH = std::stof(val); g_HasPanelPos = true; }
        }
        catch (...)
        {
        }
    }

    Log::Info("LogoModelId=" + std::to_string(g_LogoModelId) +
              " FloatLogo=" + std::to_string((int)g_FloatLogoX) + "," + std::to_string((int)g_FloatLogoY) +
              " Panel=" + std::to_string((int)g_PanelX) + "," + std::to_string((int)g_PanelY));
}

void SSConfig::Save()
{
    std::string path = g_ConfigFolder + "/settings.ini";
    std::ofstream f(path);
    if (!f.is_open())
    {
        Log::Error("Could not write settings.ini");
        return;
    }
    f << "# Secret Service settings\n";
    f << "LogoModelId=" << g_LogoModelId << "\n";
    f << "FloatLogoX=" << g_FloatLogoX << "\n";
    f << "FloatLogoY=" << g_FloatLogoY << "\n";
    f << "PanelX=" << g_PanelX << "\n";
    f << "PanelY=" << g_PanelY << "\n";
    f << "PanelW=" << g_PanelW << "\n";
    f << "PanelH=" << g_PanelH << "\n";
}

std::string SSConfig::GetConfigFolder()
{
    return g_ConfigFolder;
}

int SSConfig::GetLogoModelId()
{
    return g_LogoModelId;
}

void SSConfig::GetFloatingLogoPos(float& x, float& y)
{
    x = g_FloatLogoX;
    y = g_FloatLogoY;
}

void SSConfig::SetFloatingLogoPos(float x, float y)
{
    g_FloatLogoX = x;
    g_FloatLogoY = y;
    Save();
}

bool SSConfig::GetPanelPos(float& x, float& y, float& w, float& h)
{
    if (!g_HasPanelPos) return false;
    x = g_PanelX; y = g_PanelY; w = g_PanelW; h = g_PanelH;
    return true;
}

void SSConfig::SetPanelPos(float x, float y, float w, float h)
{
    g_PanelX = x; g_PanelY = y; g_PanelW = w; g_PanelH = h;
    g_HasPanelPos = true;
    Save();
}
