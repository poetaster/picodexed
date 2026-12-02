#include <algorithm>

#include "knob.h"
#include "knobs.h"
#include "picodexed.h"
static CKnob s_knob[NUM_ADDL_KNOBS];
// mappings from marvelousMI encoders & buttons

static const struct{
  uint a,b,sw;} s_pins[NUM_ADDL_KNOBS]={
    {32,33,34},{36,37,35},{39,40,38}
};

bool knobs_init(void)
{
    for(int i=0;i<NUM_ADDL_KNOBS;i++)
        s_knob[i].Init(
            s_pins[i].a,
            s_pins[i].b,
            s_pins[i].sw,
            true,
            20);
    return true;
}

int  knob_delta(int i)
{
  return ( i>=0 && i< NUM_ADDL_KNOBS) ? s_knob[i].ReadDelta():0 ;
}

bool knob_released(int i)
{
  return ( i>=0 && i<NUM_ADDL_KNOBS )? s_knob[i].Released():false;
}

// Parameter state for the additional knobs/buttons. Each encoder
// remembers its current value so deltas apply relatively, and each
// button remembers its on/off mode.
static uint8_t s_tune   = 64;  // master tune
static uint8_t s_breath = 0;   // breath control
static uint8_t s_mw     = 0;   // mod wheel
static bool    s_sus      = false;  // sustain on/off
static bool    s_portMode = false;  // false = RETAIN, true = FOLLOW

// Apply a knob delta to a 0-127 parameter, clamped at both ends.
static uint8_t applyDelta(uint8_t &value, int delta)
{
    value = (uint8_t)std::clamp((int)value + delta, 0, 127);
    return value;
}

void ProcessAdditionalKnobs(CPicoDexed &synth)
{
    // enc 32/33 -> master tune (0-127)
    int d = knob_delta(0);
    if (d != 0)
        synth.SetMasterTune(applyDelta(s_tune, d));

    // btn 34 -> toggle sustain
    if (knob_released(0))
    {
        s_sus = !s_sus;
        synth.SetSustain(s_sus ? 100 : 0);
    }

    // enc 36/37 -> breath control (0-127)
    d = knob_delta(1);
    if (d != 0)
        synth.SetBreathControl(applyDelta(s_breath, d));

    // btn 35 -> toggle portamento mode (RETAIN/FOLLOW)
    if (knob_released(1))
    {
        s_portMode = !s_portMode;
        synth.setPortamentoMode(s_portMode ? 1 : 0);
    }

    // enc 39/40 -> mod wheel (0-127)
    d = knob_delta(2);
    if (d != 0)
        synth.SetModWheel(applyDelta(s_mw, d));
}

