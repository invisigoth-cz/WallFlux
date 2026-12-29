# SPDX-License-Identifier: GPL-3.0-or-later
# Copyright (C) 2026 invisigoth

cmake_minimum_required(VERSION 3.21)

project(WallFlux VERSION 0.50.4 LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 20)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

# WebEngineQuick pulls in Quick, Qml and Gui on its own, but naming them keeps
# the error at configure time -- with a missing module named -- rather than at
# link time.
# DBus is how the compositor is asked what is covering the wallpaper: KWin
# speaks no other language and Wayland tells a window nothing about the ones
# in front of it.
find_package(Qt6 6.5 REQUIRED COMPONENTS
    Core DBus Gui LinguistTools Multimedia Network OpenGL Qml Quick WebEngineCore WebEngineQuick Widgets)

# Only the tests need this one, and a machine that just wants to run WallFlux
# should not have to have it.
find_package(Qt6 6.5 QUIET COMPONENTS Test)

# Qt speaks no layer-shell of its own, so this is what puts the window in the
# compositor's background layer. KDE ships it; so do the wlroots distributions.
find_package(LayerShellQt REQUIRED)

# Whether KWin has switched the screens off is said over Wayland only, in
# its org_kde_kwin_dpms; KWayland is the client for it. See src/asleep.h.
find_package(KWayland REQUIRED)

qt_standard_project_setup(REQUIRES 6.5)

qt_add_executable(wallflux
    src/main.cpp
)

# Kept in qml/ on disk but placed at the module's root inside the binary.
# Without this the file would land in a subdirectory of the module, which Qt
# warns about and which needs a qmldir of its own.
set_source_files_properties(qml/Main.qml PROPERTIES QT_RESOURCE_ALIAS Main.qml)
set_source_files_properties(qml/Picker.qml PROPERTIES QT_RESOURCE_ALIAS Picker.qml)
set_source_files_properties(qml/WallpaperCard.qml PROPERTIES QT_RESOURCE_ALIAS WallpaperCard.qml)
set_source_files_properties(qml/FilterPanel.qml PROPERTIES QT_RESOURCE_ALIAS FilterPanel.qml)
set_source_files_properties(qml/PreviewTile.qml PROPERTIES QT_RESOURCE_ALIAS PreviewTile.qml)
set_source_files_properties(qml/WorkshopView.qml PROPERTIES QT_RESOURCE_ALIAS WorkshopView.qml)
set_source_files_properties(qml/WorkshopFilters.qml PROPERTIES QT_RESOURCE_ALIAS WorkshopFilters.qml)
set_source_files_properties(qml/Chip.qml PROPERTIES QT_RESOURCE_ALIAS Chip.qml)
set_source_files_properties(qml/ChipSection.qml PROPERTIES QT_RESOURCE_ALIAS ChipSection.qml)
set_source_files_properties(qml/Scroller.qml PROPERTIES QT_RESOURCE_ALIAS Scroller.qml)
set_source_files_properties(qml/RoundedButton.qml PROPERTIES QT_RESOURCE_ALIAS RoundedButton.qml)
set_source_files_properties(qml/RoundedTool.qml PROPERTIES QT_RESOURCE_ALIAS RoundedTool.qml)
set_source_files_properties(qml/RoundedCombo.qml PROPERTIES QT_RESOURCE_ALIAS RoundedCombo.qml)
set_source_files_properties(qml/SearchField.qml PROPERTIES QT_RESOURCE_ALIAS SearchField.qml)
set_source_files_properties(qml/RoundSlider.qml PROPERTIES QT_RESOURCE_ALIAS RoundSlider.qml)
set_source_files_properties(qml/Look.qml PROPERTIES QT_RESOURCE_ALIAS Look.qml QT_QML_SINGLETON_TYPE TRUE)
set_source_files_properties(qml/Details.qml PROPERTIES QT_RESOURCE_ALIAS Details.qml)
set_source_files_properties(qml/PlaylistBar.qml PROPERTIES QT_RESOURCE_ALIAS PlaylistBar.qml)
set_source_files_properties(qml/WallpaperSurface.qml PROPERTIES QT_RESOURCE_ALIAS WallpaperSurface.qml)
set_source_files_properties(qml/SceneSound.qml PROPERTIES QT_RESOURCE_ALIAS SceneSound.qml)
set_source_files_properties(qml/DisplaysView.qml PROPERTIES QT_RESOURCE_ALIAS DisplaysView.qml)
set_source_files_properties(qml/SettingsView.qml PROPERTIES QT_RESOURCE_ALIAS SettingsView.qml)
set_source_files_properties(qml/Toggle.qml PROPERTIES QT_RESOURCE_ALIAS Toggle.qml)
set_source_files_properties(qml/Choice.qml PROPERTIES QT_RESOURCE_ALIAS Choice.qml)
set_source_files_properties(qml/Heart.qml PROPERTIES QT_RESOURCE_ALIAS Heart.qml)
set_source_files_properties(qml/PropertiesView.qml PROPERTIES QT_RESOURCE_ALIAS PropertiesView.qml)
set_source_files_properties(qml/steamprofile.js PROPERTIES QT_RESOURCE_ALIAS steamprofile.js)
set_source_files_properties(qml/emblem.js PROPERTIES QT_RESOURCE_ALIAS emblem.js)
set_source_files_properties(qml/selection.js PROPERTIES QT_RESOURCE_ALIAS selection.js)
set_source_files_properties(qml/contrast.js PROPERTIES QT_RESOURCE_ALIAS contrast.js)
set_source_files_properties(qml/Display.qml PROPERTIES QT_RESOURCE_ALIAS Display.qml)
set_source_files_properties(qml/DisplayMap.qml PROPERTIES QT_RESOURCE_ALIAS DisplayMap.qml)

