#include "pico/stdlib.h"

const int segment_pins[8] = {19,18,17,16,15,14,13,3};
const int display_pin = 18;
const int ON = 0;
const int OFF = 1;


const int patterns[10][8] = {
    {0,0,0,0,0,0,1,1}, // 0
    {1,0,0,1,1,1,1,1}, // 1
    {0,0,1,0,0,1,0,1}, // 2
    {0,0,0,0,1,1,0,1}, // 3
    {1,0,0,1,1,0,0,1}, // 4
    {0,1,0,0,1,0,0,1}, // 5
    {0,1,0,0,0,0,0,1}, // 6
    {0,0,0,1,1,1,1,1}, // 7
    {0,0,0,0,0,0,0,1}, // 8
    {0,0,0,1,1,0,0,1} // 9
};

const int SASE[4][8] = {
    {0,1,0,0,1,0,0,1},
    {0,0,0,1,0,0,0,1},
    {0,1,0,0,1,0,0,1},
    {0,1,1,0,0,0,0,1}
};

void display_digit(int digit) {
    for (int i = 0; i < 8; i++) {
        gpio_put(segment_pins[i], patterns[digit][i] ? OFF : ON);
    }
    
    sleep_ms(500);
    for (int i = 0; i < 8; i++) {
    gpio_put(segment_pins[i], OFF);
    }
}

int main() {
    stdio_init_all();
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
    
    
    
    
}

