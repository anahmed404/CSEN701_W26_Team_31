#include "passive_buzzer.h"

#include "hardware/clocks.h"
#include "hardware/pwm.h"
#include "pico/critical_section.h"
#include "pico/stdlib.h"

enum {
    BUZZER_PWM_DIVIDER = 16
};

typedef enum {
    BUZZER_PHASE_IDLE = 0,
    BUZZER_PHASE_PLAYING,
    BUZZER_PHASE_RESTING
} buzzer_phase_t;

static uint16_t tone_level;
static critical_section_t buzzer_cs;
static bool buzzer_cs_inited;
static buzzer_phase_t phase = BUZZER_PHASE_IDLE;
static const PassiveBuzzer_Note *active_notes;
static size_t active_count;
static size_t active_index;
static absolute_time_t phase_deadline;

static const PassiveBuzzer_Note hit_chime[] = {
    { PASSIVE_BUZZER_TONE_HZ, 80, 0 }
};

/* Under the Sea (The Little Mermaid) - Intro + Verse 1 + Chorus 1 */
static const PassiveBuzzer_Note under_the_sea_full[] = {
    { 587, 130,   20}, { 698, 130,   20}, { 932, 130,   20}, {1175, 280,   20},
    {1175, 280,   20}, { 932, 130,   20}, {1047, 280,   20}, {1245, 280,   20},
    {1175, 280,   20}, { 932, 280,   20}, { 466, 130,   20}, { 587, 130,   20},
    { 698, 130,   20}, { 932, 280,   20}, { 932, 280,   20}, { 523, 130,   20},
    { 880, 280,   20}, {1047, 280,   20}, { 932, 300,  300}, { 587, 130,   20},
    { 698, 130,   20}, { 932, 130,   20}, {1175, 280,   20}, {1175, 280,   20},
    { 932, 130,   20}, {1047, 280,   20}, {1245, 280,   20}, {1175, 280,   20},
    { 932, 280,   20}, { 466, 130,   20}, { 587, 130,   20}, { 698, 130,   20},
    { 932, 280,   20}, { 932, 280,   20}, { 523, 130,   20}, { 880, 280,   20},
    {1047, 280,   20}, { 932,  55,   20}, { 587,  55,   20}, { 932,  55,   20},
    { 587,  55,   20}, { 932,  55,   20}, { 587,  55,   20}, { 932, 150,  220},
    { 698, 142,   20}, { 932, 169,  117}, { 932, 147,  134}, { 932, 103,   39},
    { 880, 206,   92}, {1047, 223,   83}, { 932, 241,   64}, { 698, 170,  433},
    { 587, 130,   48}, { 698, 156,  130}, { 698, 158,  119}, { 698, 141,   20},
    { 523, 245,   57}, { 698, 203,   81}, { 587, 345,  583}, { 698, 138,   28},
    { 932, 159,  124}, { 932,  78,   75}, { 932, 192,  105}, { 880, 183,  119},
    {1047, 197,   89}, { 932, 247,   69}, { 698, 191,  365}, { 587, 138,   48},
    { 698, 161,  137}, { 698, 147,  140}, { 698, 146,   20}, { 523, 211,   81},
    { 698, 212,   60}, { 587, 412,  504}, { 784, 138,   42}, { 932, 167,  128},
    { 932, 181,  106}, { 784, 131,   27}, { 698, 223,   74}, { 932, 197,   92},
    { 698, 239,   86}, { 932, 181,  410}, {1047, 116,   64}, {1047, 161,  123},
    {1047, 177,   95}, { 932,  83,   86}, {1175, 191,   96}, {1047, 205,   98},
    { 932, 270,  644}, { 784, 109,   41}, { 932, 178,  108}, { 932, 191,   93},
    { 784, 123,   33}, { 698, 248,   50}, { 932, 202,   92}, { 698, 275,   52},
    { 932, 197,  395}, {1047, 106,   71}, {1047, 153,  133}, {1047, 169,   90},
    { 932,  86,  102}, {1175, 177,  107}, {1047, 181,   97}, { 932, 247, 1044},
    {1175, 133,   40}, {1047, 159,   99}, { 932, 125,   30}, { 784, 367, 1274},
    {1175, 161,  106}, {1047, 169,  100}, { 932,  78,   80}, {1047, 458, 1259},
    {1175, 161,  105}, {1047, 188,   71}, { 932, 149,   20}, { 784, 286,   20},
    { 622, 109,   58}, {1175, 203,   80}, {1047, 181,   97}, { 932, 134,   41},
    { 784, 255,   37}, { 698, 153,   22}, {1175, 169,  118}, {1047, 186,   86},
    { 932, 102,   56}, {1175, 502, 1203}, {1175, 181,  102}, {1047, 192,   85},
    { 932, 112,   38}, { 784, 242,   63}, { 932, 211,  103}, { 932, 253,   20},
    { 784, 119,   50}, {1047, 227,  370}, {1047, 206,  108}, { 932, 147,  116},
    {1047,  78,  122}, {1175, 164,  109}, {1175, 158,   20}, {1047, 150,  117},
    {1047, 127,   20}, { 932, 269,  486}, {1175, 188,  107}, {1047, 186,   80},
    { 932, 116,   54}, { 784, 255,   37}, { 698, 141,   32}, {1175, 180,  111},
    {1047, 200,   69}, { 932, 111,   64}, { 784, 255,   53}, { 698, 150,   28},
    {1175, 180,   97}, {1047, 200,   73}, { 932, 100,   80}, { 932, 525,   60}
};

