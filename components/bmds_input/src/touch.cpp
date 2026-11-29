/**
 * @file      touch.cpp
 * @copyright Jason Howard. All rights reserved.
 *
 * SPDX-License-Identifier: MIT
 * See LICENSE file in the project root folder for license information.
 *
 * GT911 register protocol and address selection follow Elecrow's V1.2 example:
 * https://github.com/Elecrow-RD/CrowPanel-Advanced-10.1inch-ESP32-P4-HMI-AI-Display-1024x600-IPS-Touch-Screen
 */

#include <utility>
#include <driver/gpio.h>
#include <esp_ldo_regulator.h>
#include <bmds/board.h>
#include <bmds/gt911report.h>
#include <bmds/i2cbus.h>
#include <bmds/input.h>
#include <bmds/io.h>
#include <bmds/log.h>
#include <bmds/semaphore.h>
#include <bmds/staticobject.h>
#include <bmds/task.h>
#include <bmds/touch.h>

BMDS_NAMESPACE_BEGIN

namespace {

        constexpr uint16_t ProductId = 0x8140;
        constexpr uint16_t TouchStatus = 0x814e;
        constexpr unsigned TimeoutMs = 100;
        constexpr unsigned RetryMs = 10;
        constexpr unsigned Attempts = 5;

        constinit StaticObject<Semaphore> wake;
        constinit StaticObject<Task>      worker;
        constinit StaticObject<IoClaim>   pins;
        constinit Gt911Report             tracker;
        I2cDevice                        *device = nullptr;
        esp_ldo_channel_handle_t          supply = nullptr;

        uint64_t pinMask(GpioNum gpio) {
                return gpio >= 0 && gpio < 64 ? 1ull << gpio : 0;
        }

        Error read(uint16_t reg, uint8_t *data, size_t size) {
                const uint8_t address[] = {uint8_t(reg >> 8), uint8_t(reg)};
                return device->writeRead(ByteSpan(address, sizeof(address)), WritableByteSpan(data, size), TimeoutMs);
        }

        Error clearStatus() {
                const uint8_t bytes[] = {uint8_t(TouchStatus >> 8), uint8_t(TouchStatus), 0};
                return device->write(ByteSpan(bytes, sizeof(bytes)), TimeoutMs);
        }

        Error sample() {
                uint8_t status = 0;
                Error   err = read(TouchStatus, &status, 1);
                if (err.isError()) return err;
                if ((status & 0x80) == 0) return Error::NotReady;
                const size_t count = status & 0x0f;
                uint8_t      points[Gt911Report::MaxPoints * Gt911Report::PointBytes] = {};
                if (count <= Gt911Report::MaxPoints && count != 0) {
                        err = read(TouchStatus + 1, points, count * Gt911Report::PointBytes);
                        if (err.isError()) return err;
                }
                err = clearStatus();
                if (err.isError()) return err;
                PointerEvent      event;
                const BoardTouch &touch = board().touch;
                err = tracker.decode(status, ByteSpan(points, sizeof(points)), touch.width, touch.height, event);
                if (err.isOk()) Input::touchPointer(event);
                return err == Error::NotReady ? Error::Ok : err;
        }

        void interruptFromIsr(void *) {
                wake->releaseFromIsr();
                return;
        }

        void run(void *) {
                for (;;) {
                        (void)wake->acquire(WaitForever);
                        Error err = Error::NotReady;
                        for (unsigned attempt = 0; attempt < Attempts; ++attempt) {
                                err = sample();
                                if (err.isOk() || err == Error::CorruptData) break;
                                if (attempt + 1 < Attempts) Task::sleep(RetryMs);
                        }
                        if (err.isError() && err != Error::NotReady) {
                                bmdsWarn("Touch: GT911 report: %s", err.desc());
                                PointerEvent event;
                                if (tracker.release(event).isOk()) Input::touchPointer(event);
                        }
                }
        }

        void resetPins(const BoardTouch &touch) {
                (void)gpio_reset_pin(static_cast<gpio_num_t>(touch.reset.gpio));
                (void)gpio_reset_pin(static_cast<gpio_num_t>(touch.interrupt.gpio));
                return;
        }

} // namespace

