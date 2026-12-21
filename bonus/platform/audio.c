/*
 *  audio.c: Picosystem sound, see audio.h. A square wave on a PWM pin; the
 *  tone runs by itself until the next call. Author: Thomas Dzubin.
 */
#include "pico/stdlib.h"
#include "hardware/gpio.h"
#include "hardware/pwm.h"

#include "audio.h"
#include "picosystemconsts.h"

void audio_init(void)
{
    uint slice = pwm_gpio_to_slice_num(PS_PIN_AUDIO);

    gpio_set_function(PS_PIN_AUDIO, GPIO_FUNC_PWM);
    pwm_set_wrap(slice, PS_AUDIO_WRAP);
    pwm_set_gpio_level(PS_PIN_AUDIO, 0);
    pwm_set_enabled(slice, true);
}

void audio_stop(void)
{
    pwm_set_gpio_level(PS_PIN_AUDIO, 0);
}

void audio_play_sound(uint32_t left_frequency, uint32_t right_frequency)
{
    uint slice = pwm_gpio_to_slice_num(PS_PIN_AUDIO);
    uint32_t div16;

    (void)right_frequency;
    if (left_frequency == SILENCE) {
        audio_stop();
        return;
    }
    div16 = (uint32_t)(((uint64_t)PS_AUDIO_SYS_HZ * 16u) / ((uint64_t)PS_AUDIO_WRAP * left_frequency));
    if (div16 < 16)
        div16 = 16;                      /* the divider is 1.0 or more */
    if (div16 > 255 * 16 + 15)
        div16 = 255 * 16 + 15;
    pwm_set_clkdiv_int_frac(slice, (uint8_t)(div16 >> 4), (uint8_t)(div16 & 15));
    pwm_set_gpio_level(PS_PIN_AUDIO, PS_AUDIO_DUTY);
}

void audio_play_sound_blocking(uint32_t left_frequency, uint32_t right_frequency, uint32_t duration_ms)
{
    audio_play_sound(left_frequency, right_frequency);
    sleep_ms(duration_ms);
    audio_stop();
}
