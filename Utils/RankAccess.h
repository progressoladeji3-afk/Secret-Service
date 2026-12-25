#pragma once

#include "../AgentProfile.h"

// Feature unlocks by rank — from SECRET SERVICE design doc.
// Junior Agent starts limited; higher ranks unlock career systems.
//
// Rank index:
//  0 Junior Agent
//  1 Special Agent
//  2 Senior Special Agent
//  3 Supervisory Special Agent
//  4 Assistant Director
//  5 Deputy Director
//  6 Director
//  7 Director General

enum class SSFeature
{
    // Always / civilian
    Recruitment,
    Settings,

    // Junior Agent (0)+
    AgentProfile,
    CareerInfo,
    CareerStats,
    DutyToggle,          // on/off duty
    Headquarters,
    BasicAssignments,    // Security Patrol only at Junior

    // Special Agent (1)+
    AvailableAssignments,
    ActiveAssignment,
    VipEscort,           // VIP Escort, Government Escort
    SecurityPatrol,

    // Senior Special Agent (2)+
    RadioDispatch,
    MotorcadeSecurity,
    AirportProtection,
    EmergencyResponse,

    // Supervisory Special Agent (3)+
    SecurityTeam,
    VehicleManagement,
    ConvoyCommand,
    PresidentialProtection,

    // Assistant Director (4)+
    Intelligence,
    SpecialOperations,
    VipProtectionFull,
    HelicopterSupport,

    // Deputy Director (5)+
    DirectorOffice,
    FullFleet,

    // Director (6)+
    AgencyCommand,

    // Director General (7)
    AllFeatures
};

class RankAccess
{
public:
    static int RankIndex(); // -1 if not agent

    static bool IsAgent();
    static bool Can(SSFeature f);

    // Minimum rank name required for a locked feature (for UI text)
    static const char* RequiredRankName(SSFeature f);
};
