// ARM64 C entry point

// Forward declarations for UART functions that will be in uartarm.c
void uart_init_arm(void);
void uart_puts_arm(const char *s);

// kmain_arm: C entry point for the ARM64 kernel
void kmain_arm(void) {
    // Initialize UART
    uart_init_arm();

    // Print a message to the UART
    uart_puts_arm("kmain_arm running!\r\n");
    uart_puts_arm("ARM64 xv6 variant booting...\r\n");

    // Infinite loop - further OS initialization will go here in the future
    while (1) {
        //asm volatile("wfi"); // Wait for interrupt - good for power saving
    }
}