static void start_note_locked(size_t idx)
{
    const PassiveBuzzer_Note *note = &active_notes[idx];
    if (note->freq_hz > 0u) {
        PassiveBuzzer_SetFrequency(note->freq_hz);
        PassiveBuzzer_Start();
    } else {
        PassiveBuzzer_Stop();
    }
    phase = BUZZER_PHASE_PLAYING;
    phase_deadline = make_timeout_time_ms(note->play_ms);
}

void PassiveBuzzer_Init(void)
{
    if (!buzzer_cs_inited) {
        critical_section_init(&buzzer_cs);
        buzzer_cs_inited = true;
    }

    const uint counts = clock_get_hz(clk_sys) / (BUZZER_PWM_DIVIDER * PASSIVE_BUZZER_TONE_HZ);
    tone_level = (uint16_t)(counts / 2u);

    pwm_config config = pwm_get_default_config();
    pwm_config_set_clkdiv_int(&config, BUZZER_PWM_DIVIDER);
    pwm_config_set_wrap(&config, (uint16_t)(counts - 1u));
    pwm_init(pwm_gpio_to_slice_num(PASSIVE_BUZZER_PIN), &config, true);
    gpio_set_function(PASSIVE_BUZZER_PIN, GPIO_FUNC_PWM);
    gpio_set_drive_strength(PASSIVE_BUZZER_PIN, GPIO_DRIVE_STRENGTH_12MA);
}

void PassiveBuzzer_SetFrequency(uint32_t freq_hz)
{
    if (freq_hz == 0u) {
        PassiveBuzzer_Stop();
        return;
    }

    uint32_t counts = clock_get_hz(clk_sys) / (BUZZER_PWM_DIVIDER * freq_hz);
    if (counts < 2u) {
        counts = 2u;
    } else if (counts > 65536u) {
        counts = 65536u;
    }

    tone_level = (uint16_t)(counts / 2u);
    pwm_set_wrap(pwm_gpio_to_slice_num(PASSIVE_BUZZER_PIN), (uint16_t)(counts - 1u));
}

void PassiveBuzzer_Start(void)
{
    pwm_set_gpio_level(PASSIVE_BUZZER_PIN, tone_level);
}

void PassiveBuzzer_Stop(void)
{
    pwm_set_gpio_level(PASSIVE_BUZZER_PIN, 0);
}

void PassiveBuzzer_PlayMelody(const PassiveBuzzer_Note *notes, size_t count)
{
    critical_section_enter_blocking(&buzzer_cs);
    if (notes == NULL || count == 0u) {
        active_notes = NULL;
        active_count = 0u;
        active_index = 0u;
        phase = BUZZER_PHASE_IDLE;
        PassiveBuzzer_Stop();
        PassiveBuzzer_SetFrequency(PASSIVE_BUZZER_TONE_HZ);
    } else {
        active_notes = notes;
        active_count = count;
        active_index = 0u;
        start_note_locked(0u);
    }
    critical_section_exit(&buzzer_cs);
}

void PassiveBuzzer_PlayHitChime(void)
{
    PassiveBuzzer_PlayMelody(hit_chime, sizeof(hit_chime) / sizeof(hit_chime[0]));
}

void PassiveBuzzer_PlayUnderTheSea(void)
{
    PassiveBuzzer_PlayMelody(under_the_sea_full,
                             sizeof(under_the_sea_full) / sizeof(under_the_sea_full[0]));
}

void PassiveBuzzer_StopMelody(void)
{
    critical_section_enter_blocking(&buzzer_cs);
    active_notes = NULL;
    active_count = 0u;
    active_index = 0u;
    phase = BUZZER_PHASE_IDLE;
    PassiveBuzzer_Stop();
    PassiveBuzzer_SetFrequency(PASSIVE_BUZZER_TONE_HZ);
    critical_section_exit(&buzzer_cs);
}

void PassiveBuzzer_Update(void)
{
    critical_section_enter_blocking(&buzzer_cs);
    if (phase == BUZZER_PHASE_IDLE || active_notes == NULL) {
        critical_section_exit(&buzzer_cs);
        return;
    }

    if (!time_reached(phase_deadline)) {
        critical_section_exit(&buzzer_cs);
        return;
    }

    if (phase == BUZZER_PHASE_PLAYING) {
        PassiveBuzzer_Stop();
        uint16_t rest_ms = active_notes[active_index].rest_ms;
        if (rest_ms > 0u) {
            phase = BUZZER_PHASE_RESTING;
            phase_deadline = make_timeout_time_ms(rest_ms);
            critical_section_exit(&buzzer_cs);
            return;
        }
    }

    active_index++;
    if (active_index < active_count) {
        start_note_locked(active_index);
    } else {
        active_notes = NULL;
        active_count = 0u;
        active_index = 0u;
        phase = BUZZER_PHASE_IDLE;
        PassiveBuzzer_SetFrequency(PASSIVE_BUZZER_TONE_HZ);
    }
    critical_section_exit(&buzzer_cs);
}

bool PassiveBuzzer_IsPlaying(void)
{
    critical_section_enter_blocking(&buzzer_cs);
    bool playing = (phase != BUZZER_PHASE_IDLE);
    critical_section_exit(&buzzer_cs);
    return playing;
}
