/* Only the STM32G474 registers this program uses. Addresses and bit positions
 * were checked against STM32G474.svd from STM32CubeIDE 2.2.0. */
#ifndef STM32G474_REGS_H
#define STM32G474_REGS_H

#include <stdint.h>

#define REG(addr) (*(volatile uint32_t *)(addr))

#define RCC_AHB2ENR    REG(0x4002104Cu) /* bits 0, 1, 2: GPIOA, GPIOB, GPIOC */
#define RCC_APB1ENR1   REG(0x40021058u) /* bit 18: USART3, bit 28: PWR */
#define RCC_APB1ENR2   REG(0x4002105Cu) /* bit 0: LPUART1 */
#define RCC_APB2ENR    REG(0x40021060u) /* bit 14: USART1 */

#define PWR_CR3        REG(0x40007008u)
#define PWR_CR3_UCPD1_DBDIS (1u << 14)

#define GPIOA_MODER    REG(0x48000000u)
#define GPIOA_PUPDR    REG(0x4800000Cu)
#define GPIOA_BSRR     REG(0x48000018u)
#define GPIOA_AFRL     REG(0x48000020u)
#define GPIOA_AFRH     REG(0x48000024u)

#define GPIOB_MODER    REG(0x48000400u)
#define GPIOB_AFRH     REG(0x48000424u)

#define GPIOC_MODER    REG(0x48000800u)
#define GPIOC_PUPDR    REG(0x4800080Cu)
#define GPIOC_IDR      REG(0x48000810u)

typedef struct {
    volatile uint32_t CR1, CR2, CR3, BRR, GTPR, RTOR, RQR, ISR, ICR, RDR, TDR;
} uart_regs_t;

#define USART1         ((uart_regs_t *)0x40013800u)
#define USART3         ((uart_regs_t *)0x40004800u)
#define LPUART1        ((uart_regs_t *)0x40008000u)
#define USART1_IRQN    37u

#define UART_CR1_UE      (1u << 0)
#define UART_CR1_RE      (1u << 2)
#define UART_CR1_TE      (1u << 3)
#define UART_CR1_RXNEIE  (1u << 5)
#define UART_ISR_ERRORS  0x0Eu /* framing, noise, overrun (same bits in ICR) */
#define UART_ISR_RXNE    (1u << 5)
#define UART_ISR_TXE     (1u << 7)

/* Arm Cortex-M4 core registers */
#define SYST_CSR       REG(0xE000E010u)
#define SYST_RVR       REG(0xE000E014u)
#define SYST_CVR       REG(0xE000E018u)
#define NVIC_ISER1     REG(0xE000E104u) /* interrupts 32 to 63 */

#endif
