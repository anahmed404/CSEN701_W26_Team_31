#include "reward.h"

#include "hardware/pwm.h"
#include "passive_buzzer.h"
#include "pico/stdlib.h"
#include "rgb_led.h"

enum {
    REWARD_SERVO_WRAP = 19999u, // 20 ms period at 1 MHz tick
    REWARD_SERVO_CLOSED_US = 500u, // 0°
    REWARD_SERVO_OPEN_US = 1500u,  // 90°
    REWARD_OPEN_MS = 2000u
};

static uint8_t hit_count;
static uint8_t required_hits;
static bool complete;
static bool box_open;
static absolute_time_t box_close_deadline;
static Reward_HitsChangedFn hits_changed;

static void servo_write_us(uint16_t pulse_us)
{
    pwm_set_gpio_level(REWARD_SERVO_PIN, pulse_us);
}

static void servo_init(void)
{
    gpio_set_function(REWARD_SERVO_PIN, GPIO_FUNC_PWM);
    uint slice = pwm_gpio_to_slice_num(REWARD_SERVO_PIN);
    pwm_set_clkdiv(slice, 125.0f); // 125 MHz / 125 = 1 MHz
    pwm_set_wrap(slice, REWARD_SERVO_WRAP);
    servo_write_us(REWARD_SERVO_CLOSED_US);
    pwm_set_enabled(slice, true);
}

static void notify_hits_changed(void)
{
    if (hits_changed) {
        hits_changed(hit_count, required_hits);
    }
}

static void play_hit_chime(void)
{
    PassiveBuzzer_Start();
    sleep_ms(80);
    PassiveBuzzer_Stop();
}

static void play_victory_jingle(void)
{
    enum {
        // One octave higher than written (C#5-C#6) so the passive buzzer is
        // closer to its resonant frequency and noticeably louder.
        NOTE_CS5 = 554,
        NOTE_DS5 = 622,
        NOTE_E5  = 659,
        NOTE_GS5 = 831,
        NOTE_A5  = 880,
        NOTE_B5  = 988,
        NOTE_CS6 = 1109,
        TAB_COL_MS = 95,
        NOTE_GAP_MS = 30
    };

    typedef struct {
        uint16_t freq_hz;
        uint8_t total_cols;
        uint8_t sound_cols; // 0 = sound for (total_cols * TAB_COL_MS - NOTE_GAP_MS)
    } BuzzerNote;

    static const BuzzerNote melody[] = {
        // 4|C-----d-e---e---e---a---a-|
        {NOTE_CS5,  6, 0},
        {NOTE_DS5,  2, 0},
        {NOTE_E5,   4, 0},
        {NOTE_E5,   4, 0},
        {NOTE_E5,   4, 0},
        {NOTE_A5,   4, 0},
        {NOTE_A5,   4, 0}, // 2 cols + 2 leading cols of bar 1

        // 5|--C---C-------------------| / 4|------------b-a-----------|
        {NOTE_CS6,  4, 0},
        {NOTE_CS6,  6, 0},
        {NOTE_B5,   2, 0},
        {NOTE_A5,  17, 9}, // 13 cols + 4 leading cols of bar 2

        // 4|----G---a---b-------------|
        {NOTE_GS5,  4, 0},
        {NOTE_A5,   4, 0},
        {NOTE_B5,  16, 9}, // 14 cols + 2 leading cols of bar 3

        // 5|--C-----------------------| / 4|--------b-a---------------|
        {NOTE_CS6,  6, 0},
        {NOTE_B5,   2, 0},
        {NOTE_A5,  16, 10} // 16 cols
    };

    const size_t count = sizeof(melody) / sizeof(melody[0]);
    for (size_t i = 0; i < count; ++i) {
        uint32_t total_ms = (uint32_t)melody[i].total_cols * TAB_COL_MS;
        uint32_t on_ms = melody[i].sound_cols
                             ? (uint32_t)melody[i].sound_cols * TAB_COL_MS
                             : total_ms - NOTE_GAP_MS;
        uint32_t off_ms = total_ms - on_ms;

        PassiveBuzzer_SetFrequency(melody[i].freq_hz);
        PassiveBuzzer_Start();
        sleep_ms(on_ms);
        PassiveBuzzer_Stop();
        sleep_ms(off_ms);
    }

    PassiveBuzzer_SetFrequency(PASSIVE_BUZZER_TONE_HZ);
}

static void open_reward_box(void)
{
    servo_write_us(REWARD_SERVO_OPEN_US);
    box_open = true;
    box_close_deadline = make_timeout_time_ms(REWARD_OPEN_MS);
}

static void close_reward_box(void)
{
    servo_write_us(REWARD_SERVO_CLOSED_US);
    box_open = false;
}

void Reward_Init(void)
{
    hits_changed = NULL;
    servo_init();
    RGBLed_Init(true);
    PassiveBuzzer_Init();
    Reward_Reset();
}

void Reward_SetHitsChangedCallback(Reward_HitsChangedFn fn)
{
    hits_changed = fn;
}

void Reward_SetRequiredHits(uint8_t hits)
{
    if (hits < 1u) {
        hits = 1u;
    }
    if (hits > 9u) {
        hits = 9u;
    }
    required_hits = hits;
    hit_count = 0;
    complete = false;
    close_reward_box();
    RGBLed_Set(false, false, false);
    notify_hits_changed();
}

void Reward_Reset(void)
{
    hit_count = 0;
    required_hits = 0;
    complete = false;
    close_reward_box();
    RGBLed_Set(false, false, false);
    PassiveBuzzer_Stop();
    notify_hits_changed();
}

Reward_HitResult Reward_RegisterHit(void)
{
    if (complete || required_hits == 0u) {
        return REWARD_HIT_IGNORED;
    }

    hit_count++;
    if (hit_count < required_hits) {
        play_hit_chime();
        notify_hits_changed();
        return REWARD_HIT_COUNTED;
    }

    complete = true;
    RGBLed_Set(false, false, true);
    play_victory_jingle();
    open_reward_box();
    notify_hits_changed(); // current >= target => web shows TARGET CALIBRATED
    return REWARD_HIT_COMPLETE;
}

void Reward_Poll(void)
{
    if (box_open && time_reached(box_close_deadline)) {
        close_reward_box();
    }
}

uint8_t Reward_GetHits(void)
{
    return hit_count;
}

uint8_t Reward_GetRequiredHits(void)
{
    return required_hits;
}

bool Reward_IsComplete(void)
{
    return complete;
}
