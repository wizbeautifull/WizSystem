# WizSystem
For work on this repository, read and apply skills/nintendo-3ds-os-design/SKILL.md.
Prefer the smallest verified implementation; ask the user before changing the product architecture, core visual direction, or modifying console system components.

## Required development workflow

- **Superpowers:** use the relevant process skills for every task: brainstorming/planning for new functionality, test-driven development for testable behavior, systematic debugging for defects, and verification-before-completion before reporting success. Work in small, independently verifiable increments.
- **Ponytail:** prefer existing code, standard C and libctru/Citro2D APIs; avoid speculative features, duplicate logic, unnecessary dependencies and abstractions. Never sacrifice safety, correctness or accessibility for brevity.
- **Impeccable + UI Anti-Slop Codex:** apply both to interface changes. Read DESIGN.md first, preserve the original Frutiger Aero/Liquid Glass identity, establish a visual contract, and inspect both screens at 400×240 and 320×240. Verify contrast, focus, touch targets, text clipping, day/night themes and consistency with the native implementation. A browser mockup is not proof of hardware behavior.

## Definition of done

1. Give each implemented component acceptance criteria and an independent check (normal use, relevant edge cases, error/cancel paths). Add a focused regression test for new testable logic and run it.
2. Run `make test` and a fresh native `make clean all` (or verify the equivalent GitHub Actions jobs) before declaring an implementation complete. Inspect results, exit codes and produced artifacts.
3. For interface work, exercise the changed screens and controls using the preview or emulator when available; verify on real Old 3DS/2DS hardware for hardware-specific behavior. Test game/homebrew handoffs, SD writes and cancellation independently; never claim hardware validation from a successful compilation alone.
4. Report exactly what passed, what failed, and what remains unverified. If a necessary environment or console is unavailable, state the gap rather than marking it done.
