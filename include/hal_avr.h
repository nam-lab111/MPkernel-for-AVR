#ifndef HAL_AVR_H
#define HAL_AVR_H

#include <avr/io.h>
#include <avr/interrupt.h>
#include <stdint.h>

#ifndef F_CPU
#define F_CPU 16000000UL
#endif

#if defined(__AVR_3_BYTE_PC__) || defined(__AVR_ATmega2560__)
    #define HAL_PC_BYTES        3U
#else
    #define HAL_PC_BYTES        2U
#endif

#define HAL_SRAM_START_ADDR     ((uint16_t)RAMSTART)
#define HAL_SRAM_SIZE_BYTES     (RAMEND - RAMSTART + 1UL)
#define HAL_SRAM_TOTAL_CELLS    (HAL_SRAM_SIZE_BYTES >> 1)
#define HAL_EEPROM_SIZE_BYTES   (E2END + 1UL)
#define HAL_SYSTICK_VECTOR      TIMER0_OVF_vect
#define HAL_SYSTICK_COUNTER     TCNT0
#define HAL_OSCCAL_REG          OSCCAL
#define HAL_RESET_POR_BIT       PORF
#define HAL_RESET_EXTERNAL_BIT  EXTRF
#define HAL_RESET_BROWNOUT_BIT  BORF
#define HAL_RESET_WATCHDOG_BIT  WDRF
#define HAL_TWI_ENABLE_BIT      TWEN
#define HAL_TWI_INTERRUPT_BIT   TWINT
#define HAL_TWI_START_BIT       TWSTA
#define HAL_TWI_STOP_BIT        TWSTO
#define HAL_TWI_ACK_BIT         TWEA
#define HAL_TWI_STATUS_MASK     0xF8U

#if defined(__AVR_ATmega32__) || defined(__AVR_ATmega32A__) || defined(__AVR_ATmega16__)
    #if defined(__AVR_ATmega16__)
        #define HAL_BOARD_NAME  "ATmega16"
    #else
        #define HAL_BOARD_NAME  "ATmega32A"
    #endif
    // UART
    #define HAL_UBRRH           UBRRH
    #define HAL_UBRRL           UBRRL
    #define HAL_UCSRA           UCSRA
    #define HAL_UCSRB           UCSRB
    #define HAL_UCSRC           UCSRC
    #define HAL_UDR             UDR
    #define HAL_RXC_BIT         RXC
    #define HAL_UDRE_BIT        UDRE
    #define HAL_TXEN_BIT        TXEN
    #define HAL_RXEN_BIT        RXEN
    #define HAL_UCSZ_INIT       ((1 << URSEL) | (1 << UCSZ1) | (1 << UCSZ0))
    #define HAL_TIMSK0          TIMSK
    #define HAL_TCCR0_INIT()    do { TCCR0 = (1 << CS01) | (1 << CS00); } while(0)
    #define HAL_EE_BUSY_BIT     EEWE
    #define HAL_EE_MASTER_BIT   EEMWE
    #define HAL_EE_WRITE_BIT    EEWE
    #define HAL_RESET_CAUSE_REG MCUCSR
    #define HAL_WDT_CONTROL_REG WDTCR
    #define HAL_WDT_CHANGE_BIT  WDTOE
    #define HAL_SPI_DDR         DDRB
    #define HAL_SPI_PORT        PORTB
    #define HAL_SPI_SS          PB4
    #define HAL_SPI_MOSI        PB5
    #define HAL_SPI_MISO        PB6
    #define HAL_SPI_SCK         PB7
    #define HAL_SPI_RESERVED_MASK 0xF0U
    #define HAL_I2C_PORT        PORTC
    #define HAL_I2C_SCL         PC0
    #define HAL_I2C_SDA         PC1
    #define HAL_GPIO_PORTA_VALID_MASK 0xFFU
    #define HAL_GPIO_PORTA_RESERVED_MASK 0x00U
    #define HAL_GPIO_PORTB_VALID_MASK 0xFFU
    #define HAL_GPIO_PORTB_RESERVED_MASK 0xF0U
    #define HAL_GPIO_PORTC_VALID_MASK 0xFFU
    #define HAL_GPIO_PORTC_RESERVED_MASK 0x3FU
    #define HAL_GPIO_PORTD_VALID_MASK 0xFFU
    #define HAL_GPIO_PORTD_RESERVED_MASK 0x03U
    #define HAL_GPIO_PORTD_LED1_MASK (1U << PD7)
    #define HAL_GPIO_PORTD_LED2_MASK (1U << PD6)
    #define HAL_LED_PIN_MASK    0x01U

