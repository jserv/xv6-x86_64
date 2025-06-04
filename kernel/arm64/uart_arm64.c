#include "types.h"
#include "uart_arm.h" // Include the new header

// Basic spin delay
static void delay(int count) {
    for (volatile int i = 0; i < count; i++);
}

void uart_init_arm(void) {
    // Disable UART
    *UART_CR = 0;
    delay(100); // Short delay

    // Configure baud rate (example for 115200 on a 24MHz clock)
    // This would need to be calculated based on the actual system clock
    // supplied to the UART. For QEMU virt, it's often 24MHz.
    // Baud Rate Divisor = UARTCLK / (16 * Baud Rate)
    // IBRD = integer part, FBRD = fractional part * 64 + 0.5
    // Example: 24,000,000 / (16 * 115200) = 13.020833
    // IBRD = 13
    // FBRD = int(0.020833 * 64 + 0.5) = int(1.333 + 0.5) = 1
    *UART_IBRD = 13;
    *UART_FBRD = 1;

    // Configure line control register: 8 data bits, no parity, one stop bit, FIFOs enabled
    *UART_LCRH = UART_LCRH_WLEN8 | UART_LCRH_FEN;

    // Enable UART, TX, RX
    *UART_CR = UART_CR_UARTEN | UART_CR_TXE | UART_CR_RXE;
    delay(100); // Short delay
}

void uart_putc_arm(char c) {
    // Wait for TX FIFO to not be full
    while (*UART_FR & UART_FR_TXFF);

    *UART_DR = c;
}

// Simple function to print a string using uart_putc_arm
void uart_puts_arm(const char *s) {
    while (*s) {
        uart_putc_arm(*s++);
    }
}
