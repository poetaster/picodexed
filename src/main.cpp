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
      use, copy, modify, merge, publish, distribute, sublicense, and/or sell copies of
      the Software, and to permit persons to whom the Software is furnished to do so,
      subject to the following conditions:
      
      The above copyright notice and this permission notice shall be included in all
      copies or substantial portions of the Software.
      
      THE SOFTWARE IS PROVIDED "AS IS", WITHOUT WARRANTY OF ANY KIND, EXPRESS OR
      IMPLIED, INCLUDING BUT NOT LIMITED TO THE WARRANTIES OF MERCHANTABILITY, FITNESS
      FOR A PARTICULAR PURPOSE AND NONINFRINGEMENT. IN NO EVENT SHALL THE AUTHORS OR
      COPYRIGHT HOLDERS BE LIABLE FOR ANY CLAIM, DAMAGES OR OTHER LIABILITY, WHETHERIN
      AN ACTION OF CONTRACT, TORT OR OTHERWISE, ARISING FROM, OUT OF OR IN CONNECTION
      WITH THE SOFTWARE OR THE USE OR OTHER DEALINGS IN THE SOFTWARE.
*/
#include <cstdio>
#include <stdio.h>
#include "pico/stdlib.h"
#include "hardware/clocks.h"
#include "arm_math.h"
#include "picodexed.h"
#include "pico_perf.h"
#include "knobs.h"
#include "cv.h"

#define POLYPHONY 8
#define PICODEXED_OVERCLOCK 1
#define CV_TRACE 0            // serial debug trace of gate/CV1/note (set 1 to enable)
CPicoDexed picoDexed;
static uint8_t s_tune=64, s_mw=0, s_breath=0;
static bool    s_sus=false, s_portMode=false;

static void ProcessAdditionalKnobs(void){
    int d;
    // enc 32/33 -> SetMasterTune (0-127)
    d=knob_delta(0);
    if(d){ int v=(int)s_tune+d; v=v<0?0:(v>127?127:v); s_tune=(uint8_t)v;
           picoDexed.SetMasterTune(s_tune); }
    // btn 34 -> toggle sustain
    if(knob_released(0)){ s_sus=!s_sus; picoDexed.SetSustain(s_sus?100:0); }
    // enc 36/37 -> SetBreathControl (0-127)
    d=knob_delta(1);
    if(d){ int v=(int)s_breath+d; v=v<0?0:(v>127?127:v); s_breath=(uint8_t)v;
           picoDexed.SetBreathControl(s_breath); }
    // btn 35 -> toggle portamento mode (RETAIN/FOLLOW)
    if(knob_released(1)){ s_portMode=!s_portMode; picoDexed.setPortamentoMode(s_portMode?1:0); }
    // enc 39/40 -> SetModWheel (0-127)
    d=knob_delta(2);
    if(d){ int v=(int)s_mw+d; v=v<0?0:(v>127?127:v); s_mw=(uint8_t)v; picoDexed.SetModWheel(s_mw); }
}

static bool      s_gateOn = false;
static uint8_t   s_gateNote = 36;
static uint64_t  s_retrigT = 0;
static uint16_t  s_gateCV1 = 0;   // CV1 value at the last trigger (hysteresis anchor)

// Retrigger hysteresis: a semitone is ~85 ADC counts (4090/48). Only retrigger
// when CV1 has moved by more than half a semitone from the anchor, so that
// input noise around a semitone boundary (which flips the mapped note by 1)
// does not cause a re-trigger click storm.
#define CV1_RETRIG_STEP 42u

static void ProcessCV(void){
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

int main(void) {
  // Overclock the Pico to 250MHz instead of the default 133MHz.
  // I have it on good authority (read, my Mastodon follows)
  // that this is an ok thing to do.  So there.
#if PICODEXED_OVERCLOCK==1
  set_sys_clock_khz(250000, false);
#endif

  stdio_init_all();
  fprintf(stderr,"PicoDexed %s ...\n", PICODEXED_VERSION);
  fprintf(stderr,"\nConfiguration:\n");
  fprintf(stderr,"  Sample Rate:  %d\n", PICODEXED_SAMPLE_RATE);
  fprintf(stderr,"  Polyphony:    %d\n", PICODEXED_POLYPHONY);
#if PICODEXED_OVERCLOCK==1
  fprintf(stderr,"  Overclocking: On\n");
#else
  fprintf(stderr,"  Overclocking: Off\n");
#endif
  //gpio_debug_pins_init(); // For Pico Library timing pins
  ledInit();
  // Use GPIO 2-3 for timing signals for testing
//  timingInit(2);
//  timingInit(3);
  
  ledFlash(1);
  sleep_ms(200);
  
  picoDexed.Init();
  knobs_init();
  cv_init();

  ledFlash(2);
  
  while (1) {
    picoDexed.Process();
    ProcessAdditionalKnobs();
    ProcessCV();
  }
  
  return 0;
}
