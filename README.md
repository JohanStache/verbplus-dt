# VERB+ 0.7.1 for Digitakt MK1 (OS 1.54)

By JohanStache + Claude. GPL-2.0-or-later.

VERB+ is the Digitakt's own reverb with a second page of settings. It runs the stock reverb code with the stock DMA. VERB+ only changes what that code reads (line and diffuser lengths, diffuser strength, per-line gains, pre-delay) and works on the reverb's output (LOFI, WIDTH) and its own VOL (PUMP).

With every page-2 setting at its default, the reverb is the stock one.

## Flashing

There's also `build/Digitakt_OS1.54_verbplus0.7.1_chrd0.1_mp1.12_digihealth1.2.syx` (**VPC5**): the same with CHRD 0.1 and machine-pages 1.12.


Send `build/Digitakt_OS1.54_verbplus0.7.1_digihealth1.2.syx` the usual way. The build includes core 4.4, seq-events 0.1 (PUMP follows the sequencer through it) and digihealth 1.2, and its version string is **VPL8**.

## Page 1: the stock reverb page (FUNC+AMP), plus tempo sync

- **FUNC+turn PRE** switches between milliseconds (stock) and sync. It switches once per FUNC press, so it can't flip back and forth while you turn. Release FUNC to switch again.
- In sync mode, PRE steps through 1/64, 1/32T, 1/32, 1/16T, 1/16, 1/8T, 1/16D, 1/8, 1/4T, 1/8D and 1/4 (2 detents per step). The dial shows the note value, with a bar above it.
- Switching sync back on returns to the note value you last used.
- Sync is capped at 341 ms, which is the length of the line.
- Switching sync off gives back the stock PRE exactly as it was.

## Page 2: RIGHT, or FUNC+AMP again (LEFT, NO or FUNC+AMP go back)

| Knob | Setting | Range | Default |
|---|---|---|---|
| A | SIZE | all 8 delay lines 0.35x–2.30x. Diffusers follow up to 1.24x; lines 4 and 8 go up to 1.17x (a firmware limit). Changes glide. | 1.00x |
| B | DIFF | diffuser strength 0–125 % | 100 % |
| C | TAIL | bank 2's decay vs bank 1, 0.25x–4x (a two-stage tail) | 1.00x |
| D | WIDE | stereo width, 0 % (mono) to 200 % | 100 % |
| E | PUMP | how far the reverb's level dips on each beat; it comes back up over the beat, like sidechain compression. 100 % = silent at the beat. | OFF |
| F | RATE | the beat PUMP follows: 1/16, 1/8T, 1/8, 1/4T, 1/4, 1/2, 1BAR (3 detents per step) | 1/4 |
| G | LOFI | the reverb's sample rate, 48 kHz (OFF) down to 1 kHz. No filter, so it aliases on purpose. | OFF |
| H | TYPE | presets that set A–G and page 1's PRE, DEC, FREQ, GAIN, HPF and LPF in one turn (3 detents per step); USER when page 2 matches none. FUNC+turn = STOCK. | STOCK |
| YES | FREEZE | holds the tail and shuts out the input | off |

- **FUNC+turn** resets a knob to its default.
- **Fast turns** move 2x or 4x.

PUMP is locked to the sequencer: track 1's steps place it in the bar (1/16 per step), so it lands on the beat while playing. When stopped, it keeps running at the tempo. If track 1 has a different scale or length, it follows track 1's steps. PUMP works by scaling the reverb's VOL, which the firmware applies itself, so the VOL knob still sets the level and PUMP dips below it.

Settings are saved in the pattern, in spare track-flag bits (8, 11, 12 and 13 of tracks 1–14).

## Presets (H TYPE)

A preset sets page 2 and also page 1's PRE, DECAY, shelf FREQ/GAIN, HPF and LPF. Page 1's dials move as if you had turned them, and the values are saved with the kit like any edit. VOL and the routing are never touched, so the reverb's level in your mix stays where it was. If PRE is in sync mode, sync stays on.

