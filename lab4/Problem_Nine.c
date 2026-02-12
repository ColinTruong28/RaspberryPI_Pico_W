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
        if (i == 7 && position == 3) {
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
    sleep_ms(10);
    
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
    
    // setup the ADC
    adc_init();
    adc_gpio_init(adc_pin);
    adc_select_input(0);
    
    // pwm setup
    
    gpio_set_function(PWM_output, GPIO_FUNC_PWM); // configures the gpio pin to act in PWM instead of being a normal digital io pin
    uint slice_num = pwm_gpio_to_slice_num(PWM_output); // looks up and assigns the PWM slice that belong to the PWM output pin to a variable
    pwm_set_clkdiv(slice_num, 125); // sets the clock divider for the PWM slice
    pwm_set_wrap(slice_num, 99); // sets the tick per cycle to 100 before wrapping
    pwm_set_enabled(slice_num, true); // starts the PWM generator
    

    // initialization period ends
    
    const float conversion_factor = 3.3f / (1 << 12); // bit shift to the left by 12 binary places (basically just 4096 since adc_read returns a raw int value betwee 0-4095)
    
    while (true) {
        uint16_t adc_raw = adc_read();
        float voltage = adc_raw * conversion_factor; // 0 - 3.3
        
        // problem nine code
        int v_int = (int)(voltage * 1000);
        int digits[4] = {
          (int)v_int / 1000, // displays 1000ths place
          (int)(v_int / 100) % 10, // displays 100ths place
          (int)(v_int / 10) % 10, // displays 10ths place
          (int)v_int % 10 // you get it
        };
        
        // problem ten code 
        //float PWM = (voltage/3.3) * 100; // ratio of voltage in percentage
        //pwm_set_chan_level(slice_num, PWM_CHAN_A, PWM);
        
        //int digits[4] = {
        //    (int)PWM / 100, // displays 10ths place
        //    (int)(PWM / 10) % 10, // displays 1s place
        //    (int)PWM % 10, // displays 10s place
        //    (int)(PWM * 10) % 10 // displays 100s place
        //};
        
        for (int i = 0; i < 4; i++) { // loop to actually display
          display_digit(digits[3-i], i);
        }
    }
    
}

