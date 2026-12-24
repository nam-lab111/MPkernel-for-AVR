#ifndef DMESG_H
#define DMESG_H

#include <stdbool.h>
#include <stdint.h>

void k_dmesg_log_P(const char *text);
void k_dmesg_log_num(uint16_t value);
void k_dmesg_echo(bool enabled);
void k_dmesg_dump(void);

#endif
