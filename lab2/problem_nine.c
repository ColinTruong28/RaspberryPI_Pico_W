#include "pico/stdlib.h" // including/importing pico library

const int segment_pins[8] = {19,18,17,16,15,14,13,3}; // all gpio pins we use for seven segment display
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

const int SASE[4][8] = { // will be used later
    {0,1,0,0,1,0,0,1},
    {0,0,0,1,0,0,0,1},
    {0,1,0,0,1,0,0,1},
    {0,1,1,0,0,0,0,1}
};

void display_digit(int digit) {   // function to display digits on the seven segment display
    for (int i = 0; i < 8; i++) { // for loop that goes through each gpio segment we use
        gpio_put(segment_pins[i], patterns[digit][i] ? OFF : ON); // checks in the 2D array patterns to ensure to turn on and off the specific lights that correlate to the number chosen through the parameter digit
    }
    
    sleep_ms(500); // slight delay
    for (int i = 0; i < 8; i++) {
    gpio_put(segment_pins[i], OFF); // turns all segments off
    }
}

int main() {
    stdio_init_all();    // initializes the pico
    for (int i = 0; i < 8; i++) {     // initializes all the used gpio segments
        gpio_init(segment_pins[i]);
        gpio_set_dir(segment_pins[i], GPIO_OUT); // sets all gpio segments to output
        gpio_put(segment_pins[i], OFF); // ensures all LEDs are off initially (just in case)
    }
    while (true) {                // this while loop initializes the continuous loop that will run until the program is interupted
        for (int i = 0; i < 10; i++) { // for loop traverse will display each digit in order from 0-9
          display_digit(i);
        }
        
      } 
}