#elif defined(__AVR_ATmega328P__) || defined(__AVR_ATmega328__)
    #define HAL_BOARD_NAME      "Arduino Uno/Nano (ATmega328P)"
    #define HAL_UBRRH           UBRR0H
    #define HAL_UBRRL           UBRR0L
    #define HAL_UCSRA           UCSR0A
    #define HAL_UCSRB           UCSR0B
    #define HAL_UCSRC           UCSR0C
    #define HAL_UDR             UDR0
    #define HAL_RXC_BIT         RXC0
    #define HAL_UDRE_BIT        UDRE0
    #define HAL_TXEN_BIT        TXEN0
    #define HAL_RXEN_BIT        RXEN0
    #define HAL_UCSZ_INIT       ((1 << UCSZ01) | (1 << UCSZ00))
    #define HAL_TIMSK0          TIMSK0
    #define HAL_TCCR0_INIT()    do { TCCR0B = (1 << CS01) | (1 << CS00); } while(0)
    #define HAL_EE_BUSY_BIT     EEPE
    #define HAL_EE_MASTER_BIT   EEMPE
    #define HAL_EE_WRITE_BIT    EEPE
    #define HAL_RESET_CAUSE_REG MCUSR
    #define HAL_WDT_CONTROL_REG WDTCSR
    #define HAL_WDT_CHANGE_BIT  WDCE
    #define HAL_SPI_DDR         DDRB
    #define HAL_SPI_PORT        PORTB
    #define HAL_SPI_SS          PB2
    #define HAL_SPI_MOSI        PB3
    #define HAL_SPI_MISO        PB4
    #define HAL_SPI_SCK         PB5
    #define HAL_SPI_RESERVED_MASK 0x3CU
    #define HAL_I2C_PORT        PORTC
    #define HAL_I2C_SCL         PC5
    #define HAL_I2C_SDA         PC4
    #define HAL_GPIO_PORTB_VALID_MASK 0xFFU
    #define HAL_GPIO_PORTB_RESERVED_MASK 0xFCU
    #define HAL_GPIO_PORTC_VALID_MASK 0x3FU
    #define HAL_GPIO_PORTC_RESERVED_MASK 0x30U
    #define HAL_GPIO_PORTD_VALID_MASK 0xFFU
    #define HAL_GPIO_PORTD_RESERVED_MASK 0x03U
    #define HAL_GPIO_PORTD_LED1_MASK (1U << PD7)
    #define HAL_GPIO_PORTD_LED2_MASK (1U << PD6)
    #define HAL_LED_PIN_MASK    0x01U 
