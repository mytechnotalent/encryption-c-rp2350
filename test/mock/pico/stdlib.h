/**
 * FILE: stdlib.h
 *
 * DESCRIPTION:
 * Host mock header for Pico SDK stdlib and hardware abstractions.
 *
 * BRIEF:
 * Pico SDK mock for native unit testing.
 *
 * AUTHOR: Kevin Thomas
 * DATE: September 2026
 */

#ifndef MOCK_PICO_STDLIB_H
#define MOCK_PICO_STDLIB_H

#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>
#include <stdio.h>
#include <string.h>

/**
 * @brief Unsigned integer shorthand matching Pico SDK convention.
 */
typedef unsigned int uint;

/**
 * @brief Direction constant for GPIO output mode.
 */
#define GPIO_OUT true

/**
 * @brief Direction constant for GPIO input mode.
 */
#define GPIO_IN false

/**
 * @brief Return code from getchar_timeout_us when no input is ready.
 */
#define PICO_ERROR_TIMEOUT (-1)

/**
 * @brief Maximum GPIO pin count tracked by mock.
 */
#define MOCK_MAX_GPIOS 32u

/**
 * @brief Capacity of mock UART transmit and receive ring buffers.
 */
#define MOCK_UART_BUF_SIZE 2048u

/**
 * @brief Recorded GPIO output levels.
 */
static int s_mock_gpio_levels[MOCK_MAX_GPIOS];

/**
 * @brief Recorded GPIO directions.
 */
static bool s_mock_gpio_dirs[MOCK_MAX_GPIOS];

/**
 * @brief Mock UART transmitted bytes.
 */
static char s_mock_tx_buf[MOCK_UART_BUF_SIZE];

/**
 * @brief Number of bytes currently in mock UART transmit buffer.
 */
static size_t s_mock_tx_len;

/**
 * @brief Mock UART incoming bytes buffer for getchar_timeout_us.
 */
static char s_mock_rx_buf[MOCK_UART_BUF_SIZE];

/**
 * @brief Total length of incoming bytes in mock UART receive buffer.
 */
static size_t s_mock_rx_len;

/**
 * @brief Current read index in mock UART receive buffer.
 */
static size_t s_mock_rx_pos;

/**
 * @brief Reset mock GPIO pin states.
 *
 * @param void No parameters.
 * @return void
 */
static inline void mock_gpio_reset(void) {
    size_t i;
    for (i = 0u; i < MOCK_MAX_GPIOS; ++i) {
        s_mock_gpio_levels[i] = 0;
        s_mock_gpio_dirs[i] = false;
    }
}

/**
 * @brief Reset mock UART transmit and receive buffers.
 *
 * @param void No parameters.
 * @return void
 */
static inline void mock_uart_reset(void) {
    s_mock_tx_len = 0u;
    s_mock_rx_len = 0u;
    s_mock_rx_pos = 0u;
    memset(s_mock_tx_buf, 0, sizeof(s_mock_tx_buf));
    memset(s_mock_rx_buf, 0, sizeof(s_mock_rx_buf));
}

/**
 * @brief Reset all mock GPIO and UART state.
 *
 * @param void No parameters.
 * @return void
 */
static inline void mock_reset_all(void) {
    mock_gpio_reset();
    mock_uart_reset();
}

/**
 * @brief Query current mock GPIO output state.
 *
 * @param gpio Pin number to inspect.
 * @return int Recorded pin level (0 or 1), or -1 if invalid pin.
 */
static inline int mock_gpio_get(uint gpio) {
    if (gpio >= MOCK_MAX_GPIOS) {
        return -1;
    }
    return s_mock_gpio_levels[gpio];
}

/**
 * @brief Copy transmitted UART bytes into a caller buffer.
 *
 * @param buf Destination buffer.
 * @param max_len Maximum bytes to copy.
 * @return size_t Number of bytes copied.
 */
static inline size_t mock_uart_get_tx(char *buf, size_t max_len) {
    size_t copy_len;
    if (buf == NULL || max_len == 0u) {
        return 0u;
    }
    copy_len = (s_mock_tx_len < max_len) ? s_mock_tx_len : max_len;
    memcpy(buf, s_mock_tx_buf, copy_len);
    return copy_len;
}

/**
 * @brief Prime the mock UART receive buffer with test characters.
 *
 * @param input Input string of characters to supply to getchar_timeout_us.
 * @param len Number of characters in input.
 * @return void
 */
static inline void mock_uart_set_rx(const char *input, size_t len) {
    size_t copy_len;
    s_mock_rx_pos = 0u;
    if (input == NULL || len == 0u) {
        s_mock_rx_len = 0u;
        return;
    }
    copy_len = (len < MOCK_UART_BUF_SIZE) ? len : MOCK_UART_BUF_SIZE;
    memcpy(s_mock_rx_buf, input, copy_len);
    s_mock_rx_len = copy_len;
}

/**
 * @brief Mock implementation of gpio_init.
 *
 * @param gpio Pin number being initialized.
 * @return void
 */
static inline void gpio_init(uint gpio) {
    if (gpio < MOCK_MAX_GPIOS) {
        s_mock_gpio_levels[gpio] = 0;
        s_mock_gpio_dirs[gpio] = false;
    }
}

/**
 * @brief Mock implementation of gpio_set_dir.
 *
 * @param gpio Pin number.
 * @param out True for output, false for input.
 * @return void
 */
static inline void gpio_set_dir(uint gpio, bool out) {
    if (gpio < MOCK_MAX_GPIOS) {
        s_mock_gpio_dirs[gpio] = out;
    }
}

/**
 * @brief Mock implementation of gpio_put.
 *
 * @param gpio Pin number.
 * @param value Output level (0 or 1).
 * @return void
 */
static inline void gpio_put(uint gpio, bool value) {
    if (gpio < MOCK_MAX_GPIOS) {
        s_mock_gpio_levels[gpio] = value ? 1 : 0;
    }
}

/**
 * @brief Mock implementation of putchar_raw.
 *
 * @param ch Character to emit over UART.
 * @return void
 */
static inline void putchar_raw(int ch) {
    if (s_mock_tx_len + 1u < MOCK_UART_BUF_SIZE) {
        s_mock_tx_buf[s_mock_tx_len] = (char)ch;
        s_mock_tx_len += 1u;
    }
}

/**
 * @brief Mock implementation of getchar_timeout_us.
 *
 * @param timeout Timeout in microseconds (unused in host mock).
 * @return int Next buffered character or PICO_ERROR_TIMEOUT.
 */
static inline int getchar_timeout_us(uint32_t timeout) {
    (void)timeout;
    if (s_mock_rx_pos < s_mock_rx_len) {
        int ch = (unsigned char)s_mock_rx_buf[s_mock_rx_pos];
        s_mock_rx_pos += 1u;
        return ch;
    }
    return PICO_ERROR_TIMEOUT;
}

/**
 * @brief Mock implementation of tight_loop_contents.
 *
 * @param void No parameters.
 * @return void
 */
static inline void tight_loop_contents(void) {
}

/**
 * @brief Mock implementation of stdio_init_all.
 *
 * @param void No parameters.
 * @return void
 */
static inline void stdio_init_all(void) {
}

#endif // MOCK_PICO_STDLIB_H
