/*
 * EMS-ESP - https://github.com/emsesp/EMS-ESP32
 * Copyright (C) 2020-2026 The EMS-ESP authors and contributors
 * 
 * This program is free software: you can redistribute it and/or modify
 * it under the terms of the GNU General Public License as published by
 * the Free Software Foundation, either version 3 of the License, or
 * (at your option) any later version.
 *
 * This program is distributed in the hope that it will be useful,
 * but WITHOUT ANY WARRANTY; without even the implied warranty of
 * MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE.  See the
 * GNU General Public License for more details.
 *
 * You should have received a copy of the GNU General Public License
 * along with this program.  If not, see <http://www.gnu.org/licenses/>.
 */

// ESP32 UART port by @ArwedL and improved by @MichaelDvP. See https://github.com/emsesp/EMS-ESP/issues/380

#ifndef EMSESP_STANDALONE

#include "freertos/FreeRTOS.h"
#include "freertos/task.h"
#include "freertos/queue.h"
#include "freertos/idf_additions.h"
#include "esp_heap_caps.h"
#include "driver/uart.h"
#include "driver/gpio.h"
#include "hal/uart_ll.h"
#include "esp_rom_sys.h"
#include "soc/uart_reg.h"
#include "uart/emsuart_esp32.h"
#include "emsesp.h"

#include <atomic>