#elif defined(__AVR_ATmega2560__)
    #define HAL_BOARD_NAME      "Arduino Mega 2560 (ATmega2560)"
    #define HAL_UBRRH           UBRR0H
    #define HAL_UBRRL           UBRR0L
    #define HAL_UCSRA           UCSR0A
    #define HAL_UCSRB           UCSR0B
    #define HAL_UCSRC           UCSR0C
    #define HAL_UDR             UDR0
    #define HAL_RXC_BIT         RXC0
    #define HAL_UDRE_BIT        UDRE0
    #define HAL_TXEN_BIT        TXEN0
    #define HAL_RXEN_BIT        RXEN0
    #define HAL_UCSZ_INIT       ((1 << UCSZ01) | (1 << UCSZ00))
    #define HAL_TIMSK0          TIMSK0
    #define HAL_TCCR0_INIT()    do { TCCR0B = (1 << CS01) | (1 << CS00); } while(0)
    #define HAL_EE_BUSY_BIT     EEPE
    #define HAL_EE_MASTER_BIT   EEMPE
    #define HAL_EE_WRITE_BIT    EEPE
    #define HAL_RESET_CAUSE_REG MCUSR
    #define HAL_WDT_CONTROL_REG WDTCSR
    #define HAL_WDT_CHANGE_BIT  WDCE
    #define HAL_SPI_DDR         DDRB
    #define HAL_SPI_PORT        PORTB
    #define HAL_SPI_SS          PB0
    #define HAL_SPI_MOSI        PB2
    #define HAL_SPI_MISO        PB3
    #define HAL_SPI_SCK         PB1
    #define HAL_SPI_RESERVED_MASK 0x0FU
    #define HAL_I2C_PORT        PORTD
    #define HAL_I2C_SCL         PD0
    #define HAL_I2C_SDA         PD1
    #define HAL_GPIO_PORTA_VALID_MASK 0xFFU
    #define HAL_GPIO_PORTA_RESERVED_MASK 0x00U
    #define HAL_GPIO_PORTB_VALID_MASK 0xFFU
    #define HAL_GPIO_PORTB_RESERVED_MASK 0x0FU
    #define HAL_GPIO_PORTC_VALID_MASK 0xFFU
    #define HAL_GPIO_PORTC_RESERVED_MASK 0x00U
    #define HAL_GPIO_PORTD_VALID_MASK 0xFFU
    #define HAL_GPIO_PORTD_RESERVED_MASK 0x03U
    #define HAL_GPIO_PORTD_LED1_MASK (1U << PD7)
    #define HAL_GPIO_PORTD_LED2_MASK (1U << PD6)
    #define HAL_GPIO_PORTE_VALID_MASK 0xFFU
    #define HAL_GPIO_PORTE_RESERVED_MASK 0x03U
    #define HAL_GPIO_PORTF_VALID_MASK 0xFFU
    #define HAL_GPIO_PORTF_RESERVED_MASK 0xF0U
    #define HAL_GPIO_PORTG_VALID_MASK 0x3FU
    #define HAL_GPIO_PORTG_RESERVED_MASK 0x00U
    #define HAL_GPIO_PORTH_VALID_MASK 0x7FU
    #define HAL_GPIO_PORTH_RESERVED_MASK 0x00U
    #define HAL_GPIO_PORTJ_VALID_MASK 0x7FU
    #define HAL_GPIO_PORTJ_RESERVED_MASK 0x00U
    #define HAL_GPIO_PORTK_VALID_MASK 0xFFU
    #define HAL_GPIO_PORTK_RESERVED_MASK 0x00U
    #define HAL_GPIO_PORTL_VALID_MASK 0xFFU
    #define HAL_GPIO_PORTL_RESERVED_MASK 0x00U
    #define HAL_LED_PIN_MASK    0x80U // D13 (PB7 trên Mega 2560)
#elif defined(__AVR_ATmega1284P__) || defined(__AVR_ATmega1284__)
    #define HAL_BOARD_NAME      "ATmega1284/P"
    #define HAL_UBRRH           UBRR0H
    #define HAL_UBRRL           UBRR0L
    #define HAL_UCSRA           UCSR0A
    #define HAL_UCSRB           UCSR0B
    #define HAL_UCSRC           UCSR0C
    #define HAL_UDR             UDR0
    #define HAL_RXC_BIT         RXC0
    #define HAL_UDRE_BIT        UDRE0
    #define HAL_TXEN_BIT        TXEN0
    #define HAL_RXEN_BIT        RXEN0
    #define HAL_UCSZ_INIT       ((1 << UCSZ01) | (1 << UCSZ00))
    #define HAL_TIMSK0          TIMSK0
    #define HAL_TCCR0_INIT()    do { TCCR0B = (1 << CS01) | (1 << CS00); } while(0)
    #define HAL_EE_BUSY_BIT     EEPE
    #define HAL_EE_MASTER_BIT   EEMPE
    #define HAL_EE_WRITE_BIT    EEPE
    #define HAL_RESET_CAUSE_REG MCUSR
    #define HAL_WDT_CONTROL_REG WDTCSR
    #define HAL_WDT_CHANGE_BIT  WDCE
    #define HAL_SPI_DDR         DDRB
    #define HAL_SPI_PORT        PORTB
    #define HAL_SPI_SS          PB4
    #define HAL_SPI_MOSI        PB5
    #define HAL_SPI_MISO        PB6
    #define HAL_SPI_SCK         PB7
    #define HAL_SPI_RESERVED_MASK 0xF0U
    #define HAL_I2C_PORT        PORTC
    #define HAL_I2C_SCL         PC0
    #define HAL_I2C_SDA         PC1
    #define HAL_GPIO_PORTA_VALID_MASK 0xFFU
    #define HAL_GPIO_PORTA_RESERVED_MASK 0x00U
    #define HAL_GPIO_PORTB_VALID_MASK 0xFFU
    #define HAL_GPIO_PORTB_RESERVED_MASK 0xF0U
    #define HAL_GPIO_PORTC_VALID_MASK 0xFFU
    #define HAL_GPIO_PORTC_RESERVED_MASK 0x3FU
    #define HAL_GPIO_PORTD_VALID_MASK 0xFFU
    #define HAL_GPIO_PORTD_RESERVED_MASK 0x0FU
    #define HAL_GPIO_PORTD_LED1_MASK (1U << PD7)
    #define HAL_GPIO_PORTD_LED2_MASK (1U << PD6)
    #define HAL_LED_PIN_MASK    0x01U
    #define HAL_EEPROM_PER_BLOCK_STATUS 0U
    #define HAL_EEPROM_BLOCK_MAP_BASE 64U
