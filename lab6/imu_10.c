#include <stdio.h>
#include "pico/stdlib.h"
#include "hardware/i2c.h"
#include "hardware/pwm.h"

#define I2C_PORT i2c0
#define MPU_ADDX 0x68           // MPU6050 I2C address
#define REG_PWR_MGMT_1 0x6B     // Power management registration
#define REG_ACCEL_CONFIG 0x1C   // Accelerometer config
#define REG_ACCEL_XOUT_H 0x3B   // High byte of accel x
#define ACCEL_CONFIG_VALUE 0x08 // +- 4g full scale range

// self explanatory
#define SDA_PIN 4
#define SCL_PIN 5
#define PWM_A 0
#define PWM_B 1

int ON = 0;
int OFF = 1;

const int segment_pins[8] = {19,18,17,16,15,14,13,20};
const int anode_pins[4] = {12,11,10,9};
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

// Resets MPU6050
void mpu6050_reset() {
    uint8_t reset[] = {REG_PWR_MGMT_1, 0x00};
    i2c_write_blocking(I2C_PORT, MPU_ADDX, reset, 2, false);
    sleep_ms(25);
}

// configures the accelerometer sensitivity
void mpu6050_config() {
    uint8_t accel_config[] = {REG_ACCEL_CONFIG, ACCEL_CONFIG_VALUE};
    i2c_write_blocking(I2C_PORT, MPU_ADDX, accel_config, 2, false);
}

// Read raw 16-bit accelerometer X-axis value
int16_t read_accel_x() {
    uint8_t reg = REG_ACCEL_XOUT_H;
    uint8_t data[2];
    i2c_write_blocking(I2C_PORT, MPU_ADDX, &reg, 1, true); // selects register
    i2c_read_blocking(I2C_PORT, MPU_ADDX, data, 2, false); // reads 2 bytes
    return (int16_t)((data[0] << 8) | data[1]); // combines high + low
}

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
    sleep_ms(5);

    
}

int main() {
    stdio_init_all();
    
    // initializes segments pins
    for (int i = 0; i < 8; i++) {
        gpio_init(segment_pins[i]);
        gpio_set_dir(segment_pins[i], GPIO_OUT);
    }
    for (int i = 0; i < 4; i++) {
        gpio_init(anode_pins[i]);
        gpio_set_dir(anode_pins[i], GPIO_OUT);
    }

    // pwm setup
    gpio_init(PWM_A);
    gpio_init(PWM_B);
    gpio_set_function(PWM_A, GPIO_FUNC_PWM);
    gpio_set_function(PWM_B, GPIO_FUNC_PWM);
    uint slice_A = pwm_gpio_to_slice_num(PWM_A);
    uint slice_B = pwm_gpio_to_slice_num(PWM_B);
    pwm_set_wrap(slice_A, 99);
    pwm_set_clkdiv(slice_A, 125);
    pwm_set_wrap(slice_B, 99);
    pwm_set_clkdiv(slice_B, 125);
    pwm_set_enabled(slice_A, true);
    pwm_set_enabled(slice_B, true);
    
    //setup I2C and MPU6050
    i2c_init(I2C_PORT, 400000);
    gpio_set_function(SDA_PIN, GPIO_FUNC_I2C);
    gpio_set_function(SCL_PIN, GPIO_FUNC_I2C);
    mpu6050_reset();
    mpu6050_config();

    while (true) {
        int16_t raw_x = read_accel_x();
        float ax = raw_x / 8192.0f; // converts raw value to g (where +-4 is the range)
        if (ax > 1.0f) ax = 1.0f;
        if (ax < -1.0f) ax = -1.0f;

        uint duty_A = 0, duty_B = 0;
        if (ax > 0) {
            duty_B = (uint)(ax * 100); //forwards
        } else {
            duty_A = (uint)(-ax * 100);//backwards
        }

        pwm_set_chan_level(slice_A, PWM_CHAN_A, duty_A);
        pwm_set_chan_level(slice_B, PWM_CHAN_B, duty_B);

        float accel = ax * 100; // puts as a number from 0-100
        if (accel < 0) accel = -accel;// reverses direction

        int digits[4] = {
            (int)accel / 100,
            ((int)accel / 10) % 10,
            ((int)accel) % 10,
            ((int)(accel * 10)) % 10
        };

        for (int i = 0; i < 4; i++) {
            display_digit(digits[3 - i], i);
        }
    }
}

