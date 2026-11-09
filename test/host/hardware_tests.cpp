#include "Test.h"
#include "HostBus.h"
#include "drivers/Board.h"
#include "TestBus.h"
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

void sharedReceive()
{
    using namespace PuzzleBus;
    Labyrinth::Hardware::prepareTwi();
    CHECK((DDRC & 0x30) == 0 && (PORTC & 0x30) == 0x30);
    Frame command;
    command.operation = Operation::Generate;
    command.status.type = PuzzleType::Labyrinth;
    command.status.round.id = UINT64_MAX;
    command.status.round.seed = 9999;
    command.status.round.difficulty = 2;
    uint8_t bytes[80] = {};
    CHECK(encode(command, bytes, FRAME_SIZE));

    for (size_t size = 0; size <= sizeof(bytes); ++size) {
        PuzzleNode node(PuzzleType::Labyrinth);
        AvrTwiNode bus(node);
        CHECK(bus.begin(0x12));
        CHECK(TWAR == 0x12 * 2 && TWAMR == 0);
        HostBus::deliver(bytes, size);
        CHECK(node.status().state == PuzzleBus::State::Waiting);
        bus.update();
        CHECK((node.status().state == PuzzleBus::State::Preparing) == (size == FRAME_SIZE));
        Command received;
        CHECK(node.takeCommand(received) == (size == FRAME_SIZE));
        if (size == FRAME_SIZE) {
            CHECK(received.round.id == UINT64_MAX && received.round.seed == 9999);
            CHECK(node.ready());
            bus.update();
        } else {
            CHECK(bus.droppedPackets() == 1);
        }
    }

    PuzzleNode node(PuzzleType::Labyrinth);
    AvrTwiNode bus(node);
    CHECK(bus.begin(0x12));
    HostBus::deliver(bytes, FRAME_SIZE);
    HostBus::deliver(bytes, FRAME_SIZE);
    CHECK(bus.droppedPackets() == 1);
    bus.update();
    Command received;
    CHECK(node.takeCommand(received));
    CHECK(!node.takeCommand(received));
    CHECK(node.ready());
    bus.update();
    HostBus::interrupt(0x60);
    HostBus::interrupt(0x80, 42);
    HostBus::interrupt(0x00);
    CHECK(bus.busErrors() == 1 && (TWCR & _BV(TWSTO)));
    HostBus::interrupt(0xA0);
    bus.update();
    CHECK(node.status().state == PuzzleBus::State::Playing);
}

void sharedTransmit()
{
    using namespace PuzzleBus;
    PuzzleNode node(PuzzleType::Labyrinth);
    AvrTwiNode bus(node);
    CHECK(bus.begin(0x12));
    Frame frame;
    CHECK(decode(HostBus::reply().data(), FRAME_SIZE, frame) == DecodeResult::Ok);
    CHECK(frame.status.state == PuzzleBus::State::Waiting);
    Frame command;
    command.operation = Operation::Generate;
    command.status.type = PuzzleType::Labyrinth;
    command.status.round.id = 1;
    CHECK(node.receive(command));
    Command taken;
    CHECK(node.takeCommand(taken) && node.ready());
    bus.update();
    HostBus::interrupt(0xA8);
    std::vector<uint8_t> snapshot{TWDR};
    CHECK(node.smallError());
    bus.update();
    for (size_t i = 1; i < FRAME_SIZE; ++i) {
        HostBus::interrupt(0xB8);
        snapshot.push_back(TWDR);
    }
    HostBus::interrupt(0xC0);
    CHECK(decode(snapshot.data(), snapshot.size(), frame) == DecodeResult::Ok);
    CHECK(frame.status.smallErrors == 0);
    const auto fresh = HostBus::reply();
    CHECK(decode(fresh.data(), fresh.size(), frame) == DecodeResult::Ok);
    CHECK(frame.status.smallErrors == 1);
    for (uint8_t saved : {uint8_t(0), uint8_t(0x80)}) {
        SREG = saved;
        bus.update();
        (void)bus.droppedPackets();
        (void)bus.busErrors();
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
        run("TWI 0..80 bytes, overflow, deferred mailbox and recovery", sharedReceive);
        run("TWI snapshots, partial/oversized reads and repeated START", sharedTransmit);
        std::cout << cases << " groups, " << checks << " checks\n";
    } catch (const std::exception &error) {
        std::cerr << "FAIL " << error.what() << "\n";
        return 1;
    }
}