| Preset | Page 2 | Page 1 (PRE / DEC / GAIN / HPF / LPF) |
|---|---|---|
| STOCK | all defaults | 8 / 88 / 32 / 52 / 96 (the test project's reverb page) |
| ROOM | 0.5x, dense, bank 2 shorter | 16 / 30 (~1 s) / 48 / 20 / 110 |
| BOOTH | 0.35x, dense, narrow | 8 / 12 (~0.6 s) / 56 / 30 / 100 |
| PLATE | 0.7x, dense, 150 % wide | 8 / 57 (~2 s) / 64 (flat) / 25 / 120 |
| HALL | 1.5x, less diffuse, 150 % wide | 40 / 80 (~3.5 s) / 40 / 20 / 100 |
| CHURCH | 2.3x, bank 2 3x longer, 200 % wide | 56 / 100 (~7 s) / 32 / 15 / 90 |
| BLOOM | 1.25x, 4x halo | 32 / 90 / 40 / 25 / 100 |
| ECHOES | 1.5x, no diffusion | 24 / 66 / 48 / 30 / 105 |
| PUMP | pumps 70 % on the quarters | 24 / 73 / 40 / 30 / 100 |
| TIDE | pumps 90 % on the half notes | 8 / 90 / 40 / 30 / 100 |
| DUSTY | plate size, 12 kHz | 16 / 57 / 32 / 35 / 80 |
| CRUSH | hall size, 4 kHz, narrow | 24 / 73 / 32 / 40 / 70 |
| MONO | stock, mono | as STOCK |

- GAIN 64 is a flat shelf. Lower values darken the tail.
- Each step loads at once, so browsing passes through the presets in between. Their page-1 values get set along the way, then the one you stop on sets its own.
- H shows a preset's name while page 2 matches it. Changing page-1 knobs doesn't switch H to USER.
- FUNC+turn H = STOCK on both pages.

## CPU

These figures are cycles per audio block, statically estimated in digiemu with the cftiming tables. The stock reverb itself is about 9,130.

| Setting | Added | vs the reverb |
|---|---|---|
| everything at default | ~500 | +5 % |
| PUMP on | ~1,050 | +11 % |
| LOFI on | ~1,190 | +13 % |
| everything on (steady) | ~2,300 (estimate) | +25 % |

PUMP replaced DUCK, which cost ~1,860 (+20 %). Settings you aren't using cost nothing beyond the default overhead. Use digihealth's CPU page on hardware for the real numbers.

## Limits

- Lines 4 and 8 are the LFO-modulated ones. The firmware computes their length as `base << 18`, which overflows above 8191 samples, so VERB+ caps them at 8150.
- VERB+ can't be combined with VERB-DT or DUBTAKT, because they use the same hook sites and flag bits.
- Patterns saved with VERB+ 0.1/0.2 page-2 settings will read differently (the layout changed in 0.3). In 0.7, a saved DUCK/REL setting reads as PUMP/RATE.

## Emulator tests (digiemu, noise into the reverb input)

| Test | Result |
|---|---|
| fwcheck | run pass |
| Defaults vs stock | same lines, same decay; FUNC+turn on everything gives back the exact stock gain table |
| PUMP 100 % at 1/4, 98 BPM | the reverb dips to silence every ~612 ms (one beat), stopped and playing |
| PUMP at 1/8 | dips every ~300 ms |
| Preset names (0.7.1) | stepping H up and down shows each preset by name in turn; editing a knob gives USER; the next step lands on the last preset |
| Step lock | track 1's step reads arrive every 153 ms (a 16th at 98 BPM) and place PUMP in the bar |
| LOFI 3.2 kHz / 1 kHz | 93 % / 98 % of samples held (matches 1 − rate/48k) |
| Presets | each loads page 2 and page 1 (kit values and the reverb's working copy both follow; the dials move; HALL pre-delay 1637 samples, CHURCH 3173); PUMP pumps, BLOOM's tail is ~3x longer; from USER the next step lands on the last preset; FUNC+H gives the exact stock gain table |
| Page-1 sync at 98 BPM | 1/64 = 1835, 1/16 = 7345, 1/4 capped at 16383; off gives back stock |
| SIZE max | mod lines 8150/8142, tail stays bounded |
| WIDE 0 | mono |

Not yet tested on hardware.
