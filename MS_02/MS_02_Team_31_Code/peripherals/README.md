# Pico W component bench test

## 1. Wire the breadboard

Disconnect USB while wiring. The table assumes a Raspberry Pi Pico W, two normally open push buttons, a four-lead RGB LED, a passive buzzer, a mechanical limit switch, and a potentiometer. Physical numbers refer to the Pico W's 40-pin header. Check the [Pico W pinout](https://www.raspberrypi.com/documentation/microcontrollers/pico-series.html) for orientation.

| Component connection | Pico W GPIO or supply | Physical pin |
| --- | --- | --- |
| Push button 1, one contact | GP6 | 9 |
| Push button 2, one contact | GP7 | 10 |
| Limit switch, NO (normally open) | GP8 | 11 |
| RGB LED red through a 330 Ω resistor | GP10 | 14 |
| RGB LED green through a 330 Ω resistor | GP11 | 15 |
| RGB LED blue through a 330 Ω resistor | GP12 | 16 |
| Buzzer signal or driver input | GP14 | 19 |
| Potentiometer center wiper | GP26 / ADC0 | 31 |
| Potentiometer outer ends | 3V3(OUT) and AGND | 36 and 33 |

- Connect the other contact of each button and the limit switch COM to GND. The firmware enables internal pull-ups. For four-leg push buttons, use a pair of contacts that have continuity only when pressed.
- Use one resistor per LED color. Connect the RGB common cathode to GND. For a common-anode LED, connect the common lead to 3V3(OUT) and use `-DCOMPONENT_TEST_COMMON_ANODE=ON` at configure time.
- Use a passive piezo buzzer rated for direct 3.3 V GPIO drive, or use a suitable driver for a magnetic or higher-current buzzer. Connect the buzzer or driver ground to Pico GND. Check the component pinout and electrical ratings before connecting it.

## 2. Build the test firmware

The project uses Raspberry Pi Pico C/C++ SDK 2.3.1, Arm GNU 15.2.Rel1, CMake, Ninja, and picotool. Run these commands from the repository root in PowerShell. The first line loads the environment created by the [Pico tools installer](https://github.com/raspberrypi/pico-sdk-tools/tree/main/installer). A VS Code terminal with the Pico tools on PATH can start at the `cmake` command.

```powershell
. "$env:USERPROFILE/.pico-sdk/picorc.ps1"
cmake -S MS_02/MS_02_Team_31_Code -B MS_02/MS_02_Team_31_Code/build -G Ninja -DPICO_BOARD=pico_w
cmake --build MS_02/MS_02_Team_31_Code/build --target test_push_button test_rgb_led test_passive_buzzer test_limit_switch test_potentiometer
```

You can build just one target by passing its name after `--target`. Each target creates a matching UF2 in `MS_02/MS_02_Team_31_Code/build/`. For a plain Raspberry Pi Pico, use `-DPICO_BOARD=pico` and a fresh build directory.

## 3. Flash and verify

Hold **BOOTSEL** while connecting the Pico with a USB data cable. Copy the UF2 for the component you want to test onto the `RPI-RP2` drive. The board reboots automatically. Open its COM port in the Raspberry Pi Pico Serial Monitor or another serial terminal at 115200 baud. Repeat BOOTSEL and flash the next UF2 when you're ready to test another component.

| Firmware | Expected result |
| --- | --- |
| `test_push_button.uf2` | Press and release each button. The serial terminal shows one press and one release per actuation and identifies each button by its GPIO. |
| `test_rgb_led.uf2` | The LED cycles through red, green, blue, white, and off at one-second intervals. |
| `test_passive_buzzer.uf2` | The buzzer emits a short 2 kHz tone every two seconds. |
| `test_limit_switch.uf2` | Press and release the switch by hand. The serial terminal shows both events. |
| `test_potentiometer.uf2` | Turn the knob from end to end. The USB serial reading updates four times a second and changes smoothly across most of the 0–4095 range. |

After the individual checks, you can build and flash `test_components.uf2` to try the complete breadboard. Button 1 steps through the RGB colors and button 2 plays a short tone. The serial terminal shows the switch events and potentiometer readings.
