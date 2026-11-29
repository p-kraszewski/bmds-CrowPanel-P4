/**
 * @file      pointerbuttons.h
 * @copyright Jason Howard. All rights reserved.
 *
 * SPDX-License-Identifier: MIT
 * See LICENSE file in the project root folder for license information.
 */

#pragma once

#include <bmds/inputevent.h>

BMDS_NAMESPACE_BEGIN

/** @brief Combines local mouse and touchscreen buttons; caller serializes access. */
class PointerButtons {
        public:
                /** @brief Updates the mouse state and returns the event with combined buttons. */
                PointerEvent mouse(PointerEvent event) {
                        _mouse = event.buttons;
                        event.buttons = _mouse | _touch;
                        return event;
                }

                /** @brief Updates the touch state and returns the event with combined buttons. */
                PointerEvent touch(PointerEvent event) {
                        _touch = event.buttons;
                        event.buttons = _mouse | _touch;
                        return event;
                }

        private:
                uint8_t _mouse = 0;
                uint8_t _touch = 0;
};

BMDS_NAMESPACE_END
