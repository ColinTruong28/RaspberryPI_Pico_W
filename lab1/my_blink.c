#include "pico/stdlib.h"
#include "pico/cyw43_arch.h"

int main() {
    stdio_init_all();

    if (cyw43_arch_init()) {
	printf("Wi-Fi init failed");
	return -1;
    }
    while(true) {
	cyw43_arch_gpio_put(CYW43_WL_GPIO_LED_PIN, 1);
	sleep_ms(500);
	cyw43_arch_gpio_put(CYW43_WL_GPIO_LED_PIN, 0);
	sleep_ms(500);
    }
}


for (int i = 0; i < 8; i++) {
        gpio_init(segment_pins[i]);
        gpio_set_dir(segment_pins[i], GPIO_OUT);
        gpio_put(segment_pins[i], OFF);
    }

    while (true) {
        for (int i = 0; i < 10; i++) {
          display_digit(i);
        }
        
        for (int i = 0; i < 7; i++) {
          gpio_put(segment_pins[i], ON);
          sleep_ms(500);
          gpio_put(segment_pins[i], OFF);
        }
        
        while (true) {
        for (int i = 0; i < 4; i++) {
          for (int j = 0; j < 8; j++) {
            gpio_put(segment_pins[j], SASE[i][j] ? OFF:ON);
          }
          sleep_ms(300);
        }
        sleep_ms(700);
        }
        
    }

