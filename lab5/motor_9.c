#include "pico/stdlib.h"
#include "hardware/gpio.h"
#include "hardware/adc.h"
#include "hardware/pwm.h"

void display_digit(int digit, int position);

const int segment_pins[8] = {19,18,17,16,15,14,13,20}; // segment pins for 7 segment display
const int DP = 20; // dp pin (for clarification
const int anode_pins[4] = {12,11,10,9}; // from left to right, it is 1000ths, 100ths, 10ths, most significant 
const int adc_pin = 26; // adc pin
const int PWM_output = 0; // pwm output pin
const int trans_mtr = 22; // transistor motor pin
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

void display_digit(int digit, int position) { // function to display a digit to a specific position on the multidisplay
    for (int i = 0; i < 8; i++) { // cycles through each segment pin
        int value = patterns[digit][i]; 
        if (i == 7 && position == 1) {
          value = ON; //turn on DP if requested
        }
        gpio_put(segment_pins[i], value ? OFF : ON); // goes to each segment pin and turns it off or on depending on the pattern
    }
    
    // Enable one digit
    for (int i = 0; i < 4; i++) {
        if (position != i) {
            gpio_put(anode_pins[i], 0);
        }
    }
    gpio_put(anode_pins[position], 1);
    sleep_ms(5);
    
}

int main() {
    // initialization period begins
    stdio_init_all();
    for (int i = 0; i < 8; i++) {
        gpio_init(segment_pins[i]);
        gpio_set_dir(segment_pins[i], GPIO_OUT);
        gpio_put(segment_pins[i], OFF);
    }
    for (int i = 0; i < 4; i++) {
        gpio_init(anode_pins[i]);
        gpio_set_dir(anode_pins[i], GPIO_OUT);
        gpio_put(anode_pins[i], OFF);
    }
    gpio_init(PWM_output); 
    gpio_init(trans_mtr); // initializes transistor motor pin
    
    // setup the ADC
    adc_init();
    adc_gpio_init(adc_pin);
    adc_select_input(0);
    
    // pwm setup
    
    gpio_set_function(trans_mtr, GPIO_FUNC_PWM); // configures the gpio pin to act in PWM instead of being a normal digital io pin
    uint slice_num = pwm_gpio_to_slice_num(trans_mtr); // looks up and assigns the PWM slice that belong to the PWM output pin to a variable
    pwm_set_clkdiv(slice_num, 250); // sets the clock divider for the PWM slice
    pwm_set_wrap(slice_num, 99); // sets the tick per cycle to 100 before wrapping
    pwm_set_enabled(slice_num, true); // starts the PWM generator
    

    // initialization period ends
    
    const float conversion_factor = 3.3f / (1 << 12); // bit shift to the left by 12 binary places (basically just 4096 since adc_read returns a raw int value betwee 0-4095)
    float adc_data = 0; // adc average used
    float pwm_value = 0;
    uint16_t buffer[10] = {0};
    uint16_t sum = 0; // average sum
    int index = 0;
    bool buffer_full = false;
    float PWM = 0;
    
    
    while (true) {
        uint16_t adc_raw = adc_read();
        sum -= buffer[index]; // remove end
        buffer[index] = adc_raw; // adds most recent adc value to array
        sum += adc_raw; // adds most recent adc value to sum
        index = (index + 1) % 10; // increments index while looping after it hits 10
        if (buffer_full || index == 0) {
          buffer_full = true;
          adc_data = sum/10; // averages data
          PWM = 100 * ((adc_data * conversion_factor) / 3.3); // uses adc average to calculate PWM
        }
        sleep_ms(10); //sleep for a window of 10ms so we get 10 values every 100 ms
      

        pwm_set_chan_level(slice_num, PWM_CHAN_A, 100-PWM); // I have 100-PWM because for some reason it was the opposite of what was expected

        int digits[4] = {
            (int)PWM / 100, // displays 10ths place
            (int)(PWM / 10) % 10, // displays 1s place
            (int)PWM % 10, // displays 10s place
            (int)(PWM * 10) % 10 // displays 100s place
        };
        
        for (int i = 0; i < 4; i++) { // loop to actually display
          display_digit(digits[3-i], i);
        }
    }
    
}

