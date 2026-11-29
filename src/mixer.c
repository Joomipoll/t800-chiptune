#include <process.h>
#include "synth.h"
#include "stdint.h"

// 2-pole Butterworth Low-Pass Biquad (Fs = 32258 Hz, Fc = 11.5 kHz)
#define B0	0.52052014
#define B1	1.04104028
#define B2	0.52052014
#define A1	0.79735112
#define A2	0.28472944

typedef struct {
	double z1;
	double z2;
} BiquadState;

static double biquad_step(BiquadState *st, double x) {
	double y = B0 * x + st->z1;
	st->z1	 = B1 * x - A1 * y + st->z2;
	st->z2	 = B2 * x - A2 * y;
	return y;
}

void mixer_proc(Process *p, Channel *req_out[NUM_VOICES], Channel *sample_in[NUM_VOICES]) {
	BiquadState lpf = { 0.0, 0.0 };
	int next_tick = ProcTime();
	int i;

	(void)p;
	while (1) {
		int32_t raw_mix = 0;

		// Send a request to all voices and collect samples
		for (i = 0; i < NUM_VOICES; ChanOutChar(req_out[i++], 0));
		for (i = 0; i < NUM_VOICES; raw_mix += ChanInInt(sample_in[i++]));

		// Aliasing smoothing in real64
		double filtered = biquad_step(&lpf, (double)raw_mix);
		int32_t out = (int32_t)filtered;

		if (out > 127) out = 127;
		else if (out < -128) out = -128;

		next_tick = ProcTimePlus(next_tick, SAMPLE_TICKS_US);
		ProcAfter(next_tick);

		DAC_EMI_PORT = (uint8_t)(out + 128);
	}
}
