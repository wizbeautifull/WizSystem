# WizSystem

Original interface for Old Nintendo 3DS. Start as a reversible native .3dsx homebrew app on Luma3DS; grow toward deeper system integration through separately approved milestones.

## Concept (v0.6 Aero Glass shell)
- Top screen: 400 × 240; large clock, date, landscape, selected module artwork and information ribbon.
- Bottom screen: 320 × 240; 3 × 2 touch and D-pad menu.
- Aero Glass (default) and purple Aero Night. Original sculpted glossy icons, a floating translucent dock, sampled optical rim highlights, landscape wallpaper and eased focus/theme transitions. The 400 × 240 RGB565 wallpaper is embedded in the executable.
- A opens a module; B goes back; START leaves the app. A or tap switches theme in Settings. Y explicitly confirms launching, X refreshes lists/widgets or resets the stopwatch.

### Implemented in native code (hardware validation pending)
- Games: read installed 3DS application and DSiWare title IDs and product codes through AM, try CTR cartridge enumeration, select a title and confirm Y to hand off to libctru's application chainloader. The actual launch must be confirmed on-device. TWiLight Menu++ is recognized if installed. SELECT switches between installed titles and a DS-file browser. DS cartridges are detected and offered through TWiLight when installed. Installed DS forwarders appear as normal titles; raw .nds files and DS cartridges still require selecting the game in TWiLight.
- Homebrew: browse SD:/3ds, filter .3dsx files, validate the executable magic and hand off to the existing Luma Rosalina loader after explicit confirmation. No homebrew or game files are bundled.
- Files: SD directory navigation and file sizes. A opens a folder or file details, B goes back/up, X refreshes lists, L/R pages. SELECT opens or creates SD:/WizSystem; Y creates a named subfolder there. In file details X copies to the workspace without overwrites, L renames a workspace file, and R asks for confirmation before deleting a workspace file (Y confirms, B cancels). No writes elsewhere; no recursive delete or folder copy. For .nds, Y opens an installed TWiLight Menu++ and you choose the file there.
- Settings: theme selection persisted to SD:/3ds/WizSystem/appearance.cfg. No console system settings or NAND writes.
- System apps: stopwatch and countdown timer (SELECT switches; left/right adjusts timer minutes, A starts/pauses, X resets). Widgets: local time, actual battery level and charging status, and SD free space (X refresh).
- Glass: both screens, selection and light content surfaces use lightweight static wallpaper sampling and alpha compositing. No full-frame blur, no dynamic framebuffer refraction. Target 60 FPS still requires hardware measurements.

Launch references: [libctru APT chainloader](https://github.com/devkitPro/libctru/blob/master/libctru/source/services/apt.c), [devkitPro hbmenu Rosalina loader protocol](https://github.com/devkitPro/3ds-hbmenu/blob/master/source/loaders/rosalina.c), and [TWiLight Menu++ installation](https://wiki.ds-homebrew.com/twilightmenu/installing-3ds.html). This project implements a small independent client of these interfaces, not an emulator or replacement loader.

Wallpaper: assets/aero-wallpaper.png, original generated artwork (built-in image generation; prompt: luminous emerald hills, turquoise lake, blue sky and subtle water droplets in a nostalgic Frutiger Aero aesthetic, calm sky, no UI, text or logos).

Icons: assets/aero-icons/0.png through 5.png, original artwork generated with the built-in image generator from a six-icon Frutiger Aero sprite-sheet prompt (controller, terminal, folder, cog, four app squares, clock; transparent background), sliced and resized to 128 × 128 for the native texture atlas.

Design contract: DESIGN.md. Open design/preview.html in a browser to inspect the interactive two-screen visual preview. Arrow keys move focus, A/Enter opens, B/Escape returns; mouse clicks act as touch. The browser uses its own font and CSS blur; it is not an emulator or a hardware screenshot.

## Build on macOS
Install Apple Command Line Tools if absent, then follow https://devkitpro.org/wiki/Getting_Started for the current macOS installer. Install the 3DS toolchain group with the devkitPro package manager:
```sh
sudo dkp-pacman -S 3ds-dev
make
make test
```
Copy the resulting `build/WizSystem.3dsx` to the SD card's `3ds/WizSystem/` folder and launch via the existing Homebrew Launcher only after a successful build. Do not replace system files.

## Milestones
1. Build, run and validate both screens and input on Old 3DS.
2. Discover and launch installed 3DS games and supported official applications; verify cartridge handling and permissions.
3. Integrate a compatible DS/DSi launcher, verifying DSiWare and user-owned DS/DSi content separately. Use the existing system/loader, not a bespoke emulator.
4. Homebrew discovery and launch; protected file manager; persistent settings; system apps and more widgets.
5. Discuss deeper system integration only after reliable tests, backup and recovery. No NAND/boot modifications in the prototype.

Project skill: `skills/nintendo-3ds-os-design/SKILL.md`. Public repository: https://github.com/wizbeautifull/WizSystem .
