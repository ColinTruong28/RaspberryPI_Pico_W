#include "pico/stdlib.h"
#include "hardware/gpio.h"
#include "hardware/adc.h"
#include "hardware/pwm.h"

volatile int display_index = 0;
volatile float display_num = 0;

int gpio_pins[7] = {19,18,17,16,15,14,13}; // a through g for seven seg

//anode gpio pin array 
int gpio_an[4] = {9,10,11,12};

//decimal point gpio pin array
const int gpio_dp = 20;

//gpio pins for pwm
const int gpio_pwm = 0;
const int gpio_pwm2 = 1;

// encoder gpio pin
const int gpio_enc = 3;

// frequency slice of encoder counter
int freq_slice;

// 2-D array to cycle through for seven segment display
const int num_display[10][7] = {
    {0,0,0,0,0,0,1}, // 0
    {1,0,0,1,1,1,1}, // 1
    {0,0,1,0,0,1,0}, // 2
    {0,0,0,0,1,1,0}, // 3
    {1,0,0,1,1,0,0}, // 4
    {0,1,0,0,1,0,0}, // 5
    {0,1,0,0,0,0,0}, // 6
    {0,0,0,1,1,1,1}, // 7
    {0,0,0,0,0,0,0}, // 8
    {0,0,0,1,1,0,0} // 9
};

// display a number on 7-seg
void display(int num) {
    //num is index of num_display
    
    //initialize a display for all seven segments
    for (int i = 0; i < 7; i ++) {
        gpio_put(gpio_pins[i], num_display[num][i]);
    }
}

int digit_index (float num, int index) {
    // num is the number given
    // index is the index (0-3)
    
    int scaled = (int)(num * 10);
    
    int digits[4] = {3};
    
    for (int i = 3; i >= 0; i--) {
        digits[i] = scaled % 10;
        scaled = scaled / 10;
    }
    
    return digits[index];
    
}

void light_an(int index) {
    for(int i = 0; i < 4; i++) {
        if (index == i) {
            gpio_put(gpio_an[i],1); // light an anode
        } else {
            gpio_put(gpio_an[i],0); // pull down anode
        }
    }
}

int64_t display_callback(alarm_id_t id, void *user_data) {
    light_an(display_index); // light anode
    gpio_put(gpio_dp, (display_index != 2));
    display(digit_index(display_num, display_index));
    display_index = (display_index + 1) % 4;
    return 1000;
}

void init_pico() {
    stdio_init_all();
    
    gpio_set_function(gpio_pwm, GPIO_FUNC_PWM);
    gpio_set_function(gpio_pwm2, GPIO_FUNC_PWM);
    
    for (int i = 9; i < 21; i++) {
        gpio_init(i); 
        gpio_set_dir(i, GPIO_OUT);
    }
    
}

void init_counter (int gpio_in) {
    freq_slice = pwm_gpio_to_slice_num(gpio_in);
    gpio_set_function(gpio_in, GPIO_FUNC_PWM);
    
    pwm_config cfg = pwm_get_default_config();
    pwm_config_set_clkdiv_mode(&cfg, PWM_DIV_B_RISING);
    pwm_config_set_clkdiv(&cfg, 1);
    pwm_init(freq_slice, &cfg, false);
}

uint16_t read_freq(int msec) {
    pwm_set_counter(freq_slice, 0);
    pwm_set_enabled(freq_slice, true);
    sleep_ms(msec);
    pwm_set_enabled(freq_slice, true);
    return (uint16_t) pwm_get_counter(freq_slice);
}

int main() {
    init_pico();
    init_counter(gpio_enc);
    
    add_alarm_in_us(1000, display_callback, NULL, true);
    
    uint slice_num = pwm_gpio_to_slice_num(gpio_pwm);
    pwm_set_clkdiv(slice_num, 1); // sets the clock divider for the PWM slice
    pwm_set_wrap(slice_num, 12500); // sets the tick per cycle to 100 before wrapping
    pwm_set_enabled(slice_num, true); // starts the PWM generator
    uint slice_num2 = pwm_gpio_to_slice_num(gpio_pwm2);
    pwm_set_clkdiv(slice_num2, 1); // sets the clock divider for the PWM slice
    pwm_set_wrap(slice_num2, 12500); // sets the tick per cycle to 100 before wrapping
    pwm_set_enabled(slice_num2, true); // starts the PWM generator
    
    // PID control variables from slides
    uint16_t count = 0;
    int window_ms = 1000; // refresh every sec
    int set_point = 100; // desired RPM
    int sp_pwm = (int) ((set_point * 49.809) + 1860.6); // 1860.6 is the initial set point according to the slides
    int error = 0;
    int prev_error = 0;
    float kp = 2.5;
    float ki = 2;
    int kd = 0;
    int current_pwm = sp_pwm;
    int next_pwm = 0;
    int p_out = 0;
    int i_out = 0;
    int current_rpm = 100;
    
    pwm_set_chan_level(slice_num, PWM_CHAN_A, 0);
    pwm_set_chan_level(slice_num2, PWM_CHAN_B, sp_pwm);
  
    while (true) {
        
        // PI Loop
        count = (int) read_freq( window_ms );
        current_rpm = (count*60) / 700;
        //error = sp_pwm - (int) ((3.6211 * count) + 1834.9); // reading count compare with prediction
        error = set_point - current_rpm;
        p_out = (int) kp * error; // kp term
        i_out = (int) ki * (error + prev_error);

        next_pwm = p_out + i_out;
        pwm_set_chan_level(slice_num2, PWM_CHAN_B, next_pwm + 6000);
        current_pwm = next_pwm; // save corrected value
        prev_error = error; // prev error
        display_num = current_rpm;
    }
}
