#include "reward.h"

#include "hardware/pwm.h"
#include "passive_buzzer.h"
#include "pico/stdlib.h"
#include "rgb_led.h"

enum {
    REWARD_SERVO_WRAP = 19999u, // 20 ms period at 1 MHz tick
    REWARD_OPEN_MS = 2000u
};

static uint8_t hit_count;
static uint8_t required_hits;
static bool complete;
static bool box_open;
static absolute_time_t box_close_deadline;
static uint16_t servo_current_us = REWARD_SERVO_CLOSED_US;
static uint16_t servo_start_us = REWARD_SERVO_CLOSED_US;
static uint16_t servo_target_us = REWARD_SERVO_CLOSED_US;
static absolute_time_t servo_move_start;
static bool servo_moving;
static Reward_HitsChangedFn hits_changed;

static void servo_write_us(uint16_t pulse_us)
{
    servo_current_us = pulse_us;
    pwm_set_gpio_level(REWARD_SERVO_PIN, pulse_us);
}

static void servo_start_ramp(uint16_t target_us)
{
    servo_start_us = servo_current_us;
    servo_target_us = target_us;
    servo_move_start = get_absolute_time();
    servo_moving = (servo_start_us != servo_target_us);
}

static void servo_update_ramp(void)
{
    if (!servo_moving) {
        return;
    }

    int64_t elapsed_us = absolute_time_diff_us(servo_move_start, get_absolute_time());
    const int64_t duration_us = (int64_t)REWARD_SERVO_MOVE_MS * 1000;
    if (elapsed_us >= duration_us) {
        servo_write_us(servo_target_us);
        servo_moving = false;
        return;
    }
    if (elapsed_us < 0) {
        elapsed_us = 0;
    }

    float t = (float)elapsed_us / (float)duration_us;
    float eased = t * t * (3.0f - 2.0f * t); // smoothstep ease-in / ease-out
    float pos = (float)servo_start_us + eased * ((float)servo_target_us - (float)servo_start_us);
    servo_write_us((uint16_t)(pos + 0.5f));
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
        NOTE_D5  = 587,
        NOTE_E5  = 659,
        NOTE_G5  = 784,
        NOTE_B5  = 988,
        NOTE_C6  = 1047,
        NOTE_D6  = 1175
    };

    typedef struct {
        uint16_t freq_hz;
        uint16_t play_ms;
        uint16_t rest_ms;
    } melody_note_t;

    static const melody_note_t under_the_sea[] = {
        // The seaweed is always greener (^C ^C-^C ^C B-^D ^C-G)
        {NOTE_C6, 150, 25}, {NOTE_C6, 150, 25}, {NOTE_C6, 150, 25}, {NOTE_C6, 150, 25},
        {NOTE_B5, 150, 25}, {NOTE_D6, 220, 35}, {NOTE_C6, 150, 25}, {NOTE_G5, 320, 140},
        // In somebody else's lake (E G-G-E D-G E)
        {NOTE_E5, 150, 25}, {NOTE_G5, 150, 25}, {NOTE_G5, 150, 25}, {NOTE_E5, 220, 35},
        {NOTE_D5, 150, 25}, {NOTE_G5, 220, 35}, {NOTE_E5, 360, 200},
        // You dream about going up there (^C ^C ^C-^C B-^D ^C G)
        {NOTE_C6, 150, 25}, {NOTE_C6, 150, 25}, {NOTE_C6, 150, 25}, {NOTE_C6, 150, 25},
        {NOTE_B5, 150, 25}, {NOTE_D6, 220, 35}, {NOTE_C6, 150, 25}, {NOTE_G5, 320, 140},
        // But that is a big mistake (E G G E D G-E)
        {NOTE_E5, 150, 25}, {NOTE_G5, 150, 25}, {NOTE_G5, 150, 25}, {NOTE_E5, 220, 35},
        {NOTE_D5, 150, 25}, {NOTE_G5, 220, 35}, {NOTE_E5, 420, 60}
    };

    const size_t count = sizeof(under_the_sea) / sizeof(under_the_sea[0]);
    for (size_t i = 0; i < count; ++i) {
        PassiveBuzzer_SetFrequency(under_the_sea[i].freq_hz);
        PassiveBuzzer_Start();
        sleep_ms(under_the_sea[i].play_ms);
        PassiveBuzzer_Stop();
        sleep_ms(under_the_sea[i].rest_ms);
    }

    PassiveBuzzer_SetFrequency(PASSIVE_BUZZER_TONE_HZ);
}

static void open_reward_box(void)
{
    servo_start_ramp(REWARD_SERVO_OPEN_US);
    box_open = true;
    box_close_deadline = make_timeout_time_ms(REWARD_SERVO_MOVE_MS + REWARD_OPEN_MS);
}

static void close_reward_box(void)
{
    servo_start_ramp(REWARD_SERVO_CLOSED_US);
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
    servo_update_ramp();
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
