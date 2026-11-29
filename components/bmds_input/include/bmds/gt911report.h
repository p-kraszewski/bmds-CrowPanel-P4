/**
 * @file      gt911report.h
 * @copyright Jason Howard. All rights reserved.
 *
 * SPDX-License-Identifier: MIT
 * See LICENSE file in the project root folder for license information.
 */

#pragma once

#include <bmds/error.h>
#include <bmds/inputevent.h>
#include <bmds/span.h>

BMDS_NAMESPACE_BEGIN

/** @brief Tracks a single GT911 contact across ready reports. Not thread-safe. */
class Gt911Report {
        public:
                static constexpr size_t MaxPoints = 5;
                static constexpr size_t PointBytes = 8;

                /**
                 * @brief Decodes the status and its contact records.
                 * @return `Ok` for an event, `NotReady` for no event, or `CorruptData`.
                 */
                Error decode(uint8_t status, ByteSpan points, uint16_t width, uint16_t height, PointerEvent &event);

                /** @brief Releases a tracked contact after a communication failure. */
                Error release(PointerEvent &event);

        private:
                int      _id = -1;
                bool     _suppressed = false;
                uint16_t _x = 0, _y = 0;
};

BMDS_NAMESPACE_END
