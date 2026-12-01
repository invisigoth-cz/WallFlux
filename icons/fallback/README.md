# Icons carried for a theme that lacks them

WallFlux names its icons by the freedesktop theme names and asks the
desktop's icon theme for them first. These are used only where the theme has
nothing under that name (`QIcon::setFallbackSearchPaths` in `src/main.cpp`):
a desktop other than Plasma, or a system without Steam.

- Every file but `steam.svg` is from KDE's Breeze icon theme
  (breeze-icons 6), unmodified, under the LGPL-3.0-or-later --
  `../licenses/Breeze-LGPL-3.0.txt`.
- `steam.svg` is Simple Icons' Steam glyph (simple-icons 13.21.0, CC0-1.0 --
  `../licenses/SimpleIcons-CC0-1.0.md`), given a fill colour. The Steam logo
  is a trademark of Valve Corporation and is used only to mean Steam. Where
  Steam is installed, its own icon is found first and this one is not used.