#else
    #error "kernelhal: No support!"
#endif

#if defined(DDRA)
    #define HAL_GPIO_PORTA_DDR  DDRA
    #define HAL_GPIO_PORTA_PORT PORTA
    #define HAL_GPIO_PORTA_PIN  PINA
#endif
#if defined(DDRB)
    #define HAL_GPIO_PORTB_DDR  DDRB
    #define HAL_GPIO_PORTB_PORT PORTB
    #define HAL_GPIO_PORTB_PIN  PINB
#endif
#if defined(DDRC)
    #define HAL_GPIO_PORTC_DDR  DDRC
    #define HAL_GPIO_PORTC_PORT PORTC
    #define HAL_GPIO_PORTC_PIN  PINC
#endif
#if defined(DDRD)
    #define HAL_GPIO_PORTD_DDR  DDRD
    #define HAL_GPIO_PORTD_PORT PORTD
    #define HAL_GPIO_PORTD_PIN  PIND
#endif
#if defined(DDRE)
    #define HAL_GPIO_PORTE_DDR  DDRE
    #define HAL_GPIO_PORTE_PORT PORTE
    #define HAL_GPIO_PORTE_PIN  PINE
#endif
#if defined(DDRF)
    #define HAL_GPIO_PORTF_DDR  DDRF
    #define HAL_GPIO_PORTF_PORT PORTF
    #define HAL_GPIO_PORTF_PIN  PINF
#endif
#if defined(DDRG)
    #define HAL_GPIO_PORTG_DDR  DDRG
    #define HAL_GPIO_PORTG_PORT PORTG
    #define HAL_GPIO_PORTG_PIN  PING
#endif
#if defined(DDRH)
    #define HAL_GPIO_PORTH_DDR  DDRH
    #define HAL_GPIO_PORTH_PORT PORTH
    #define HAL_GPIO_PORTH_PIN  PINH
#endif
#if defined(DDRJ)
    #define HAL_GPIO_PORTJ_DDR  DDRJ
    #define HAL_GPIO_PORTJ_PORT PORTJ
    #define HAL_GPIO_PORTJ_PIN  PINJ
#endif
#if defined(DDRK)
    #define HAL_GPIO_PORTK_DDR  DDRK
    #define HAL_GPIO_PORTK_PORT PORTK
    #define HAL_GPIO_PORTK_PIN  PINK
#endif
#if defined(DDRL)
    #define HAL_GPIO_PORTL_DDR  DDRL
    #define HAL_GPIO_PORTL_PORT PORTL
    #define HAL_GPIO_PORTL_PIN  PINL
#endif

#ifndef HAL_GPIO_PORTA_VALID_MASK
    #define HAL_GPIO_PORTA_VALID_MASK 0x00U
#endif
#ifndef HAL_GPIO_PORTA_RESERVED_MASK
    #define HAL_GPIO_PORTA_RESERVED_MASK 0x00U