# The QML lives in the binary rather than beside it, so the program runs from
# wherever it is put without losing its interface.
# The backend belongs to the QML module rather than merely being compiled
# alongside it: that is what makes qmltyperegistrar see QML_NAMED_ELEMENT and
# QML_VALUE_TYPE and write the types into qmldir, where qmllint and the QML
# compiler can find them.
qt_add_qml_module(wallflux
    URI WallFlux
    VERSION 1.0
    QML_FILES
        qml/Main.qml
        qml/Picker.qml
        qml/WallpaperCard.qml
        qml/FilterPanel.qml
        qml/PreviewTile.qml
        qml/WorkshopView.qml
        qml/WorkshopFilters.qml
        qml/Chip.qml
        qml/ChipSection.qml
        qml/Scroller.qml
        qml/RoundedButton.qml
        qml/RoundedTool.qml
        qml/RoundedCombo.qml
        qml/SearchField.qml
        qml/RoundSlider.qml
        qml/Look.qml
        qml/Details.qml
        qml/PlaylistBar.qml
        qml/WallpaperSurface.qml
        qml/Display.qml
        qml/DisplayMap.qml
        qml/SceneSound.qml
        qml/DisplaysView.qml
        qml/SettingsView.qml
        qml/Toggle.qml
        qml/Choice.qml
        qml/Heart.qml
        qml/PropertiesView.qml
        qml/steamprofile.js
        qml/selection.js
        qml/contrast.js
        qml/emblem.js
    SOURCES
        src/autostart.h
        src/autostart.cpp
        src/usage.h
        src/usage.cpp
        src/power.h
        src/power.cpp
        src/updater.h
        src/updater.cpp
        src/otheraudio.h
        src/otheraudio.cpp
        src/playlists.h
        src/playlists.cpp
        src/playlistrun.h
        src/playlistrun.cpp
        src/showing.h
        src/showing.cpp
        src/profiles.h
        src/profiles.cpp
        src/language.h
        src/language.cpp
        src/screencover.h
        src/screencover.cpp
        src/kwinscript.h
        src/kwinscript.cpp
        src/mirror.h
        src/mirror.cpp
        src/pointer.h
        src/pointer.cpp
        src/plasmadesktop.h
        src/plasmadesktop.cpp
        src/clicks.h
        src/clicks.cpp
        src/desktop.h
        src/desktop.cpp
        src/sceneview.h
        src/sceneview.cpp
        src/steamworks.h
        src/steamworks.cpp
        src/tags.h
        src/tags.cpp
        src/wallpapercore.h
        src/wallpapercore.cpp
        src/compatibility.h
        src/compatibility.cpp
        src/webguard.h
        src/tray.h
        src/tray.cpp
        src/asleep.h
        src/asleep.cpp
)

