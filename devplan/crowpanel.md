# CrowPanel Advanced 10.1-inch ESP32-P4 V1.2 port

Status: experimental, incomplete. A board definition, UART0 console and experimental fixed-panel
scanout and touch have been added. The user reports that the picture looks OK; touch remains
experimental and its gestures need hardware validation.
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

### GT911 touch implementation

The board describes its touch controller, reset and interrupt pins, bus, address and shared fixed
IO rail. Reset selects address 0x5d with INT low, as in Elecrow's V1.2 example. The main firmware
claims the pins and rail, identifies the controller and starts one bounded-stack task. A GPIO
interrupt wakes that task; I2C transfers and status acknowledgement never run in the ISR. It reads
up to five contacts, tracks the first contact until it lifts, and emits absolute left-button
press, move and release events. Other fingers are ignored until all contacts lift. The existing
input sink combines local touch and mouse button states so either can release independently.
Recovery remains keyboard/serial-driven. The target budget is one 3 KiB internal task stack,
one semaphore and a 41-byte report; measure the image and runtime cost after implementation.
Validate identification, all screen corners, dragging and release on hardware before calling touch
supported; failure must be logged and must not prevent the serial shell from booting.
The schematic marks R75, the interrupt line's external pull-up, unpopulated (`2K_NC`); enable the
P4's internal pull-up while the line is an input.
The first touch-enabled image identified GT911 at 0x5d on the connected board. In that run the
system also experienced a store-access panic in desktop-entry parsing and a later watchdog reset;
their cause and relationship to touch have not been established. After enabling the internal
pull-up, the controller identified again and no reset was observed in an 80-second idle sample.
Touch events have not yet been verified on the physical panel. With the same ESP-IDF checkout,
the touch-enabled main image is `0x366e40` bytes, with 182,148 bytes of static DIRAM and
3,454,844 bytes of flash sections (4,480 bytes more than before touch). The touch task's 3 KiB
internal stack had 2,352 bytes free at idle; touch activity's stack use is not yet measured.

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

After touch was added, the user reported slight flicker absent on the first successful display
run. A one-minute serial sample after opening the UART showed four underruns, three resyncs and
zero stalls throughout, with no DSI host errors; it did not reproduce or visually characterize
the flicker. The display timing and driver are unchanged from the committed first-run baseline,
although touch initialization changes the system workload. The first sample was taken shortly
after boot, suggesting that opening the CH340 may have reset the board; opening or closing the
port can toggle reset, so sync the mounted SD card before intentional resets. Drawing load, a
controlled touch-disabled comparison, power and physical backlight behavior remain untested.
The user later described the flicker as resembling an interlaced display and reported underruns
on major screen updates. At 80 MHz PSRAM with the original 2D-DMA regulator level 6,
`bench run -n display.fillcost runs=2 warmup=0` recorded one scanout underrun and
`bench run -n memory.traffic runs=1 warmup=0` recorded two; both ran with the desktop active.
The benchmark output and desktop redraws also caused further underruns outside those measured
intervals. These results establish contention under load, not the cause of the interlace-like
appearance. Elecrow's screen example uses RGB565; BMDS currently scans RGB888, requiring
approximately 97 MB/s of average framebuffer reads at this resolution and refresh rate.
With the 2D-DMA write regulator tightened from level 6 to 7, the same fill and traffic
benchmarks produced no new underruns, nor did the desktop redraws between them (over 170
presents). The off-screen full-area fill rose from 15.3 ms to 30.0 ms and its tiled case from
28.8 ms to 55.7 ms. This setting reduces measured contention at a drawing-speed cost, not a
guarantee under every workload. The user still observed the interlace-like shimmer on the
experimental image, so its cause and a visual fix remain unverified. The user subsequently
reported that redraw underruns were gone with this image.
The user confirmed that the shimmer continues even on a static screen. ESP-IDF's current HAL
compensates for its integer clock divider by shortening the horizontal front porch to preserve
the requested 51 MHz timing's refresh rate. A separate experiment using that compensation
(front porch 77 at 48 MHz, measured 55.911 Hz) did not change the shimmer according to the user;
the original timing was restored. Forcing the DSI clock lane into high-speed mode also did not
change it; automatic clock mode was restored. The user reports that the shimmer occurs in
dithered patterns, not uniform gray, and persists with an adequate power supply. The cause
remains unverified; panel inversion or a spatial-pattern interaction is a hypothesis, not a
diagnosis. The first working display image predated touch. A comparison image with touch
initialization disabled still shimmered; returning its DMA regulator to the original level 6
also made no visible difference. The touch-enabled image and level 7 were restored afterward.
The user reports that the first shimmer-free run showed the same pattern and that the shimmer
is most intense near the screen edges. A full power cycle did not change it. A separately built
image of the committed pre-touch baseline (`d3c307d5`, same SDK configuration) shimmered more
in the user's comparison. This rebuild is not the original flashed binary. The current image
was restored with touch and the level 7 regulator.

The user then flashed the CrowPanel factory demo and reported no shimmer in its normal images,
though these did not include the same dithered pattern. Faint remnants of the BMDS desktop
remained near the edges after over a minute powered off and cleared after about three minutes
running the demo. This is consistent with temporary image retention, but neither its cause nor
any connection to the shimmer is established. Avoid prolonged display of the suspect pattern
while investigating.

The supplied factory demo source selects RGB565 and two 1000 Mbit/s DSI lanes, requests a
51 MHz pixel clock, and uses two DPI framebuffers. Its BSP specifies no hardware panel-reset
GPIO and drives the backlight using 30 kHz, 10-bit PWM (duty 1023 at 100%); BMDS uses
RGB888, 900 Mbit/s lanes, GPIO41 panel reset and a steady GPIO31 backlight. These source-level
differences have not been individually tested against the currently flashed demo, whose exact
build settings and panel driver version have not been independently verified. In particular,
the lack of shimmer on different content does not establish how the demo handles the BMDS
dithered pattern.

With the same 48 MHz pixel timing, changing the link from 900 to 1000 Mbit/s made the shimmer
less noticeable to the user, but the host reported `INT_ST1=0x00080000` (DPI payload buffer
underflow) in 167 of 333 sampled frames, rising to 482 of 964 frames. The bridge underrun
counter stayed at one after startup. At 960 Mbit/s, which gives a whole number of lane-byte
clocks per line, the host reported no errors in 961 sampled frames, but the user reported worse
shimmer. At 1000 Mbit/s with horizontal front porch increased from 160 to 186 pixels (a whole
number of lane-byte clocks per line), the host reported no errors in 947 sampled frames; the
user again reported worse shimmer. This is consistent with line rounding contributing to the
host flags, not proof of the shimmer's cause. Error-frame counts are samples of a sticky flag,
not counts of individual underflows.

At the original 900 Mbit/s and timing, permitting low-power transitions during blanking also
looked worse to the user. The original timing and high-speed blanking were restored; the user
reported that they too now looked worse than before these tests. The shimmer, previously mostly
at the edges, now covers the unoccupied background. The user reports the same pattern and
colors and no visible retained image. Substituting the factory-style DCS software reset for the
hardware reset also looked worse. None of these trials establishes a visual fix; the
original hardware reset and link settings have been restored. BMDS drives the backlight-enable
GPIO continuously high while the display is on, so there is no higher software duty cycle.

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
