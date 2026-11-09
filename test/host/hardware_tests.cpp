#include "Test.h"
#include "drivers/Board.h"
#include "module_bus.h"
#include "Config.h"

#include <avr/io.h>
#include <array>
#include <cstring>
#include <vector>

void TWI_vect();
void TIMER0_COMPA_vect();

namespace Host {
inline bool capture = false;
inline uint8_t previous = 0;
inline uint16_t shifted = 0;
inline unsigned bits = 0;
inline std::vector<std::pair<uint8_t, uint8_t>> frames;

void portChanged(uint8_t value)
{
    if (capture) {
        if ((previous & _BV(PB2)) && !(value & _BV(PB2))) {
            shifted = 0;
            bits = 0;
        }
        if (!(value & _BV(PB2)) && !(previous & _BV(PB5)) && (value & _BV(PB5))) {
            shifted = uint16_t(shifted << 1) | bool(value & _BV(PB3));
            ++bits;
        }
        if (!(previous & _BV(PB2)) && (value & _BV(PB2))) {
            CHECK(bits == 16);
            frames.emplace_back(shifted >> 8, shifted & 0xFF);
        }
    }
    previous = value;
}
}

using namespace Labyrinth::Hardware;

namespace {

void interrupt(uint8_t status, uint8_t value = 0)
{
    TWSR = status;
    TWDR = value;
    TWI_vect();
}

void send(const uint8_t *data, size_t length, uint8_t addressStatus = 0x60)
{
    interrupt(addressStatus);
    for (size_t i = 0; i < length; ++i) {
        interrupt(i < 20 ? 0x80 : 0x88, data[i]);
    }
    interrupt(0xA0);
}

std::vector<uint8_t> read(size_t length)
{
    interrupt(0xA8);
    std::vector<uint8_t> out;
    for (size_t i = 0; i < length; ++i) {
        out.push_back(TWDR);
        if (i + 1 < length) { interrupt(0xB8); }
    }
    interrupt(0xC0);
    return out;
}

void board()
{
    DDRB = DDRC = DDRD = PORTC = PORTD = 0;
    PORTB = 0;
    beginBoard();
    CHECK((DDRD & 0x3C) == 0 && (PORTD & 0x3C) == 0x3C);
    CHECK((DDRD & 0xC0) == 0xC0);
    CHECK((DDRB & 0x3D) == 0x3D);
    CHECK((PORTB & 0x3D) == _BV(PB2));
    CHECK(UBRR0L == 103 && UBRR0H == 0 && UCSR0B == _BV(TXEN0));

    for (uint8_t mask = 0; mask < 16; ++mask) {
        PIND = uint8_t(~(mask << 2));
        CHECK(readButtons() == mask);
    }
    for (uint8_t mask = 0; mask < 8; ++mask) {
        for (bool alert : {false, true}) {
            PORTB |= _BV(PB2) | _BV(PB3) | _BV(PB5);
            setIndicators(mask, alert);
            CHECK(bool(PORTD & _BV(PD6)) == bool(mask & 1));
            CHECK(bool(PORTD & _BV(PD7)) == bool(mask & 2));
            CHECK(bool(PORTB & _BV(PB0)) == bool(mask & 4));
            CHECK(bool(PORTB & _BV(PB4)) == alert);
            CHECK((PORTD & 0x3C) == 0x3C);
            CHECK((PORTB & 0x2C) == 0x2C); // Пины матрицы сохранены.
        }
    }
}

void matrix()
{
    Host::capture = false;
    PORTB |= _BV(PB2);
    PORTB &= uint8_t(~_BV(PB5));
    setIndicators(4, true);
    Host::frames.clear();
    Host::capture = true;
    SREG = 0x80;
    beginMatrix();
    CHECK((Host::frames == std::vector<std::pair<uint8_t, uint8_t>>({
        {0x0F, 0}, {0x09, 0}, {0x0B, 7}, {0x0A, 4}, {0x0C, 1},
    })));
    CHECK(SREG == 0x80 && (PORTB & 0x11) == 0x11);

    for (unsigned pattern = 0; pattern < 256; ++pattern) {
        uint8_t rows[8];
        for (uint8_t row = 0; row < 8; ++row) { rows[row] = uint8_t(pattern + row); }
        Host::frames.clear();
        showFrame(rows);
        CHECK(Host::frames.size() == 8);
        for (uint8_t row = 0; row < 8; ++row) {
            CHECK(Host::frames[row].first == row + 1 && Host::frames[row].second == rows[row]);
        }
        CHECK(PORTB & _BV(PB2));
        CHECK(!(PORTB & _BV(PB5)));
        CHECK((PORTB & 0x11) == 0x11);
        CHECK(SREG == 0x80);
    }
    Host::frames.clear();
    showFrame(nullptr);
    CHECK(Host::frames.empty());
    Host::capture = false;
}

void clockChecks()
{
    TIFR0.raise(0xFF);
    beginClock();
    CHECK(OCR0A == 249 && TCNT0 == 0 && TIMSK0 == _BV(OCIE0A));
    CHECK(TCCR0A == _BV(WGM01) && TCCR0B == (_BV(CS01) | _BV(CS00)));
    CHECK(!(TIFR0 & _BV(OCF0A)));
    const uint32_t base = millis();
    TCNT0 = 249;
    CHECK(micros() == base * 1000 + 996);
    TCNT0 = 2;
    TIFR0.raise(_BV(OCF0A));
    CHECK(micros() == (base + 1) * 1000 + 8);
    TIFR0 = _BV(OCF0A);
    TIMER0_COMPA_vect();
    CHECK(millis() == base + 1);

    for (uint8_t saved : {uint8_t(0), uint8_t(0x80)}) {
        SREG = saved;
        (void)millis(); (void)micros();
        CHECK(SREG == saved);
    }
    SREG = 0x80;
}

void receive()
{
    beginTwi(0x12);
    CHECK(TWAR == 0x24 && TWAMR == 0);
    CHECK((TWCR & (_BV(TWIE) | _BV(TWEN) | _BV(TWEA))) ==
          (_BV(TWIE) | _BV(TWEN) | _BV(TWEA)));
    uint8_t bytes[80], packet[20];
    for (uint8_t i = 0; i < 80; ++i) { bytes[i] = i; }
    for (size_t size = 0; size <= sizeof(bytes); ++size) {
        send(bytes, size);
        CHECK(takeCommand(packet) == (size == 20));
        if (size == 20) { CHECK(!memcmp(bytes, packet, 20)); }
        CHECK(!takeCommand(packet));
    }
    send(bytes, 20, 0x68);
    CHECK(!takeCommand(nullptr));
    CHECK(takeCommand(packet) && !memcmp(bytes, packet, 20));

    interrupt(0x60);
    for (uint8_t i = 0; i < 20; ++i) { interrupt(0x80, bytes[i]); }
    CHECK(!takeCommand(packet));
    CHECK(!(TWCR & _BV(TWEA)));
    interrupt(0xA0);
    CHECK(takeCommand(packet));

    send(bytes, 20);
    bytes[0] = 200;
    send(bytes, 20);
    CHECK(takeCommand(packet) && packet[0] == 0);
    CHECK(!takeCommand(packet));
    interrupt(0x60);
    interrupt(0x80, 42);
    interrupt(0x00);
    CHECK(TWCR & _BV(TWSTO));
    interrupt(0xA0);
    CHECK(!takeCommand(packet));
    send(bytes, 20);
    CHECK(takeCommand(packet) && packet[0] == 200);
    interrupt(0x60);
    interrupt(0x80, 42);
    interrupt(0xF8);
    interrupt(0xA0);
    CHECK(!takeCommand(packet));
}

void transmit()
{
    uint8_t first[20], second[20], packet[20];
    for (uint8_t i = 0; i < 20; ++i) {
        first[i] = i + 10;
        second[i] = i + 100;
    }
    publishStatus(first);
    interrupt(0xA8);
    CHECK(TWDR == first[0]);
    publishStatus(second);
    for (uint8_t i = 1; i < 20; ++i) {
        interrupt(0xB8);
        CHECK(TWDR == first[i]);
    }
    for (uint8_t i = 0; i < 40; ++i) {
        interrupt(0xB8);
        CHECK(TWDR == 0);
    }
    interrupt(0xC8);
    CHECK(read(20) == std::vector<uint8_t>(second, second + 20));
    CHECK(read(1)[0] == second[0]);
    CHECK(read(20) == std::vector<uint8_t>(second, second + 20));
    interrupt(0xB0);
    CHECK(TWDR == second[0]);
    interrupt(0xC0);
    send(first, 20);
    CHECK(read(20) == std::vector<uint8_t>(second, second + 20));
    CHECK(takeCommand(packet) && !memcmp(packet, first, 20));

    for (uint8_t saved : {uint8_t(0), uint8_t(0x80)}) {
        SREG = saved;
        publishStatus(first);
        (void)takeCommand(packet);
        beginTwi(0x12);
        CHECK(SREG == saved);
    }
    SREG = 0x80;
}

} // namespace

int main()
{
    try {
        run("GPIO, button mapping and independent indicators", board);
        run("MAX7219 initialization and all 256 row patterns on GPIO", matrix);
        run("Timer0, pending compare and interrupt state", clockChecks);
        run("TWI 0..80 bytes, overflow, deferred mailbox and recovery", receive);
        run("TWI snapshots, partial/oversized reads and repeated START", transmit);
        std::cout << cases << " groups, " << checks << " checks\n";
    } catch (const std::exception &error) {
        std::cerr << "FAIL " << error.what() << "\n";
        return 1;
    }
}