# The Czech catalogue, compiled into the binary under /i18n -- which is where
# Language looks for it. `cmake --build build --target update_translations`
# refreshes the .ts file after strings change.
qt_add_translations(wallflux TS_FILES i18n/wallflux_cs.ts)

# The typefaces Settings > Appearance offers besides the desktop's own, and
# WallFlux's icon, compiled into the binary. All seven typefaces are under
# the SIL Open Font License, which the package installs beside them.
qt_add_resources(wallflux "assets"
    PREFIX "/"
    FILES
        fonts/Inter.ttf
        fonts/Geist.ttf
        fonts/Manrope.ttf
        fonts/PlusJakartaSans.ttf
        fonts/Figtree.ttf
        fonts/Onest.ttf
        fonts/DMSans.ttf
        icons/wallflux.svg
)

# The icons WallFlux names, for a theme that does not have them -- Breeze's,
# under the LGPL, which the package installs beside them. Looked up by name
# in `:/icons/fallback` once the theme has nothing (src/main.cpp).
file(GLOB fallback_icons CONFIGURE_DEPENDS RELATIVE "${CMAKE_CURRENT_SOURCE_DIR}" icons/fallback/*.svg)
qt_add_resources(wallflux "fallback_icons"
    PREFIX "/"
    FILES ${fallback_icons}
)

target_include_directories(wallflux PRIVATE src)

# Scene wallpapers are drawn by the renderer under crates/, which cargo builds
# into a static library inside this build tree: one file linked into the
# binary, nothing installed beside it. Always in release -- a debug renderer
# draws a heavy scene at a few frames a second, which is no way to judge one.
# WALLFLUX_CARGO_FLAGS is where a package build says --frozen, and a machine
# without the network says --offline.
find_program(CARGO cargo REQUIRED)
set(WALLFLUX_CARGO_FLAGS "--locked" CACHE STRING "Extra flags for cargo build")
separate_arguments(wallflux_cargo_flags UNIX_COMMAND "${WALLFLUX_CARGO_FLAGS}")
# The .js is the scripting host, which the renderer takes in with include_str!.
file(GLOB_RECURSE wallflux_rust_sources CONFIGURE_DEPENDS
    ${CMAKE_SOURCE_DIR}/crates/*.rs ${CMAKE_SOURCE_DIR}/crates/*.js
    ${CMAKE_SOURCE_DIR}/crates/*/Cargo.toml)
set(wallflux_scene_lib ${CMAKE_BINARY_DIR}/cargo/release/libwallflux.a)
add_custom_command(
    OUTPUT ${wallflux_scene_lib}
    COMMAND ${CARGO} build --release --lib -p wallflux
            --target-dir ${CMAKE_BINARY_DIR}/cargo ${wallflux_cargo_flags}
    WORKING_DIRECTORY ${CMAKE_SOURCE_DIR}
    DEPENDS ${wallflux_rust_sources} ${CMAKE_SOURCE_DIR}/Cargo.toml ${CMAKE_SOURCE_DIR}/Cargo.lock
    COMMENT "Building the scene renderer with cargo"
    USES_TERMINAL
)
add_custom_target(wallflux_scene_build DEPENDS ${wallflux_scene_lib})
add_library(wallflux_scene STATIC IMPORTED)
# What the renderer wants from the system -- PulseAudio, to hear what the
# speakers are playing, and what Rust's standard library needs -- goes with
# it to whatever links it. `cargo rustc -- --print native-static-libs` is
# where this list is from.
set_target_properties(wallflux_scene PROPERTIES
    IMPORTED_LOCATION ${wallflux_scene_lib}
    INTERFACE_LINK_LIBRARIES "pulse-simple;pulse;gcc_s;util;rt;pthread;m;dl")
add_dependencies(wallflux_scene wallflux_scene_build)
target_include_directories(wallflux PRIVATE crates/wallflux/include)

# The number the footer's About icon shows, taken off project() above rather
# than written out a third time: it already has to agree with the PKGBUILD's
# pkgver, and two places is one too many as it is.
target_compile_definitions(wallflux PRIVATE WALLFLUX_VERSION="${PROJECT_VERSION}")

