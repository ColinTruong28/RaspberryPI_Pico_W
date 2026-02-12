// import libraries
#include "pico/stdlib.h"
#include "hardware/gpio.h"
#include "hardware/adc.h"
#include "hardware/pwm.h"
#include "hardware/i2c.h"

// define constants
#define I2C_PORT i2c0
#define mpu_addr 0x68

// array for gpio pins
int gpio_pins[7] = {19, 18, 17, 16, 15, 14, 13}; // a through g for seven seg

// anode gpio pin array
int gpio_an[4] = {9, 10, 11, 12};

// decimal point gpio 
const int gpio_dp = 20;

// pwm gpio
const int gpio_pwm = 0;

// gpio for i2c
const int sda_pin = 4;
const int scl_pin = 5;


int num_display[10][7] = {
  {0, 0, 0, 0, 0, 0, 1}, //  0
  {1, 0, 0, 1, 1, 1, 1}, //  1
  {0, 0, 1, 0, 0, 1, 0}, //  2
  {0, 0, 0, 0, 1, 1, 0}, //  3
  {1, 0, 0, 1, 1, 0, 0}, //  4
  {0, 1, 0, 0, 1, 0, 0}, //  5
  {0, 1, 0, 0, 0, 0, 0}, //  6
  {0, 0, 0, 1, 1, 1, 1}, //  7
  {0, 0, 0, 0, 0, 0, 0}, //  8
  {0, 0, 0, 0, 1, 0, 0}  //  9
};

// Display variables
volatile int display_index = 0; // current digit
volatile int display_value = 0; // number to show

// Display a single digit
void display_digit(int num, int digit){
    for(int i=0;i<4;i++) gpio_put(gpio_an[i],0); // turn all anodes off
    gpio_put(gpio_an[digit-1],1);                // turn on current digit
    for(int j=0;j<8;j++) gpio_put(gpio_pins[j],num_display[num][j]);
    if(digit==3) gpio_put(gpio_dp,0); // optional decimal point
}

// Timer callback to multiplex display
int64_t display_callback(alarm_id_t id, void *user_data){
    int temp = display_value * 10; // scale for one decimal
    int digits[4];
    for(int i=3;i>=0;i--){
        digits[i] = temp % 10;
        temp /= 10;
    }

    display_digit(digits[display_index], display_index+1);
    display_index = (display_index + 1) % 4;

    return 2000; // repeat in 2ms -> 500Hz multiplex
}

// initializes gpio pins
void init_pico(){
  stdio_init_all(); // initialize
    
    // initialize gpio pins to output
    for (int i=9; i<21; i++){
      gpio_init(i); // initialize pin
      gpio_set_dir(i, GPIO_OUT); // set GPIO pin to output pin
    }
    
    // initialize i2c
    i2c_init(I2C_PORT, 200000); // set 100kHz
    gpio_set_function(sda_pin, GPIO_FUNC_I2C);
    gpio_set_function(scl_pin, GPIO_FUNC_I2C);
    
    // initializes mpu
    uint8_t init_mpu[2] = {0x6B, 0x00};
    i2c_write_blocking(I2C_PORT, mpu_addr, init_mpu, 2, false);
    
    // initializes accel
    uint8_t init_accel_config[2] = {0x1C, 0x08};
    i2c_write_blocking(I2C_PORT, mpu_addr, init_accel_config, 2, false);
}

// main function call
int main() {
    init_pico(); // initializes gpio pins
    
    // set gpio to pwm
    gpio_set_function(gpio_pwm, GPIO_FUNC_PWM);
    uint slice_num = pwm_gpio_to_slice_num(gpio_pwm);

    // 50 Hz PWM = 20 ms period
    pwm_set_clkdiv(slice_num, 125);     // divides system clock by 125 
    pwm_set_wrap(slice_num, 20000);     // sets wrap to 20,000

    // Enable PWM
    pwm_set_enabled(slice_num, true);

    
    //i2c variables
    uint8_t x_reg_1 = 0x3B; // x-axis register 1
    uint8_t x_reg_2 = 0x3C; // x-axis register 2
    uint8_t data[2];
    uint16_t xraw = 0;
    int16_t xraw2 = 0;
    float accel = 0;
    
    // main loop
    while(true) {
        i2c_write_blocking(I2C_PORT, mpu_addr, &x_reg_1, 1, true);
        i2c_read_blocking(I2C_PORT, mpu_addr, data, 2, false);
        xraw = ((data[0] << 8) | data[1]); // combine x-axis
        xraw2 = (int16_t) xraw; // 2's comp
        accel = (float) xraw2 / 8192; // convert to g
        
        // clamp acceleration to -1 & 1
        if (accel > 1) accel = 1;
        if (accel < -1) accel = -1;
        
        // servo motion = 0.5ms – 2.5ms (wider range)
        float duty_us = 1500 + accel * 2000; // 1500 ± 2000 µs →  -1→-500 µs, +1→3500 µs
        if (duty_us < 400) duty_us = 400;    // clamp to 0.4 ms
        if (duty_us > 2600) duty_us = 2600;  // clamp to 2.6 ms
        pwm_set_chan_level(slice_num, PWM_CHAN_A, (uint16_t)duty_us);



        
        
        if (accel < 0) accel = -accel; // set acceleration to positive value
        display_value = accel;
    }
}

