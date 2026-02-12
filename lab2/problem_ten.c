#include "pico/stdlib.h"

const int segment_pins[8] = {19,18,17,16,15,14,13,3}; // all gpio pins we will be using for the seven segment display
const int display_pin = 18;
const int ON = 0;
const int OFF = 1;

const int SASE[4][8] = { // 2D array of the combinations need to spell out the word SASE
    {0,1,0,0,1,0,0,1}, // S
    {0,0,0,1,0,0,0,1}, // A
    {0,1,0,0,1,0,0,1}, // S
    {0,1,1,0,0,0,0,1}  // E
};



int main() {
    stdio_init_all(); // initializes pico
    for (int i = 0; i < 8; i++) {
        gpio_init(segment_pins[i]); // initializes all the gpio pins we will be using
        gpio_set_dir(segment_pins[i], GPIO_OUT); // sets all initializes pins to output
        gpio_put(segment_pins[i], OFF); // ensures all LEDs are turned off (just in case)
    }
    while (true) {   // loop that ensures SASE will be repeatedly played until interupted   
        for (int i = 0; i < 4; i++) { // runs through each row of 2D array
          for (int j = 0; j < 8; j++) { // runs through each column of 2D array
            gpio_put(segment_pins[j], SASE[i][j] ? OFF:ON); // turns on/off a segment of the seven
          }
          sleep_ms(300);
        }
        sleep_ms(700);
    }
      
    
    
    
    
}

