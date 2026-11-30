#include "knob.h"
#include "knobs.h"
static CKnob s_knob[NUM_ADDL_KNOBS];
static const struct{uint a,b,sw;} s_pins[NUM_ADDL_KNOBS]={
    {32,33,34},{36,37,35},{39,40,38}
};
bool knobs_init(void){
    for(int i=0;i<NUM_ADDL_KNOBS;i++)
        s_knob[i].Init(s_pins[i].a,s_pins[i].b,s_pins[i].sw,true,20);
    return true;
}
int  knob_delta(int i)   {return (i>=0&&i<NUM_ADDL_KNOBS)?s_knob[i].ReadDelta():0;}
bool knob_released(int i){return (i>=0&&i<NUM_ADDL_KNOBS)?s_knob[i].Released():false;}