#endif
#ifndef HAL_GPIO_PORTB_VALID_MASK
    #define HAL_GPIO_PORTB_VALID_MASK 0x00U
#endif
#ifndef HAL_GPIO_PORTB_RESERVED_MASK
    #define HAL_GPIO_PORTB_RESERVED_MASK 0x00U
#endif
#ifndef HAL_GPIO_PORTC_VALID_MASK
    #define HAL_GPIO_PORTC_VALID_MASK 0x00U
#endif
#ifndef HAL_GPIO_PORTC_RESERVED_MASK
    #define HAL_GPIO_PORTC_RESERVED_MASK 0x00U
#endif
#ifndef HAL_GPIO_PORTD_VALID_MASK
    #define HAL_GPIO_PORTD_VALID_MASK 0x00U
#endif
#ifndef HAL_GPIO_PORTD_RESERVED_MASK
    #define HAL_GPIO_PORTD_RESERVED_MASK 0x00U
#endif
#ifndef HAL_GPIO_PORTE_VALID_MASK
    #define HAL_GPIO_PORTE_VALID_MASK 0x00U
#endif
#ifndef HAL_GPIO_PORTE_RESERVED_MASK
    #define HAL_GPIO_PORTE_RESERVED_MASK 0x00U
#endif
#ifndef HAL_GPIO_PORTF_VALID_MASK
    #define HAL_GPIO_PORTF_VALID_MASK 0x00U
#endif
#ifndef HAL_GPIO_PORTF_RESERVED_MASK
    #define HAL_GPIO_PORTF_RESERVED_MASK 0x00U
#endif
#ifndef HAL_GPIO_PORTG_VALID_MASK
    #define HAL_GPIO_PORTG_VALID_MASK 0x00U
#endif
#ifndef HAL_GPIO_PORTG_RESERVED_MASK
    #define HAL_GPIO_PORTG_RESERVED_MASK 0x00U
#endif
#ifndef HAL_GPIO_PORTH_VALID_MASK
    #define HAL_GPIO_PORTH_VALID_MASK 0x00U
#endif
#ifndef HAL_GPIO_PORTH_RESERVED_MASK
    #define HAL_GPIO_PORTH_RESERVED_MASK 0x00U
#endif
#ifndef HAL_GPIO_PORTJ_VALID_MASK
    #define HAL_GPIO_PORTJ_VALID_MASK 0x00U
#endif
#ifndef HAL_GPIO_PORTJ_RESERVED_MASK
    #define HAL_GPIO_PORTJ_RESERVED_MASK 0x00U
#endif
#ifndef HAL_GPIO_PORTK_VALID_MASK
    #define HAL_GPIO_PORTK_VALID_MASK 0x00U
#endif
#ifndef HAL_GPIO_PORTK_RESERVED_MASK
    #define HAL_GPIO_PORTK_RESERVED_MASK 0x00U
#endif
#ifndef HAL_GPIO_PORTL_VALID_MASK
    #define HAL_GPIO_PORTL_VALID_MASK 0x00U
#endif
#ifndef HAL_GPIO_PORTL_RESERVED_MASK
    #define HAL_GPIO_PORTL_RESERVED_MASK 0x00U
#endif

