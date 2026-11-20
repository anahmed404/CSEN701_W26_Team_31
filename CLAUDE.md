# CLAUDE.md

This file provides guidance to Claude Code (claude.ai/code) when working with code in this repository.

## What this is

Team 31's CSEN701 (Embedded Systems Architecture, GUC) course project: **Project 6, "The Remote Ballistic Calibrator"**, in C on a **Raspberry Pi Pico W** (Pico SDK 2.3.1, C11, board `pico_w`). The full spec is in `Project Theme 4-General.md` (Project 6 starts at the `# Project 6` heading, around line 399). `MS02_CONTEXT.md` holds the current milestone brief: driver APIs, planned pins, the LCD protocol details and the course coding style. Read it before working on MS2.

The user is responsible **only for the 16×2 LCD over I2C (PCF8574 I2C serial interface adapter)** driver. `MS02_CONTEXT.md` also lists Subsystem 2 (DC motor + ultrasonic), but the user has said that's not theirs. Don't start motor or ultrasonic work unless they ask. The motor and positioning notes below are only team context.

## How the user wants to work

- **Never create, edit or delete project files without asking first**, unless the user explicitly says to make that change. `CLAUDE.md` is the only exception. Propose the change and explain it, then wait for a yes.

- This is their first time writing hardware drivers. Go **one step at a time** and explain what each piece of code does and why. Don't drop several finished files at once.
- **They don't have the hardware yet.** The goal right now is code that compiles cleanly. Every hardware-dependent value (pins, I2C address, motor direction, speeds, distances, tunnel table) must be a `#define` in the relevant `.h` so it's a one-line change later.
- After each step, the code must still compile.
- Remind the user to log useful prompts in `MS_02/MS_02_Prompts.txt` (a required deliverable: prompts only, not full chat histories).

## Repository layout and milestones

Each milestone has a self-contained submission folder `MS_0N/MS_0N_Team_31_Code/` with its own `CMakeLists.txt`, `pico_sdk_import.cmake` and sources. The folder names are graded, so keep them exactly as they are.

- `MS_01/`: done (button/LED demo in `Project.c` plus a video).
- `MS_02/MS_02_Team_31_Code/`: in progress, due **Mon 23 Nov 2026, 23:59**. Target `MS_02` is built from `main.c dc_motor.c ultrasonic.c lcd_i2c.c`, links `pico_stdlib hardware_pwm hardware_i2c pico_cyw43_arch_none`, and has USB stdio enabled. MS2 also needs a MATLAB Stateflow model (Subsystem 2 as a hierarchical state that broadcasts a "target ready" event) and a demo video.
- **What the IDE builds:** `cmake.sourceDirectory` in `.vscode/settings.json` decides which milestone the Compile button builds. It currently points at `MS_02/MS_02_Team_31_Code`. After changing it, delete `build/`, because a stale CMake cache refuses a different source directory. The root `CMakeLists.txt` is a leftover MS_01 wrapper that the IDE doesn't use.
- The root `main.c` is an empty, untracked file. It isn't part of any build.

## Build / flash

There are no tests or linters. "Verify" means it compiles with the Pico toolchain.

- Build with the **Raspberry Pi Pico VS Code extension** (Compile button / "Compile Project" task = `~/.pico-sdk/ninja/v1.13.2/ninja -C build`). The Microsoft CMake Tools extension conflicts with it ("cmake not found in PATH").
- Command-line equivalent (toolchain under `~/.pico-sdk/`, versions in `.vscode/settings.json`):
  ```
  cmake -G Ninja -S MS_02/MS_02_Team_31_Code -B build -DPICO_BOARD=pico_w
  ninja -C build
  ```
  This needs `PICO_SDK_PATH` and the ARM toolchain on `PATH`, as set in `terminal.integrated.env.*` in `.vscode/settings.json`. The `~/.pico-sdk` toolchain may not be installed where Claude runs. If it isn't, say so rather than claiming the code compiles.
- Flash: "Run Project" task (`picotool load <elf> -fx`) or drag the `.uf2` onto the board in BOOTSEL mode.
- Don't edit the `== DO NOT EDIT ==` block in the CMakeLists files. The Pico extension needs it.

## Code architecture (course style, Tutorial 4)

- Layers: **`main.c` (application) → driver `.h/.c` pairs (HAL) → Pico SDK `hardware_*` / `gpio_*` / `pwm_*` / `i2c_*` calls (MCAL)**. `main.c` never touches pins or the SDK hardware APIs directly.
- `.h`: include guard, pin `#define`s under a "Board wiring: change here only" comment (overridable with `#ifndef X / #define X n / #endif`), prototypes only.
- `.c`: includes its own header first. Private helpers are `static`. Only SDK calls, no raw register addresses.
- Motor PWM follows the tutorial: `pwm_set_wrap(slice, 255)`, `pwm_set_clkdiv(slice, 24.4f)` (≈20 kHz). Set PWM to 0 and wait 1 ms before reversing direction.
- The ultrasonic read must have timeouts on both echo waits (~30 ms) and return `-1` on timeout. Leave at least ~60 ms between pings.
- LCD lines hold 16 characters at most. The spec's "ACCESS WEB SERVER" (17 chars) doesn't fit, so use shorter strings and split long messages across the two rows.
- Positioning: tunnel index 1–7 → a cm lookup table (only T1 = 15, T4 = 40, T7 = 75 come from the spec; the rest are placeholders). Stop within ±1 cm, slow down near the target, and add a timeout and limits. A blocking version is fine for MS2. Later milestones must turn it into a **non-blocking state machine** (`target_set_tunnel/update/is_ready/reset`), because aim sync over WebSockets runs in parallel.

## Planned pins (not confirmed with the team yet)

LCD SDA/SCL = GP4/GP5 (I2C0, address `0x27`, otherwise `0x3F`); ultrasonic TRIG/ECHO = GP2/GP3 (ECHO goes through a voltage divider); motor ENA/IN1/IN2 = GP8/GP6/GP7.
