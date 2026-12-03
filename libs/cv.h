/*
 * blueprint@poetaster.de https://www.poetaster.org
 * cv handling shim for marvelousMI hardware
*/
#ifndef _cv_h
#define _cv_h

#include <stdint.h>
#include <stdbool.h>

#include "pico/stdlib.h"
#include "hardware/adc.h"

// Analog CV input on an RP2350B ADC pin (GPIO 40-47 = ADC channels 0-7).
// Moving-average smoothing (same convention as the MarvelousMI firmware:
// 15 reads), plus a minimum change so callers only see real movement.
// the original convention from pikobeats (hslip) included potlocking
// which also accounted for funtion changes. we will probably need this
class CCVInput
{
public:
    // gpio: ADC-capable pin (ADC_BASE_PIN .. +NUM_ADC_CHANNELS-1)
    bool     Init (uint gpio, int avg_count);

    // Averaged ADC value, 0..4095
    uint16_t Read (void);

    // True (and *pVal updated) when the value moved by at least minchange
    // counts since the last report
    bool     ReadChanged (uint16_t *pVal, int minChange);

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
