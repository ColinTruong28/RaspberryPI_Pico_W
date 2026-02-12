// necessary libraries for the lab, as as imports the header files/functions for the hardware on the board (timer and gpio pins)
#include "pico/stdlib.h"
#include "hardware/timer.h"
#include "hardware/gpio.h"

struct repeating_timer my_timer; // initializes a repeating_timer object called "my_timer"
void display_digit(int digit); // defines the function display digit
int click_counter = 0; // click counter to keep track of how many times the button has been pushed

bool cb_timer(struct repeating_timer *t) { // timer call back function everytime the repeating timer object initiates an interupt
    click_counter = (click_counter + 1) % 10;  // wrap around 0–9
    display_digit(click_counter);
    return true; // keep repeating
}


const int segment_pins[8] = {19,18,17,16,15,14,13,3}; // gpio pins connected to the 7 segment display
const int switch_pin = 7; // pin connected to the button
// defines Off and On so I don't get confused lol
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
    {0,1,0,0,1,0,0,1}, // S
    {0,0,0,1,0,0,0,1}, // A
    {0,1,0,0,1,0,0,1}, // S
    {0,1,1,0,0,0,0,1}  // E
};

void display_digit(int digit) {
    for (int i = 0; i < 8; i++) {
        gpio_put(segment_pins[i], patterns[digit][i] ? OFF : ON); //traverses through the 2D array "patterns" and turns on and off light segments dependent on what number what put in as the parameter for calling this function
    }
    
}

void increment_clicks() { // self explanatory
    click_counter = (click_counter + 1) % 10;  // wrap 0–9
    display_digit(click_counter); // displays the updated click counter
}

void bounce() { // no delay click counting function
    if (gpio_get(switch_pin) == 0) {
        increment_clicks();
    }
}

void debounce() { // debounce click counting function (waits 3 ms)
    if (gpio_get(switch_pin) == 0) {
        sleep_ms(3);
        if (gpio_get(switch_pin) == 1) { // checks that the button has been let go
          increment_clicks();
        }
    }
}

int main() {
    // initialization period begins
    stdio_init_all();
    for (int i = 0; i < 8; i++) {
        gpio_init(segment_pins[i]);
        gpio_set_dir(segment_pins[i], GPIO_OUT);
        gpio_put(segment_pins[i], OFF);
    }
    
    gpio_init(switch_pin);
    gpio_set_dir(switch_pin, GPIO_IN);
    gpio_pull_up(switch_pin);
    
    add_repeating_timer_ms(1000, cb_timer, NULL, &my_timer); // points to the repeating_timer objects and calls back the function cb_timer function every 1000ms
    // initialization period ends
    
    display_digit(0);
    while (true) {
        // debounce(); ignore
    }
    
    
    
    
}