target_link_libraries(wallflux PRIVATE
    LayerShellQt::Interface
    Plasma::KWaylandClient
    Qt6::Core
    Qt6::DBus
    Qt6::Gui
    Qt6::Multimedia
    # The previews the workshop shows come off Steam's own servers, and
    # keeping them is what makes a page already looked at cost nothing.
    Qt6::Network
    # The framebuffer a scene wallpaper is drawn into.
    Qt6::OpenGL
    Qt6::Qml
    Qt6::Quick
    Qt6::WebEngineCore
    Qt6::WebEngineQuick
    # The tray icon and its menu (Tray).
    Qt6::Widgets
    # The scene renderer.
    wallflux_scene
)

if(Qt6Test_FOUND)
    enable_testing()
    # Compiles the one file it is about rather than linking the application,
    # so the test needs neither main() nor the web engine.
    qt_add_executable(tst_wallpapercore
        tests/tst_wallpapercore.cpp
        src/showing.cpp
        src/wallpapercore.cpp
    )
    target_include_directories(tst_wallpapercore PRIVATE src)
    target_include_directories(tst_wallpapercore PRIVATE crates/wallflux/include)
    target_link_libraries(tst_wallpapercore PRIVATE Qt6::Qml Qt6::Test wallflux_scene)
    add_test(NAME wallpapercore COMMAND tst_wallpapercore)

    qt_add_executable(tst_autostart
        tests/tst_autostart.cpp
        src/autostart.cpp
    )
    target_include_directories(tst_autostart PRIVATE src)
    target_link_libraries(tst_autostart PRIVATE Qt6::Qml Qt6::Test)
    add_test(NAME autostart COMMAND tst_autostart)

    qt_add_executable(tst_updater
        tests/tst_updater.cpp
        src/updater.cpp
    )
    target_include_directories(tst_updater PRIVATE src)
    target_link_libraries(tst_updater PRIVATE Qt6::Network Qt6::Qml Qt6::Test)
    add_test(NAME updater COMMAND tst_updater)

    qt_add_executable(tst_power
        tests/tst_power.cpp
        src/power.cpp
    )
    target_include_directories(tst_power PRIVATE src)
    target_link_libraries(tst_power PRIVATE Qt6::DBus Qt6::Qml Qt6::Test)
    add_test(NAME power COMMAND tst_power)

    qt_add_executable(tst_usage
        tests/tst_usage.cpp
        src/usage.cpp
    )
    target_include_directories(tst_usage PRIVATE src)
    target_link_libraries(tst_usage PRIVATE Qt6::Qml Qt6::Test)
    add_test(NAME usage COMMAND tst_usage)

    qt_add_executable(tst_tray
        tests/tst_tray.cpp
        src/tray.cpp
    )
    target_include_directories(tst_tray PRIVATE src)
    target_link_libraries(tst_tray PRIVATE Qt6::Qml Qt6::Widgets Qt6::Test)
    add_test(NAME tray COMMAND tst_tray)

    # The library's choosing of several wallpapers, plain JavaScript.
    find_program(QMLTESTRUNNER qmltestrunner HINTS "${QT6_INSTALL_PREFIX}/${QT6_INSTALL_BINS}" /usr/lib/qt6/bin)
    add_test(NAME selection COMMAND ${QMLTESTRUNNER} -input ${CMAKE_SOURCE_DIR}/tests/tst_selection.qml)
    set_tests_properties(selection PROPERTIES ENVIRONMENT "QT_QPA_PLATFORM=offscreen")
    add_test(NAME searchfield COMMAND ${QMLTESTRUNNER} -input ${CMAKE_SOURCE_DIR}/tests/tst_searchfield.qml)
    set_tests_properties(searchfield PROPERTIES ENVIRONMENT "QT_QPA_PLATFORM=offscreen")
    # Text must read on what it is drawn on: WCAG's 4.5 to 1.
    add_test(NAME contrast COMMAND ${QMLTESTRUNNER} -input ${CMAKE_SOURCE_DIR}/tests/tst_contrast.qml)
    set_tests_properties(contrast PROPERTIES ENVIRONMENT "QT_QPA_PLATFORM=offscreen")
    # No panel is needed to check what the menu holds, and none is touched.
    set_tests_properties(tray PROPERTIES ENVIRONMENT "QT_QPA_PLATFORM=offscreen")

    qt_add_executable(tst_playlists
        tests/tst_playlists.cpp
        src/playlists.cpp
        src/playlistrun.cpp
    )
    target_include_directories(tst_playlists PRIVATE src)
    target_link_libraries(tst_playlists PRIVATE Qt6::Qml Qt6::Test)
    add_test(NAME playlists COMMAND tst_playlists)

    qt_add_executable(tst_profiles
        tests/tst_profiles.cpp
        src/profiles.cpp
    )
    target_include_directories(tst_profiles PRIVATE src)
    target_link_libraries(tst_profiles PRIVATE Qt6::Qml Qt6::Test)
    add_test(NAME profiles COMMAND tst_profiles)

    qt_add_executable(tst_tags
        tests/tst_tags.cpp
        src/tags.cpp
        src/wallpapercore.cpp
    )
    target_include_directories(tst_tags PRIVATE src)
    target_include_directories(tst_tags PRIVATE crates/wallflux/include)
    target_link_libraries(tst_tags PRIVATE Qt6::Qml Qt6::Test wallflux_scene)
    add_test(NAME tags COMMAND tst_tags)

    qt_add_executable(tst_otheraudio
        tests/tst_otheraudio.cpp
        src/otheraudio.cpp
    )
    target_include_directories(tst_otheraudio PRIVATE src)
    target_link_libraries(tst_otheraudio PRIVATE Qt6::Qml Qt6::Test)
    add_test(NAME otheraudio COMMAND tst_otheraudio)

    qt_add_executable(tst_sceneview
        tests/tst_sceneview.cpp
        src/sceneview.cpp
        src/wallpapercore.cpp
    )
    target_include_directories(tst_sceneview PRIVATE src crates/wallflux/include)
    target_link_libraries(tst_sceneview PRIVATE
        Qt6::OpenGL Qt6::Qml Qt6::Quick Qt6::Test wallflux_scene)
    add_test(NAME sceneview COMMAND tst_sceneview)

    qt_add_executable(tst_mirror
        tests/tst_mirror.cpp
        src/mirror.cpp
    )
    target_include_directories(tst_mirror PRIVATE src)
    target_link_libraries(tst_mirror PRIVATE Qt6::OpenGL Qt6::Qml Qt6::Quick Qt6::Test)
    add_test(NAME mirror COMMAND tst_mirror)

    qt_add_executable(tst_screencover
        tests/tst_screencover.cpp
        src/screencover.cpp
        src/kwinscript.cpp
    )
    target_include_directories(tst_screencover PRIVATE src)
    target_link_libraries(tst_screencover PRIVATE Qt6::DBus Qt6::Qml Qt6::Test)
    add_test(NAME screencover COMMAND tst_screencover)
    # Pointed at a bus that is not there, so building ScreenCover in a test
    # cannot load a script into the compositor of whoever runs the tests.
    set_tests_properties(screencover PROPERTIES
        ENVIRONMENT "DBUS_SESSION_BUS_ADDRESS=unix:path=/nonexistent/wallflux-no-bus")

    qt_add_executable(tst_pointer
        tests/tst_pointer.cpp
        src/pointer.cpp
        src/kwinscript.cpp
    )
    target_include_directories(tst_pointer PRIVATE src)
    target_link_libraries(tst_pointer PRIVATE Qt6::DBus Qt6::Qml Qt6::Test)
    add_test(NAME pointer COMMAND tst_pointer)
    set_tests_properties(pointer PROPERTIES
        ENVIRONMENT "DBUS_SESSION_BUS_ADDRESS=unix:path=/nonexistent/wallflux-no-bus")

    qt_add_executable(tst_plasmadesktop
        tests/tst_plasmadesktop.cpp
        src/plasmadesktop.cpp
        src/kwinscript.cpp
    )
    target_include_directories(tst_plasmadesktop PRIVATE src)
    target_link_libraries(tst_plasmadesktop PRIVATE Qt6::DBus Qt6::Gui Qt6::Qml Qt6::Test)
    add_test(NAME plasmadesktop COMMAND tst_plasmadesktop)
    # No bus, so a test cannot switch the wallpaper of whoever runs it.
    set_tests_properties(plasmadesktop PROPERTIES
        ENVIRONMENT "DBUS_SESSION_BUS_ADDRESS=unix:path=/nonexistent/wallflux-no-bus")

    # With a bus of its own, where the test stands in for plasmashell.
    qt_add_executable(tst_plasmahandback
        tests/tst_plasmahandback.cpp
        src/plasmadesktop.cpp
        src/kwinscript.cpp
    )
    target_include_directories(tst_plasmahandback PRIVATE src)
    target_link_libraries(tst_plasmahandback PRIVATE Qt6::DBus Qt6::Gui Qt6::Qml Qt6::Test)
    add_test(NAME plasmahandback COMMAND dbus-run-session -- $<TARGET_FILE:tst_plasmahandback>)
    set_tests_properties(plasmahandback PROPERTIES ENVIRONMENT "QT_QPA_PLATFORM=offscreen")

    qt_add_executable(tst_clicks
        tests/tst_clicks.cpp
        src/clicks.cpp
    )
    target_include_directories(tst_clicks PRIVATE src)
    target_link_libraries(tst_clicks PRIVATE Qt6::Quick Qt6::Qml Qt6::Test)
    add_test(NAME clicks COMMAND tst_clicks)
    set_tests_properties(clicks PROPERTIES ENVIRONMENT "QT_QPA_PLATFORM=offscreen")

    # A session that asks for MangoHud everywhere must not bring WallFlux
    # down (see main.cpp). The file need not exist: the player opens a Vulkan
    # device before it looks. Without MangoHud installed this passes unproven.
    add_test(NAME mangohud COMMAND sh -c
        "echo '{\"id\":\"t\",\"kind\":\"video\",\"source\":\"file:///nonexistent.mp4\"}' | \"$1\" --grade"
        sh $<TARGET_FILE:wallflux>)
    set_tests_properties(mangohud PROPERTIES
        TIMEOUT 30
        ENVIRONMENT "QT_QPA_PLATFORM=offscreen;MANGOHUD=1")
