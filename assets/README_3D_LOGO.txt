SECRET SERVICE — HQ DUTY PICKUP (Danilo ModPolicia style)
=========================================================

The HQ marker at LS City Hall uses the SAME system as Mod Policia duty:

  CREATE_PICKUP model 1210, type 6

That is the classic floating + spinning pickup you see at the police
department in Mod Policia 1.6.2 (and later).

WHAT YOU SEE IN-GAME
--------------------
- Red checkpoint sphere
- Map blip
- Floating, rotating duty pickup (model 1210) inside the marker

No MenuVSL. No custom DFF required for this.

WHY 1210?
---------
Mod Policia uses:
  Duty       = 1210
  Equipment  = 1242
  Partner    = 1314

We use 1210 so Secret Service HQ matches the duty-station feel.

LATER: REAL USSS SEAL
---------------------
When you have a custom DFF+TXD of the US Secret Service star badge:
1. Install it under a free object/pickup model ID (IMG + TXD tools)
2. We can switch m_PickupModelId (or add settings.ini override)
3. Same float+spin behavior if used as a pickup, or CREATE_OBJECT if preferred

For now: pure Danilo duty pickup. Rebuild libSecretService.so and test.
