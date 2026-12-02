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
#ifndef _cv_h
#define _cv_h

#include <stdint.h>
#include <stdbool.h>

#include "pico/stdlib.h"
#include "hardware/adc.h"

// Analog CV input on an RP2350B ADC pin (GPIO 40-47 = ADC channels 0-7).
// Moving-average smoothing (same convention as the MarvelousMI firmware:
// 15 reads), plus a change deadband so callers only see real movement.
class CCVInput
{
public:
    // gpio: ADC-capable pin (ADC_BASE_PIN .. +NUM_ADC_CHANNELS-1)
    bool     Init (uint gpio, int avg_count);

    // Averaged ADC value, 0..4095
    uint16_t Read (void);

    // True (and *pVal updated) when the value moved by at least deadband
    // counts since the last report
    bool     ReadChanged (uint16_t *pVal, int deadband);

private:
    uint     channel;      // ADC channel
    int      avg_;       // moving-average depth
    bool     ok_;
    uint16_t last_;
};

// Gate/trigger input: ADC read with level threshold + software debounce
// (a gate source may be analog, so threshold instead of GPIO digital).
class CGate
{
public:
    // One poll: current debounced level plus any transition since the last poll
    struct Event
    {
        bool level;    // debounced gate level (true = on)
        bool rising;   // true once per gate-on transition
        bool falling;  // true once per gate-off transition
    };

    // threshold_adc: gate counts as on only above this ADC value
    bool    Init (uint gpio, uint16_t threshold_adc, uint debounce_ms, uint reject_ms);
    Event   Poll (void);

    bool     Level (void);   // debounced gate level
    uint16_t Raw   (void);   // last averaged gate read (0..4095)

private:
    uint     channel;
    uint16_t thresh;
    uint64_t debounce_us;
    uint64_t reject_us; // rising edge within this of an accepted falling edge = settling, not a trigger
    bool     level;
    bool     recorded;
    uint64_t t_;
    uint64_t t_off_;
    uint16_t raw_;
};

// Module-level accessors (knobs.h style). Pins: gate=41, CV1(note)=42,
// CV2(cutoff)=43, CV3(resonance)=44, CV4(LFO speed)=45.
bool cv_init  (void);
int  cv_gate  (void);              // +1 gate on, -1 gate off, 0 no change
int  cv_note  (void);              // CV1 -> MIDI note 36..84
int  cv_note_from(uint16_t v);     // raw 0..4095 -> MIDI note 36..84 (mapping only)
bool cv_changed(int idx, uint16_t *pVal); // idx 1..3 = CV2..CV4
bool gate_level (void);            // debounced gate level (for debug)
uint16_t gate_raw  (void);         // last raw gate read (for debug)
uint16_t cv1_raw   (void);         // current CV1 read (for debug)

// CV -> synth glue called from the main loop: gate/note retrigger plus
// CV2..CV4 -> filter/LFO. Defined in cv.cpp along with its state
// (s_gateOn etc.) and the CV1_RETRIG_STEP hysteresis constant.
class CPicoDexed;
void ProcessCV(CPicoDexed &picoDexed);

#endif
