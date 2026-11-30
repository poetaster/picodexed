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
#include "knob.h"
#include <initializer_list>

// Quadrature transition table, index = (prev << 2) | curr,
// where state = (B << 1) | A.
// +1 = clockwise, -1 = counter-clockwise, 0 = diagonal (ignored)
static const int8_t kTrans[16] =
{
    /*prev 0*/  0,  1, -1,  0,
    /*prev 1*/ -1,  0,  0,  1,
    /*prev 2*/  1,  0,  0, -1,
    /*prev 3*/  0, -1,  1,  0
};

bool CKnob::Init (uint pinA, uint pinB, uint pinSW, bool invert, uint debounce_ms)
{
    pinA_ = pinA;
    pinB_ = pinB;
    pinSW_ = pinSW;
    invert_ = invert;
    debounce_us_ = (uint)debounce_ms * 1000;
    acc_ = 0;

    for (uint p : {pinA_, pinB_, pinSW_})
    {
        gpio_init(p);
        gpio_set_dir(p, GPIO_IN);
        gpio_pull_up(p);
    }
    // Prime the state so the first ReadDelta() has a valid reference
    state_ = (gpio_get(pinB_) << 1) | gpio_get(pinA_);

    // Init button state from the current level so a held-at-boot
    // button does not generate a spurious release
    pressed_ = !gpio_get(pinSW_);
    btn_t_ = time_us_64();

    return true;
}

int CKnob::ReadDelta (void)
{
    int st = (gpio_get(pinB_) << 1) | gpio_get(pinA_);
    int d = kTrans[(state_ << 2) | st];
    state_ = st;

    acc_ += invert_ ? -d : d;
    int detents = acc_ / 4;
    acc_ %= 4;
    return detents;
}

bool CKnob::Released (void)
{
    bool raw = !gpio_get(pinSW_);
    if (raw != pressed_ &&
        (time_us_64() - btn_t_) >= (uint64_t)debounce_us_)
    {
        bool released = !pressed_;
        pressed_ = raw;
        btn_t_ = time_us_64();
        return released;
    }
    return false;
}
