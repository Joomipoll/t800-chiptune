#ifndef SYNTH_H
#define SYNTH_H

#include <channel.h>
#include <process.h>

// Physical addrs INMOS T800
#define LINK0_IN_ADDR	((Channel *)0x80000010U)
#define DAC_EMI_PORT	(*(volatile uint8_t *)0x40000000U)

// Synth Params
#define NUM_VOICES	4
#define NUM_WAVES	6
#define WAVE_SIZE	128
#define SAMPLE_TICKS_US 31

#define WS_ROUTER_BYTES 256
#define WS_VOICE_BYTES	256
#define WS_MIXER_BYTES	256

// Protocol opcodes
enum {
	CMD_NOTE_ON  = 0x1,
	CMD_NOTE_OFF = 0x2,
	CMD_SET_WAVE = 0x3,
	CMD_SET_VOL  = 0x4,
	CMD_SET_RATE = 0x5,
	CMD_SET_STEP = 0x6
};

// Internal communication between Router and Voice via a CSP channel
typedef struct {
	uint8_t  op;
	uint8_t  _pad;
	uint16_t arg;
} VoiceCmd;

// Process entry points
void router_proc(Process *p, Channel *link0_in, Channel *cmd_out[NUM_VOICES]);
void voice_proc(Process *p, Channel *cmd_in, Channel *req_in, Channel *sample_out);
void mixer_proc(Process *p, Channel *req_out[NUM_VOICES], Channel *sample_in[NUM_VOICES]);

#endif
