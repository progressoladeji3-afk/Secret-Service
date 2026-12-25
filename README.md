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
├── Android.mk / Application.mk
├── main.cpp                 # AML entry + opcode registration
├── opcodes.h                # PROCESS_SECRETSERVICE (0x0F30)
├── Mod.h / Mod.cpp          # Core controller + Update loop
├── AgentProfile.h/cpp       # Persistent career data
├── SecretServiceHQ.h/cpp    # HQ + recruitment
├── Menu/                    # Built-in touch UI
├── Utils/                   # Log, Input, Config, CleoFunctions
└── cleo/SecretService.txt   # CLEO driver script (compile to .csa)
```

## How the Update Loop Works

Same pattern as Danilo’s Mod Policia:

1. `main.cpp` registers custom CLEO opcode `0x0F30` (`PROCESS_SECRETSERVICE`)
2. CLEO script (`cleo/SecretService.txt`) runs every frame and calls that opcode
3. The opcode handler calls `Mod::Update(dt)` + `Mod::Draw()`
4. All systems (HQ, Menu, Input, future Assignments/Convoy…) run from there

## Current Status (v0.1.0 skeleton)

| System                    | Status        |
|---------------------------|---------------|
| AML bootstrap             | Done          |
| CLEO opcode + driver loop | Done          |
| Built-in menu (no MenuVSL)| Done          |
| AgentProfile save/load    | Done          |
| 8 ranks + reputation      | Done          |
| HQ proximity + recruitment| Done (logic)  |
| Touch input               | Partial       |
| Drawing (rects/text)      | Stubs         |
| Real CLEO wrappers        | Stubs         |
| Assignments / Convoy      | Not started   |

## Build Requirements

- Android NDK (r21+)
- AML headers + CLEO headers (place in `include/`)
- Compile CLEO script with Sanny Builder → `SecretService.csa`

## Test Controls (temporary)

- Tap **top-left corner** of the screen (approx 80×80 px) → opens main menu

---

**Author:** Progress (Ola Digital World / DealTree)  
**Reference architecture:** Danilo1301 GTASA_libModPolicia
