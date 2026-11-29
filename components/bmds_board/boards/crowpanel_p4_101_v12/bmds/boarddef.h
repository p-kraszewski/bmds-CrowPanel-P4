/**
 * @file      boarddef.h
 * @copyright Jason Howard. All rights reserved.
 *
 * SPDX-License-Identifier: MIT
 * See LICENSE file in the project root folder for license information.
 *
 * Elecrow CrowPanel Advanced 10.1-inch ESP32-P4, V1.2.
 * The schematic and the port's current limitations are in devplan/crowpanel.md.
 */

#pragma once

#include <esp_heap_caps.h>

BMDS_NAMESPACE_BEGIN

namespace Detail {

        // Pins for devices not yet supported remain fixed, so the I/O setup cannot
        // accidentally drive them as if they were unused expansion pins.
        inline constexpr BoardPin BoardPins[] = {
                {0, BoardPinUse::Fixed, "32.768 kHz crystal", ""},
                {1, BoardPinUse::Fixed, "32.768 kHz crystal", ""},
                {2, BoardPinUse::Free, "Expansion GPIO", ""},
                {3, BoardPinUse::Free, "Expansion GPIO", ""},
                {4, BoardPinUse::Free, "Expansion GPIO", ""},
                {5, BoardPinUse::Free, "Expansion GPIO", ""},
                {6, BoardPinUse::Fixed, "Wireless socket SPI MOSI", ""},
                {7, BoardPinUse::Fixed, "Wireless socket SPI MISO", ""},
                {8, BoardPinUse::Fixed, "Wireless socket SPI clock", ""},
                {9, BoardPinUse::Fixed, "Wireless socket", ""},
                {10, BoardPinUse::Fixed, "Wireless socket", ""},
                {11, BoardPinUse::Fixed, "Board wiring", ""},
                {12, BoardPinUse::Fixed, "Board wiring", ""},
                {13, BoardPinUse::Fixed, "Board wiring", ""},
                {14, BoardPinUse::Fixed, "C6 SDIO D3", ""},
                {15, BoardPinUse::Fixed, "C6 SDIO D2", ""},
                {16, BoardPinUse::Fixed, "C6 SDIO D1", ""},
                {17, BoardPinUse::Fixed, "C6 SDIO D0", ""},
                {18, BoardPinUse::Fixed, "C6 SDIO clock", ""},
                {19, BoardPinUse::Fixed, "C6 SDIO command", ""},
                {20, BoardPinUse::Fixed, "Microphone select", ""},
                {21, BoardPinUse::Fixed, "Audio LRCLK", ""},
                {22, BoardPinUse::Fixed, "Audio BCLK", ""},
                {23, BoardPinUse::Fixed, "Audio output", ""},
                {24, BoardPinUse::Fixed, "Audio MCLK", ""},
                {25, BoardPinUse::Free, "Expansion GPIO", ""},
                {26, BoardPinUse::Fixed, "Microphone data", ""},
                {27, BoardPinUse::Fixed, "Wireless socket", ""},
                {28, BoardPinUse::Fixed, "Wireless socket", ""},
                {29, BoardPinUse::Fixed, "LCD backlight power", ""},
                {30, BoardPinUse::Fixed, "Audio amplifier", ""},
                {31, BoardPinUse::Fixed, "LCD backlight enable", ""},
                {32, BoardPinUse::Fixed, "C6 enable", ""},
                {33, BoardPinUse::Free, "UART3 RX", ""},
                {34, BoardPinUse::Free, "UART3 TX", ""},
                {35, BoardPinUse::Device, "BOOT button", "Active low"},
                {36, BoardPinUse::Fixed, "Board wiring", ""},
                {37, BoardPinUse::Fixed, "UART0 TX", "CH340"},
                {38, BoardPinUse::Fixed, "UART0 RX", "CH340"},
                {39, BoardPinUse::Device, "SD D0", ""},
                {40, BoardPinUse::Device, "Touch reset", ""},
                {41, BoardPinUse::Fixed, "LCD reset", ""},
                {42, BoardPinUse::Device, "Touch interrupt", ""},
                {43, BoardPinUse::Device, "SD clock", ""},
                {44, BoardPinUse::Device, "SD command", ""},
                {45, BoardPinUse::Device, "I2C SDA", ""},
                {46, BoardPinUse::Device, "I2C SCL", ""},
                {47, BoardPinUse::Free, "UART1 TX", ""},
                {48, BoardPinUse::Free, "UART1 RX", ""},
                {49, BoardPinUse::Free, "Expansion GPIO", ""},
                {50, BoardPinUse::Free, "Expansion GPIO", ""},
                {51, BoardPinUse::Free, "Expansion GPIO", ""},
                {52, BoardPinUse::Free, "Expansion GPIO", ""},
                {53, BoardPinUse::Free, "Expansion GPIO", ""},
                {54, BoardPinUse::Free, "Expansion GPIO", ""},
        };

        inline constexpr Board BoardDefinition = {
                .name = "Elecrow CrowPanel ESP32-P4 10.1 V1.2",
                .xtalHz = 40'000'000,
                .flashBytes = 16u * 1024u * 1024u,
                .psramBytes = 32u * 1024u * 1024u,
                .memSpaces =
                        {
                                {.heapCaps = MALLOC_CAP_INTERNAL | MALLOC_CAP_DMA | MALLOC_CAP_8BIT},
                                {.heapCaps = MALLOC_CAP_INTERNAL | MALLOC_CAP_DMA | MALLOC_CAP_8BIT},
                                {.heapCaps = MALLOC_CAP_SPIRAM | MALLOC_CAP_8BIT},
                                {.heapCaps = MALLOC_CAP_SPIRAM | MALLOC_CAP_DMA | MALLOC_CAP_CACHE_ALIGNED},
                                {.heapCaps = MALLOC_CAP_SPM},
                        },
                .i2c = {{.port = 0, .sda = 45, .scl = 46, .clockHz = 100'000}},
                .uart = {.port = 0, .tx = 37, .rx = 38},
                .userButton = {.gpio = 35, .activeLow = true},
                .sdCard =
                        {
                                .slot = 0,
                                .busWidth = 1,
                                .clk = 43,
                                .cmd = 44,
                                .d0 = 39,
                                .ioLdo = 4,
                                .ioLdoMv = 3300,
                                .ioLdoFixed = true,
                        },
                .display =
                        {
                                .bridge = BoardDisplayBridge::Ek79007,
                                .dsiLanes = 2,
                                .laneMbps = 900,
                                .phyLdo = 3,
                                .phyLdoMv = 2500,
                                .reset = {.gpio = 41, .activeLow = true},
                                .panelTiming = {48'000, 1024, 160, 70, 160, 600, 12, 10, 23},
                                .backlight = {.gpio = 31},
                                .ioLdo = 4,
                                .ioLdoMv = 3300,
                        },
                .touch =
                        {
                                .address = 0x5d,
                                .reset = {.gpio = 40, .activeLow = true},
                                .interrupt = {.gpio = 42, .activeLow = true},
                                .ioLdo = 4,
                                .ioLdoMv = 3300,
                                .width = 1024,
                                .height = 600,
                        },
                .serial = chipMacSerial,
                .pins = BoardPins,
                .connectors = {},
                .jpegCodecs = 1,
        };

} // namespace Detail

BMDS_NAMESPACE_END
