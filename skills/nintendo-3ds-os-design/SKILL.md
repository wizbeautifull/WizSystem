---
name: nintendo-3ds-os-design
description: Design and develop WizSystem or an original Nintendo 3DS homebrew shell. Use for dual-screen UX, native C/C++ and Citro2D rendering, input, 3DS and DS/DSi launch integration, resource budgets, and hardware testing on Old 3DS.
---

# Nintendo 3DS OS design — WizSystem

Read the project's README and latest code first; treat them as the source of truth. WizSystem starts as a reversible homebrew application, then expands only after milestones are proven. Never call a homebrew prototype an independent operating system.

## Project direction

- Target Old Nintendo 3DS exclusively for now, with Luma3DS available on the owner's console. No New 3DS-only assumptions.
- Original Frutiger Aero identity: default to natural blue/green wallpaper, glossy color-coded icons, and restrained Liquid Glass optical rims; keep a purple/black Aero Night option. Use a single shared glass dock rather than repetitive card containers. Do not copy Nintendo's HOME Menu or proprietary assets.
- Prioritize legibility at actual logical screen sizes (top 400 × 240, touch 320 × 240), not desktop mockup resolution. Keep key information on top, interactive controls on bottom unless the user chooses otherwise.
- Support both D-pad/ABXY and touch. Provide visible focus, consistent Back, no touch-only essential control, and test hit targets on the real screen.
- Product modules: 3DS and DS/DSi game launching, homebrew launching, file manager, settings, original system apps, widgets. Preserve access to existing official system applications.

## Implementation

- Use Ponytail's simplest-working-solution approach: reuse libctru, Citro2D/Citro3D, standard C/C++ and existing native APIs before adding abstractions or dependencies.
- For glass, prefer gradients, translucent layers, and pre-rendered highlights to expensive real-time blur. Avoid per-frame heap allocations; cache text and art when profiling shows a need. Test for frame pacing, memory use, and readability on Old hardware, not just an emulator.
- Verify API names and link flags against the installed devkitPro headers and official examples, then build a .3dsx. If the toolchain is missing, clearly label the source and build as unverified. Run small focused tests for navigation and other pure logic.
- Distinguish installed 3DS titles, cartridge titles, DS/DSiWare titles, and user-owned .nds content. Investigate native application jumps and compatible existing DS launchers (TWiLight Menu++/nds-bootstrap) rather than writing an emulator. Test each path independently; never bundle commercial ROMs, keys or proprietary SDKs.
- Until a target is genuinely supported, display truthful unsupported/unimplemented states rather than a simulated success. For file management, begin read-only, protect system directories, and confirm destructive actions.
- Do not write to NAND, patch boot components or replace HOME Menu in an early milestone. Later integration needs a tested backup/recovery path, explicit user approval, hardware-specific documentation and a separate test plan. Keep an exit path to the original system.
- Keep the owner informed at architectural and visual checkpoints; proceed independently with implementation and tests within approved scope. Keep changes in the project Git repository. Never claim a build, hardware run or push succeeded without evidence.

## Authoritative starting points

- https://devkitpro.org/wiki/Getting_Started
- https://github.com/devkitPro/3ds-examples
- https://github.com/devkitPro/libctru
- https://github.com/devkitPro/citro2d
- https://www.3dbrew.org/wiki/Hardware
- https://github.com/DS-Homebrew/nds-bootstrap
- https://wiki.ds-homebrew.com/
