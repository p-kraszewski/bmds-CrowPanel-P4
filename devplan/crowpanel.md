# CrowPanel Advanced 10.1-inch ESP32-P4 V1.2 port

Status: experimental, incomplete. A board definition, UART0 console and experimental fixed-panel
scanout have been added. The user reports that the picture looks OK; touch is not supported.
Do not flash an Olimex build to the CrowPanel.
SD removal without a card-detect switch is not implemented; do not remove a mounted card.
The experimental firmware and recovery still require further hardware validation.

## Sources and verified facts

- [Elecrow's V1.2 schematic](https://github.com/Elecrow-RD/CrowPanel-Advanced-10.1inch-ESP32-P4-HMI-AI-Display-1024x600-IPS-Touch-Screen/tree/master/Eagle_SCH%26PCB/1.2)
  and [product wiki](https://www.elecrow.com/wiki/CrowPanel_Advanced_10.1inch_ESP32-P4_HMI_AI_Display_1024x600_IPS.html).
- [V1.2 ESP-IDF examples](https://github.com/Elecrow-RD/CrowPanel-Advanced-10.1inch-ESP32-P4-HMI-AI-Display-1024x600-IPS-Touch-Screen/tree/master/example/V1.2/idf-code),
  particularly the screen and SD-card examples. The wiki includes earlier revisions too; the
  schematic is the authority for V1.2 pin assignments.
- The connected device identifies as ESP32-P4 revision 1.3, 40 MHz crystal, through the CH340
  on UART0. The schematic identifies an ESP32-P4NRW32 and W25Q128JVSIQ flash.

| Function | V1.2 wiring / implementation |
|---|---|
| Programming and serial | CH340 on UART0 TX GPIO37 and RX GPIO38. The USB 2.0 connector is the P4's OTG port, not this UART. |
| Screen | EK79007, 1024 x 600, two DSI lanes. The example uses 900 Mbit/s/lane, 51 MHz pixel clock, horizontal sync/back/front 70/160/160 and vertical 10/23/12. DSI PHY LDO3 is 2.5 V; LDO4 supplies the LCD reset GPIO's IO domain at 3.3 V. LCD reset is GPIO41 and backlight enable/PWM GPIO31. The schematic marks the GPIO29-controlled P-MOSFET unpopulated and instead connects backlight power to 5 V through R184 (0 ohms); do not assume GPIO29 controls it. |
| Touch | GT911, SDA GPIO45, SCL GPIO46, interrupt GPIO42, reset GPIO40; address depends on reset sequence. |
| SD | Slot 0: CLK GPIO43, CMD GPIO44, D0 GPIO39; example uses one-bit mode at 10 MHz. No card-detect GPIO is wired. |
| Audio | ES8311 on the I2C bus, I2S MCLK GPIO24, BCLK GPIO22, LRCLK GPIO21, output GPIO23; amplifier control GPIO30. The board also has an ES7210 input codec. Validate addresses and input routing before enabling audio. |
| USB | USB 2.0 OTG on a USB-C connector; no Olimex hub. Verify host VBUS and connector role before enabling host. |
| Network | ESP32-C6 companion on SDIO; V1.2 swaps some wireless-socket pins relative to earlier revisions. No Olimex Ethernet PHY. |

The vendor example uses 80 MHz PSRAM; the Olimex default of 200 MHz has not been validated on
this board. The available UART0 appears as `/dev/ttyUSB0` on the current host. Port names can
change. The vendor warns that display operation may need more power than a computer USB port
provides.

## Implementation and verification

1. Add an explicitly selected V1.2 board definition from the schematic, with no inherited Olimex
   GPIOs, and board-specific build defaults. Keep the Olimex selection working. Check the actual
   flash and PSRAM configuration before enabling the faster settings.
2. Implement an interrupt-driven UART0 console, including log routing, terminal signals, flow
   control and recovery firmware. Select the console by board; do not instantiate a missing
   USB-Serial/JTAG console. Verify a serial login and recovery before adding other hardware.
3. Implement fixed-panel output and EK79007 initialization on the existing display/scanout path,
   including both power rails, reset, backlight, panel timing and display-off behavior. Preserve
   HDMI behavior on Olimex and existing userspace interfaces. Confirm the panel's required
   commands and licensing before incorporating a driver.
4. Support the one-bit SD slot without a card-detect switch. Define and test insertion/removal
   and retry behavior rather than treating an absent card as permanently present; avoid unsafe
   operations on removal. Coordinate LDO4 ownership with the display.
5. Add GT911 touch input and map it into the existing input model. Verify coordinates, orientation,
   interrupt/reset sequencing and coexistence with a keyboard and mouse.
6. Bring up audio and USB host only after checking codec clocking, amplifier polarity and USB
   VBUS. Keep unsupported devices disabled instead of driving unrelated pins. The C6 network
   path requires a separate integration; it must not be mistaken for an Ethernet PHY.
7. Build firmware and recovery, run host and ABI tests, measure `idf.py size` and runtime
   memory, and record results here. Flash only the CrowPanel build; validate boot, serial,
   screen, input, storage and supported peripherals on V1.2 hardware. Keep flash contents and
   userspace compatibility in mind when choosing the initial flash procedure.

Resource budgets and timing, including panel scanout and idle CPU usage, remain unmeasured.
For panel bring-up, use the vendor's 900 Mbit/s two-lane link and panel initialization sequence.
The existing scanout divides its DPI clock by integers; use 48 MHz with the vendor's porches
(about 52.6 Hz) as an experimental mode, rather than silently presenting it as 51 MHz. Initialize
the panel after the DSI link is ready on both startup and rebuild, and keep the backlight off until
video starts. LDO4 is a fixed shared 3.3 V rail; never switch it to 1.8 V. Verify the resulting
picture and scanout underrun counters under sustained load before considering this mode supported.
With ESP-IDF commit `827cc6229fb`, the experimental main image is `0x365cb0` bytes and the
recovery image is `0x13cea0` bytes. The main image's static DIRAM use is 181,980 bytes, and its
external RAM noinit section is 65,824 bytes. These build-time figures do not measure runtime
allocations or power.

On the connected board, the main firmware started the 1024 x 600 scanout at 48 MHz, with
two 900 Mbit/s DSI lanes. In one run there were four startup underruns and another during
an output off/on cycle; the counter then remained at five over a 25-second idle sample.
The host reported no DSI link errors. A `display link mbps=800` attempt did not change the
active 900 Mbit/s link or rebuild it, so it did not test the rebuild path. The user reports the
picture looks OK; backlight switching and sustained load remain unverified.

On the connected revision 1.3 board, the experimental main and panel-enabled recovery images
booted and `version` ran in both over the CH340 at 115200 baud. Recovery's screen stage succeeded
and reported a startup underrun; its picture remains visually unverified. The main system returned
from recovery.
With no SD card, its first check timed out. On the connected board, subsequent attempts were
observed at five-second intervals; ESP-IDF logs a timeout on each empty-slot attempt. Insertion
after boot remains to be tested. A 62 MB SDSC card subsequently mounted at boot as FAT16 at
10 MHz in one-bit mode. Removal or replacement of an attached card cannot be detected and remains
unsafe. LDO4 is held at 3.3 V without voltage switching so the display driver can share it;
UHS-I is disabled on this board.
The loader reported that programs run in M-mode despite `programs/protect` being on. In the
installed ESP-IDF, `bootloader_init_mem()` calls IDF's region-protection setup in the application
unconditionally, before BMDS's initialization hooks. The port must not be considered isolated
until that startup ordering is resolved and U-mode is verified.
