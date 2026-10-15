# Embedded Systems Project - Raspberry Pi Pico W

This project contains C firmware for the **Raspberry Pi Pico W** microcontroller (RP2040 + Infineon CYW43439 Wi-Fi/Bluetooth chip).

---

## Project Structure

```text
embedded systems project/
├── .vscode/
│   ├── extensions.json       # Recommended VS Code extensions
│   └── settings.json         # CMake and board configurations
├── .gitignore                # Ignore build folders, ELF/UF2 binaries, and temporary files
├── CMakeLists.txt            # CMake build definitions configured for pico_w
├── main.c                    # Starter C application (CYW43 LED blink & USB serial)
├── pico_sdk_import.cmake     # Standard Pico SDK locator / downloader script
└── README.md                 # Project documentation and build instructions
```

---

## Hardware Notes (Pico W vs. standard Pico)

- **Onboard LED**: On the standard Raspberry Pi Pico, the LED is wired to GPIO 25. On the **Raspberry Pi Pico W**, the onboard LED is connected to the **CYW43439** Wi-Fi chip (`CYW43_WL_GPIO_LED_PIN`).
- To toggle the LED, include `<pico/cyw43_arch.h>`, initialize the CYW43 architecture with `cyw43_arch_init()`, and toggle using `cyw43_arch_gpio_put(CYW43_WL_GPIO_LED_PIN, ...)`.
- Link against `pico_cyw43_arch_none` in `CMakeLists.txt` for GPIO/LED only, or `pico_cyw43_arch_lwip_threadsafe_background` / `pico_cyw43_arch_lwip_poll` when enabling Wi-Fi TCP/IP networking.

---

## Getting Started

### 1. Prerequisites
Ensure you have the following installed:
- [ARM GNU Toolchain (`arm-none-eabi-gcc`)](https://developer.arm.com/downloads/-/gnu-rm)
- [CMake](https://cmake.org/download/) (v3.13 or newer)
- [Pico C/C++ SDK](https://github.com/raspberrypi/pico-sdk)
- [Ninja](https://ninja-build.org/) or MinGW Make

Set the `PICO_SDK_PATH` environment variable pointing to your cloned SDK directory:
```powershell
[System.Environment]::SetEnvironmentVariable('PICO_SDK_PATH', 'C:\path\to\pico-sdk', 'User')
```
*(Alternatively, configure `set(PICO_SDK_FETCH_FROM_GIT ON)` in `CMakeLists.txt` to auto-fetch the SDK via CMake).*

### 2. Building from the Command Line

```powershell
# Navigate to the project directory
cd "embedded systems project"

# Create and enter build directory
mkdir build
cd build

# Generate build configuration for Pico W
cmake -DPICO_BOARD=pico_w ..

# Compile the firmware
cmake --build .
```

This will produce the compiled binary formats in the `build/` directory:
- `embedded_systems_project.uf2`
- `embedded_systems_project.elf`
- `embedded_systems_project.bin`
- `embedded_systems_project.hex`

### 3. Flashing to the Raspberry Pi Pico W

1. Hold down the **`BOOTSEL`** button on your Pico W.
2. Plug the micro-USB cable into your computer while keeping **`BOOTSEL`** pressed.
3. Release the button. A removable drive named **`RPI-RP2`** will mount on your system.
4. Drag and drop `build/embedded_systems_project.uf2` into the **`RPI-RP2`** drive.
5. The Pico W will reboot automatically and run your code.

### 4. Viewing USB Serial Output

Open any serial terminal monitor (such as PuTTY, Tera Term, VS Code Serial Monitor, or `minicom`) connecting to the COM port assigned to the Pico W at **115200 baud** (or default serial baud rate).
