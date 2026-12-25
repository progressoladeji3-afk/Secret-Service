# SECRET SERVICE — GTA San Andreas Android Mod

Complete government-protection career simulation mod for **GTA San Andreas Android** (v2.00).

## Overview

Become a Secret Service agent. Join the agency, receive protection assignments, protect VIPs and government officials, manage security teams and convoys, respond to emergencies, and progress through official career ranks.

### Key Features (Planned)

- Dedicated Secret Service Headquarters with recruitment
- 8 career ranks (Junior Agent → Director General)
- Automatic + player-selected protection assignments
- VIP protection & presidential motorcades
- Convoy operations (max 4 ground vehicles + 1 helicopter)
- Controllable security agents
- Random security incidents
- Intelligence assignments
- Reputation & promotion system
- Vehicle management & garage
- Radio dispatch
- Persistent career profile (save system)
- **Built-in menu** (no external MenuVSL dependency)

## Technical Specs

| Item              | Value                  |
|-------------------|------------------------|
| Game              | GTA San Andreas Android |
| Game version      | 2.00                   |
| Mod loader        | AML 1.3.0+             |
| CLEO              | 2.0.1.10+              |
| Language          | Native C++17           |
| Architecture      | ARM32 / 32-bit         |
| Menu              | Built-in (no MenuVSL)  |

## Project Structure

```
Secret-Service/
├── Android.mk
├── Application.mk
├── main.cpp                 # AML entry point
├── Mod.h / Mod.cpp          # Core controller + Update loop
├── AgentProfile.h/cpp       # Persistent career data
├── SecretServiceHQ.h/cpp    # Headquarters + recruitment
├── Menu/                    # Built-in touch UI
│   ├── Menu.h/cpp
│   └── Draw.h/cpp
├── Utils/
│   ├── CleoFunctions.h/cpp
│   ├── Log.h/cpp
│   ├── Input.h/cpp
│   └── Config.h/cpp
└── include/                 # AML / CLEO headers (add later)
```

## Build Requirements

- Android NDK (r21+ recommended)
- AML headers
- CLEO headers
- SAUtils (optional but recommended)

## Status

**Skeleton phase** — Core architecture, built-in menu, HQ marker, and save system.

---

**Author:** Progress (Ola Digital World / DealTree)  
**Reference architecture:** Danilo1301 GTASA_libModPolicia
