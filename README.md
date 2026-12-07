# WallFlux

Live wallpapers for Linux. Plays the Wallpaper Engine wallpapers you already
own, on KDE Plasma 6 under Wayland. Wayland only: WallFlux does not run on
X11.

A purchased copy of Wallpaper Engine on Steam is required: WallFlux reads the
wallpapers from your Steam workshop folder and ships no assets of its own.

![WallFlux's library over a scene wallpaper playing on the desktop](docs/screenshots/library.jpg)

## What it does

WallFlux sits in the panel as a tray icon. The icon opens a window with:

- **Your library** -- every installed wallpaper, with search, filters,
  favourites and a panel saying what each one is, with its own settings
  and quality. Playlists along the bottom: wallpapers that take turns,
  with fades between them.
- **The Steam Workshop** -- browse, search and download without leaving
  the window; a new download turns up in the library by itself.
- **Displays** -- a wallpaper of its own on each monitor, or one wallpaper
  cloned onto all of them, and profiles that remember an arrangement.
- **Settings** -- language (English, Czech), quality presets, sound,
  themes and typefaces, starting at login, a guide to every part of the
  window, and a report of any wallpaper that does not play whole and why.

All three kinds of Wallpaper Engine wallpaper play: **web**, **video** and
**scene**, scenes with their music, particles, scripts and the mouse, and
those that follow the music you are playing. On Plasma the wallpaper sits
under the desktop's icons and widgets, and the desktop works as it always
did; a click on the empty desktop also reaches an interactive web
wallpaper. The wallpaper knows when it is not being looked at -- a window
over it, another program with the keyboard or playing sound, the screens
off or locked -- and you choose in Settings whether it then keeps playing,
mutes, pauses or stops.

![Two monitors, each with a wallpaper of its own](docs/screenshots/displays.jpg)

![Settings, Appearance: six themes, eight typefaces and an accent colour](docs/screenshots/settings.jpg)

## System requirements

- **Wallpaper Engine**, purchased on Steam and installed through the
  **Steam client**, which also downloads its wallpapers. Scene wallpapers
  use the shaders that come with Wallpaper Engine, so it has to be
  installed, not only owned. Steam has to be running only for the Steam
  Workshop tab; wallpapers already downloaded play without it.
- **Arch Linux** or a system built on it -- CachyOS, EndeavourOS, Manjaro
  and the like. WallFlux is a pacman package.
- **KDE Plasma 6 on Wayland.** Not X11; other desktops are not supported.
- **A 64-bit x86 processor with SSE3**, which is any from the last fifteen
  years or so.
- **A graphics card and driver with OpenGL 3.3.** Video and web wallpapers
  are light. Scene wallpapers are drawn by WallFlux itself and the heaviest
  ask a good deal of the processor; Settings › Performance has Wallpaper
  Engine's Low to Ultra presets to match the machine.
- **PipeWire** with its PulseAudio server, which is what Plasma uses by
  default -- for the wallpapers' sound and for the ones that follow your
  music.
- **An internet connection** for the Steam Workshop tab and for updates.

Everything else is installed along with WallFlux: Qt 6 (with QtWebEngine
and QtMultimedia), layer-shell-qt, KWayland, FFmpeg, the Breeze icons and
Valve's Steamworks SDK.

## Install

For **Arch Linux users** and Arch-based systems. Open a terminal and paste
this line:

    curl -fsSL https://raw.githubusercontent.com/invisigoth-cz/WallFlux/main/install.sh | bash

**Or read the script before running it**, which is wise with anything off
the internet:

    curl -fsSLO https://raw.githubusercontent.com/invisigoth-cz/WallFlux/main/install.sh
    less install.sh
    bash install.sh

The script ([install.sh](install.sh)) installs Valve's Steamworks SDK from
the AUR if it is missing -- the Steam Workshop tab needs it, and no AUR
account or helper is needed for it -- and then builds the newest release of
WallFlux on your machine and installs it as an ordinary pacman package. The
build takes a few minutes. It asks whether to go ahead, asks for your
password, and then runs to the end.

WallFlux is then in the application menu. Start it and its icon appears in
the panel; click the icon to choose a wallpaper.

## Update

Settings says when a new version is out. **Update** opens a terminal and
runs the same line there: it asks once, builds the newest release in place
of the old one and starts WallFlux again. The line is shown under it with
a Copy button, to run in a terminal yourself instead.

Prefer to do it by hand? The script does nothing more than this, from a
clone of this repository:

    paru -S steamworks-sdk        # or yay -S, once
    git clone https://github.com/invisigoth-cz/WallFlux.git
    cd WallFlux/packaging && makepkg -si

## Uninstall

**Uninstall WallFlux** in Settings › General asks whether its settings,
playlists, profiles and cache go too, and then removes the package in a
terminal, asking for your password. The desktop gets its own wallpaper
back. The wallpapers are Steam's and stay.

Or by hand -- this line removes WallFlux, whatever it needed that nothing
else does, its settings, its playlists and its cache:

    sudo pacman -Rns wallflux; rm -rf ~/.config/WallFlux ~/.cache/WallFlux ~/.config/autostart/wallflux.desktop

## How it works

A Wallpaper Engine wallpaper of the web kind is HTML, CSS and JavaScript, and
one of the video kind is an ordinary video file. A desktop already knows how
to draw both, so WallFlux hands web wallpapers to QtWebEngine, which is
Chromium, and video wallpapers to QtMultimedia.

The scene kind is Wallpaper Engine's own: a package of images, particle
systems, effects and shaders written in its own dialect. Nothing else draws
those, so WallFlux has a renderer of its own for them, in Rust and OpenGL,
under `crates/`. It reads the packages, translates the shaders and draws
into the same window as the other two kinds, linked into the program rather
than run beside it.

On Plasma, WallFlux also carries a small Plasma wallpaper plugin. It makes
the desktop see-through, so the icons and widgets stay above the wallpaper,
and passes a click on the empty desktop to a web wallpaper. WallFlux puts
it on a desktop while it plays there and takes it off again; whenever
WallFlux is not playing, Plasma has its own wallpaper back.

## Thanks

WallFlux is inspired by [linux-wallpaperengine][lwe] by Almamu, which has been
playing Wallpaper Engine wallpapers on Linux for years and is the reason this
seemed worth attempting at all. It is a separate project, under the same
licence as this one. Its code is read where Wallpaper Engine's own
behaviour is not on the disk to be read -- the way a scene moves with the
mouse follows the formula it arrived at -- and none of it is copied.

Wallpaper Engine is a product of Wallpaper Engine Team and is not affiliated
with this project.

[lwe]: https://github.com/Almamu/linux-wallpaperengine

## License

GPL-3.0-or-later, with one added permission. WallFlux is free software: use
it, change it and pass it on, as long as what you pass on stays free on the
same terms. See [LICENSE](LICENSE).

The added permission is for the Steamworks SDK, and for nothing else: it
allows WallFlux to be linked against it and distributed that way. A workshop
item for a paid application can be fetched only by an account that owns that
application, and the Steamworks SDK is the only interface Valve offers for
doing so. See [LICENSE-EXCEPTION](LICENSE-EXCEPTION).