endif()

include(GNUInstallDirs)

install(TARGETS wallflux
    RUNTIME DESTINATION ${CMAKE_INSTALL_BINDIR}
)

# What the application menu and the desktop file show; the tray draws its own
# in the window's colours.
install(FILES icons/wallflux.svg
    DESTINATION ${CMAKE_INSTALL_DATADIR}/icons/hicolor/scalable/apps
)

# Without this on the system, the desktop portal refuses to register the
# application and says so on every start.
install(FILES wallflux.desktop
    DESTINATION ${CMAKE_INSTALL_DATADIR}/applications
)

# The same file again, where the session looks for what to start at login: a
# wallpaper that waits to be started by hand is not doing its job. One file
# rather than two because nothing about the way it is launched differs.
#
# GNUInstallDirs keeps sysconfdir under the prefix, so a /usr install would
# file this under /usr/etc, which no session reads and which gives no sign
# that anything is wrong -- the wallpaper simply never starts. Anyone who
# wants it elsewhere can still say so with -DCMAKE_INSTALL_SYSCONFDIR.
if(CMAKE_INSTALL_PREFIX STREQUAL "/usr" AND NOT IS_ABSOLUTE "${CMAKE_INSTALL_SYSCONFDIR}")
    set(CMAKE_INSTALL_SYSCONFDIR "/etc")
endif()

install(FILES wallflux.desktop
    DESTINATION ${CMAKE_INSTALL_SYSCONFDIR}/xdg/autostart
)

# The Plasma wallpaper WallFlux puts on a desktop while it plays there, so
# the desktop's icons stay above the wallpaper. QML only, read by plasmashell.
install(DIRECTORY plasma/cz.invisigoth.wallflux
    DESTINATION ${CMAKE_INSTALL_DATADIR}/plasma/wallpapers
)

# Qt is linked shared here, so qmlimportscanner finds nothing a target
# needs -- and it scans the whole source folder, plasma/ included, whose
# imports of Plasma's own modules came out as some three hundred warnings
# that no plugin would be linked. Off for every program built here.
get_property(built DIRECTORY PROPERTY BUILDSYSTEM_TARGETS)
foreach(target IN LISTS built)
    get_target_property(kind ${target} TYPE)
    if(kind STREQUAL "EXECUTABLE")
        set_target_properties(${target} PROPERTIES QT_QML_MODULE_NO_IMPORT_SCAN TRUE)
    endif()
endforeach()
