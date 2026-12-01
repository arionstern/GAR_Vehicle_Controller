/* Telemetry demo for the NUCLEO-G474RE.
 *
 * Sends made-up data to the ESP32 from PB10 (D6) 20 times a second, at 115200
 * baud. It also shows each message on the ST-LINK USB serial port. It does not
 * use the receiver, servo or motor.
 *
 * Press the blue button to move to the next state:
 *   1. Remote connected   LD2 on
 *   2. Signal lost        LD2 blinking
 *   3. Stop sending       LD2 off (the dashboard shows NO DATA)
 */
#include "../../rc_receiver_test/src/stm32g474_regs.h"
#include "telemetry_msg.h"

#define CLOCK_HZ        16000000u /* HSI16, the clock used after reset */
#define BAUD            115200u
#define SEND_PERIOD_MS  50u
#define DEBOUNCE_MS     30u

enum { CONNECTED, SIGNAL_LOST, NOT_SENDING, NUM_STATES };

static volatile uint32_t ms_ticks;

void SysTick_Handler(void)
{
    ms_ticks++;
}

static void hardware_init(void)
{
    RCC_AHB2ENR |= (1u << 0) | (1u << 1) | (1u << 2);
    RCC_APB1ENR1 |= (1u << 18) | (1u << 28);
    RCC_APB1ENR2 |= 1u << 0;
    (void)RCC_APB1ENR2; /* let the clocks start before using them */

    /* Same start-up setting as the receiver program (DS12288 p72, note 6). */
    PWR_CR3 |= PWR_CR3_UCPD1_DBDIS;

    /* PA5: LD2 output */
    GPIOA_MODER = (GPIOA_MODER & ~(3u << 10)) | (1u << 10);

    /* PC13: blue button input, with a pull-down */
    GPIOC_PUPDR = (GPIOC_PUPDR & ~(3u << 26)) | (2u << 26);
    GPIOC_MODER &= ~(3u << 26);

    /* LPUART1: PA2 (AF12), to the ST-LINK USB serial port */
    LPUART1->BRR = (uint32_t)((256ull * CLOCK_HZ + BAUD / 2u) / BAUD);
    LPUART1->CR1 = UART_CR1_TE | UART_CR1_UE;
    GPIOA_AFRL = (GPIOA_AFRL & ~(0xFu << 8)) | (12u << 8);
    GPIOA_MODER = (GPIOA_MODER & ~(3u << 4)) | (2u << 4);

    /* USART3: PB10 (AF7), to the ESP32. Started before the pin is connected,
     * so the line goes straight to its resting level. */
    USART3->BRR = (CLOCK_HZ + BAUD / 2u) / BAUD;
    USART3->CR1 = UART_CR1_TE | UART_CR1_UE;
    GPIOB_AFRH = (GPIOB_AFRH & ~(0xFu << 8)) | (7u << 8);
    GPIOB_MODER = (GPIOB_MODER & ~(3u << 20)) | (2u << 20);

    SYST_RVR = CLOCK_HZ / 1000u - 1u;
    SYST_CVR = 0;
    SYST_CSR = 7u; /* core clock, interrupt on, timer on */
}

static void uart_send(uart_regs_t *uart, const char *s)
{
    while (*s) {
        while (!(uart->ISR & UART_ISR_TXE)) {
        }
        uart->TDR = (uint8_t)*s++;
    }
}

/* True once per press. The button reads 1 while it is held down. */
static bool button_pressed(uint32_t now)
{
    static bool stable, last_raw;
    static uint32_t changed_ms;
    const bool raw = (GPIOC_IDR >> 13) & 1u;

    if (raw != last_raw) {
        last_raw = raw;
        changed_ms = now;
    }
    if (raw != stable && now - changed_ms >= DEBOUNCE_MS) {
        stable = raw;
        return stable;
    }
    return false;
}

/* Smoothly moves between -range and +range. */
static int triangle(uint32_t ms, uint32_t period, int range)
{
    const int p = (int)(ms % period);
    const int half = (int)(period / 2u);
    const int up = p < half ? p : (int)period - p;
    return up * 2 * range / half - range;
}

static void send_message(unsigned state, uint32_t now)
{
    telemetry_msg_t m = {.demo = true, .link_ok = false,
                         .steering_us = 1500, .throttle_us = 1500,
                         .link_quality = 0, .rssi_dbm = -120};
    char text[TELEMETRY_MSG_SIZE];

    if (state == CONNECTED) {
        m.link_ok = true;
        m.steering_us += triangle(now, 4000, 400);
        m.throttle_us += triangle(now, 6000, 150);
        m.link_quality = 95 + triangle(now, 3000, 5);
        m.rssi_dbm = -55 + triangle(now, 5000, 10);
    }
    telemetry_msg_build(text, &m);
    uart_send(USART3, text);
    uart_send(LPUART1, text);
}

int main(void)
{
    unsigned state = CONNECTED;
    uint32_t last_send = 0;

    hardware_init();
    uart_send(LPUART1, "\nGAR telemetry sender (DEMO DATA)\n");

    for (;;) {
        const uint32_t now = ms_ticks;

        if (button_pressed(now)) {
            state = (state + 1u) % NUM_STATES;
        }

        const bool led = state == CONNECTED ||
                         (state == SIGNAL_LOST && (now / 250u) % 2u);
        GPIOA_BSRR = led ? 1u << 5 : 1u << (5 + 16);

        if (state != NOT_SENDING && now - last_send >= SEND_PERIOD_MS) {
            last_send = now;
            send_message(state, now);
        }
    }
}
