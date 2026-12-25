SECRET SERVICE — 3D HQ LOGO (no MenuVSL)
=========================================

The mod places a REAL 3D world object at LS City Hall (next to the red marker).

DEFAULT
-------
Model ID 1226 (vanilla SA bollard / pedestal-style prop).
Always works — no extra files needed.

CUSTOM SECRET SERVICE SEAL / LOGO
---------------------------------
1. Install your custom .dff + .txd with a free model ID (e.g. via modloader / IMG tool).
2. Create file:
   <AML config>/SecretService/settings.ini

   Contents:
   LogoModelId=YOUR_MODEL_ID

   Example:
   LogoModelId=18631

3. Restart the game. Log should show:
   REQUEST_MODEL logo 18631
   HQ logo object handle ...
   3D HQ logo object created and frozen in place

Notes
-----
- No MenuVSL required.
- Object is frozen so it does not fall or despawn easily.
- If CREATE_OBJECT fails, check the model ID is valid and the DFF is installed.
