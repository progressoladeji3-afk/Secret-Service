# SECRET SERVICE — GTA San Andreas Android Mod

Complete government-protection career simulation mod for **GTA San Andreas Android** (v2.00).

## Current status (v0.1.3)

- Stable load (CLEO deferred until player is defined — Danilo ModPolicia pattern)
- **HQ at LS City Hall** — same style as Mod Policia duty station:
  - Red sphere + map blip
  - **Duty pickup model 1210** (floats + spins automatically)
- **Recruitment: Accept / Decline**
  - Walk into the red marker → welcome prompt
  - **Accept:** phone widget (widget 37) or top-left tap
  - **Decline:** walk away from the marker
- Persistent agent profile
- Duty toggle (after join) via phone widget
- **No MenuVSL** — works with SAADOX / graphics packs that break MenuVSL

## Install

1. `libSecretService.so` → game `mods` folder (AML)
2. Optional CLEO:
   - Compile `cleo/SecretService.txt` → `SecretService.csa`
   - Copy `SecretService.csa` **and** `cleo/SecretService.fxt` into your CLEO folder  
     (FXT gives proper on-screen welcome / accept / decline text)

Required: AML 1.3+, CLEO 2.0.1.x, SAUtils 1.6, GTA SA Android **2.00**

## How recruitment works

1. Spawn / load game
2. Go to **Los Santos City Hall** (map blip / red checkpoint + floating duty pickup)
3. Stand in the marker → welcome message
4. **Accept** with the **phone widget**, or **Decline** by leaving the marker
5. After accept, profile is saved; use phone widget again later for duty toggle

## Technical

| Item | Value |
|------|--------|
| Game | GTA SA Android 2.00 |
| Loader | AML 1.3.0+ |
| CLEO | 2.0.1.10+ |
| Language | C++17 |
| Arch | ARM32 (armeabi-v7a) |
| HQ visual | CREATE_PICKUP 1210 type 6 (ModPolicia duty) |
| Menu | Built-in (no MenuVSL — SAADOX safe) |

Reference architecture: Danilo1301 GTASA_libModPolicia **1.6.2-style** (pre-MenuVSL dependency for core flow)

**Author:** Progress (Ola Digital World / DealTree)
