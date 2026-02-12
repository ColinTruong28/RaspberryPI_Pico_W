#include "pico/stdlib.h"
#include "hardware/timer.h"
#include "hardware/gpio.h"

struct repeating_timer my_timer;
void display_digit(int digit);
int click_counter = 0;

bool cb_timer(struct repeating_timer *t) {
    click_counter = (click_counter + 1) % 10;  // wrap around 0–9
    display_digit(click_counter);
    return true; // keep repeating
}


const int segment_pins[8] = {19,18,17,16,15,14,13,3};
const int switch_pin = 7;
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
    
}

void increment_clicks() {
    click_counter = (click_counter + 1) % 10;  // wrap 0–9
    display_digit(click_counter);
}

void bounce() {
    if (gpio_get(switch_pin) == 0) {
        increment_clicks();
    }
}

void debounce() {
    if (gpio_get(switch_pin) == 0) {
        sleep_ms(50);
        increment_clicks();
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
    
    add_repeating_timer_ms(1000, cb_timer, NULL, &my_timer);
    // initialization period ends
    
    display_digit(0);
    while (true) {
        //debounce();
    }
    
    
    
    
}

