/**
 * @file      touch.h
 * @copyright Jason Howard. All rights reserved.
 *
 * SPDX-License-Identifier: MIT
 * See LICENSE file in the project root folder for license information.
 */

#pragma once

#include <bmds/config.h>
#include <bmds/error.h>

BMDS_NAMESPACE_BEGIN

/** @brief Starts the board's GT911 touch input, if present, after I2C and Input.
 * @par Thread Safety
 * Called once by the boot task.
 * @blocking During reset and device identification.
 */
namespace Touch {
        Error init();
}

BMDS_NAMESPACE_END
