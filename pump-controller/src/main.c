/*
 * Pump controller - ATmega328P (Arduino Uno), 16 MHz, pure C.
 *
 *   PB5 (Arduino D13) : heartbeat LED (on-board)
 *   PB1 (Arduino D9)  : MOSFET gate -> pump
 *
 * Timer1 fires an interrupt every 1 ms and increments a tick counter.
 * main() compares that counter against timestamps, so nothing blocks.
 */
#include <avr/io.h>
#include <avr/interrupt.h>
#include <util/atomic.h>
#include <stdint.h>
#include <stdbool.h>

#define LED_PIN        PB5
#define PUMP_PIN       PB1

#define HEARTBEAT_MS   500UL
#define PERIOD_MS      (60UL * 60UL * 1000UL)   /* start a run every 60 min */
#define RUN_MS         (5UL * 60UL * 1000UL)    /* each run lasts 5 min     */

static volatile uint32_t g_ms;                  /* milliseconds since boot  */

ISR(TIMER1_COMPA_vect)
{
    g_ms++;
}

static uint32_t millis(void)
{
    uint32_t t;
    ATOMIC_BLOCK(ATOMIC_RESTORESTATE) {         /* 32-bit read isn't atomic on AVR */
        t = g_ms;
    }
    return t;
}

static void timer1_init_1ms(void)
{
    TCCR1A = 0;
    TCCR1B = (1 << WGM12) | (1 << CS11) | (1 << CS10);  /* CTC, clk/64 */
    OCR1A  = (F_CPU / 64 / 1000) - 1;                   /* 249 at 16 MHz */
    TIMSK1 = (1 << OCIE1A);
}

int main(void)
{
    DDRB  |= (1 << LED_PIN) | (1 << PUMP_PIN);
    PORTB &= ~(1 << PUMP_PIN);                  /* pump off at boot */

    timer1_init_1ms();
    sei();

    uint32_t last_beat  = 0;
    uint32_t last_start = 0;
    bool     pump_on    = false;

    for (;;) {
        uint32_t now = millis();

        if (now - last_beat >= HEARTBEAT_MS) {
            last_beat += HEARTBEAT_MS;
            PINB = (1 << LED_PIN);              /* writing 1 to PINx toggles the pin */
        }

        if (!pump_on && (now - last_start >= PERIOD_MS)) {
            last_start += PERIOD_MS;
            pump_on = true;
            PORTB |= (1 << PUMP_PIN);
        } else if (pump_on && (now - last_start >= RUN_MS)) {
            pump_on = false;
            PORTB &= ~(1 << PUMP_PIN);
        }
    }
}
