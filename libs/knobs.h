#ifndef _knobs_h
#define _knobs_h

#include <stdbool.h>
#define NUM_ADDL_KNOBS 3
bool knobs_init(void);
int  knob_delta(int i);
bool knob_released(int i);

// Called from the main loop with the synth passed in by reference.
// Defined in knobs.cpp (state lives there too, like knob.cpp).
class CPicoDexed;
void ProcessAdditionalKnobs(CPicoDexed &picoDexed);

#endif
