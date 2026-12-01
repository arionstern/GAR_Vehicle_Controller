/* RC receiver test for the NUCLEO-G474RE.
 *
 * Reads CRSF on PA10 (D2) and prints the channels on the ST-LINK USB serial
 * port at 115200 baud. It does not control the servo or the motor.
 *
 * LD2 on:       valid channel data
 * LD2 blinking: signal lost
 *
 * SELFTEST=1 sends made-up frames out of PA9 (D8). Disconnect the receiver and
 * connect D8 to D2. It sends for 3 s, then stops for 2 s, and repeats.
 */
#include "crsf.h"
#include "stm32g474_regs.h"

#define CLOCK_HZ         16000000u /* HSI16, the clock used after reset */
#define CONSOLE_BAUD     115200u
#define LINK_TIMEOUT_MS  250u /* bench value; choose a final one before driving */
#define PRINT_PERIOD_MS  100u
#define CHANNELS_SHOWN   10u  /* the T8L has up to 10 channels */

#define RX_SIZE 1024u /* must be a power of two */

static volatile uint32_t ms_ticks;
static volatile uint8_t rx_buf[RX_SIZE];
static volatile uint32_t rx_head, rx_tail;
static volatile uint32_t uart_errors, rx_dropped;

void SysTick_Handler(void)
{
    ms_ticks++;
}

void USART1_IRQHandler(void)
{
    const uint32_t isr = USART1->ISR;

    if (isr & UART_ISR_ERRORS) {
        USART1->ICR = isr & UART_ISR_ERRORS;
        uart_errors++;
    }
    if (isr & UART_ISR_RXNE) {
        /* Damaged bytes are kept: the frame's CRC check will reject them. */
        const uint8_t byte = (uint8_t)USART1->RDR;
        if (rx_head - rx_tail < RX_SIZE) {
            rx_buf[rx_head % RX_SIZE] = byte;
            rx_head++;
        } else {
            rx_dropped++;
        }
    }
}

static void pin_af(unsigned pin, uint32_t af)
{
    volatile uint32_t *afr = pin < 8u ? &GPIOA_AFRL : &GPIOA_AFRH;
    const unsigned shift = (pin % 8u) * 4u;
    *afr = (*afr & ~(0xFu << shift)) | (af << shift);
    GPIOA_MODER = (GPIOA_MODER & ~(3u << (pin * 2u))) | (2u << (pin * 2u));
}

static void hardware_init(void)
{
    RCC_AHB2ENR |= 1u << 0;
    RCC_APB1ENR1 |= 1u << 28;
    RCC_APB1ENR2 |= 1u << 0;
    RCC_APB2ENR |= 1u << 14;
    (void)RCC_APB2ENR; /* let the clocks start before using them */

    /* Stop PA9 / PA10 from turning on pull-downs on PB6 / PB4
     * (DS12288 p72, note 6). */
    PWR_CR3 |= PWR_CR3_UCPD1_DBDIS;

    /* PA5: LD2 output */
    GPIOA_MODER = (GPIOA_MODER & ~(3u << 10)) | (1u << 10);

    /* PA2: LPUART1 TX (AF12), to the ST-LINK USB serial port */
    pin_af(2, 12);
    LPUART1->BRR = (uint32_t)((256ull * CLOCK_HZ + CONSOLE_BAUD / 2u) / CONSOLE_BAUD);
    LPUART1->CR1 = UART_CR1_TE | UART_CR1_UE;

    /* PA10: USART1 RX (AF7). The pull-up keeps it quiet if unplugged. */
    GPIOA_PUPDR = (GPIOA_PUPDR & ~(3u << 20)) | (1u << 20);
    pin_af(10, 7);
    USART1->BRR = (CLOCK_HZ + CRSF_BAUD / 2u) / CRSF_BAUD;
    uint32_t cr1 = UART_CR1_RE | UART_CR1_RXNEIE | UART_CR1_UE;
#if SELFTEST
    pin_af(9, 7); /* PA9 is only driven in the self-test */
    cr1 |= UART_CR1_TE;
#endif
    USART1->CR1 = cr1;
    NVIC_ISER1 = 1u << (USART1_IRQN - 32u);

    SYST_RVR = CLOCK_HZ / 1000u - 1u;
    SYST_CVR = 0;
    SYST_CSR = 7u; /* core clock, interrupt on, timer on */
}

static void put_char(char ch)
{
    while (!(LPUART1->ISR & UART_ISR_TXE)) {
    }
    LPUART1->TDR = (uint8_t)ch;
}

static void put_str(const char *s)
{
    while (*s) {
        put_char(*s++);
    }
}

static void put_uint(uint32_t v)
{
    char tmp[10];
    unsigned n = 0;
    do {
        tmp[n++] = (char)('0' + v % 10u);
        v /= 10u;
    } while (v);
    while (n) {
        put_char(tmp[--n]);
    }
}

static void put_field(const char *name, uint32_t v)
{
    put_str(name);
    put_uint(v);
}

static void print_status(const crsf_t *c, bool ok)
{
#if SELFTEST
    put_str("SELFTEST ");
#endif
    if (ok) {
        put_str("OK");
        for (unsigned i = 0; i < CHANNELS_SHOWN; i++) {
            put_field(" ch", i + 1u);
            put_field("=", (uint32_t)crsf_to_us(c->channels[i]));
        }
        if (c->stats_seen) {
            put_field(" LQ=", c->link_quality);
            put_field("% RSSI=-", c->rssi_dbm_neg);
        }
    } else {
        put_str("SIGNAL LOST"); /* never show old stick values */
    }
    put_field(" frames=", c->channel_frames);
    put_field(" crc=", c->crc_errors);
    put_field(" uart=", uart_errors);
    put_field(" dropped=", rx_dropped);
    put_str("\r\n");
}

#if SELFTEST
static void selftest_send(uint32_t now)
{
    static uint32_t last;
    if (now % 5000u >= 3000u || now - last < 20u) {
        return;
    }
    last = now;

    uint16_t ch[CRSF_NUM_CHANNELS];
    for (unsigned i = 0; i < CRSF_NUM_CHANNELS; i++) {
        ch[i] = 992;
    }
    ch[0] = (uint16_t)(172u + (now / 2u) % 1640u); /* channel 1 sweeps */
    ch[1] = 172;
    ch[2] = 1811;

    uint8_t frame[CRSF_CHANNELS_FRAME];
    const size_t n = crsf_build_channels(frame, ch);
    for (size_t i = 0; i < n; i++) {
        while (!(USART1->ISR & UART_ISR_TXE)) {
        }
        USART1->TDR = frame[i];
    }
}
#endif

int main(void)
{
    static crsf_t crsf;
    uint32_t last_print = 0;

    crsf_init(&crsf);
    hardware_init();
    put_str("\r\nGAR RC receiver test\r\n");

    for (;;) {
#if SELFTEST
        selftest_send(ms_ticks);
#endif
        while (rx_tail != rx_head) {
            const uint8_t byte = rx_buf[rx_tail % RX_SIZE];
            rx_tail++;
            crsf_push(&crsf, byte, ms_ticks);
        }

        const uint32_t now = ms_ticks;
        const bool ok = crsf_link_ok(&crsf, now, LINK_TIMEOUT_MS);
        const bool led = ok || (now / 250u) % 2u;
        GPIOA_BSRR = led ? 1u << 5 : 1u << (5 + 16);

        if (now - last_print >= PRINT_PERIOD_MS) {
            last_print = now;
            print_status(&crsf, ok);
        }
    }
}
