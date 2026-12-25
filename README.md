# SECRET SERVICE — GTA San Andreas Android Mod

Complete government-protection career simulation mod for **GTA San Andreas Android** (v2.00).

## Current status (v0.1.4)

- Stable load (CLEO deferred until player is defined — Danilo ModPolicia pattern)
- **HQ at LS City Hall** — same style as Mod Policia duty station:
  - Red sphere + map blip
  - **Duty pickup model 1247** (star / bribegold — TXD-replaceable for USSS seal)
- **Recruitment: Accept / Decline**
  - Walk into the red marker → welcome prompt
  - **Accept:** phone widget (widget 37) or top-left tap
  - **Decline:** walk away from the marker
- Persistent agent profile
- Duty toggle (after join) via phone widget
- **Menu + logo**
  - With **MenuVSL**: full drawn menu panel + header logo (`ss_logo.png`)
  - Without MenuVSL: SAADOX-safe text/GXT fallback (core still works)

## Logo setup

1. Rename your logo file to **`ss_logo.png`** (if it still has a random name in `assets/`).
2. Copy it on-device to:
   `.../AML/SecretService/assets/ss_logo.png`
3. Install [MenuVSL](https://github.com/Danilo1301/GTASA_libMenuVSL/releases) for the drawn menu + logo.

## Install

1. `libSecretService.so` → game `mods` folder (AML)
2. Optional CLEO:
   - Compile `cleo/SecretService.txt` → `SecretService.csa`
   - Copy `SecretService.csa` **and** `cleo/SecretService.fxt` into your CLEO folder  
     (FXT gives proper on-screen welcome / accept / decline text)
3. Optional: MenuVSL for full menu UI + logo

Required: AML 1.3+, CLEO 2.0.1.x, SAUtils 1.6, GTA SA Android **2.00**

## How recruitment works

1. Spawn / load game
2. Go to **Los Santos City Hall** (map blip / red checkpoint + floating duty pickup)
3. Stand in the marker → welcome message
4. **Accept** with the **phone widget**, or **Decline** by leaving the marker
5. After accept, profile is saved; use phone widget again later for duty toggle / menu

## Technical

| Item | Value |
|------|--------|
| Game | GTA SA Android 2.00 |
| Loader | AML 1.3.0+ |
| CLEO | 2.0.1.10+ |
| Language | C++17 |
| Arch | ARM32 (armeabi-v7a) |
| HQ visual | CREATE_PICKUP 1247 type 6 (star; TXD for logo) |
| Menu | Built-in logic + optional MenuVSL drawing |
| Logo | `AML/SecretService/assets/ss_logo.png` |

Reference architecture: Danilo1301 GTASA_libModPolicia **1.6.2-style**

**Author:** Progress (Ola Digital World / DealTree)
