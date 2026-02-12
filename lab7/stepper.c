// Libraries
#include "pico/stdlib.h"
#include "hardware/gpio.h"
#include "pico/time.h"

// 7-Segment Display Pins
const int LEDa = 19;
const int LEDb = 18;
const int LEDc = 17;
const int LEDd = 16;
const int LEDe = 15;
const int LEDf = 14;
const int LEDg = 13;
const int LEDdp = 20; // decimal point

const int AN1 = 9;
const int AN2 = 10;
const int AN3 = 11;
const int AN4 = 12;

// Button
const int button = 7;

// Stepper motor GPIO pins
const int GPIO_A = 0;
const int GPIO_B = 1;
const int GPIO_C = 2;
const int GPIO_D = 3;

// Variables
int motor_position = 0;   // current position (degrees)
int wait = 2;             // time between steps (ms)
int direc = 1;           
bool last_button_state = 0;

// Arrays for display
const int GPIOpins[8] = {LEDa, LEDb, LEDc, LEDd, LEDe, LEDf, LEDg, LEDdp};
const int ANpins[4] = {AN1, AN2, AN3, AN4};

// 7-segment patterns (active low)
const int num_pattern[10][8] = {
    {0,0,0,0,0,0,1,1}, //0
    {1,0,0,1,1,1,1,1}, //1
    {0,0,1,0,0,1,0,1}, //2
    {0,0,0,0,1,1,0,1}, //3
    {1,0,0,1,1,0,0,1}, //4
    {0,1,0,0,1,0,0,1}, //5
    {0,1,0,0,0,0,0,1}, //6
    {0,0,0,1,1,1,1,1}, //7
    {0,0,0,0,0,0,0,1}, //8
    {0,0,0,0,1,0,0,1}  //9
};

// Display variables
volatile int display_index = 0; // current digit
volatile int display_value = 0; // number to show

// Display a single digit
void display_digit(int num, int digit){
    for(int i=0;i<4;i++) gpio_put(ANpins[i],0); // turn all anodes off
    gpio_put(ANpins[digit-1],1);                // turn on current digit
    for(int j=0;j<8;j++) gpio_put(GPIOpins[j],num_pattern[num][j]);
    if(digit==3) gpio_put(LEDdp,0); // optional decimal point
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

// Stepper pulse function
void apply_pulse(int step, int in1, int in2, int in3, int in4){
    gpio_put(GPIO_A,in1);
    gpio_put(GPIO_B,in2);
    gpio_put(GPIO_C,in3);
    gpio_put(GPIO_D,in4);
    sleep_ms(step);
}

// Simple pseudo random between 90–270
int get_random_angle(){
    static uint32_t seed = 1;
    seed = (1664525 * seed + 1013904223) & 0xFFFFFFFF; // generates seemingly random number using LCG formula to transform seed every time called
    return 90 + (seed % 181); // clamps randomly generated number to 90-270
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
    gpio_set_function(scl_pin, GPIO_FUNC_I2C)
    
    // initializes accel
    uint8_t init_accel_config[2] = {0x1C, 0x08};
    i2c_write_blocking(I2C_PORT, mpu_addr, init_accel_config, 2, false);
    
    // Initialize button
    gpio_init(button); gpio_set_dir(button,GPIO_IN); gpio_pull_up(button);
}

// main function call
int main(){
    init_pico();

    // Start display multiplexing timer
    add_alarm_in_us(1000, display_callback, NULL, true);

    // Move stepper to home (180° CCW)
    for(int i=0;i<512;i++){
        apply_pulse(wait,0,0,1,1);
        apply_pulse(wait,0,1,1,0);
        apply_pulse(wait,1,1,0,0);
        apply_pulse(wait,1,0,0,1);
    }
    motor_position = 180;
    display_value = motor_position;

    while(true){
        bool button_state = !gpio_get(button); // active low
        if(button_state && !last_button_state){
            // Flip direction
            direc *= -1;

            // Generates random angle and calculates the steps to get to that angle
            int random_deg = get_random_angle();
            int steps = (int)(random_deg * 2048.0 / 360.0);

            for(int i=0;i<steps/4;i++){
                if(direc==1){ // CCW
                    apply_pulse(wait,0,0,1,1);
                    apply_pulse(wait,0,1,1,0);
                    apply_pulse(wait,1,1,0,0);
                    apply_pulse(wait,1,0,0,1);
                } else { // CW
                    apply_pulse(wait,1,0,0,1);
                    apply_pulse(wait,1,1,0,0);
                    apply_pulse(wait,0,1,1,0);
                    apply_pulse(wait,0,0,1,1);
                }
            }

            // Update motor position
            motor_position += direc * random_deg;
            
            // wraps motor position if it goes past 0/360
            if(motor_position <0) motor_position+=360;
            if(motor_position >=360) motor_position-=360;

            display_value = motor_position; // update displayed value
        }
        last_button_state = button_state;

        sleep_ms(20); // debounce
    }
}

