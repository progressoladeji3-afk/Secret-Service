// SECRET SERVICE - GTA SA Android
// Native C++17 AML mod
// Based on Danilo1301 architecture (without MenuVSL)

#include <mod/amlmod.h>
#include <mod/logger.h>
#include <mod/config.h>

#include <dlfcn.h>
#include <string>
#include <vector>

#include "Utils/Log.h"
#include "Utils/Config.h"
#include "Mod.h"
#include "opcodes.h"

// CLEO
#include "cleo.h"
cleo_ifs_t* cleo = NULL;

// SAUtils (optional but needed for markers / player pos)
#include "isautils.h"
ISAUtils* sautils = NULL;

// Minimal game type stubs (full SDK not needed for skeleton)
struct CVector2D { float x, y; };
class CCamera;

// ---------------------------------------

MYMODCFG(net.progress.secretservice, SecretService, 0.1.0, Progress)

// ---------------------------------------

// Game symbols
CVector2D *m_vecCachedPos = nullptr;
bool *CTouchInterface_m_bTouchDown = nullptr; // same as Danilo MenuVSL Input
uintptr_t* pVehiclePool = nullptr;
uintptr_t* pPedPool = nullptr;

int (*ScreenGetWidth)() = nullptr;
int (*ScreenGetHeight)() = nullptr;
int (*GetVehicleRef)(int) = nullptr;
void* (*GetVehicleFromRef)(int) = nullptr;
int (*GetPedRef)(int) = nullptr;
void* (*GetPedFromRef)(int) = nullptr;

CCamera* camera = nullptr;
bool* userPaused = nullptr;
bool* codePaused = nullptr;
int nGameLoaded = -1;

// ---------------------------------------

DECL_HOOK(void*, UpdateGameLogic, uintptr_t a1)
{
    // Drive the mod every frame even if CLEO .csa is missing
    // (CLEO opcode path still works in parallel when the script is installed)
    if (nGameLoaded == 0)
    {
        Mod::Update(16);
        Mod::Draw();
    }
    return UpdateGameLogic(a1);
}

// ---------------------------------------

std::string CheckModVersion(std::vector<std::string> GUIDs, std::vector<std::string> versions)
{
    for (int ii = (int)GUIDs.size() - 1; ii >= 0; ii--)
    {
        auto GUID = GUIDs[ii];
        for (int i = (int)versions.size() - 1; i >= 0; i--)
        {
            std::string version = versions[i];
            if (aml->HasModOfVersion(GUID.c_str(), version.c_str()))
                return version;
        }
    }
    return "";
}

// ---------------------------------------

extern "C" void OnModPreLoad()
{
    SSConfig::MakePaths();

    char logPath[512];
    sprintf(logPath, "%s/SecretService/", aml->GetConfigPath());
    Log::Open(logPath, "SecretService");

    Log::Info("Preload()");
    logger->SetTag("SecretService");
    logger->Info("Preload");

    Log::Info("Preload() END");
}

extern "C" void OnModLoad()
{
    Log::Info("Load()");

    // About section
    cfg->Bind("Author", "", "About")->SetString("Progress"); cfg->ClearLast();
    cfg->Bind("Mod", "", "About")->SetString("SECRET SERVICE"); cfg->ClearLast();
    cfg->Bind("GitHub", "", "About")->SetString("https://github.com/progressoladeji3-afk/Secret-Service"); cfg->ClearLast();
    cfg->Save();

    // Interfaces
    cleo = (cleo_ifs_t*)GetInterface("CLEO");
    sautils = (ISAUtils*)GetInterface("SAUtils");

    if (!cleo)
    {
        Log::Error("CLEO not found! Mod will not work.");
        return;
    }

    if (!sautils)
        Log::Error("SAUtils not found! HQ markers and player position will not work.");

    // Version checks
    std::string cleoVersion = CheckModVersion(
        { "net.rusjj.cleolib", "net.rusjj.cleomod" },
        { "2.0.1", "2.0.1.1", "2.0.1.2", "2.0.1.3", "2.0.1.4", "2.0.1.5", "2.0.1.10" }
    );

    std::string amlVersion = CheckModVersion(
        { "net.rusjj.aml" },
        { "1.2", "1.2.1", "1.2.2", "1.3.0" }
    );

    Log::Info("----------------------------");
    Log::Info("SECRET SERVICE v0.1.0");
    Log::Info("CLEO version: " + cleoVersion);
    Log::Info("AML version: " + amlVersion);
    Log::Info("SAUtils: " + std::string(sautils ? "yes" : "NO"));
    Log::Info("----------------------------");

    // Resolve symbols from libGTASA.so
    void* hGTASA = dlopen("libGTASA.so", RTLD_LAZY);
    uintptr_t gameAddr = (uintptr_t)(cleo->GetMainLibraryLoadAddress());

    SET_TO(camera, cleo->GetMainLibrarySymbol("TheCamera"));
    SET_TO(userPaused, cleo->GetMainLibrarySymbol("_ZN6CTimer11m_UserPauseE"));
    SET_TO(codePaused, cleo->GetMainLibrarySymbol("_ZN6CTimer11m_CodePauseE"));

    if ((uintptr_t)camera == gameAddr + 0x951FA8)
        nGameLoaded = 0; // SA 2.00
    else
    {
        Log::Error("This mod only supports GTA:SA v2.00. Aborting...");
        return;
    }

    SET_TO(m_vecCachedPos, aml->GetSym(hGTASA, "_ZN15CTouchInterface14m_vecCachedPosE"));
    // Same symbol Danilo uses for touch pressed state
    SET_TO(CTouchInterface_m_bTouchDown, aml->GetSym(hGTASA, "_ZN15CTouchInterface11m_bTouchDownE"));

    SET_TO(pVehiclePool, aml->GetSym(hGTASA, "_ZN6CPools15ms_pVehiclePoolE"));
    SET_TO(pPedPool, aml->GetSym(hGTASA, "_ZN6CPools11ms_pPedPoolE"));

    SET_TO(ScreenGetWidth, aml->GetSym(hGTASA, "_Z17OS_ScreenGetWidthv"));
    SET_TO(ScreenGetHeight, aml->GetSym(hGTASA, "_Z18OS_ScreenGetHeightv"));
    SET_TO(GetVehicleRef, aml->GetSym(hGTASA, "_ZN6CPools13GetVehicleRefEP8CVehicle"));
    SET_TO(GetVehicleFromRef, aml->GetSym(hGTASA, "_ZN6CPools10GetVehicleEi"));
    SET_TO(GetPedRef, aml->GetSym(hGTASA, "_ZN6CPools9GetPedRefEP4CPed"));
    SET_TO(GetPedFromRef, aml->GetSym(hGTASA, "_ZN6CPools6GetPedEi"));

    if (!m_vecCachedPos)
        Log::Error("m_vecCachedPos not resolved");
    if (!CTouchInterface_m_bTouchDown)
        Log::Error("CTouchInterface_m_bTouchDown not resolved - touch menu will not work");

    HOOKPLT(UpdateGameLogic, gameAddr + 0x66FE58);

    // Register custom CLEO opcodes
    Log::Info("Registering CLEO opcodes...");
    __reg_op_func(PROCESS_SECRETSERVICE, PROCESS_SECRETSERVICE);
    __reg_op_func(SS_SEND_TOUCH, SS_SEND_TOUCH);

    // Config + core init
    SSConfig::Load();
    Mod::Init();

    Log::Info("Load() END - SECRET SERVICE ready");
    Log::Info("Tap top-left corner to open menu. HQ is at LS City Hall.");
}
