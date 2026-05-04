#include "config.h"

#include "pico/stdlib.h"

#include "hardware/gpio.h"
#include "hardware/pwm.h"
#include "hardware/irq.h"

void pwm_irq() {
    // Static as these values have to retain their values accross calls
    static int value = 0;
    static bool fadeout = false;

    // Clear the flag so that it can be set again in the future
    pwm_clear_irq(pwm_gpio_to_slice_num(LED_PIN));

    if(fadeout) {
        value--;

        // If value is underflowing
        if(value < 0) {
            value = 0;
            fadeout = false;
        }
    } else {
        value++;

        // If value is going to overflow
        // Here max limit is 256 as we're going to be squaring this in the final output
        // and 256 ^ 2 is 65536, the max value of the pwm
        // We square it to give that premium feel to our perception
        if(value > 256) {
            value = 256;
            fadeout = true;
        }
    }

    // Now set the PWM pin value to the square of the value
    // Also we'll subtract 1 is the value is 256 because 65536 will cause the value to roll over to 0
    pwm_set_gpio_level(LED_PIN, value * value - (value == 256));
}

int main() {
    // Commented as I don't really need it now
    // stdio_init_all();

    // Initlise GPIO
    gpio_set_function(LED_PIN, GPIO_FUNC_PWM);
    uint slice_num = pwm_gpio_to_slice_num(LED_PIN);

    // Clear the IRQs and set our own
    pwm_clear_irq(slice_num);
    pwm_set_irq_enabled(slice_num, true);
    // pwm_irq gets called when ever the counter overflows i.e. 65535 rolls back to 0
    irq_set_exclusive_handler(PWM_IRQ_WRAP, pwm_irq);
    irq_set_enabled(PWM_IRQ_WRAP, true);

    // Configure PWM and actually start running it
    pwm_config config = pwm_get_default_config();
    pwm_config_set_clkdiv(&config, 8.0f); // Here 8f is the divider
                                        // So the counter gets incremented by 1 every 8 clock cycles
                                        // We can calculate the number of times it will overflow every second by using
                                        // cpu_clk / (65536 * 8)
                                        // So in this case the function should be called approx 240 times per second
    pwm_init(slice_num, &config, true);

    // Now the main loop to prevent the program from exiting
    while(true) {
        // This is needed to ensure the compiler doesn't eat this loop up
        tight_loop_contents();
    }

    return 0;
}