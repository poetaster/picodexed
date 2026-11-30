#ifndef _knobs_h
#define _knobs_h
#include <stdbool.h>
#define NUM_ADDL_KNOBS 3
bool knobs_init(void);
int  knob_delta(int i);
bool knob_released(int i);
#endif
