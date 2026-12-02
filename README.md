# BMGC — Bare-Metal STM32F401 Custom Game Controller

![BMGC Rev 1.0 3D PCB Render](hardware/images/pcb_3d_render.png)

**Status:** PCB Rev 1.0 Design & Manufacturing Outputs Complete | Core Firmware Verified via `USART2` on STM32F401RE

A bare-metal USB Custom HID dual-analog game controller built around the **STM32F401RETx** (`ARM Cortex-M4`). The repository contains the complete KiCad 10 Rev 1.0 hardware design (with custom footprints/3D models, schematic PDF, Gerbers, BOM, and pick-and-place CPL) alongside the STM32CubeMX / STM32CubeIDE firmware.

---

## Hardware Architecture (`hardware/`)

| Subsystem | Details |
| :--- | :--- |
| **MCU** | STMicroelectronics `STM32F401RETx` (`LQFP-64`), 84 MHz SYSCLK, 48 MHz USB OTG FS |
| **PCB Stackup** | 2-layer FR-4 (`123.3 mm × 95.3 mm`, `1.6 mm` board thickness) |
| **USB Interface** | 16-pin USB Type-C (`KH-TYPE-C-16P`), `5.1 kΩ` CC pull-downs (`R9`, `R10`), `22 Ω` D+/D− series resistors (`R5`, `R6`), `USBLC6-2SC6` ESD protection (`U3`), shield RC termination (`R11` 1 MΩ ∥ `C14` 4.7 nF/100 V) |
| **Power Regulation** | `AP2112K-3.3` 3.3 V LDO (`U4`) with `10 µF` input/output decoupling (`C12`, `C13`), `2.2 µF` `VCAP1` (`C5`), and `100 nF` VDD/VREF+ decoupling |
| **Oscillator** | 4-pin SMD crystal `Y1` (`3.2 × 2.5 mm`, targeted for **25 MHz crystal `C9006`**) with `18 pF` load capacitors (`C16`, `C17`) |
| **Inputs & Debug** | 2× 5-pin analog joystick headers (`J3` Left, `J4` Right) with `1 kΩ` / `100 nF` RC filtering, 4× 6×6 mm tactile switches (`SW1`–`SW4`), 5-pin SWD header (`J1`) |

- **Schematic PDF:** [hardware/schematic.pdf](hardware/schematic.pdf)
- **KiCad Project:** [hardware/kicad/Project BMGC_v2.kicad_pro](hardware/kicad/Project%20BMGC_v2.kicad_pro) (includes `Custom_Libraries/`, `sym-lib-table`, and `fp-lib-table`)

### 2D Copper Layout
![2D PCB Copper Layout](hardware/images/pcb_2d_layout.svg)

---

## Pin Mapping (`BMGC_Final_Pinmap.ioc`)

| Signal | MCU Pin | Peripheral / Mode | Notes |
| :--- | :--- | :--- | :--- |
| `JOYL_Y` | `PA0` | `ADC1_IN0` (Rank 1) | Left stick Y-axis |
| `JOYL_X` | `PA4` | `ADC1_IN4` (Rank 2) | Left stick X-axis |
| `JOYR_X` | `PB1` | `ADC1_IN9` (Rank 3) | Right stick X-axis |
| `JOYR_Y` | `PC5` | `ADC1_IN15` (Rank 4) | Right stick Y-axis |
| `BTN_A` | `PB14` | `GPIO_Input` (Pull-Up) | HID Button 1 (bit 0, active-low) |
| `BTN_B` | `PC6` | `GPIO_Input` (Pull-Up) | HID Button 2 (bit 1, active-low) |
| `BTN_X` | `PC8` | `GPIO_Input` (Pull-Up) | HID Button 3 (bit 2, active-low) |
| `BTN_Y` | `PB12` | `GPIO_Input` (Pull-Up) | HID Button 4 (bit 3, active-low) |
| `L_SW` | `PC3` | `GPIO_Input` (Pull-Up) | HID Button 5 (bit 4, active-low) |
| `R_SW` | `PA7` | `GPIO_Input` (Pull-Up) | HID Button 6 (bit 5, active-low) |
| `USB_DM` / `USB_DP` | `PA11` / `PA12` | `USB_OTG_FS` (`Device_Only`) | Full-Speed USB Custom HID |
| `USART2_TX` / `RX` | `PA2` / `PA3` | `USART2` (`115200 8N1`) | Serial debug telemetry |
| `SWDIO` / `SWCLK` | `PA13` / `PA14` | `SYS_Serial_Wire` | SWD programming/debug (`J1`) |

---

## Firmware Overview (`firmware/`)

