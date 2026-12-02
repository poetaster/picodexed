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

// Button state (each button toggles a synth mode)
static bool s_sus      = false;  // sustain on/off
static bool s_portMode = false;  // false = RETAIN, true = FOLLOW

// Apply a knob delta to a 0-127 parameter, clamped at both ends.
static uint8_t applyDelta(uint8_t current, int delta)
{
    return (uint8_t)std::clamp((int)current + delta, 0, 127);
}

void ProcessAdditionalKnobs(CPicoDexed &synth)
{
    int d;

    // enc 32/33 -> master tune. The delta applies to the synth's current
    // value rather than a locally tracked one, so it also works after a
    // MIDI message has changed the tune.
    d = knob_delta(0);
    if (d != 0)
        synth.SetMasterTune(applyDelta(synth.GetMasterTune(), d));

    // btn 34 -> toggle sustain
    if (knob_released(0))
    {
        s_sus = !s_sus;
        synth.SetSustain(s_sus ? 100 : 0);
    }

    // enc 36/37 -> filter cutoff
    d = knob_delta(1);
    if (d != 0)
        synth.SetFilterCutoff(applyDelta(synth.GetFilterCutoff(), d));

    // btn 35 -> toggle portamento mode (RETAIN/FOLLOW)
    if (knob_released(1))
    {
        s_portMode = !s_portMode;
        synth.setPortamentoMode(s_portMode ? 1 : 0);
    }

    // enc 39/40 -> filter resonance
    d = knob_delta(2);
    if (d != 0)
        synth.SetFilterResonance(applyDelta(synth.GetFilterResonance(), d));
}