#define HAL_GPIO_DEFAULT_PIN(mask) ((uint8_t)((mask) & (uint8_t)(~(mask) + 1U)))
#define HAL_GPIO_PORTA_SAFE_MASK (HAL_GPIO_PORTA_VALID_MASK & (uint8_t)~HAL_GPIO_PORTA_RESERVED_MASK)
#define HAL_GPIO_PORTB_SAFE_MASK (HAL_GPIO_PORTB_VALID_MASK & (uint8_t)~HAL_GPIO_PORTB_RESERVED_MASK)
#define HAL_GPIO_PORTC_SAFE_MASK (HAL_GPIO_PORTC_VALID_MASK & (uint8_t)~HAL_GPIO_PORTC_RESERVED_MASK)
#define HAL_GPIO_PORTD_SAFE_MASK (HAL_GPIO_PORTD_VALID_MASK & (uint8_t)~HAL_GPIO_PORTD_RESERVED_MASK)
#define HAL_GPIO_PORTE_SAFE_MASK (HAL_GPIO_PORTE_VALID_MASK & (uint8_t)~HAL_GPIO_PORTE_RESERVED_MASK)
#define HAL_GPIO_PORTF_SAFE_MASK (HAL_GPIO_PORTF_VALID_MASK & (uint8_t)~HAL_GPIO_PORTF_RESERVED_MASK)
#define HAL_GPIO_PORTG_SAFE_MASK (HAL_GPIO_PORTG_VALID_MASK & (uint8_t)~HAL_GPIO_PORTG_RESERVED_MASK)
#define HAL_GPIO_PORTH_SAFE_MASK (HAL_GPIO_PORTH_VALID_MASK & (uint8_t)~HAL_GPIO_PORTH_RESERVED_MASK)
#define HAL_GPIO_PORTJ_SAFE_MASK (HAL_GPIO_PORTJ_VALID_MASK & (uint8_t)~HAL_GPIO_PORTJ_RESERVED_MASK)
#define HAL_GPIO_PORTK_SAFE_MASK (HAL_GPIO_PORTK_VALID_MASK & (uint8_t)~HAL_GPIO_PORTK_RESERVED_MASK)
#define HAL_GPIO_PORTL_SAFE_MASK (HAL_GPIO_PORTL_VALID_MASK & (uint8_t)~HAL_GPIO_PORTL_RESERVED_MASK)

#define HAL_GPIO_PORTA_DEFAULT_PIN HAL_GPIO_DEFAULT_PIN(HAL_GPIO_PORTA_SAFE_MASK)
#define HAL_GPIO_PORTB_DEFAULT_PIN (HAL_GPIO_PORTB_SAFE_MASK & HAL_LED_PIN_MASK)
#define HAL_GPIO_PORTC_DEFAULT_PIN HAL_GPIO_DEFAULT_PIN(HAL_GPIO_PORTC_SAFE_MASK)
#define HAL_GPIO_PORTD_DEFAULT_PIN HAL_GPIO_DEFAULT_PIN(HAL_GPIO_PORTD_SAFE_MASK)
#define HAL_GPIO_PORTE_DEFAULT_PIN HAL_GPIO_DEFAULT_PIN(HAL_GPIO_PORTE_SAFE_MASK)
#define HAL_GPIO_PORTF_DEFAULT_PIN HAL_GPIO_DEFAULT_PIN(HAL_GPIO_PORTF_SAFE_MASK)
#define HAL_GPIO_PORTG_DEFAULT_PIN HAL_GPIO_DEFAULT_PIN(HAL_GPIO_PORTG_SAFE_MASK)
#define HAL_GPIO_PORTH_DEFAULT_PIN HAL_GPIO_DEFAULT_PIN(HAL_GPIO_PORTH_SAFE_MASK)
#define HAL_GPIO_PORTJ_DEFAULT_PIN HAL_GPIO_DEFAULT_PIN(HAL_GPIO_PORTJ_SAFE_MASK)
#define HAL_GPIO_PORTK_DEFAULT_PIN HAL_GPIO_DEFAULT_PIN(HAL_GPIO_PORTK_SAFE_MASK)
#define HAL_GPIO_PORTL_DEFAULT_PIN HAL_GPIO_DEFAULT_PIN(HAL_GPIO_PORTL_SAFE_MASK)

#define HAL_TWI_STATUS         TWSR
#define HAL_TWI_BIT_RATE       TWBR
#define HAL_TWI_CONTROL        TWCR
#define HAL_TWI_DATA           TWDR
#define HAL_SPI_CONTROL        SPCR
#define HAL_SPI_DATA           SPDR
#define HAL_SPI_STATUS         SPSR
#define HAL_SPI_ENABLE_BIT     SPE
#define HAL_SPI_MASTER_BIT     MSTR
#define HAL_SPI_COMPLETE_BIT   SPIF

static inline void hal_uart_init(uint32_t baud) {
    uint16_t ubrr = (uint16_t)((F_CPU / (16UL * baud)) - 1UL);
    HAL_UBRRH = (uint8_t)(ubrr >> 8);
    HAL_UBRRL = (uint8_t)(ubrr & 0xFF);
    HAL_UCSRB = (1 << HAL_TXEN_BIT) | (1 << HAL_RXEN_BIT);
    HAL_UCSRC = HAL_UCSZ_INIT;
}

