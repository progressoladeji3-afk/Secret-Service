# SECRET SERVICE — GTA San Andreas Android Mod

Complete government-protection career simulation mod for **GTA San Andreas Android** (v2.00).

## Current status (v0.1.5)

- Stable load (CLEO deferred until player is defined — Danilo ModPolicia pattern)
- **HQ compound on Santa Maria beach** — red sphere + map blip + floating duty pickup (model 1247 star)
- **Recruitment: Accept / Decline** (phone widget or walk away)
- Persistent agent profile + duty toggle
- **Native drawn menu** — uses the game’s own `CSprite2d` / `CFont`  
  (same draw path MenuVSL uses internally). **No MenuVSL required.**  
  Designed to display correctly with **SAADOX** and other graphics packs.
- Danilo-style on-screen text (FXT with colour codes)

## Why not MenuVSL?

Mod Policia only *required* MenuVSL from **1.6.3** onward.  
1.6.2-style core flow does not need it. We draw with the same engine functions MenuVSL wraps, so the menu should stay visible under SAADOX without an extra menu plugin.

MenuVSL remains **optional** (extra world text / logo helpers only).

## Install

1. `libSecretService.so` → game `mods` folder (AML)
2. CLEO (recommended):
   - Compile `cleo/SecretService.txt` → `SecretService.csa`
   - Copy `SecretService.csa` **and** `cleo/SecretService.fxt` into your CLEO folder
3. Optional logo: copy `ss_logo.png` to `AML/SecretService/assets/ss_logo.png`

Required: AML 1.3+, CLEO 2.0.1.x, SAUtils 1.6, GTA SA Android **2.00**

## How to use

1. Load the game
2. Go to the **headquarters on Santa Maria beach** (map blip / red checkpoint)
3. Stand in the marker → welcome message
4. **Accept** with the **phone widget**, or **Decline** by leaving
5. After join: phone widget / top-left tap opens the Secret Service menu

## Technical

| Item | Value |
|------|--------|
| Game | GTA SA Android 2.00 |
| Loader | AML 1.3.0+ |
| CLEO | 2.0.1.10+ |
| Language | C++17 |
| Arch | ARM32 (armeabi-v7a) |
| HQ visual | CREATE_PICKUP 1247 type 6 |
| Menu | Native CSprite2d + CFont (SAADOX-safe) |
| MenuVSL | Optional only |

Reference: Danilo1301 GTASA_libModPolicia 1.6.2-style core + MenuVSL symbol path for drawing.

**Author:** Progress (Ola Digital World / DealTree)

## Headquarters files (`assets/hq`)

1. Import every `.dff` and `sshq.col` from `assets/hq` into `gta3.img`, then replace `secretservice.ide` and `secretservice.ipl`. Walk straight in: there is no teleport.
2. Copy `secretservice.ide` and `secretservice.ipl` to `data/maps/`.
3. In `data/gta.dat`, add the first line after the other `IDE` lines and the
   second after the other `IPL` lines. Do not add a `COLFILE` line: it crashes the game.

       IDE DATA\MAPS\SECRETSERVICE.IDE
       IPL DATA\MAPS\SECRETSERVICE.IPL

The headquarters is one hollow, glass-fronted building: walk straight in.

The compound stands on the Lil' Probe'Inn lot in Las Venturas. The mod hides the inn and its sign.
Copy `cleo/SecretService.fxt` to the CLEO folder as well.
