---
version: alpha
name: WizSystem Aero Glass
colors:
  primary: "#1761A1"
  ink: "#0D314C"
  secondary: "#254C64"
  glass-light: "#E5F6FC"
  night-base: "#130D27"
  night-text: "#FAF6FF"
typography:
  clock:
    fontFamily: "Nintendo system font"
    fontSize: 36px
    fontWeight: 400
    lineHeight: 1.12
  heading:
    fontFamily: "Nintendo system font"
    fontSize: 21px
    fontWeight: 400
    lineHeight: 1.2
  label:
    fontFamily: "Nintendo system font"
    fontSize: 12px
    fontWeight: 400
    lineHeight: 1.25
rounded:
  dock: 16px
  selection: 12px
spacing:
  xs: 4px
  sm: 8px
  md: 12px
components:
  dock:
    backgroundColor: "{colors.glass-light}"
    textColor: "{colors.ink}"
    rounded: "{rounded.dock}"
---

## Overview
Native handheld launcher, exclusively Old 3DS. Frutiger Aero landscape and polished object icons are the content; optical glass is navigation chrome. Original identity, not a reconstruction of another OS.

## Visual contract
- Top 400×240: uncluttered horizon, large local clock, focused application artwork, opaque-enough information ribbon. Bottom 320×240: one dock with six full-cell targets.
- User job: select/open one of the six modules, inspect its name on the top display, return via B. File operations stay inside the existing module surface: a file detail action row, native keyboard for names, and a distinct confirmation for deletion. Other SD paths are read-only.
- Reference family: 2007–2012 optimistic nature imagery; borrow Liquid Glass rim highlights, controlled transparency, and layering, not Apple layouts or branding.
- Required states: selected/focused, open, back, theme toggle, and clearly unavailable modules. No fabricated system stats.
- Avoid uniform card grids, redundant headings, tiny light-grey copy, gratuitous capsules, or glass covering the whole display.
- Verification: actual screen sizes and touch bounds, D-pad/A/B, real native build, visual preview on Mac. Real console validation remains required.

## Colors
Blue accent for focus; dark navy text on light material. Purple Night uses a separate dark surface and light text. Rich color belongs to the landscape and individual icon objects; not to labels.

## Typography
Use native font in the 3DS build, tabular-looking clock, sentence case labels. Avoid uppercase tracking. Minimum target label about 12 logical pixels.

## Layout
Fixed 400×240 top and 320×240 bottom. 3×2 dock using the established 96×76 touch regions. No essential touch-only controls.

## Elevation & Depth
Glass is a single functional layer: broad translucent fill, fine light edge, short offset shadow. Native shader-free texture sampling approximates lens displacement on both screens; no real-time full-frame blur.

## Shapes
16px dock, 12px selection, inner radius decreases with border inset. Do not frame every icon.

## Components
Home: selected artwork and label, clock, launcher dock. Modules: readable tinted glass content surfaces; real data from the console, explicit errors and missing-source states. No fictional content in browser preview. Compositing and focus should remain legible on old hardware.

## Do's and Don'ts
- Preserve landscape and recognizable original icons.
- Maintain keyboard and touch parity; test all six items.
- Use no cosmetic badges, simulated games, fake battery information, or decorative card grids.
- Target 60 FPS; only claim measured hardware results.