static inline void hal_uart_putc(char c) {
    if (c == '\n') {
        while (!(HAL_UCSRA & (1 << HAL_UDRE_BIT)));
        HAL_UDR = '\r';
    }
    while (!(HAL_UCSRA & (1 << HAL_UDRE_BIT)));
    HAL_UDR = (uint8_t)c;
}

static inline char hal_uart_getc(void) {
    while (!(HAL_UCSRA & (1 << HAL_RXC_BIT)));
    return (char)HAL_UDR;
}

static inline void hal_systick_init(void) {
    HAL_TCCR0_INIT();
    HAL_TIMSK0 |= (1 << TOIE0);
}

static inline uint16_t hal_get_sp(void) {
    return SP;
}

static inline uint8_t hal_get_sreg(void) {
    return SREG;
}

static inline void hal_i2c_init(uint32_t frequency) {
    HAL_I2C_PORT |= (1 << HAL_I2C_SCL) | (1 << HAL_I2C_SDA);
    HAL_TWI_STATUS = 0;
    HAL_TWI_BIT_RATE = (uint8_t)((F_CPU / frequency - 16UL) / 2UL);
    HAL_TWI_CONTROL = (1 << TWEN);
}

static inline void hal_spi_init(void) {
    HAL_SPI_DDR |= (1 << HAL_SPI_MOSI) | (1 << HAL_SPI_SCK) | (1 << HAL_SPI_SS);
    HAL_SPI_DDR &= (uint8_t)~(1 << HAL_SPI_MISO);
    HAL_SPI_PORT |= (1 << HAL_SPI_SS);
    HAL_SPI_CONTROL = (1 << HAL_SPI_ENABLE_BIT) | (1 << HAL_SPI_MASTER_BIT);
}

static inline uint8_t hal_spi_transfer(uint8_t data) {
    HAL_SPI_DATA = data;
    while (!(HAL_SPI_STATUS & (1 << HAL_SPI_COMPLETE_BIT)));
    return HAL_SPI_DATA;
}

static inline void hal_spi_select(void) {
    HAL_SPI_PORT &= (uint8_t)~(1 << HAL_SPI_SS);
}

static inline void hal_spi_deselect(void) {
    HAL_SPI_PORT |= (1 << HAL_SPI_SS);
}

static inline uint8_t hal_eeprom_read_byte(uint16_t addr) {
    while (EECR & (1 << HAL_EE_BUSY_BIT));
    EEAR = addr;
    EECR |= (1 << EERE);
    return EEDR;
}

static inline void hal_eeprom_update_byte(uint16_t addr, uint8_t value) {
    if (hal_eeprom_read_byte(addr) == value) return;
    while (EECR & (1 << HAL_EE_BUSY_BIT));
    EEAR = addr;
    EEDR = value;
    uint8_t sreg = SREG;
    cli();
    EECR |= (1 << HAL_EE_MASTER_BIT);
    EECR |= (1 << HAL_EE_WRITE_BIT);
    SREG = sreg;
}

static inline void hal_watchdog_disable(void) {
    uint8_t sreg = SREG;
    cli();
    HAL_RESET_CAUSE_REG &= (uint8_t)~((1 << HAL_RESET_WATCHDOG_BIT));
    HAL_WDT_CONTROL_REG = (1 << HAL_WDT_CHANGE_BIT) | (1 << WDE);
    HAL_WDT_CONTROL_REG = 0;
    SREG = sreg;
}

static inline void hal_watchdog_reset(void) {
    cli();
    asm volatile ("wdr");
    HAL_WDT_CONTROL_REG = (1 << HAL_WDT_CHANGE_BIT) | (1 << WDE);
    HAL_WDT_CONTROL_REG = (1 << WDE);
    for (;;) {
    }
}

static inline uint8_t hal_irq_save(void) {
    uint8_t sreg = SREG;
    cli();
    return sreg;
}

static inline void hal_irq_restore(uint8_t sreg) {
    SREG = sreg;
}

static inline void hal_irq_disable(void) {
    cli();
}

static inline void hal_irq_enable(void) {
    sei();
}

#endif 
