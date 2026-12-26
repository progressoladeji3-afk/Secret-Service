#include "RankAccess.h"
#include "../Mod.h"

static int MinRank(SSFeature f)
{
    switch (f)
    {
    case SSFeature::Recruitment:
    case SSFeature::Settings:
        return -1; // anyone

    case SSFeature::AgentProfile:
    case SSFeature::CareerInfo:
    case SSFeature::CareerStats:
    case SSFeature::DutyToggle:
    case SSFeature::Headquarters:
    case SSFeature::BasicAssignments:
    case SSFeature::SecurityPatrol:
        return 0; // Junior Agent

    case SSFeature::ActiveAssignment:
        return 0; // Junior Agent
    case SSFeature::AvailableAssignments:
    case SSFeature::VipEscort:
        return 1; // Special Agent

    case SSFeature::RadioDispatch:
    case SSFeature::MotorcadeSecurity:
    case SSFeature::AirportProtection:
    case SSFeature::EmergencyResponse:
        return 2; // Senior Special Agent

    case SSFeature::SecurityTeam:
    case SSFeature::VehicleManagement:
    case SSFeature::ConvoyCommand:
    case SSFeature::PresidentialProtection:
        return 3; // Supervisory Special Agent

    case SSFeature::Intelligence:
    case SSFeature::SpecialOperations:
    case SSFeature::VipProtectionFull:
    case SSFeature::HelicopterSupport:
        return 4; // Assistant Director

    case SSFeature::DirectorOffice:
    case SSFeature::FullFleet:
        return 5; // Deputy Director

    case SSFeature::AgencyCommand:
        return 6; // Director

    case SSFeature::AllFeatures:
        return 7; // Director General
    }
    return 7;
}

int RankAccess::RankIndex()
{
    if (!Mod::m_IsAgent || !AgentProfile::HasProfile())
        return -1;
    return static_cast<int>(AgentProfile::m_Rank);
}

bool RankAccess::IsAgent()
{
    return RankIndex() >= 0;
}

bool RankAccess::Can(SSFeature f)
{
    int need = MinRank(f);
    if (need < 0) return true; // public
    int have = RankIndex();
    if (have < 0) return false;
    return have >= need;
}

const char* RankAccess::RequiredRankName(SSFeature f)
{
    static const char* names[] = {
        "Junior Agent",
        "Special Agent",
        "Senior Special Agent",
        "Supervisory Special Agent",
        "Assistant Director",
        "Deputy Director",
        "Director",
        "Director General"
    };
    int need = MinRank(f);
    if (need < 0) return "None";
    if (need > 7) need = 7;
    return names[need];
}
