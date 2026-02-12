#include "pico/stdlib.h"
#include "hardware/gpio.h"
#include "hardware/adc.h"
#include "hardware/pwm.h"

void display_digit(int digit, int position);

const int segment_pins[8] = {19,18,17,16,15,14,13,20}; // segment pins for 7 segment display
const int DP = 20; // dp pin (for clarification
const int anode_pins[4] = {12,11,10,9}; // from left to right, it is 1000ths, 100ths, 10ths, most significant 
int rpm = 0;
const int PWM_output_A = 0; // pwm output pin for channel A
const int PWM_output_B = 1; // pwm output pin for channel B
const int ON = 0;
const int OFF = 1;
uint16_t freq_slice = 0;

struct repeating_timer timer;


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

    
}

void init_counter(int pin_in) {
    freq_slice = pwm_gpio_to_slice_num(pin_in);
    
    gpio_set_function(pin_in, GPIO_FUNC_PWM);
    
    pwm_config cfg = pwm_get_default_config();
    pwm_config_set_clkdiv_mode(&cfg, PWM_DIV_B_RISING);
    pwm_config_set_clkdiv(&cfg, 1);
    pwm_init(freq_slice, &cfg, false);
}

uint16_t read_freq(int msec) {
    pwm_set_counter (freq_slice, 0); // zeroes counter
    pwm_set_enabled(freq_slice, true); // enables counter
    sleep_ms(msec); // waits
    pwm_set_enabled(freq_slice, false); // read counter
    return (uint16_t) pwm_get_counter(freq_slice);
}

bool display_callback(struct repeating_timer *t) {
    extern int rpm; // make sure rpm is globally accessible
    static int digit_index = 0;

    int digits[4] = {
        (int)rpm / 100,
        (int)(rpm / 10) % 10,
        (int)rpm % 10,
        (int)(rpm * 10) % 10
    };

    display_digit(digits[3 - digit_index], digit_index); // display one digit
    digit_index = (digit_index + 1) % 4; // cycle to next digit

    return true;
}



int main() {
    // initialization period begins
    stdio_init_all();
    init_counter(7);
    
    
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
    gpio_init(PWM_output_A);
    gpio_init(PWM_output_B);
    
    // pwm setup
    
    gpio_set_function(PWM_output_A, GPIO_FUNC_PWM); // configures the gpio pin to act in PWM instead of being a normal digital io pin
    gpio_set_function(PWM_output_B, GPIO_FUNC_PWM); // configures the gpio pin to act in PWM instead of being a normal digital io pin
    uint slice_num_A = pwm_gpio_to_slice_num(PWM_output_A); // looks up and assigns the PWM slice that belong to the PWM output pin to a variable
    uint slice_num_B = pwm_gpio_to_slice_num(PWM_output_B); // looks up and assigns the PWM slice that belong to the PWM output pin to a variable
    pwm_set_clkdiv(slice_num_A, 12.5); // sets the clock divider for the PWM slice
    pwm_set_wrap(slice_num_A, 9999); // sets the tick per cycle to 100 before wrapping
    pwm_set_enabled(slice_num_A, true); // starts the PWM generator
    pwm_set_clkdiv(slice_num_B, 12.5); // sets the clock divider for the PWM slice
    pwm_set_wrap(slice_num_B, 9999); // sets the tick per cycle to 100 before wrapping
    pwm_set_enabled(slice_num_B, true); // starts the PWM generator
    

    // initialization period ends
    

    
    
    // PID control variables from slides
    uint16_t count = 0;
    int window_ms = 1000; // refresh every sec
    int set_point = 100; // desired RPM
    int sp_pwm = (int) ((set_point * 49.809) + 1860.6); // 1860.6 is the initial set point according to the slides
    int error = 0;
    int prev_error = 0;
    float kp = 2;
    float ki = .2;
    int kd = 0;
    int current_pwm = sp_pwm;
    int next_pwm = 0;
    int p_out = 0;
    int i_out = 0;
    
    pwm_set_chan_level(slice_num_A, PWM_CHAN_A, 0);
    pwm_set_chan_level(slice_num_B, PWM_CHAN_B, sp_pwm);
    
    add_repeating_timer_ms(-5, display_callback, NULL, &timer); // refresh every 5ms
    
    while (true) {
        
        // PI Loop
        count = (int) read_freq( window_ms );
        error = sp_pwm - (int) ((3.6211 * count) + 1834.9); // reading count compare with prediction
        p_out = (int) kp * error; // kp term
        i_out = (int) ki * (error + prev_error);
        next_pwm = current_pwm + p_out + i_out;
        pwm_set_chan_level(slice_num_B, PWM_CHAN_B, next_pwm);
        current_pwm = next_pwm; // save corrected value
        prev_error = error; // prev error
        // End of PI Loop
        
        
        rpm = (count * 60) / 700;
        
    }
    
}

