/*
// Simple DIY Electronic Music Projects - picoDexed
//    diyelectromusic.wordpress.com
//
// Some aspects of this code are based on the MiniDexed and Synth_Dexed projects.
// See CREDITS listed here for details: https://github.com/diyelectromusic/picodexed

      MIT License

      Copyright (c) 2025 diyelectromusic (Kevin)

      Permission is hereby granted, free of charge, to any person obtaining a copy of
      this software and associated documentation files (the "Software"), to deal in
      the Software without restriction, including without limitation the rights to
      use, copy, modify, merge, publish, distribute, sublicense, or sell copies of
      the Software, and to permit persons to whom the Software is furnished to do so,
      subject to the following conditions:

      The above copyright notice and this permission notice shall be included in all
      copies or substantial portions of the Software.

      THE SOFTWARE IS PROVIDED "AS IS", WITHOUT WARRANTY OF ANY KIND, EXPRESS OR
      IMPLIED, INCLUDING BUT NOT LIMITED TO THE WARRANTIES OF MERCHANTABILITY, FITNESS
      FOR A PARTICULAR PURPOSE AND NONINFRINGEMENT. IN NO EVENT SHALL THE AUTHORS OR
      COPYRIGHT HOLDERS BE LIABLE FOR ANY CLAIM, DAMAGES OR OTHER LIABILITY, WHETHER
      IN AN ACTION OF CONTRACT, TORT OR OTHERWISE.
*/
#include "cv.h"
#include "picodexed.h"

// CCVInput
bool CCVInput::Init (uint gpio, int avg_count)
{
    // On RP2350B the ADC channels 0..(NUM_ADC_CHANNELS-2) sit on GPIOs
    // ADC_BASE_PIN..(ADC_BASE_PIN+NUM_ADC_CHANNELS-2) (i.e. GPIO 40-47).
    if (gpio < ADC_BASE_PIN || gpio >= ADC_BASE_PIN + (NUM_ADC_CHANNELS - 1))
        return false;

    channel = gpio - ADC_BASE_PIN;
    avg_  = (avg_count > 0) ? avg_count : 15;
    last_ = 0;
    ok_   = true;
    adc_gpio_init(gpio);
    return true;
}

// read averaged adc input value
uint16_t CCVInput::Read (void)
{
    if (!ok_) return 0;

    adc_select_input(channel);
    int sum = 0;
    for (int i = 0; i < avg_; i++)
        sum += adc_read();
    return (uint16_t)(sum / avg_);
}

// read accounting for deadzone
bool CCVInput::ReadChanged (uint16_t *pVal, int deadband)
{
    uint16_t v = Read();
    int d = (int)v - (int)last_;
    if (d < 0) d = -d;

    if (d >= deadband)
    {
        last_ = v;
        *pVal = v;
        return true;
    }
    return false;
}

// CGate with extra guards since the single pin inputs on marvelousMI
// bounce on inputs like those from kastle
bool CGate::Init (uint gpio, uint16_t threshold_adc, uint debounce_ms, uint rejectms)
{
    if (gpio < ADC_BASE_PIN || gpio >= ADC_BASE_PIN + (NUM_ADC_CHANNELS - 1))
        return false;

    channel         = gpio - ADC_BASE_PIN;
    thresh          = threshold_adc;
    debounce_us  = (uint64_t)debounce_ms * 1000ull;
    reject_us = (uint64_t)rejectms * 1000ull;
    level        = false;
    recorded     = false;
    t_            = 0;
    t_off_        = 0;
    raw_          = 0;
    adc_gpio_init(gpio);
    return true;
}

CGate::Event CGate::Poll (void) {
    Event e;
    e.level   = level;
    e.rising  = false;
    e.falling = false;

    // 5-sample average, same as the MarvelousMI read_trigger()
    adc_select_input(channel);
    int sum = 0;
    for (int i = 0; i < 5; i++)
        sum += adc_read();
    int avg = sum / 5;
    raw_    = (uint16_t)avg;
    bool raw = avg > (int)thresh;

    uint64_t now = time_us_64();
    if (raw != level && (now - t_) >= debounce_us)
    {
        // A rising edge following recorded falling edge inside the
        // reject window is ringing on the gate input, not a new
        // trigger - reject it 
        bool reject = raw && (now - t_off_) < reject_us;
        if (!reject) {
            level = raw;
            t_     = now;
            if (!raw) t_off_ = now;
        }
    }

    if (level != recorded) {
        if (level) e.rising = true;
        else        e.falling = true;
        recorded = level;
    }
    return e;
}

bool CGate::Level (void) {
    return level;
}

uint16_t CGate::Raw (void) {
    return raw_;
}

// Module instance + accessors (knobs.cpp style)

#define CV_TRACE 0         // serial debug trace of gate/CV1/note 
#define GATE_PIN   41u    // gate/trigger
#define CV1_PIN    42u    // CV1 -> MIDI note
#define CV2_PIN    43u    // CV2 -> filter cutoff
#define CV3_PIN    44u    // CV3 -> filter resonance
#define CV4_PIN    45u    // CV4 -> LFO speed
#define GATE_THR   (4095u * 3u / 4u) // 75% scale: strong signal
#define GATE_DEBOUNCE_MS 20u
#define GATE_rejectMS 50u // ignore gate right after a gate-off
#define CV_AVG     15     // matches cv_avg in MarvelousMI
#define CV_DEADBAND 16    // partial  scale before reporting a change

