/**
 * @file      serialconsole.h
 * @copyright Jason Howard. All rights reserved.
 *
 * SPDX-License-Identifier: MIT
 * See LICENSE file in the project root folder for license information.
 */

#pragma once

#include <bmds/config.h>
#include <bmds/error.h>

BMDS_NAMESPACE_BEGIN

class Console;

/** @brief The board's boot console. Initialized once by the boot task; thread-safe thereafter. */
namespace SerialConsole {

        /** @brief Starts the selected console. For UART, Io::init() must have succeeded first. */
        Error init();

        /** @brief Returns the initialized console, or null if initialization failed. */
        Console *instance();

} // namespace SerialConsole

BMDS_NAMESPACE_END
