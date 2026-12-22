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
        if ((previous & _BV(PB1)) && !(value & _BV(PB1))) {
            shifted = 0;
            bits = 0;
        }
        if (!(value & _BV(PB1)) && !(previous & _BV(PB2)) && (value & _BV(PB2))) {
            shifted = uint16_t(shifted << 1) | bool(value & _BV(PB0));
            ++bits;
        }
        if (!(previous & _BV(PB1)) && (value & _BV(PB1))) {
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
    CHECK((DDRD & 0xC0) == _BV(PD7));
    CHECK(!(PORTD & _BV(PD7)));
    CHECK(DDRB == 0x07);
    CHECK(PORTB == _BV(PB1));
    CHECK(UBRR0L == 103 && UBRR0H == 0 && UCSR0B == _BV(TXEN0));

    for (uint8_t mask = 0; mask < 16; ++mask) {
        PIND = uint8_t(~(mask << 2));
        CHECK(readButtons() == mask);
    }

}

void matrix()
{
    Host::capture = false;
    PORTB |= _BV(PB1);
    PORTB &= uint8_t(~_BV(PB2));
    PORTB |= 0x38; // Unused pins must survive matrix writes.
    Host::frames.clear();
    Host::capture = true;
    SREG = 0x80;
    beginMatrix();
    CHECK((Host::frames == std::vector<std::pair<uint8_t, uint8_t>>({
        {0x0F, 0}, {0x09, 0}, {0x0B, 7}, {0x0A, 4}, {0x0C, 1},
    })));
    CHECK(SREG == 0x80 && (PORTB & 0x38) == 0x38);

    for (unsigned pattern = 0; pattern < 256; ++pattern) {
        uint8_t rows[8];
        for (uint8_t row = 0; row < 8; ++row) { rows[row] = uint8_t(pattern + row); }
        Host::frames.clear();
        showFrame(rows);
        CHECK(Host::frames.size() == 8);
        for (uint8_t row = 0; row < 8; ++row) {
            CHECK(Host::frames[row].first == row + 1 && Host::frames[row].second == rows[row]);
        }
        CHECK(PORTB & _BV(PB1));
        CHECK(!(PORTB & _BV(PB2)));
        CHECK((PORTB & 0x38) == 0x38);
        CHECK(SREG == 0x80);
    }
    Host::frames.clear();
    showFrame(nullptr);
    CHECK(Host::frames.empty());
    Host::capture = false;
}

void alertLed()
{
    const uint8_t direction = DDRD;
    // Проверяем включение и выключение D7 для всех состояний остальных семи битов PORTD.
    for (uint8_t port = 0; port < 128; ++port) {
        PORTD = port;
        setAlert(true);
        CHECK(PORTD == (port | (1 << PD7)));
        setAlert(false);
        CHECK(PORTD == port);
        CHECK(DDRD == direction);
    }
}

void roundSerialOutput()
{
    UCSR0A |= (1 << UDRE0); // Буфер передатчика готов принимать байты.
    UDR0.bytes.clear();
    debugRound(0, 0);
    debugRound(7, 1);
    debugRound(9999, 2);
    CHECK(std::string(UDR0.bytes.begin(), UDR0.bytes.end()) ==
          "seed=0000 difficulty=0\r\n"
          "seed=0007 difficulty=1\r\n"
          "seed=9999 difficulty=2\r\n");
}

void startupNoise()
{
    DDRC = 0xFF;
    PORTC = 0xFF;
    ADCSRA.sampleBase = 17;
    ADCSRA.conversions = 0;
    const uint32_t first = randomStartupValue();
    CHECK(DDRC == 0xF0 && PORTC == 0xF0);
    CHECK(ADCSRA.conversions == 32 && ADCSRA == 0);
    CHECK(ADMUX == ((1 << REFS0) | 3));

    ADCSRA.sampleBase = 251;
    ADCSRA.conversions = 0;
    CHECK(randomStartupValue() != first);
    CHECK(ADCSRA.conversions == 32 && ADCSRA == 0);
}

void clockChecks()
{
    TIFR0.raise(0xFF);
    beginClock();
    CHECK(OCR0A == 249 && TCNT0 == 0 && TIMSK0 == _BV(OCIE0A));
    CHECK(TCCR0A == _BV(WGM01) && TCCR0B == (_BV(CS01) | _BV(CS00)));
    CHECK(!(TIFR0 & _BV(OCF0A)));
    const uint32_t base = millis();
    TIMER0_COMPA_vect();
    CHECK(millis() == base + 1);

    for (uint8_t saved : {uint8_t(0), uint8_t(0x80)}) {
        SREG = saved;
        (void)millis();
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
        run("GPIO and consecutive button mapping", board);
        run("red LED on D7 preserves other GPIO pins", alertLed);
        run("UART round parameters and four-digit seed formatting", roundSerialOutput);
        run("startup random value depends on ADC samples", startupNoise);
        run("MAX7219 initialization and all 256 row patterns on GPIO", matrix);
        run("Timer0, millisecond counter and interrupt state", clockChecks);
        run("TWI 0..80 bytes, overflow, deferred mailbox and recovery", sharedReceive);
        run("TWI snapshots, partial/oversized reads and repeated START", sharedTransmit);
        std::cout << cases << " groups, " << checks << " checks\n";
    } catch (const std::exception &error) {
        std::cerr << "FAIL " << error.what() << "\n";
        return 1;
    }
}
