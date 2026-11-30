/*
 * Pico 2 (RP2350) in the 48-GPIO "B" package - our hardware.
 *
 * The stock boards/pico2.h targets the RP2350 "A" (30 GPIO) package, which
 * sets NUM_BANK0_GPIOS=30 and disables the PIO GPIO-base machinery, so pins
 * 32-47 (our three rotary knobs) could not be routed to PIO SMs correctly.
 *
 * This header reuses boards/pico2.h and only overrides PICO_RP2350A, which
 * flips NUM_BANK0_GPIOS to 48 and enables PICO_PIO_USE_GPIO_BASE so the SDK
 * handles pins > 31 via the PIO gpio_base register as intended.
 *
 * NOTE: THIS HEADER IS ALSO SCANNED BY ASSEMBLER/CMAKE SO SHOULD ONLY
 *       CONSIST OF PREPROCESSOR DIRECTIVES (and #include of another board header)
 */

#ifndef _BOARDS_PICO2B_H
#define _BOARDS_PICO2B_H

#include "boards/pico2.h"

// --- RP2350 VARIANT: B (48 GPIO), not A (30 GPIO) ---
#undef PICO_RP2350A
#define PICO_RP2350A 0

#endif
