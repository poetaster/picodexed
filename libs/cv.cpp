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

// ---------------------------------------------------------------------------
// CCVInput
// ---------------------------------------------------------------------------
bool CCVInput::Init (uint gpio, int avg_count)
{
    // On RP2350B the ADC channels 0..(NUM_ADC_CHANNELS-2) sit on GPIOs
    // ADC_BASE_PIN..(ADC_BASE_PIN+NUM_ADC_CHANNELS-2) (i.e. GPIO 40-47).
    if (gpio < ADC_BASE_PIN || gpio >= ADC_BASE_PIN + (NUM_ADC_CHANNELS - 1))
        return false;

    chan_ = gpio - ADC_BASE_PIN;
    avg_  = (avg_count > 0) ? avg_count : 15;
    last_ = 0;
    ok_   = true;
    adc_gpio_init(gpio);
    return true;
}

uint16_t CCVInput::Read (void)
{
    if (!ok_) return 0;

    adc_select_input(chan_);
    int sum = 0;
    for (int i = 0; i < avg_; i++)
        sum += adc_read();
    return (uint16_t)(sum / avg_);
}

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

// ---------------------------------------------------------------------------
// CGate
// ---------------------------------------------------------------------------
bool CGate::Init (uint gpio, uint16_t threshold_adc, uint debounce_ms, uint refractory_ms)
{
    if (gpio < ADC_BASE_PIN || gpio >= ADC_BASE_PIN + (NUM_ADC_CHANNELS - 1))
        return false;

    chan_         = gpio - ADC_BASE_PIN;
    thr_          = threshold_adc;
    debounce_us_  = (uint64_t)debounce_ms * 1000ull;
    refractory_us_ = (uint64_t)refractory_ms * 1000ull;
    level_        = false;
    reported_     = false;
    t_            = 0;
    t_off_        = 0;
    raw_          = 0;
    adc_gpio_init(gpio);
    return true;
}

CGate::Event CGate::Poll (void)
{
    Event e;
    e.level   = level_;
    e.rising  = false;
    e.falling = false;

    // 5-sample average, same as the MarvelousMI read_trigger()
    adc_select_input(chan_);
    int sum = 0;
    for (int i = 0; i < 5; i++)
        sum += adc_read();
    int avg = sum / 5;
    raw_    = (uint16_t)avg;
    bool raw = avg > (int)thr_;

    uint64_t now = time_us_64();
    if (raw != level_ && (now - t_) >= debounce_us_)
    {
        // A rising edge that follows an accepted falling edge inside the
        // refractory window is ringing/settling on the gate line, not a new
        // trigger - reject it (retried on later polls if it persists).
        bool reject = raw && (now - t_off_) < refractory_us_;
        if (!reject)
        {
            level_ = raw;
            t_     = now;
            if (!raw) t_off_ = now;
        }
    }

    if (level_ != reported_)
    {
        if (level_) e.rising = true;
        else        e.falling = true;
        reported_ = level_;
    }
    return e;
}

bool CGate::Level (void)
{
    return level_;
}

uint16_t CGate::Raw (void)
{
    return raw_;
}

// ---------------------------------------------------------------------------
// Module instance + accessors (knobs.cpp style)
// ---------------------------------------------------------------------------
#define GATE_PIN   41u    // gate/trigger
#define CV1_PIN    42u    // CV1 -> MIDI note
#define CV2_PIN    43u    // CV2 -> filter cutoff
#define CV3_PIN    44u    // CV3 -> filter resonance
#define CV4_PIN    45u    // CV4 -> LFO speed
#define GATE_THR   (4095u * 3u / 4u) // 75% of full scale: on only for a strong signal
#define GATE_DEBOUNCE_MS 20u
#define GATE_REFRACTORY_MS 50u // ignore gate-on blips right after a gate-off
#define CV_AVG     15     // matches cv_avg in MarvelousMI
#define CV_DEADBAND 16    // ~0.4% of full scale before reporting a change

static CCVInput s_cv[4];
static CGate    s_gate;

bool cv_init (void)
{
    adc_init();
    return s_gate.Init (GATE_PIN, GATE_THR, GATE_DEBOUNCE_MS, GATE_REFRACTORY_MS)
        && s_cv[0].Init (CV1_PIN, CV_AVG)
        && s_cv[1].Init (CV2_PIN, CV_AVG)
        && s_cv[2].Init (CV3_PIN, CV_AVG)
        && s_cv[3].Init (CV4_PIN, CV_AVG);
}

// Gate state since the last call: +1 = gate on, -1 = gate off, 0 = no change
int cv_gate (void)
{
    CGate::Event e = s_gate.Poll();
    if (e.rising)  return +1;
    if (e.falling) return -1;
    return 0;
}

// CV1 (pin 42) mapped to a MIDI note. MarvelousMI voct_midi() convention:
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

// CV2..CV4 (index 1..3): true (and *pVal updated) when moved by >= deadband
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