- **ADC Input Pipeline:** 4-channel polled `ADC1` scan (`12-bit`, `480` cycles sample time) converted to signed `[-127, +127]` axes via `map_axis()` with per-axis center calibration (`JOY*_CENTER`), deadzone (`DEADZONE = 50`), and inversion flags.
- **USB Custom HID Report (5 bytes):**
  - Descriptor length: `USBD_CUSTOM_HID_REPORT_DESC_SIZE = 49U` (defined in `usbd_conf.h` and `usbd_customhid.h`)
  - Endpoint IN size: `CUSTOM_HID_EPIN_SIZE = 0x05U`
  - Polling interval: `CUSTOM_HID_FS_BINTERVAL = 0x5U` (5 ms)
  - Payload: `[button_mask (6 bits + 2 pad bits), LX (int8), LY (int8), RX (int8), RY (int8)]`
- **UART Debug Telemetry:** `#define DEBUG_UART` is enabled by default in [firmware/Core/Src/main.c](firmware/Core/Src/main.c), printing mapped axes and hex `button_mask` over `USART2` every `100 ms`. Comment out `#define DEBUG_UART` for a non-blocking release build.

### Clock Tree Configuration (Nucleo Prototype vs. Custom PCB)

The checked-in `.ioc` and `SystemClock_Config()` are kept at **8 MHz** for Nucleo testing. When flashing the **custom PCB** (fitted with a 25 MHz crystal `Y1` / `C9006`), update the HSE and PLL divider as shown below:

| Parameter | Nucleo Prototype *(Current Repo Default)* | Custom PCB (`25 MHz` Crystal `C9006`) |
| :--- | :--- | :--- |
| `HSE_VALUE` (`stm32f4xx_hal_conf.h` / `.ioc`) | `8000000U` | `25000000U` |
| `HSEState` (`SystemClock_Config`) | `RCC_HSE_BYPASS` *(if driven by ST-LINK MCO)* / `RCC_HSE_ON` | `RCC_HSE_ON` |
| `PLLM` | `8` | `25` |
| `PLLN` | `336` | `336` |
| `PLLP` | `RCC_PLLP_DIV4` → **84 MHz SYSCLK** | `RCC_PLLP_DIV4` → **84 MHz SYSCLK** |
| `PLLQ` | `7` → **48 MHz USB** | `7` → **48 MHz USB** |

---

## Manufacturing & Assembly Notes (`hardware/production/`)

- [gerbers.zip](hardware/production/gerbers.zip) — Gerber layers (`F_Cu`, `B_Cu`, masks, paste, silkscreen, `Edge_Cuts`), PTH/NPTH Excellon drill files, and `.gbrjob`
- [bom.csv](hardware/production/bom.csv) — Bill of Materials (20 unique line items; `Supplier and ref` column left blank pending final LCSC/MPN assignment)
- [cpl.csv](hardware/production/cpl.csv) — Component placement file (38 placements)
- **THT Assembly Note:** Through-hole components (`J1`, `J3`, `J4` `1×5` `2.54 mm` headers and `SW1`–`SW4` `6×6 mm` tactile switches) should be marked **DNP (Do Not Populate)** for SMT PCBA and hand-soldered post-assembly.

---

## Building the Firmware

Unmodified `Drivers/` (CMSIS & STM32F4xx HAL) and unmodified `Middlewares/` files from `STM32Cube FW_F4 V1.28.3` are omitted from version control to keep the repository lightweight (the modified [usbd_customhid.h](firmware/Middlewares/ST/STM32_USB_Device_Library/Class/CustomHID/Inc/usbd_customhid.h) is included).

1. Open [firmware/BMGC_Final_Pinmap.ioc](firmware/BMGC_Final_Pinmap.ioc) in **STM32CubeMX** or **STM32CubeIDE** and click **Generate Code** to populate `Drivers/` and the remaining `Middlewares/` files (`USER CODE` blocks and `usbd_conf.h` overrides will be preserved).
2. Confirm `USBD_CUSTOM_HID_REPORT_DESC_SIZE` remains `49U` and `CUSTOM_HID_EPIN_SIZE` remains `0x05U` in `USB_DEVICE/Target/usbd_conf.h`.
3. Run **Project → Clean** and **Build** (`STM32CubeIDE`).

---

## Verification & Known Issues

- **Verified:** 4-channel ADC joystick sampling, deadzone/inversion mapping, active-low 6-button bitmasking, and `115200` baud `USART2` serial telemetry verified on an `STM32F401RE` Nucleo breadboard prototype.
- **USB Enumeration Notes:** Breadboard prototype USB enumeration failed during initial testing; subsequent code audit identified a truncated HID report descriptor (`USBD_CUSTOM_HID_REPORT_DESC_SIZE` was `2U` instead of `49U`), an IN endpoint packet size mismatch (`CUSTOM_HID_EPIN_SIZE` was `0x02U` instead of `0x05U`), and `RCC_HSE_ON` vs. `RCC_HSE_BYPASS` / breadboard USB signal integrity issues. The descriptor and endpoint size bugs are now fixed in firmware.
- **Fabrication Status:** PCB manufacturing files (Gerbers, BOM, CPL) were generated and checked; physical board fabrication was deferred.

