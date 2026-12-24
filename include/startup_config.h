#ifndef STARTUP_CONFIG_H
#define STARTUP_CONFIG_H

#include <stdbool.h>
#include <stdint.h>

/*
 * EEPROM bytes 0..63 are reserved for startup overrides. They correspond to
 * SRAM blocks permanently reserved for the kernel and are not block metadata.
 */
#define STARTUP_CONFIG_EEPROM_BASE  0U
#define STARTUP_CONFIG_EEPROM_BYTES 64U

bool startup_config_is_disabled(uint16_t service_id);
bool startup_config_set_disabled(uint16_t service_id, bool disabled);

#endif
