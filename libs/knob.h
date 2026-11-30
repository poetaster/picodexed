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
      IN AN ACTION OF CONTRACT, TORT OR OTHERWISE, ARISING FROM, OUT OF THE USE OF OR
      OTHER DEALINGS IN THE SOFTWARE.
*/
#ifndef _knob_h
#define _knob_h

#include <stdint.h>
#include <stdbool.h>

#include "pico/stdlib.h"
#include "hardware/gpio.h"

// Simple GPIO-sampled rotary encoder with push button.
// A/B are polled in quadrature at the caller's loop rate (Process());
// 4 transitions = 1 detent. Button is pull-up, active low, time-debounced.
// (The PIO CRotaryEncoder class is single-instance, so additional
//  encoders are handled this way - plenty for knob-speed rotation.)
class CKnob
{
public:
    // debounce_ms: minimum time a level change must persist to be accepted
    bool Init(uint pinA, uint pinB, uint pinSW, bool invert, uint debounce_ms);

    // Knob detents since the last call (+CW / -CCW)
    int ReadDelta (void);

    // True once per debounced button release
    bool Released (void);

private:
    uint pinA_;
    uint pinB_;
    uint pinSW_;
    uint debounce_us_;
    int  state_;      // last (B<<1|A) state
    int  acc_;        // accumulated transitions (4 = 1 detent)
    bool invert_;
    bool pressed_;    // debounced button state (true = pressed)
    uint64_t btn_t_;  // time_us_64() of last accepted button state change
};

#endif
