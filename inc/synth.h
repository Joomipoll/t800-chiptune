#ifdef	SYNTH_H
#define	SYNTH_H

#include <process.h>
#include <stdint.h>

#define DAC_EMI_PORT	(*(volatile uint8_t *)0x40000000U)

#define	NUM_WAVES	6
#define	WAVE_SIZE	128
#define SAMPLE_TICKS_US	31

#define WS_VOICE_BYTES	256

void voice_proc(Process *p);

#endif