namespace emsesp {
uint8_t  EMSuart::last_tx_src_ = 0;
uint8_t  EMSuart::last_tx_len_ = 0;
uint32_t EMSuart::brk_missed_  = 0;

static QueueHandle_t uart_queue;
static uint8_t       tx_mode_     = EMS_TXMODE_INIT;
static uint32_t      inverse_mask = 0;
// set by stop(): bytes are still read so the count stays in step, but not passed on.
// Suspending the task instead could freeze it holding the log or Rx lock, and hang the upload that stopped it
static std::atomic<bool> stopped_{false};

// receive task, wait for break and call incoming_telegram
void EMSuart::uart_event_task(void * pvParameters) {
    uart_event_t event;
    uint8_t      telegram[UART_HW_FIFO_LEN(EMSUART_NUM) + 1]; // same size as in driver_install
    uint8_t      length = 0;

    while (1) {
        // Waiting for UART event.
        if (xQueueReceive(uart_queue, (void *)&event, portMAX_DELAY)) {
            if (event.type == UART_DATA) {
                length += event.size;
            } else if (event.type == UART_BREAK) {
                // read buffer up to break
                uart_read_bytes(EMSUART_NUM, telegram, length, portMAX_DELAY);
                if (stopped_) {
                    // discard
                } else if (length == 2 || (length >= 6 && length <= EMS_MAXBUFFERSIZE)) {
                    EMSESP::incoming_telegram(telegram, (uint8_t)(length - 1));
                } else if (length > 2) {
                    EMSESP::dropped_telegram(telegram, (uint8_t)(length - 1));
                }

                length = 0;
            } else if (event.type == UART_BUFFER_FULL) {
                uart_flush_input(EMSUART_NUM);
                if (!stopped_) {
                    EMSESP::dropped_telegram(nullptr, length);
                }
                length = 0;
            }
        }
    }
}

// initialize UART driver
void EMSuart::start(const uint8_t tx_mode, const uint8_t rx_gpio, const uint8_t tx_gpio) {
    if (tx_mode_ == EMS_TXMODE_INIT) {
        uart_config_t uart_config = {.baud_rate           = EMSUART_BAUD,
                                     .data_bits           = UART_DATA_8_BITS,
                                     .parity              = UART_PARITY_DISABLE,
                                     .stop_bits           = UART_STOP_BITS_1,
                                     .flow_ctrl           = UART_HW_FLOWCTRL_DISABLE,
                                     .rx_flow_ctrl_thresh = 0};
#if !CONFIG_IDF_TARGET_ESP32C6
        uart_config.source_clk = UART_SCLK_APB; // the C6 has no APB clock source
#endif
#if defined(EMSUART_RX_INVERT)
        inverse_mask |= UART_SIGNAL_RXD_INV;
#endif
#if defined(EMSUART_TX_INVERT)
        inverse_mask |= UART_SIGNAL_TXD_INV;
#endif
        uart_param_config(EMSUART_NUM, &uart_config);
        // IDF 5 uart_set_pin() no longer selects the GPIO function on the Rx pad when routing via the GPIO matrix.
        // Pins that boot with another IO_MUX function (e.g. GPIO43/44 = UART0 on S3, JTAG pins) would never see the signal.
        gpio_reset_pin((gpio_num_t)rx_gpio);
        uart_set_pin(EMSUART_NUM, tx_gpio, rx_gpio, UART_PIN_NO_CHANGE, UART_PIN_NO_CHANGE);
        gpio_pullup_en((gpio_num_t)rx_gpio); // IDF 5 no longer enables the Rx pull-up, some custom interfaces rely on it
        uart_set_line_inverse(EMSUART_NUM, inverse_mask);
        uart_driver_install(EMSUART_NUM,
                            UART_HW_FIFO_LEN(EMSUART_NUM) + 1,
                            0,
                            UART_HW_FIFO_LEN(EMSUART_NUM) + 3,
                            &uart_queue,
                            0); // buffer must be > fifo, queue can hold data+break+overflow message
        uart_set_rx_full_threshold(EMSUART_NUM, 1);
        uart_set_rx_timeout(EMSUART_NUM, 0); // disable

        // note esp32s3 crashes with 2k stacksize, stack overflow here sometimes wipes settingsfiles.
#if defined(CONFIG_FREERTOS_UNICORE) || (EMSESP_UART_RUNNING_CORE < 0)
        const BaseType_t core = tskNO_AFFINITY;
#else
        const BaseType_t core = EMSESP_UART_RUNNING_CORE;
#endif
        bool created = false;
#if CONFIG_FREERTOS_TASK_CREATE_ALLOW_EXT_MEM || CONFIG_SPIRAM_ALLOW_STACK_EXTERNAL_MEMORY
        // stack in PSRAM to save internal heap (M15). Nothing on this task may write flash (IDF asserts with a PSRAM stack):
        // it only queues telegrams, answers on the bus and logs. The task is never deleted
        created = xTaskCreatePinnedToCoreWithCaps(
                      uart_event_task, "uart_event_task", EMSESP_UART_STACKSIZE, NULL, EMSESP_UART_PRIORITY, NULL, core, MALLOC_CAP_SPIRAM | MALLOC_CAP_8BIT)
                  == pdPASS;
#endif
        if (!created) {
            xTaskCreatePinnedToCore(uart_event_task, "uart_event_task", EMSESP_UART_STACKSIZE, NULL, EMSESP_UART_PRIORITY, NULL, core);
        }
    } else {
        gpio_reset_pin((gpio_num_t)rx_gpio);
        uart_set_pin(EMSUART_NUM, tx_gpio, rx_gpio, UART_PIN_NO_CHANGE, UART_PIN_NO_CHANGE);
        gpio_pullup_en((gpio_num_t)rx_gpio);
    }

    tx_mode_ = tx_mode;
    stopped_ = false;
    uart_enable_intr_mask(EMSUART_NUM, UART_BRK_DET_INT_ENA | UART_RXFIFO_FULL_INT_ENA);
}

// Stop, disable interrupt
void EMSuart::stop() {
    if (tx_mode_ != EMS_TXMODE_INIT) { // only call after driver initialisation
        stopped_ = true;
        uart_disable_intr_mask(EMSUART_NUM, UART_BRK_DET_INT_ENA | UART_RXFIFO_FULL_INT_ENA);
    }
};

// generate <BRK> by inverting tx. IRAM, an inline register write and the ROM delay, so a flash cache miss can't stretch the <BRK>
void IRAM_ATTR EMSuart::uart_gen_break(uint32_t length_us) {
    portMUX_TYPE mux = portMUX_INITIALIZER_UNLOCKED;
    portENTER_CRITICAL(&mux);
    uart_ll_inverse_signal(UART_LL_GET_HW(EMSUART_NUM), UART_SIGNAL_TXD_INV ^ inverse_mask);
    esp_rom_delay_us(length_us);
    uart_ll_inverse_signal(UART_LL_GET_HW(EMSUART_NUM), inverse_mask);
    portEXIT_CRITICAL(&mux);
}

// busy-wait until Rx holds `want` bytes, false on timeout. Only the UART task sends, so nothing reads Rx meanwhile
static bool wait_rx(const size_t want, uint16_t timeoutcnt) {
    size_t rx;
    do {
        delayMicroseconds(EMSUART_TX_BUSY_WAIT);
        uart_get_buffered_data_len(EMSUART_NUM, &rx);
    } while ((rx < want) && (--timeoutcnt));
    return rx >= want;
}

// the bus master echoes our <BRK> after it ends. If it doesn't, no device sees the end of what we sent (#3549).
// The echoed <BRK> arrives as a 0x00 byte after the echo of every byte we sent, so wait until Rx holds all of them
// (rx_want) and count the misses. A late echo of our last byte can't be taken for the <BRK> this way.
// Not repeated: once missed, the master ignores a second <BRK> and waits for its timeout anyway.
// Not for hardware mode, there the bytes go out without waiting for their echo
void EMSuart::send_break(const uint32_t length_us, const size_t rx_want) {
    uart_gen_break(length_us);
    // the echo takes about one <BRK> length, wait twice that
    if (!wait_rx(rx_want, 2 * length_us / EMSUART_TX_BUSY_WAIT)) {
        brk_missed_++;
    }
}

// Send data to Tx line, ending with a <BRK>
// buf contains the CRC and len is #bytes including the CRC
// returns code, 1=success
uint8_t EMSuart::transmit(const uint8_t * buf, const uint8_t len) {
    if (len == 0 || len >= EMS_MAXBUFFERSIZE) {
        return EMS_TX_STATUS_ERR;
    }

    // TXMODE is OFF
    if (tx_mode_ == EMS_TXMODE_OFF) {
        return EMS_TX_STATUS_OK;
    }

    last_tx_src_ = len < 4 ? 0 : buf[0]; // update last tx source
    last_tx_len_ = len;

    // TXMODE is hardware controlled mode
    if (tx_mode_ == EMS_TXMODE_HW) {
        uart_write_bytes(EMSUART_NUM, buf, len);
        uart_wait_tx_done(EMSUART_NUM, pdMS_TO_TICKS(50));
        delayMicroseconds(EMSUART_TX_BRK_GAP);
        uart_gen_break(EMSUART_TX_BRK_EMS);
        return EMS_TX_STATUS_OK;
    }

    size_t rx_start; // echoes are counted from here
    uart_get_buffered_data_len(EMSUART_NUM, &rx_start);

    // Auto: EMS+ if boiler monitor 0xE4 seen (is_ems2), else HT3 address mask, else EMS.
    // Do not key off extended telegrams alone - Junkers HT3 uses those too (#3283, #3245).
    auto tx_mode = tx_mode_ != EMS_TXMODE_AUTO ? tx_mode_ : EMSbus::is_ems2() ? EMS_TXMODE_EMSPLUS : EMSbus::is_ht3() ? EMS_TXMODE_HT3 : EMS_TXMODE_EMS;

    // TXMODE is EMS+ with long delay, and like EMS a wait for an echo that is still late after it (busy master, #3549)
    // no echo: the master has lost us, end with the <BRK> and report the send as failed
    if (tx_mode == EMS_TXMODE_EMSPLUS) {
        bool    echoed = true;
        uint8_t sent   = 0;
        while (echoed && sent < len) {
            uart_write_bytes(EMSUART_NUM, &buf[sent++], 1);
            delayMicroseconds(EMSUART_TX_WAIT_PLUS);
            echoed = wait_rx(rx_start + sent, EMSUART_TX_TIMEOUT);
        }

        send_break(EMSUART_TX_BRK_PLUS, rx_start + sent + 1);
        return echoed ? EMS_TX_STATUS_OK : EMS_TX_STATUS_ERR;
    }

    // TXMODE is HT3 with 7 bittimes delay
    if (tx_mode == EMS_TXMODE_HT3) {
        for (uint8_t i = 0; i < len; i++) {
            uart_write_bytes(EMSUART_NUM, &buf[i], 1);
            delayMicroseconds(EMSUART_TX_WAIT_HT3);
        }

        send_break(EMSUART_TX_BRK_HT3, rx_start + len + 1);
        return EMS_TX_STATUS_OK;
    }

    // TXMODE default: wait for the echo after each byte, sending on before it arrives makes the master miss the <BRK> (#3549)
    // no echo: the master has lost us, end with the <BRK> and report the send as failed
    bool    echoed = true;
    uint8_t sent   = 0;
    while (echoed && sent < len) {
        uart_write_bytes(EMSUART_NUM, &buf[sent++], 1);
        echoed = wait_rx(rx_start + sent, EMSUART_TX_TIMEOUT);
    }

    delayMicroseconds(EMSUART_TX_BRK_GAP);
    send_break(EMSUART_TX_BRK_EMS, rx_start + sent + 1);
    return echoed ? EMS_TX_STATUS_OK : EMS_TX_STATUS_ERR;
}

} // namespace emsesp

#endif
