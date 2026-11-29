# T800-Chiptune

A deterministic 4-channel wavetable synthesizer written in **INMOS Parallel C** for the **INMOS Transputer T800**.

Inspired by discrete-logic wavetable designs (`74HC-Chiptune`), this implementation re-architects the engine around the unique hardware capabilities of the T800:
- **Zero External Memory Bottlenecks:** All wavetables, CSP channels, process descriptors, and `Workspaces` are statically allocated inside the T800's single-cycle **4 KB internal SRAM** (`0x80000070` – `0x80000FFF`) with zero heap usage.
- **True CSP Concurrency:** 6 hardware-scheduled processes (`Router`, 4x `Voice`, `Mixer`) communicating strictly via internal `Channel` primitives with zero shared mutable state.
- **Concurrent FPU Anti-Aliasing:** Uses the T800's on-chip 64-bit IEEE-754 FPU to run a 2-pole Butterworth low-pass biquad filter (`Fc = 11.5 kHz`) in parallel with integer channel accumulation.
- **Jitter-Free EMI Output:** Sample timing is locked to the `High-Priority` 1 mus hardware timer (`31 mus` period ≈ `32,258 Hz`) via `ProcAfter`, writing directly to a memory-mapped DAC on the External Memory Interface (`0x40000000`).

## Architecture & CSP Topology

```mermaid
flowchart LR
    Link0(["<b>Link 0 (DMA)</b><br/>0x80000010"])
    Router["<b>Router</b><br/><i>Low Priority</i>"]

    subgraph Voices ["4× Voice Processes (High Priority)"]
        direction TB
        V0["<b>Voice 0</b>"]
        V1["<b>Voice 1</b>"]
        V2["<b>Voice 2</b>"]
        V3["<b>Voice 3</b>"]
    end

    Mixer["<b>Mixer + FPU Biquad</b><br/><i>High Priority (31 µs)</i>"]
    DAC(["<b>EMI DAC</b><br/>0x40000000"])

    Link0 --> Router

    Router -- "cmd_ch[0]" --> V0
    Router -- "cmd_ch[1]" --> V1
    Router -- "cmd_ch[2]" --> V2
    Router -- "cmd_ch[3]" --> V3

    V0 -- "out_ch[0]" --> Mixer
    V1 -- "out_ch[1]" --> Mixer
    V2 -- "out_ch[2]" --> Mixer
    V3 -- "out_ch[3]" --> Mixer

    Mixer -. "req_ch[0..3]" .-> Voices
    Mixer --> DAC
```

- **`Router` (Low Priority):** Reads binary note/parameter packets from hardware `Link 0` (`0x80000010`) and dispatches `VoiceCmd` structs to target voices.
- **`Voice[0..3]` (High Priority):** Computes 16-bit phase accumulation, 7-bit wavetable lookup (`6 x 128` signed 8-bit samples), and 4-state ADSR envelope scaling. Uses `ProcAlt` to accept control commands without blocking sample delivery.
- **`Mixer` (High Priority):** Collects 4 voice samples, applies a `REAL64` Direct Form II Transposed biquad LPF on the FPU, hard-clips to `[-128, 127]`, and outputs to the EMI DAC on exact `31 mus` boundaries.

## Internal SRAM Memory Map (4 KB)

| Address Range | Size | Allocation | Description |
| :--- | :--- | :--- | :--- |
| `0x80000000` – `0x8000006F` | 112 B | Hardware Vectors | Reserved for T800 Link/Timer/Interrupt pointers |
| `0x80000070` – `0x8000036F` | 768 B | `WAVETABLES` | Single-cycle read-only waveform lookup tables |
| `0x80000370` – `0x8000043F` | ~208 B | `Channel` & `Process` | Static CSP channels and `Process` descriptors |
| `0x80000440` – `0x8000053F` | 256 B | `ws_router` | Isolated stack/workspace for `Router` |
| `0x80000540` – `0x8000093F` | 1024 B | `ws_voices[0..3]` | Isolated workspaces (`4 x 256 B`) for voices |
| `0x80000940` – `0x80000A3F` | 256 B | `ws_mixer` | Isolated workspace + FPU biquad state |
| `0x80000A40` – `0x80000FFF` | ~1472 B | Free SRAM | Available for polyphony expansion |


## Link 0 Binary Protocol

Commands sent over `Link 0` use a compact 1-to-3 byte framing:
- **Byte 0 (Header):** `[7:4] Opcode` | `[3:2] Reserved (0)` | `[1:0] Voice Channel (0..3)`

| Opcode | Name | Payload | Description |
| :--- | :--- | :--- | :--- |
| `0x1` | `CMD_NOTE_ON` | None | Triggers Attack phase (`level = 0`) |
| `0x2` | `CMD_NOTE_OFF` | None | Triggers Release phase |
| `0x3` | `CMD_SET_WAVE` | 1 byte (`0..5`) | `0`: sqr50, `1`: sq12, `2`: sq25, `3`: sine, `4`: saw, `5`: noise |
| `0x4` | `CMD_SET_VOL` | 1 byte (`0..31`) | Master channel volume |
| `0x5` | `CMD_SET_RATE` | 1 byte (`0..255`) | Envelope step divider |
| `0x6` | `CMD_SET_STEP` | 2 bytes (LE `uint16`) | Phase increment: `freq * 8192 / 32258` |

## Building

Requires **Lua** (for wavetable generation) and the **INMOS ANSI C Toolset** (`icc`, `ilink`, `iconf`):

```bash
make all
```

This generates `inc/wavetables.h` and compiles the bootable transputer image `synth.btl`.

## License

BSD 2-Clause License — see [LICENSE.md](LICENSE.md) for details.
