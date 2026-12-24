#include "dmesg.h"

#include <avr/pgmspace.h>

#include "hal_avr.h"

#define DMESG_BUFFER_SIZE 96U

static volatile char dmesg_buffer[DMESG_BUFFER_SIZE];
static volatile uint8_t dmesg_head;
static volatile uint8_t dmesg_count;
static uint8_t echo_output;

static void dmesg_append(char c) {
    uint8_t sreg = hal_irq_save();
    dmesg_buffer[dmesg_head] = c;
    dmesg_head++;
    if (dmesg_head == DMESG_BUFFER_SIZE) {
        dmesg_head = 0;
    }
    if (dmesg_count < DMESG_BUFFER_SIZE) {
        dmesg_count++;
    }
    hal_irq_restore(sreg);
    if (echo_output) {
        hal_uart_putc(c);
    }
}

void k_dmesg_echo(bool enabled) {
    echo_output = enabled ? 1U : 0U;
}

void k_dmesg_log_P(const char *text) {
    char c;
    while ((c = (char)pgm_read_byte(text++)) != '\0') {
        dmesg_append(c);
    }
}

void k_dmesg_log_num(uint16_t value) {
    char digits[5];
    uint8_t count = 0;

    if (value == 0) {
        dmesg_append('0');
        return;
    }
    while (value != 0) {
        digits[count++] = (char)('0' + (value % 10U));
        value /= 10U;
    }
    while (count > 0) {
        dmesg_append(digits[--count]);
    }
}

void k_dmesg_dump(void) {
    uint8_t sreg = hal_irq_save();
    uint8_t count = dmesg_count;
    uint8_t index = dmesg_head >= count
        ? (uint8_t)(dmesg_head - count)
        : (uint8_t)(DMESG_BUFFER_SIZE - count + dmesg_head);
    hal_irq_restore(sreg);

    if (count == 0) {
        hal_uart_putc('\n');
        return;
    }
    while (count-- > 0) {
        hal_uart_putc(dmesg_buffer[index++]);
        if (index == DMESG_BUFFER_SIZE) {
            index = 0;
        }
    }
    hal_uart_putc('\n');
}
