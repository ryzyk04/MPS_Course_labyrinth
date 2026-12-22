#pragma once

#include <stdint.h>
#include <avr/io.h>

namespace Labyrinth {
namespace Hardware {
namespace Pins {

// PORTD — кнопки вверх, вниз, влево, вправо (D2..D5) и красный светодиод (D7).
constexpr uint8_t BUTTONS = (1 << PD2) | (1 << PD3)
                          | (1 << PD4) | (1 << PD5);
constexpr uint8_t ALERT_LED = (1 << PD7);

// PORTB — линии управления MAX7219 (D8..D10).
constexpr uint8_t MATRIX_DIN = (1 << PB0);
constexpr uint8_t MATRIX_CS = (1 << PB1);
constexpr uint8_t MATRIX_CLK = (1 << PB2);
constexpr uint8_t MATRIX_PINS = MATRIX_DIN | MATRIX_CS | MATRIX_CLK;

// PORTC — свободные аналоговые входы A0..A3 для сбора шума при запуске.
constexpr uint8_t RANDOM_INPUTS = (1 << PC0) | (1 << PC1)
                                | (1 << PC2) | (1 << PC3);

// PORTC — линии аппаратного I²C (A4, A5).
constexpr uint8_t TWI_SDA = (1 << PC4);
constexpr uint8_t TWI_SCL = (1 << PC5);
constexpr uint8_t TWI_PINS = TWI_SDA | TWI_SCL;

} // namespace Pins
} // namespace Hardware
} // namespace Labyrinth
