/**
 * @file      serialconsole.cpp
 * @copyright Jason Howard. All rights reserved.
 *
 * SPDX-License-Identifier: MIT
 * See LICENSE file in the project root folder for license information.
 */

#include <new>
#include <utility>
#include <hal/uart_ll.h>
#include <bmds/board.h>
#include <bmds/console.h>
#include <bmds/io.h>
#include <bmds/ioport.h>
#include <bmds/log.h>
#include <bmds/memory.h>
#include <bmds/serialconsole.h>
#include <bmds/staticobject.h>
#include <bmds/task.h>
#include <bmds/usbserialconsole.h>

#include "uartconsole.h"

BMDS_NAMESPACE_BEGIN

namespace {

        Console                        *active = nullptr;
        constinit StaticObject<IoClaim> uartClaim;

        void uartLog(const char *text, size_t length) {
                if (active != nullptr && active->mode().logs)
                        (void)active->write(ByteSpan(reinterpret_cast<const uint8_t *>(text), length), 20);
                return;
        }

} // namespace

namespace SerialConsole {

        Error init() {
                if (board().usbSerialJtag) {
                        const Error err = UsbSerialConsole::init();
                        if (err.isOk()) active = &UsbSerialConsole::instance();
                        return err;
                }
                const BoardUart &uart = board().uart;
                if (uart.tx == NoGpio || uart.rx == NoGpio) return Error::NotSupported;
                const IoUse uses[] = {{Io::pad(uart.tx), "console TX"},
                                      {Io::pad(uart.rx), "console RX"},
                                      {Io::instance(IoKind::Uart, uart.port), "console UART"}};
                auto [claim, err] = Io::claim("console", uses, 0, nullptr);
                if (err.isError()) return err;

                void *mem = Memory::alloc(MemSpace::Psram,
                                          sizeof(UartConsole) + UartConsole::TxBytes + UartConsole::RxBytes);
                if (mem == nullptr) return Error::NoMem;
                auto *rings = static_cast<uint8_t *>(mem) + sizeof(UartConsole);
                auto *console = ::new (mem)
                        UartConsole(uart.port, WritableByteSpan(rings, UartConsole::TxBytes),
                                    WritableByteSpan(rings + UartConsole::TxBytes, UartConsole::RxBytes), true);
                IoUartSetup setup;
                setup.tx = uart.tx;
                setup.rx = uart.rx;
                // Preserve boot messages already queued by IDF before resetting UART0.
                for (unsigned int i = 0; i < 20 && !uart_ll_is_tx_idle(UART_LL_GET_HW(uart.port)); ++i) Task::sleep(1);
                if (!uart_ll_is_tx_idle(UART_LL_GET_HW(uart.port))) {
                        console->~UartConsole();
                        Memory::free(mem);
                        return Error::Timeout;
                }
                err = console->start(setup);
                if (err.isError()) {
                        console->~UartConsole();
                        Memory::free(mem);
                        return err;
                }
                uartClaim.create(std::move(claim));
                active = console;
                Log::setSink(uartLog);
                return Error::Ok;
        }

        Console *instance() {
                return active;
        }

} // namespace SerialConsole

BMDS_NAMESPACE_END
