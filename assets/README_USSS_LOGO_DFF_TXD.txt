SECRET SERVICE — Custom USSS logo (DFF + TXD) for HQ pickup
============================================================

Yes: to show the real United States Secret Service seal instead of the
vanilla briefcase (model 1210), you replace that model's files with your
own .dff (mesh) and .txd (textures).

The mod still calls CREATE_PICKUP 1210 type 6 — the game will load YOUR
mesh/texture under that ID, so it keeps floating + spinning inside the marker.

------------------------------------------------------------
1. Get the logo image
------------------------------------------------------------
Official star badge (US government work):
  https://commons.wikimedia.org/wiki/File:Logo_of_the_United_States_Secret_Service.svg
  https://commons.wikimedia.org/wiki/File:USSS_New_Star.svg

Export / convert to a square PNG (e.g. 256x256 or 512x512), transparent background if possible.

------------------------------------------------------------
2. Make a simple 3D model (DFF)
------------------------------------------------------------
You need a small badge / disc / star mesh exported as GTA SA .dff.

Options:
  A) Use an existing small pickup-sized mesh from another mod and only change texture
  B) Model a flat disc or star in Blender / ZModeler and export to SA DFF
  C) Ask a GTA Android modeller for a "pickup badge" sized to match 1210

Size tip: match the vanilla 1210 briefcase scale so it fits inside the red sphere.

Texture: apply your USSS PNG on the face of the mesh → export TXD + DFF.

------------------------------------------------------------
3. Install on Android (replace model 1210)
------------------------------------------------------------
Tools (phone):
  - GTA IMG Tool
  - TXD Tool
  - ZArchiver (or similar file manager)

Paths (typical AML unprotected):
  Android/data/com.rockstargames.gtasa/.../texdb/gta3.img
  (or your data's gta3.img / texdb)

DFF:
  1. Open gta3.img with GTA IMG Tool
  2. Search for the original 1210 model name (pickup-related; often listed by ID tools)
     OR use "Add with replace" if you named your file to match the original entry
  3. Replace with your usss_logo.dff (named exactly like the original entry you replace)
  4. Rebuild the IMG

TXD:
  1. Open the matching TXD in TXD Tool
  2. Replace / import your logo texture(s)
  3. Save

IMPORTANT: Back up the original 1210 dff/txd before replacing. Other mods that use
pickup 1210 (including Mod Policia duty) will also show your logo.

Safer alternative: replace a rarely used pickup ID and change m_PickupModelId in code
to that ID (we can add settings.ini LogoModelId for this).

------------------------------------------------------------
4. Test
------------------------------------------------------------
1. Install new libSecretService.so (height fix build)
2. Install your DFF/TXD replacement
3. Go to LS City Hall
4. Pickup should spin in the MIDDLE of the red marker with your seal

If still too high/low: tell me and we tweak PICKUP_Z_OFFSET in SecretServiceHQ.cpp
(currently -0.95).

------------------------------------------------------------
5. Legal note
------------------------------------------------------------
USSS seal is a US government emblem. Fine for a private fan mod.
Do not use it in ads or anything that pretends to be official Secret Service.
