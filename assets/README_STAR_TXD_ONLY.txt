SECRET SERVICE HQ — Star pickup + TXD-only logo (no new DFF needed)
====================================================================

WHAT THE MOD USES NOW
---------------------
Model ID: 1247  (name: bribegold)
Type:     CREATE_PICKUP type 6
Shape:    3D STAR (vanilla GTA SA)
Size:     ~0.4 m — same class as duty briefcase 1210
Height:   PICKUP_Z_OFFSET -0.95 so it sits in the MIDDLE of the red marker
Motion:   Game floats + spins it automatically (Danilo duty style)

You do NOT need a custom DFF. Only replace the TEXTURE (TXD).

------------------------------------------------------------
TXD-ONLY: put USSS logo on the star
------------------------------------------------------------
1. Download official star badge PNG/SVG:
   https://commons.wikimedia.org/wiki/File:Logo_of_the_United_States_Secret_Service.svg
   or https://commons.wikimedia.org/wiki/File:USSS_New_Star.svg
   Export square PNG (256x256 or 512x512).

2. On phone, open TXD Tool.

3. Find the texture database / TXD that contains the 1247 / bribegold / icons
   textures (often under icons / icons9 style TXDs in gta3 or dynamic).

4. Export the existing texture on that star so you know the exact texture NAME.

5. Resize your USSS PNG to match that texture size, rename it to the SAME name.

6. Import / replace that texture in TXD Tool → save.

7. Restart game → City Hall star should show your seal, still spinning in marker.

Backup the original TXD first.

------------------------------------------------------------
OPTIONAL: settings.ini
------------------------------------------------------------
<AML config>/SecretService/settings.ini

LogoModelId=1247

(Other pickup IDs if you prefer: 1210 briefcase, 1314 partner, 1242 armor)

------------------------------------------------------------
TEST height if needed
------------------------------------------------------------
If still too high/low after this build, tell Progress the offset to try
(e.g. -1.2 or -0.6). Code constant: PICKUP_Z_OFFSET in SecretServiceHQ.cpp
