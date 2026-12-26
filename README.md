# SECRET SERVICE — GTA San Andreas Android Mod

Complete government-protection career simulation mod for **GTA San Andreas Android** (v2.00).

## Verified baseline build

The confirmed reference build for this project is **GitHub Actions build #92**, created on **December 25, 2026 at 21:08:40 (+01:00)**.

- Commit: [`f1dbb50f77b8f4fca6315585d27436093c5ae8a0`](https://github.com/progressoladeji3-afk/Secret-Service/commit/f1dbb50f77b8f4fca6315585d27436093c5ae8a0)
- Workflow run: [Build #92](https://github.com/progressoladeji3-afk/Secret-Service/actions/runs/51841247768)
- Artifact: `SecretService-mod`
- Binary: `libSecretService.so`
- Verification: the downloaded build artifact's `.so` is an exact byte-for-byte match for the user's supplied binary (593,548 bytes; SHA-256: `65f534c790c4b1ccaee23588e15ccb0c7b6507e3945346bca175e8b7ad0e1ec4`).

**Project baseline:** Build #92 / commit `f1dbb50`. Preserve this build and all earlier builds as the known-good history. Later builds are not the verified reference baseline.

## Current status (v0.1.5)

- Stable load (CLEO deferred until player is defined — Danilo ModPolicia pattern)
- **HQ at LS City Hall** — red sphere + map blip + floating duty pickup (model 1247 star)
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
2. Go to **Los Santos City Hall** (map blip / red checkpoint)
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
