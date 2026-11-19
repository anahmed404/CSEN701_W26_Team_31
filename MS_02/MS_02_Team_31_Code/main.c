#include <stdio.h>
#include "pico/stdlib.h"
#include "web_server.h"

int main() {
    stdio_init_all();
    sleep_ms(2000); // Allow time for USB serial monitor to 1  connect

    printf("=== Starting Milestone 2 System ===\n");

    // Initialize Web Server in AP Mode
    if (!init_web_server("Ballistic_Calibrator", "12345678")) {
        printf("Failed to initialize web server!\n");
        return -1;
    }

    printf("Web server running at IP: %s\n", web_server_get_ip());

    while (1) {
        // Main event loop
        sleep_ms(100);
    }

    return 0;
}
