SECRET SERVICE LOGO
===================

File name required by the mod:
  ss_logo.png

WHERE TO PUT IT (on phone)
--------------------------
  <AML config>/SecretService/assets/ss_logo.png

  Same parent folder as SecretService.log
  Example path often looks like:
  Android/data/.../files/AML/SecretService/assets/ss_logo.png

CRITICAL — SIZE (black screen fix)
----------------------------------
Do NOT use a huge photo or 2MB PNG. That caused the black screen on load.

Use:
  - PNG with transparency
  - Square 128x128 or 256x256 (max)
  - File size under ~300 KB

The mod will REFUSE to load a logo larger than 400 KB and will show a
gold "SS" badge fallback instead (game stays playable).

WHAT THE LOGO IS USED FOR
-------------------------
1) Floating HUD button on screen (draggable)
   - Drag the logo to any corner
   - Tap it to open the Secret Service main menu
2) Optional visual inside the navy plate behind the button

MINIMAP / RADAR ICON
--------------------
GTA SA cannot put a custom PNG on the radar blip from a mod alone.
The map marker stays a game blip (gold-tinted). To put your seal on the
3D spinning star at HQ, use TXD replace — see README_STAR_TXD_ONLY.txt

MenuVSL required for the floating logo button:
https://github.com/Danilo1301/GTASA_libMenuVSL/releases