static CCVInput s_cv[4];
static CGate    s_gate;

bool cv_init (void)
{
    adc_init();
    return s_gate.Init (GATE_PIN, GATE_THR, GATE_DEBOUNCE_MS, GATE_rejectMS)
        && s_cv[0].Init (CV1_PIN, CV_AVG)
        && s_cv[1].Init (CV2_PIN, CV_AVG)
        && s_cv[2].Init (CV3_PIN, CV_AVG)
        && s_cv[3].Init (CV4_PIN, CV_AVG);
}

// Gate state since the last call: +1=on, -1=off, 0=no change
int cv_gate (void)
{
    CGate::Event e = s_gate.Poll();
    if (e.rising)  return +1;
    if (e.falling) return -1;
    return 0;
}

// CV1 (pin 42) mapped to a MIDI note. 
// MarvelousMI voct_midi() convention:
// 0..4090 -> MIDI 36 (C2) .. 84 (C6).
int cv_note_from (uint16_t v)
{
    unsigned n = 36u + (unsigned)v * 48u / 4090u;
    if (n > 84) n = 84;
    return (int)n;
}

int cv_note (void)
{
    return cv_note_from (s_cv[0].Read());
}

// CV2..CV4 (index 1..3): true (and *pVal updated) 
// when moved by >= deadband as in pikobeats
bool cv_changed (int idx, uint16_t *pVal)
{
    if (idx < 1 || idx > 3) return false;
    return s_cv[idx].ReadChanged (pVal, CV_DEADBAND);
}

// Debug accessors
bool gate_level (void)
{
    return s_gate.Level();
}

uint16_t gate_raw (void)
{
    return s_gate.Raw();
}

uint16_t cv1_raw (void)
{
    return s_cv[0].Read();
}

// CV -> synth glue (called from the main loop)

// Retrigger hysteresis: a semitone is ~85 ADC counts (4090/48). Only
// retrigger when CV1 has moved by more than half a semitone from the
// anchor, so that input noise around a semitone boundary (which flips
// the mapped note by 1) does not cause a re-trigger click storm.
#define CV1_RETRIG_STEP 42u

static bool      s_gateOn = false;
static uint8_t   s_gateNote = 36;
static uint64_t  s_retrigT = 0;
static uint16_t  s_gateCV1 = 0;   // CV1 value at the last trigger (hysteresis anchor)

void ProcessCV(CPicoDexed &picoDexed)
{
    uint16_t v;
    uint16_t v1 = cv1_raw();
    int n = cv_note_from(v1);
    int g = cv_gate();
    if(g > 0){ // gate on
        if(s_gateOn) picoDexed.keyup(s_gateNote); // release any previous hold
        s_gateNote = (uint8_t)n;
        picoDexed.keydown(s_gateNote, 100); // velocity: fixed 100
        s_gateOn = true;
        s_gateCV1 = v1;
        s_retrigT = time_us_64();

#if CV_TRACE
        fprintf(stderr, "GATE ON   raw=%u c1=%u keydown n=%u\n", gate_raw(), v1, s_gateNote);
#endif

    }
    else if(g < 0){ // gate off
        picoDexed.keyup(s_gateNote);
        s_gateOn = false;

#if CV_TRACE
        fprintf(stderr, "GATE OFF  raw=%u c1=%u keyup   n=%u\n", gate_raw(), v1, s_gateNote);
#endif

    }
    else if(s_gateOn &&
            (int)abs((int)v1 - (int)s_gateCV1) >= (int)CV1_RETRIG_STEP &&
            (time_us_64() - s_retrigT) >= 50000ull){
        // v/oct tracking: retrigger only when the CV has genuinely moved
        // (more than half a semitone from the anchor) while the gate is held
        uint16_t oldAnchor = s_gateCV1;
        picoDexed.keyup(s_gateNote);
        s_gateNote = (uint8_t)n;
        picoDexed.keydown(s_gateNote, 100);
        s_gateCV1 = v1;
        s_retrigT = time_us_64();

#if CV_TRACE
        fprintf(stderr, "RETRIG    c1=%u (anchor %u) keydown n=%u\n", v1, oldAnchor, s_gateNote);
#endif

    }
    if(cv_changed(1, &v)) picoDexed.SetFilterCutoff    ((uint8_t)((v * 127u) / 4095u));
    if(cv_changed(2, &v)) picoDexed.SetFilterResonance ((uint8_t)((v * 127u) / 4095u));
    if(cv_changed(3, &v)) picoDexed.SetLFOSpeed        ((uint8_t)((v * 99u)  / 4095u));

#if CV_TRACE
    // Periodic raw-signal trace (50 Hz) so we can see transients around edges
    {
        static uint64_t s_t = 0;
        uint64_t now = time_us_64();
        if(now - s_t >= 20000ull){
            s_t = now;
            fprintf(stderr, "g=%4u %s c1=%4u n=%u\n",
                    gate_raw(), gate_level() ? "ON " : "off", v1, s_gateNote);
        }
    }
#endif

}


