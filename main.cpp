// SECRET SERVICE - GTA SA Android
// MenuVSL windows + logo + world text (Danilo style)
// HQ visual = duty pickup (model 1247 star)

#include <mod/amlmod.h>
#include <mod/logger.h>
#include <mod/config.h>

#include <dlfcn.h>
#include <string>
#include <vector>

#include "Utils/Log.h"
#include "Utils/Config.h"
#include "Utils/Branding.h"
#include "Menu/Draw.h"
#include "Mod.h"
#include "Compound.h"
#include "PoolFix.h"
#include "HqTextures.h"
#include "Site.h"
#include "Sit.h"
#include "Utils/Input.h"
#include "opcodes.h"

#include "cleo.h"
cleo_ifs_t* cleo = NULL;

#include "isautils.h"
#include "Utils/Audio.h"
#include "Utils/CleoFunctions.h"
extern bool (*CalcScreenCoors)(const CVector&, CVector*, float*, float*, bool, bool);
ISAUtils* sautils = NULL;

struct CVector2D_Touch { float x, y; };
class CCamera;

MYMODCFG(net.progress.secretservice, SecretService, 0.2.0, Progress)

CVector2D_Touch *m_vecCachedPos = nullptr;
bool *CTouchInterface_m_bTouchDown = nullptr;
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

void* g_menuVSL = nullptr;

DECL_HOOK(void*, UpdateGameLogic, uintptr_t a1)
{
    if (nGameLoaded == 0)
        Mod::Update(16);
    return UpdateGameLogic(a1);
}

DECL_HOOK(void, PreRenderEnd, void* self)
{
    PreRenderEnd(self);
    if (nGameLoaded == 0)
        Mod::Draw();
}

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

    cfg->Bind("Author", "", "About")->SetString("Progress"); cfg->ClearLast();
    cfg->Bind("Mod", "", "About")->SetString("SECRET SERVICE"); cfg->ClearLast();
    cfg->Bind("GitHub", "", "About")->SetString("https://github.com/progressoladeji3-afk/Secret-Service"); cfg->ClearLast();
    cfg->Save();

    cleo = (cleo_ifs_t*)GetInterface("CLEO");
    sautils = (ISAUtils*)GetInterface("SAUtils");
    g_menuVSL = GetInterface("MenuVSL");

    if (!cleo)
    {
        Log::Error("CLEO not found! Mod will not work.");
        return;
    }

    if (!sautils)
        Log::Error("SAUtils not found! HQ markers / duty pickup / player position will not work.");

    if (!g_menuVSL)
        Log::Error("MenuVSL not found! Install MenuVSL for elegant menu, logo, and windows.");

    std::string cleoVersion = CheckModVersion(
        { "net.rusjj.cleolib", "net.rusjj.cleomod" },
        { "2.0.1", "2.0.1.1", "2.0.1.2", "2.0.1.3", "2.0.1.4", "2.0.1.5", "2.0.1.10" }
    );

    std::string amlVersion = CheckModVersion(
        { "net.rusjj.aml" },
        { "1.2", "1.2.1", "1.2.2", "1.3.0" }
    );

    Log::Info("----------------------------");
    Log::Info("SECRET SERVICE v0.2.0");
    Log::Info("CLEO version: " + cleoVersion);
    Log::Info("AML version: " + amlVersion);
    Log::Info("SAUtils: " + std::string(sautils ? "yes" : "NO"));
    Log::Info("MenuVSL: " + std::string(g_menuVSL ? "YES — elegant windows + logo" : "MISSING — install MenuVSL"));
    Log::Info("HQ visual: duty pickup 1247 star");
    Log::Info("----------------------------");

    void* hGTASA = dlopen("libGTASA.so", RTLD_LAZY);
    uintptr_t gameAddr = (uintptr_t)(cleo->GetMainLibraryLoadAddress());

    SET_TO(camera, cleo->GetMainLibrarySymbol("TheCamera"));
    SET_TO(userPaused, cleo->GetMainLibrarySymbol("_ZN6CTimer11m_UserPauseE"));
    SET_TO(codePaused, cleo->GetMainLibrarySymbol("_ZN6CTimer11m_CodePauseE"));

    if ((uintptr_t)camera == gameAddr + 0x951FA8)
        nGameLoaded = 0;
    else
    {
        Log::Error("This mod only supports GTA:SA v2.00. Aborting...");
        return;
    }

    SET_TO(m_vecCachedPos, aml->GetSym(hGTASA, "_ZN15CTouchInterface14m_vecCachedPosE"));
    SET_TO(CTouchInterface_m_bTouchDown, aml->GetSym(hGTASA, "_ZN15CTouchInterface11m_bTouchDownE"));
    if (!CTouchInterface_m_bTouchDown)
        SET_TO(CTouchInterface_m_bTouchDown, aml->GetSym(hGTASA, "_ZN15CTouchInterface12m_bTouchDownE"));

    PoolFix::Install(hGTASA);
    Site::Install(hGTASA);
    Sit::Install(hGTASA);
    HqTextures::Install(hGTASA);
    Compound::SetModelTable((void**)aml->GetSym(hGTASA, "_ZN10CModelInfo16ms_modelInfoPtrsE"));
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
        Log::Error("CTouchInterface_m_bTouchDown not resolved");
    else
        Log::Info("Touch down pointer resolved");

    Input::InstallScaleProbe((void*)aml->GetSym(hGTASA, "_ZN9CSprite2d8DrawRectERK5CRectRK5CRGBA"));

    Input::InstallGameTouchBlock(
        (void*)aml->GetSym(hGTASA, "_ZN17CWidgetRegionLook9IsTouchedEP9CVector2D"),
        (void*)aml->GetSym(hGTASA, "_ZN17CWidgetRegionLook10IsHeldDownEv"),
        (void*)aml->GetSym(hGTASA, "_ZN17CWidgetRegionMove9IsTouchedEP9CVector2D"));

    SET_TO(CalcScreenCoors, aml->GetSym(hGTASA, "_ZN7CSprite15CalcScreenCoorsERK5RwV3dPS0_PfS4_bb"));

    Draw::Init(); // optional rects only; MenuVSL handles real UI

    HOOKPLT(UpdateGameLogic, gameAddr + 0x66FE58);
    HOOKPLT(PreRenderEnd, gameAddr + 0x674188);

    Log::Info("Registering CLEO opcodes...");
    __reg_op_func(PROCESS_SECRETSERVICE, PROCESS_SECRETSERVICE);
    __reg_op_func(SS_SEND_TOUCH, SS_SEND_TOUCH);

    SSConfig::Load();
    Audio::Init();
    Mod::Init();
    Branding::Init();

    Log::Info("Load() END - SECRET SERVICE v0.2.0 ready");
    if (g_menuVSL)
        Log::Info("Go to the Las Venturas headquarters marker — MenuVSL recruitment window will open.");
    else
        Log::Info("Install MenuVSL, then retest for elegant menu.");
}
