#include "startup_config.h"

#include "hal_avr.h"

#define CONFIG_COMMIT_MARKER 0xA5U
#define CONFIG_MAGIC         0x4BU
#define CONFIG_VERSION       0x01U
#define CONFIG_HEADER_SIZE   4U
#define CONFIG_RECORD_SIZE   4U
#define CONFIG_RECORD_MARKER 0xC7U
#define CONFIG_RECORD_CHECK  0x5AU
#define CONFIG_SLOT_COUNT \
    ((STARTUP_CONFIG_EEPROM_BYTES - CONFIG_HEADER_SIZE) / CONFIG_RECORD_SIZE)

static uint16_t record_address(uint8_t slot) {
    return STARTUP_CONFIG_EEPROM_BASE + CONFIG_HEADER_SIZE +
           ((uint16_t)slot * CONFIG_RECORD_SIZE);
}

static bool config_header_valid(void) {
    uint8_t magic = hal_eeprom_read_byte(STARTUP_CONFIG_EEPROM_BASE + 1U);
    uint8_t version = hal_eeprom_read_byte(STARTUP_CONFIG_EEPROM_BASE + 2U);
    uint8_t checksum = hal_eeprom_read_byte(STARTUP_CONFIG_EEPROM_BASE + 3U);
    return hal_eeprom_read_byte(STARTUP_CONFIG_EEPROM_BASE) == CONFIG_COMMIT_MARKER &&
           magic == CONFIG_MAGIC &&
           version == CONFIG_VERSION &&
           checksum == (uint8_t)(magic ^ version ^ 0x6DU);
}

static void initialize_config(void) {
    hal_eeprom_update_byte(STARTUP_CONFIG_EEPROM_BASE, 0);
    for (uint8_t slot = 0; slot < CONFIG_SLOT_COUNT; slot++) {
        hal_eeprom_update_byte(record_address(slot), 0);
    }
    hal_eeprom_update_byte(STARTUP_CONFIG_EEPROM_BASE + 1U, CONFIG_MAGIC);
    hal_eeprom_update_byte(STARTUP_CONFIG_EEPROM_BASE + 2U, CONFIG_VERSION);
    hal_eeprom_update_byte(STARTUP_CONFIG_EEPROM_BASE + 3U,
                           (uint8_t)(CONFIG_MAGIC ^ CONFIG_VERSION ^ 0x6DU));
    hal_eeprom_update_byte(STARTUP_CONFIG_EEPROM_BASE, CONFIG_COMMIT_MARKER);
}

static bool read_record(uint8_t slot, uint16_t *service_id) {
    uint16_t address = record_address(slot);
    uint8_t marker = hal_eeprom_read_byte(address);
    uint8_t low = hal_eeprom_read_byte(address + 1U);
    uint8_t high = hal_eeprom_read_byte(address + 2U);
    uint8_t checksum = hal_eeprom_read_byte(address + 3U);

    if (marker != CONFIG_RECORD_MARKER ||
        checksum != (uint8_t)(low ^ high ^ CONFIG_RECORD_CHECK)) {
        return false;
    }
    *service_id = ((uint16_t)high << 8) | low;
    return true;
}

bool startup_config_is_disabled(uint16_t service_id) {
    if (!config_header_valid()) {
        return false;
    }

    for (uint8_t slot = 0; slot < CONFIG_SLOT_COUNT; slot++) {
        uint16_t stored_id;
        if (read_record(slot, &stored_id) && stored_id == service_id) {
            return true;
        }
    }
    return false;
}

bool startup_config_set_disabled(uint16_t service_id, bool disabled) {
    if (!config_header_valid()) {
        initialize_config();
    }
    if (!config_header_valid()) {
        return false;
    }

    uint8_t existing_slot = UINT8_MAX;
    uint8_t free_slot = UINT8_MAX;
    for (uint8_t slot = 0; slot < CONFIG_SLOT_COUNT; slot++) {
        uint16_t stored_id;
        if (read_record(slot, &stored_id)) {
            if (stored_id == service_id) {
                existing_slot = slot;
                break;
            }
        } else if (free_slot == UINT8_MAX) {
            free_slot = slot;
        }
    }

    if (!disabled) {
        if (existing_slot != UINT8_MAX) {
            uint16_t address = record_address(existing_slot);
            hal_eeprom_update_byte(address, 0);
            return hal_eeprom_read_byte(address) != CONFIG_RECORD_MARKER;
        }
        return true;
    }
    if (existing_slot != UINT8_MAX) {
        return true;
    }
    if (free_slot == UINT8_MAX) {
        return false;
    }

    uint16_t address = record_address(free_slot);
    uint8_t low = (uint8_t)service_id;
    uint8_t high = (uint8_t)(service_id >> 8);
    hal_eeprom_update_byte(address, 0);
    hal_eeprom_update_byte(address + 1U, low);
    hal_eeprom_update_byte(address + 2U, high);
    hal_eeprom_update_byte(address + 3U,
                           (uint8_t)(low ^ high ^ CONFIG_RECORD_CHECK));
    hal_eeprom_update_byte(address, CONFIG_RECORD_MARKER);
    return startup_config_is_disabled(service_id);
}
