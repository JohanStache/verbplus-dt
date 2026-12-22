# VERB+ 0.30 for Digitakt MK1 (OS 1.54)

By JohanStache + Claude. GPL-2.0-or-later.

VERB+ is the Digitakt's own reverb with a second page of settings. It runs the stock reverb code with the stock DMA. VERB+ only changes what that code reads (line and diffuser lengths, diffuser strength, per-line gains, pre-delay) and works on the reverb's output (LOFI, WIDTH) and its own VOL (PUMP).

With every page-2 setting at its default, the reverb is the stock one.


## Screenshots

| | |
|---|---|
| ![Reverb page 1](docs/page1.png) | ![Reverb page 1, PRE synced](docs/page1_sync.png) |
| The stock reverb page (FUNC+AMP) | FUNC+PRE: pre-delay in note values |
| ![Reverb page 2](docs/page2.png) | ![Reverb page 2, FREEZE on](docs/page2_freeze.png) |
| Page 2: RIGHT or FUNC+AMP again | YES: FREEZE |
| ![Track 16 FLTR](docs/track16_fltr.png) | ![Track 16 AMP](docs/track16_amp.png) |
| Track 16, FLTR: the performance page, with the HPF/LPF box | Track 16, AMP: the rest, and FREEZE |
| ![Track 16 LFO](docs/track16_lfo.png) | ![Track 16 TRIG 2/2](docs/track16_trig2_throw.png) |
| Track 16, LFO: DEST picks the reverb's parameter | TRIG 2/2 (MUTE+): ring-out and INPUT THROW |

## Flashing

There's also `build/Digitakt_OS1.54_verbplus0.30_chrd0.1_mp1.12_muteplus0.5_digihealth1.2.syx` (**VPCV**): the same with CHRD 0.1 and machine-pages 1.12.


Send `build/Digitakt_OS1.54_verbplus0.30_muteplus0.5_digihealth1.2.syx` the usual way. The build includes core 4.4, seq-events 0.1 (PUMP and the FX track go through it) and digihealth 1.2, and its version string is **VPLZ**. It includes MUTE+ 0.5. With DELAY+ 0.30 as well, it's `Digitakt_OS1.54_verbplus0.30_delayplus0.30_muteplus0.5_digihealth1.2.syx` (**VDQ3**), in the build folder of the [delayplus-dt](https://github.com/JohanStache/delayplus-dt) repo. MUTE+ has its own repo too: [muteplus-dt](https://github.com/JohanStache/muteplus-dt).

0.30: fix: a new project starts at the stock reverb again. Before, the new project's empty dials on track 16 were taken for knob turns and written into the settings, which left LPF at 0 (silence) and scrambled page 2. The same could happen when loading a project made without the mod. A project already saved that way stays as it was saved: set the knobs back, or make a new one.

0.29: LOFI's range is 48 kHz (OFF) down to 4 kHz, was 1 kHz, the same 127 steps spread over it, so each step is finer. The bottom of the old range was more grit than reverb. DUSTY, TAPE and CRUSH keep their rates (12, 8 and 4 kHz). Kits saved with LOFI on land on a higher rate than before: the knob's positions now spread over the new range.

0.28: less work when nothing needs it, the same sound. The lock loop is skipped when no lock plays (stopped, it used to clear 16 slots every block), and PRE's synced value is worked out only when the tempo or the note changes, not every block. Stopped with nothing on, VERB+ and DELAY+ together went from ~250 cycles a block to almost nothing.