Error Touch::init() {
        const BoardTouch &touch = board().touch;
        if (touch.address == 0) return Error::Ok;
        if (pinMask(touch.reset.gpio) == 0 || pinMask(touch.interrupt.gpio) == 0 || touch.width == 0 ||
            touch.height == 0 || touch.ioLdo == NoLdo || (touch.address != 0x5d && touch.address != 0x14))
                return Error::Invalid;
        I2cBus *bus = I2cBus::bus(static_cast<size_t>(touch.i2c));
        if (bus == nullptr) return Error::NotReady;
        const IoUse uses[] = {{Io::pad(touch.reset.gpio), "touch reset"},
                              {Io::pad(touch.interrupt.gpio), "touch interrupt"}};
        auto [claim, err] = Io::claim("touch", uses, 0, nullptr);
        if (err.isError()) return err;
        esp_ldo_channel_config_t ldo = {};
        ldo.chan_id = touch.ioLdo;
        ldo.voltage_mv = touch.ioLdoMv;
        esp_err_t e = esp_ldo_acquire_channel(&ldo, &supply);
        if (e != ESP_OK) return Error::fromEspErr(e);
        const auto    reset = static_cast<gpio_num_t>(touch.reset.gpio);
        const auto    interrupt = static_cast<gpio_num_t>(touch.interrupt.gpio);
        gpio_config_t config = {};
        config.pin_bit_mask = pinMask(touch.reset.gpio) | pinMask(touch.interrupt.gpio);
        config.mode = GPIO_MODE_OUTPUT;
        e = gpio_set_level(reset, touch.reset.activeLow ? 0 : 1);
        if (e == ESP_OK) e = gpio_set_level(interrupt, touch.address == 0x14 ? 1 : 0);
        if (e == ESP_OK) e = gpio_config(&config);
        if (e == ESP_OK) {
                Task::sleep(10);
                e = gpio_set_level(reset, touch.reset.activeLow ? 1 : 0);
                Task::sleep(60);
        }
        if (e == ESP_OK) {
                config = {};
                config.pin_bit_mask = pinMask(touch.interrupt.gpio);
                config.mode = GPIO_MODE_INPUT;
                config.pull_up_en = GPIO_PULLUP_ENABLE;
                config.intr_type = GPIO_INTR_DISABLE;
                e = gpio_config(&config);
        }
        err = Error::fromEspErr(e);
        if (err.isOk()) {
                auto result = bus->device(touch.address, 0, TimeoutMs);
                err = result.error();
                if (err.isOk()) device = result.value();
        }
        uint8_t id[3] = {};
        if (err.isOk()) err = read(ProductId, id, sizeof(id));
        if (err.isOk() && (id[0] != '9' || id[1] != '1' || id[2] != '1')) err = Error::DeviceError;
        bool handler = false;
        if (err.isOk()) {
                wake.create(1, 0);
                e = gpio_install_isr_service(0);
                if (e == ESP_ERR_INVALID_STATE) e = ESP_OK;
                if (e == ESP_OK) e = gpio_isr_handler_add(interrupt, interruptFromIsr, nullptr);
                handler = e == ESP_OK;
                if (e == ESP_OK) e = gpio_set_intr_type(interrupt, GPIO_INTR_ANYEDGE);
                err = Error::fromEspErr(e);
        }
        if (err.isOk()) {
                Task::Config task;
                task.name = "touch";
                task.stackBytes = 3072;
                task.priority = 4;
                worker.create();
                err = worker->start(task, run, nullptr);
        }
        if (err.isOk()) {
                pins.create(std::move(claim));
                wake->release();
                bmdsInfo("Touch: GT911 at 0x%02x, %ux%u", touch.address, touch.width, touch.height);
                return Error::Ok;
        }
        if (handler) (void)gpio_isr_handler_remove(interrupt);
        resetPins(touch);
        const esp_err_t released = esp_ldo_release_channel(supply);
        supply = nullptr;
        if (released != ESP_OK) bmdsWarn("Touch: IO supply release failed: %s", esp_err_to_name(released));
        return err;
}

BMDS_NAMESPACE_END
