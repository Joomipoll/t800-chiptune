#include <process.h>
#include "inc/synth.h"
#include "inc/wavetables.h"

void voice_proc(Process *p) {
	uint16_t phase = 0;
	uint16_t step = 112;
	uint8_t	wave = 0;
	int next_tick = ProcTime();

	(void)p;
	while (1) {
		phase += step;
		uint8_t idx = (uint8_t)((phase >> 6) & 0x7FU);
		int32_t sample = (int32_t)WAVETABLES[wave][idx];

		next_tick += SAMPLE_TICKS_US;
		ProcTimeWait(next_tick);
		DAC_EMI_PORT = (uint8_t)(sample + 128);
	}
}
