#pragma once

#include <stdint.h>
#include <vector>

#define _BV(bit) (1U << (bit))
#define PB0 0
#define PB1 1
#define PB2 2
#define PB3 3
#define PB4 4
#define PB5 5
#define PD2 2
#define PD3 3
#define PD4 4
#define PD5 5
#define PD6 6
#define PD7 7
#define PC0 0
#define PC1 1
#define PC2 2
#define PC3 3
#define PC4 4
#define PC5 5
#define WGM01 1
#define CS00 0
#define CS01 1
#define OCF0A 1
#define OCIE0A 1
#define UDRE0 5
#define TXEN0 3
#define UCSZ00 1
#define UCSZ01 2
#define ADPS0 0
#define ADPS1 1
#define ADPS2 2
#define ADSC 6
#define ADEN 7
#define REFS0 6
#define TWINT 7
#define TWEA 6
#define TWSTO 4
#define TWEN 2
#define TWIE 0

namespace Host {
void portChanged(uint8_t value);
}

struct TracePort {
    uint8_t value = 0;
    operator uint8_t() const { return value; }
    void operator=(uint8_t next) { value = next; Host::portChanged(value); }
    void operator|=(uint8_t mask) { *this = uint8_t(value | mask); }
    void operator&=(uint8_t mask) { *this = uint8_t(value & mask); }
};
inline TracePort PORTB;

inline uint8_t SREG = 0x80;
inline uint8_t DDRB = 0, DDRC = 0, DDRD = 0;
inline uint8_t PORTC = 0, PORTD = 0;
inline uint8_t PIND = 0xFF;
inline uint8_t TCCR0A = 0, TCCR0B = 0, TCNT0 = 0, OCR0A = 0, TIMSK0 = 0;
inline uint8_t ADMUX = 0;
inline uint16_t ADC = 0;

struct AdcControlRegister {
    uint8_t value = 0;
    uint16_t sampleBase = 0;
    unsigned conversions = 0;
    operator uint8_t() const { return value; }
    void operator=(uint8_t next) { value = next; }
    void operator|=(uint8_t mask)
    {
        value |= mask;
        if (mask & (1 << ADSC)) {
            ADC = sampleBase + conversions++;
            value &= ~(1 << ADSC);
        }
    }
};
inline AdcControlRegister ADCSRA;

inline uint8_t UCSR0A = 0, UCSR0B = 0, UCSR0C = 0, UBRR0H = 0, UBRR0L = 0;

struct UartDataRegister {
    std::vector<uint8_t> bytes;
    void operator=(uint8_t value) { bytes.push_back(value); }
};
inline UartDataRegister UDR0;
inline uint8_t TWSR = 0, TWDR = 0, TWCR = 0, TWAR = 0, TWAMR = 0;

struct FlagRegister {
    uint8_t value = 0;
    operator uint8_t() const { return value; }
    void operator=(uint8_t clear) { value &= uint8_t(~clear); }
    void raise(uint8_t flags) { value |= flags; }
};
inline FlagRegister TIFR0;
