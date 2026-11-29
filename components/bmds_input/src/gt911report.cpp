/**
 * @file      gt911report.cpp
 * @copyright Jason Howard. All rights reserved.
 *
 * SPDX-License-Identifier: MIT
 * See LICENSE file in the project root folder for license information.
 */

#include <bmds/gt911report.h>

BMDS_NAMESPACE_BEGIN

Error Gt911Report::decode(uint8_t status, ByteSpan points, uint16_t width, uint16_t height, PointerEvent &event) {
        if ((status & 0x80) == 0) return Error::NotReady;
        const size_t count = status & 0x0f;
        if (count > MaxPoints || points.size() < count * PointBytes || width == 0 || height == 0)
                return Error::CorruptData;
        if (count == 0) {
                _suppressed = false;
                return release(event);
        }
        if (_suppressed) return Error::NotReady;
        size_t selected = count;
        if (_id < 0) {
                selected = 0;
                _id = points[0] & 0x0f;
        } else {
                for (size_t i = 0; i < count; ++i)
                        if ((points[i * PointBytes] & 0x0f) == _id) {
                                selected = i;
                                break;
                        }
        }
        if (selected == count) {
                _suppressed = true;
                return release(event);
        }
        const size_t   offset = selected * PointBytes;
        const uint16_t x = uint16_t(points[offset + 1] | (uint16_t(points[offset + 2]) << 8));
        const uint16_t y = uint16_t(points[offset + 3] | (uint16_t(points[offset + 4]) << 8));
        _x = x < width ? x : width - 1;
        _y = y < height ? y : height - 1;
        event = {};
        event.absolute = true;
        event.x = _x;
        event.y = _y;
        event.buttons = PointerEvent::Left;
        return Error::Ok;
}

Error Gt911Report::release(PointerEvent &event) {
        if (_id < 0) return Error::NotReady;
        _id = -1;
        event = {};
        event.absolute = true;
        event.x = _x;
        event.y = _y;
        return Error::Ok;
}

BMDS_NAMESPACE_END
