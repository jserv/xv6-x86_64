#ifndef XV6_UART_ARM_H
#define XV6_UART_ARM_H

// Assuming PL011 UART on QEMU virt machine
#define UART0_BASE 0x09000000  // Base address of PL011 UART0

// PL011 UART registers, offsets from UART0_BASE
#define UART_DR    (volatile unsigned int *)(UART0_BASE + 0x00) // Data Register
#define UART_FR    (volatile unsigned int *)(UART0_BASE + 0x18) // Flag Register
#define UART_IBRD  (volatile unsigned int *)(UART0_BASE + 0x24) // Integer Baud Rate Divisor
#define UART_FBRD  (volatile unsigned int *)(UART0_BASE + 0x28) // Fractional Baud Rate Divisor
#define UART_LCRH  (volatile unsigned int *)(UART0_BASE + 0x2C) // Line Control Register
#define UART_CR    (volatile unsigned int *)(UART0_BASE + 0x30) // Control Register

// Flags in UART_FR
#define UART_FR_TXFF (1 << 5) // Transmit FIFO full
#define UART_FR_RXFE (1 << 4) // Receive FIFO empty

// Bits in UART_LCRH
#define UART_LCRH_WLEN8 (3 << 5) // 8-bit word length
#define UART_LCRH_FEN   (1 << 4) // Enable FIFOs

// Bits in UART_CR
#define UART_CR_UARTEN (1 << 0) // UART enable
#define UART_CR_TXE    (1 << 8) // Transmit enable
#define UART_CR_RXE    (1 << 9) // Receive enable

#endif // XV6_UART_ARM_H