0.27: lighter on the CPU, the same sound. WIDE's mid/side runs in assembly, the same output sample for sample (~1,500 → ~880 cycles a block). SIZE's glide stops working once the lines and diffusers have reached their lengths, and starts again when SIZE moves: that was ~560 cycles every block with any setting on, now ~110. PUMP drops to ~270 (was ~720) mostly through that. All of SIZE DIFF TAIL WIDE PUMP LOFI on: ~1,990 → ~1,350 (the mod's own code, emulator).

0.26.1: the same code as 0.26, version bump only (the shop's "tested on a unit" note).

0.26: LFO: The LFO page of track 16 (its LFO page) moves the reverb's own parameters. SPD, MULT, FADE, WAVE, PHAS, MODE and DEPTH work as on the stock LFO: a cycle takes 2048 / (SPD x MULT) steps at the tempo (the dotted MULTs at 120 BPM); WAVE TRI SINE SQR SAW EXP RMP RND; MODE FREE, TRIG (restarts at PHAS on each of the track's trigs), HOLD, ONE (one cycle) and HALF; FADE negative fades in, positive fades out after a trig. DEST lists the reverb's parameters (PRE DECAY SIZE WIDE HPF LPF LOFI PUMP FREQ GAIN TAIL DIFF RATE VOL) and takes them without a confirm. DEPTH 63 swings the parameter half its range each way around its knob or its lock. Every LFO knob locks and live-records as usual. DEST is kept in the low byte of the firmware's own DEST value, which the firmware reads as none, so the stock MIDI LFO stays idle.

0.25: THROW: with MUTE+ 0.4's INPUT set to THROW (TRIG 2/2 of track 16), the reverb's input opens only on track 16's trigs, for each trig's LEN (its own, or the track's; INF stays open), with ~5 ms fades. Trig conditions and probability decide as usual; the mute still closes it; MUTE+'s ring-out type decides the tail each time it closes.

0.24: track 16's MIDI pages get a performance layout: FLTR is PRE DECAY SIZE WIDE / HPF+LPF (one filter box, drawn like the stock reverb page's) LOFI PUMP, AMP is FREQ GAIN TAIL DIFF / RATE REV VOL FREEZE. YES on either page switches FREEZE; FUNC+PRE switches tempo sync there. Automation recorded with 0.10–0.23 plays on different settings now; record it again.

0.23: track 16's FLTR page (CC Value) looks like its AMP page: a box per knob with the value, a bar and the name, instead of the dials. Its knobs turn the reverb's own values directly; REV switches with one detent (up POST, down PRE); PRE follows tempo sync when it is on, and FUNC+PRE switches sync as on the reverb page.

0.22: track 16's AMP page (CC Select) turns like page 2: each knob steps its setting directly instead of through the firmware's slow CC-number knob. FREEZE (H) switches with one detent: up on, down off.

0.21: track 16's spare knob (CC Select H) is FREEZE. Turn it up for on, down for off; YES on page 2 records it too in live rec.

0.20: the CC Select page keeps the names shown while you turn a knob, instead of the CC number the firmware flashes there.

0.19: track 16's two pages are laid out like the reverb's pages: CC Value = page 1, CC Select = page 2. Automation recorded with 0.10–0.18 plays on different settings now; record it again.

0.18: a second automation page: track 16's AMP page (CC Select) automates FREQ, GAIN, VOL, DIFF, TAIL and RATE.

0.17: MUTE+'s mute types for track 16: RING, SHORT and KILL (see "Muting").

0.16: LOFI is back on G in place of DRIFT, with the presets as in 0.9.1 (DUSTY and CRUSH); track 16's knob H is LOFI. A pattern saved with DRIFT on comes back with LOFI at a lower rate, so set G again.

0.15: NO leaves the reverb page (either page) for the track page you were on.

0.14: track 16's CC VAL knobs are always switched on (no FUNC+knob needed).

0.13: track 16's CC Value dials follow the reverb's settings, and turning them sets the reverb.

0.12: muting track 16 cuts the reverb's input; the tail rings out.

0.11: the FX track. Track 16 records and plays back the reverb's knobs, and its CC Value page shows their names (see below).

0.10: DRIFT replaces LOFI on G. DUSTY and CRUSH are now VINTAGE and DARK, and several presets use DRIFT.

0.9.1: page 2 redraws only when something on it changes (a setting, FREEZE, or the preset H is browsing to). It used to redraw the whole screen every frame, which digihealth's CPU reading showed while page 2 was open; it now reads the same as the stock pages (9 % in the emulator, playing). Nothing else changed.

## Page 1: the stock reverb page (FUNC+AMP), plus tempo sync

- **FUNC+turn PRE** switches between milliseconds (stock) and sync. It switches once per FUNC press, so it can't flip back and forth while you turn. Release FUNC to switch again.
- In sync mode, PRE steps through 1/64, 1/32T, 1/32, 1/16T, 1/16, 1/8T, 1/16D, 1/8, 1/4T, 1/8D and 1/4 (2 detents per step). The dial shows the note value, with a bar above it.
- Switching sync back on returns to the note value you last used.
- Sync is capped at 341 ms, which is the length of the line.
- Switching sync off gives back the stock PRE exactly as it was.

## Page 2: RIGHT, or FUNC+AMP again (LEFT or FUNC+AMP go back to page 1; NO leaves the reverb page)

| Knob | Setting | Range | Default |
|---|---|---|---|
| A | SIZE | all 8 delay lines 0.35x–2.30x. Diffusers follow up to 1.24x; lines 4 and 8 go up to 1.17x (a firmware limit). Changes glide softly (at most 2 samples a block, a ~6 % pitch bend), so a big jump takes a few seconds to settle. | 1.00x |
| B | DIFF | diffuser strength 0–125 % | 100 % |
| C | TAIL | bank 2's decay vs bank 1, 0.25x–4x (a two-stage tail) | 1.00x |
| D | WIDE | stereo width, 0 % (mono) to 200 % | 100 % |
| E | PUMP | how far the reverb's level dips on each beat; it comes back up over the beat, like sidechain compression. 100 % = silent at the beat. | OFF |
| F | RATE | the beat PUMP follows: 1/16, 1/8T, 1/8, 1/4T, 1/4, 1/2, 1BAR (3 detents per step) | 1/4 |
| G | LOFI | the reverb's sample rate, 48 kHz (OFF) down to 4 kHz (1 kHz until 0.28). No filter, so it aliases on purpose. | OFF |
| H | TYPE | presets that set A–G and page 1's PRE, DEC, FREQ, GAIN, HPF and LPF in one turn (3 detents per step); USER when page 2 matches none. FUNC+turn = STOCK. | STOCK |
| YES | FREEZE | holds the tail and shuts out the input | off |

- **FUNC+turn** resets a knob to its default.
- **Fast turns** move 2x or 4x.

PUMP is locked to the sequencer: track 1's steps place it in the bar (1/16 per step), so it lands on the beat while playing. When stopped, it keeps running at the tempo. If track 1 has a different scale or length, it follows track 1's steps. PUMP works by scaling the reverb's VOL, which the firmware applies itself, so the VOL knob still sets the level and PUMP dips below it.

Settings are saved in the pattern, in spare track-flag bits (8, 11, 12 and 13 of tracks 1–14).

## The FX track: track 16 automates the reverb

Track 16 is the reverb's automation track. There is nothing to set up: it is linked when the firmware boots, and DELAY+ does the same for the delay on track 15.

**Recording:** press REC+PLAY (live rec), open the reverb pages and turn the knobs. Each move records a lock on track 16's current step, just as the firmware records locks on any other track. Recording stops with REC as usual.

| Track 16 knob | CC Value page (FLTR): performance | CC Select page (AMP) |
|---|---|---|
| A | PRE | FREQ |
| B | DECAY | GAIN |
| C | SIZE | TAIL |
| D | WIDE | DIFF |
| E | HPF (one filter box with F) | RATE |
| F | LPF | REV (post/pre comp) |
| G | LOFI | VOL |
| H | PUMP | FREEZE |

Since 0.24 the MIDI pages have their own layout for playing: FLTR holds what you reach for live, AMP the rest. Both are drawn as boxes with the value and a bar, and the names below. HPF and LPF share one box drawn like the stock reverb page's filter: each corner follows its knob, with the slopes and dotted lines; the LPF slope is not drawn when its corner is left of HPF's. Every knob turns the reverb directly (a step a detent, faster on a fast turn). PRE: FUNC+turn switches tempo sync, as on the reverb page. REV switches with one detent (up POST, down PRE). FREEZE switches with one detent on its knob, or with YES on either MIDI page (a FREEZE tag shows in the title bar); both record a lock in live rec. Its CC value rests at 64, and a lock plays as on from 64 and off below. TYPE (the presets) is left out.

These knobs are the firmware's own CC VAL and CC SELECT parameters, so they lock, record in live rec and copy with the track like any other. Because CC SELECT drives the reverb here, track 16 can no longer choose which CC numbers it sends.

While you turn a knob, the firmware shows its value under it for a moment, then the name comes back.

**Playback:** a lock holds from its step until track 16's next trig. A trig without that lock gives the knob back. So does stopping the sequencer, after about 2 s. The track is an ordinary MIDI track, so its length and scale (FUNC+PAGE), copy, paste, clear and per-step editing all work the stock way. You can also draw locks by hand: hold a step and turn the knob.

**The dials follow the reverb:** track 16's knobs on the CC Value page always sit where the reverb's settings are, so you can see them from there. It works both ways: turning a knob on that page changes the reverb too, and the reverb page shows it. The dials show the knob settings, not locks that are playing. The CC Value numbers run 0–127, the same as the reverb's. The knobs are always switched on, so there is no need to press FUNC+knob to activate them.

**Muting:** mute track 16 (FUNC+trig) and nothing new goes into the reverb (the cut fades over about 5 ms). How the tail goes is MUTE+'s type for track 16 (TRIG, then TRIG again, on track 16):

| Type | When track 16 is muted (emulator, a held tone) |
|---|---|
| RING | the tail rings out by itself (the default, and the only type without MUTE+) |
| SHORT | the tail fades away over TIME (1/4, 1/2, 1 bar or 2 bars at the tempo): gone in about 1.2 s at 1/2 and 120 BPM; then every line's gain is held at 0, so it is empty |
| KILL | the reverb's output goes silent within about 5 ms and the tail is cleared |

Unmute and sound goes in again; after SHORT or KILL the tail starts fresh. The automation keeps playing while the track is muted.

, so nothing is sent out. If you set a channel, the values go out as CCs too.

## Presets (H TYPE)

A preset sets page 2 and also page 1's PRE, DECAY, shelf FREQ/GAIN, HPF and LPF. Page 1's dials move as if you had turned them, and the values are saved with the kit like any edit. VOL and the routing are never touched, so the reverb's level in your mix stays where it was. If PRE is in sync mode, sync stays on.

| Preset | Page 2 | Page 1 (PRE / DEC / GAIN / HPF / LPF) |
|---|---|---|
| BOOTH | 0.35x, dense, narrow | 8 / 12 (~0.6 s) / 56 / 30 / 100 |
| AMBIENT | 0.42x, little diffusion, 200 % wide: space without an audible tail | 4 / 6 (~0.5 s) / 56 / 30 / 110 |
| ROOM | 0.5x, dense, bank 2 shorter | 16 / 30 (~1 s) / 48 / 20 / 110 |
| PLATE | 0.7x, dense, 150 % wide | 8 / 57 (~2 s) / 64 (flat) / 25 / 120 |
| DUSTY | plate size, 12 kHz | 16 / 57 / 32 / 35 / 80 |
| TAPE | 0.85x at 8 kHz, a little narrow: an old tape or spring unit | 16 / 50 / 32 / 35 / 75 |
| STOCK | all defaults | 8 / 88 / 32 / 52 / 96 (the test project's reverb page) |
| MONO | stock, mono | as STOCK |
| DUB | 1.1x, PUMP 30 % on the quarters; switches PRE to sync at 1/8D (the next preset switches it back) | 24 / 70 / 24 / 40 / 70 |
| PUMP | pumps 70 % on the quarters | 24 / 73 / 40 / 30 / 100 |
| BLOOM | 1.25x, 4x halo | 32 / 90 / 40 / 25 / 100 |
| ECHOES | 1.5x, no diffusion | 24 / 66 / 48 / 30 / 105 |
| CRUSH | hall size, 4 kHz, narrow | 24 / 73 / 32 / 40 / 70 |
| HALL | 1.5x, less diffuse, 150 % wide | 40 / 80 (~3.5 s) / 40 / 20 / 100 |
| SWIRL | 1.5x, a 4x halo pumping 60 % on the half notes | 24 / 96 / 32 / 25 / 95 |
| TIDE | pumps 90 % on the half notes | 8 / 90 / 40 / 30 / 100 |
| CAVE | 2x, no diffusion: slapping echoes in a huge dark space | 48 / 104 (~9 s) / 24 / 20 / 80 |
| CHURCH | 2.3x, bank 2 3x longer, 200 % wide | 56 / 100 (~7 s) / 32 / 15 / 90 |
| INF | everything at maximum, DECAY 126 (~46 s, sounds endless). Press YES for a true freeze; DECAY 127 would keep building up | 32 / 126 / 24 / 25 / 85 |

- GAIN 64 is a flat shelf. Lower values darken the tail.
- The presets run from smallest to largest, with STOCK in the middle, so neighbouring presets are close in size.
- While you turn H, only the name changes. The preset loads once H rests for about 0.4 s, so scrolling past presets doesn't change the sound.
- Loading happens inside a short dip of the reverb's level (about −6 dB for ~0.3 s, back within ~1 s). The new values go in at the bottom of the dip, which masks the start of the lines' glide.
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

Since 0.27 the default overhead and PUMP are lower (see 0.27 above). PUMP replaced DUCK, which cost ~1,860 (+20 %). Settings you aren't using cost nothing beyond the default overhead. Use digihealth's CPU page on hardware for the real numbers.

## Limits

- The FX track uses tracks 15 and 16. Notes and CCs on them still work, but their CC VAL knobs drive the FX. It can't be combined with midi-loopback 1.6 on the same unit, which relabels the CC SELECT page.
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
| Presets (0.9) | stepping H one at a time loads all 19 in order, each with its page-1 DECAY; DUB turns PRE sync on at 1/8D and the next preset turns it off |
| Presets (0.8) | nothing loads while H turns; it loads ~0.38 s after H rests, inside a dip of about −6 dB; 4 steps up from STOCK lands on ECHOES |
| Preset names (0.7.1) | stepping H up and down shows each preset by name in turn; editing a knob gives USER; the next step lands on the last preset |
| Step lock | track 1's step reads arrive every 153 ms (a 16th at 98 BPM) and place PUMP in the bar |
| LOFI 3.2 kHz / 1 kHz | 93 % / 98 % of samples held (matches 1 − rate/48k) |
| Presets | each loads page 2 and page 1 (kit values and the reverb's working copy both follow; the dials move; HALL pre-delay 1637 samples, CHURCH 3173); PUMP pumps, BLOOM's tail is ~3x longer; from USER the next step lands on the last preset; FUNC+H gives the exact stock gain table |
| Page-1 sync at 98 BPM | 1/64 = 1835, 1/16 = 7345, 1/4 capped at 16383; off gives back stock |
| SIZE max | mod lines 8150/8142, tail stays bounded |
| WIDE 0 | mono |

Not yet tested on hardware.
