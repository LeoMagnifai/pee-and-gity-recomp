# P&G Special Music

AdLib/OPL2 format. Songs: `FSM.DAT` + `FSM.IND` (18 u32 offsets), records 0..15; 16 and 17 are not songs. Instruments: `P&G-SPE.FS2` (standard AdLib BNK, 102 instruments). Derived from the code at `3533:0007`, `3542:*` (player), `393D:*` and `392C:0006` (OPL driver).

## Loading
`3533:0007(n)` copies record n into `FSM.FSM`, then `3542:0B17(FSM.FSM, P&G-SPE.FS2)` parses the song and looks up the instruments in the bank by name (28 words per instrument: 13 parameters for operator 0, 13 for operator 1, two waveforms). Song 15 has three instruments that are missing from the bank (handbell, elflute2, -s): they stay unloaded. In the render, such channels play without an instrument change.

## Song format
The header and the event stream are described in the docstring of `tools/fsm.py`. In short: the mode (+0x3A) is either rhythm (6 melodic voices + BD, SD, TOM, CYM, HH) or 9 melodic voices; all songs use rhythm mode except 15. The tempo base is at +0x3C; events start at +0x47; after the stream comes a list of instrument names, 9 bytes each. Event: [status] [data] [delta], where delta 0xF8 is extended; 0xFC after the delta jumps back to the start (looping).

Types: 0x80 note + velocity (first a note-off, channel volume = velocity if it changed), 0x90 the same, but velocity 0 only does the note-off, 0xA0 volume, 0xC0 instrument, 0xE0 pitch bend (center 0x2000), 0xF0 tempo. Volume is multiplied by DS:1560/100 (the value is 100). Ticks run at a rate of 4 * base * (b2 + b3/128) Hz. Note pitch: note number - 12 (verified: note 69 gives 440 Hz).

## OPL driver (reproduced in `tools/fsm2wav.py`, class Drv)
- Operators 0..17; the operator register comes from the table at DS:2A15. Operator pairs for the voices: DS:29ED (9 melodic), DS:29FF (rhythm mode). The channel for register 0xC0 and for volume: DS:2A39 / DS:2A4B.
- Operator parameters (14 bytes): ksl, mult, fb, attack, sustain, eg, decay, release, TL, am, vib, ksr, con, waveform.
- Registers: 0x20 = am<<7 | vib<<6 | eg<<5 | ksr<<4 | mult; 0x40 = ksl<<6 | level; 0x60 = attack<<4 | decay; 0x80 = sustain<<4 | release; 0xC0 = fb<<1 | (con == 0), written for the first operator of the pair; 0xE0 = waveform (enabled via register 1 = 0x20).
- Level (`393D:05FF`): u = 63 - (TL & 63); for carriers, for modulators with con == 0, and for rhythm voices 7..10, u = (u * channel_volume + 64) >> 7. The register receives 63 - u.
- Frequency (`392C:0006`): i = ((note<<8) + ((bend - 0x2000) >> 5) * range + 8) >> 4, bend range = 1 semitone (`393D:013D(1)`), i in 0..0x5FF. fnum = DS:2738[DS:2918[i>>4]][i&15] (12 rows of 16 values), block = DS:28B8[i>>4] - 1; for a negative fnum, block +1; if block < 0, then block +1 and fnum >>= 1. Registers 0xA0+v = fnum & 0xFF, 0xB0+v = ((fnum>>8)&3) | block<<2 | 0x20 (note on).
- Rhythm: register 0xBD = 0x20 | percussion bits (DS:2972: BD 16, SD 8, TOM 4, CYM 2, HH 1). When the note changes, the TOM voice sets the frequencies of voices 8 and 7 (SD to the note + 7). The initial notes of the rhythm voices are 0x18 and 0x1F.

All tables have been moved into `src/pg_music.h`.

## Levels and songs (from `1054:04C7`)
| Place | Song |
|---|---|
| Levels 1..7 | 6, 14, 12, 10, 11, 9, 4 |
| Splash screen/jingle | 15, then 3 (the role of 3 is presumably the title screen) |
| Menu | 2 |
| After clearing a level | 1 |
| After levels 5 and 6 | 13 |
| End of the game | 0 |
| MUSIC TEST only | 5, 7, 8 |

## Verification and limitations
- The render was done with an OPL2 emulator (pyopl, DOSBox core): `python3 tools/fsm2wav.py <game folder> <output> [numbers]`. Finished files: `music/songNN.ogg` (Vorbis, 44.1 kHz; as WAV they weigh 80 MB).
- Durations: 91, 32, 23, 43, 39, 62, 57, 62, 76, 65, 62, 49, 79, 28, 65, 8 s (songs 0..15, one pass). Note pitch was checked against the frequency formula. A by-ear comparison with the original (DOSBox) was not performed: it is a hypothesis that the render matches.
- The peaks in several songs hit the 16-bit limit (the share of clipping is below 0.5 percent).
- The default percussion initialization patches (DS:297D) are not used: the songs set the instruments themselves.
- Tempo: the model "one delta tick = one timer interrupt" was derived from the code (PIT divisor = 298295/(T*DS:1561/100)); accuracy relative to DOSBox has not been verified.
- There is no full C++ player yet: the reference for the algorithm is the Python code, with the tables in `pg_music.h`. For the port, any OPL2 emulator (Nuked-OPL, DOSBox) can be used, repeating Drv line by line.

## Fix for missing notes (music-v1)
In the port's player (Nuked OPL3), a repeated note on the same voice did not restart the envelope: the note-off and the new note-on came back to back without a chip clock tick, and Nuked notices the note-off only on a clock tick (on real hardware and in DOSBox the register write takes time). Now the chip runs one tick between them. Verification: the number of attacks (by the loudness envelope) in songs 0-15 became close to the reference pyopl render (for example, song 6: 82 -> 236, reference 236; song 4: 36 -> 113, reference 104). The files music/songNN.ogg were made with the DOSBox core and did not have this bug.

## Rasping in song 3 (music-v2)
Cause: x2.5 gain with hard clipping (about 2% of song 3's samples went over the scale) and linear resampling 49716 -> 44100 Hz. Now there is soft limiting above 0.6 of full scale (tanh) and a windowed sinc of 24 samples. Not verified by ear. The render of song 3 with this chain: intro_theme_song03.ogg.

## Overload (music-v3)
music-v2 did not help: with x2.5 gain, 8-15% of the samples of all songs hit the limiter (song 3: 15%), and that is what caused the rasping. Soloing the voices of song 3 showed that a noise spectrum exists only in the SD and HH percussion (as it should be). Now the gain is computed per song: 29500 / (99.99th percentile of the absolute value, measured over 60 s), at most 2.5; soft limiting only above 0.9 of full scale. Song 3: x1.17, 0.01% of samples are limited. The table is in pg_music_player.h (MusicPlayer::gain).

## Clarinets in song 10 (music-v4)
Level 4 plays song 10. In it, two clarinet voices (2 and 3, instrument clar1) of the rhythmic pattern receive volume events 0xA0 with the value 63, after which the note sags to almost silence (measured: the envelope drops from ~1000 to ~50, i.e. about 23 dB; by the driver formula, this is correct). The other voices have no dips (verified by soloing; Nuked and pyopl give the same picture). It is audible as a choppy part. Fix: in MusicPlayer::setVol, for song 10 and voices 2, 3, a volume below 88 is raised to 88 (88 is used in the pattern itself; the hypothesis is that this sounds "coherent"). Verification: dips (RMS < 15% of the median in a 50 ms window) went to 0 from ~60 per voice. music/song10.ogg was re-rendered with the port's player. The debug variable PG_SOLO (voice mask) was left in.

## Clarinets in song 10, fix 2 (music-v5)
music-v4 (a volume lower bound of 88) did not help: measuring the loudness of each note showed that the clarinets (voices 2 and 3) at 88 sound about 15 dB quieter than the other voices (median RMS about 240 versus 1000-2500 for the leads), so the part got lost in the mix and was perceived as fragmentary; the "15% of the median" threshold in music-v4 did not catch such a difference. Now the lower bound is 115 (about -3 dB): the median RMS of the clarinets is about 720, and there are no windows quieter than 35% of the median. The song's gain coefficient was recomputed (P[10] = 18401). The measuring tool: engine/music_render.cpp (renders a song with the port's player, voice mask PG_SOLO). music/song10.ogg was re-rendered (63 s, Vorbis q5, 44.1 kHz, the same gain and limiting chain as in the game). Not verified by ear.

## Ready-made recordings (music-v6)
The port's player now first looks for songNN.ogg (NN = 00..15) in assets/music next to the exe (and one level up); a file that is found is decoded entirely at startup (stb_vorbis, public domain; engine/stb_vorbis.c), looped over its whole length, and plays instead of OPL emulation (the file's volume is not normalized). If there is no file, OPL plays, as before. For song 10 (level 4), the user's recording is used (assets/music/song10.ogg: a seamless loop of 60.93 s, normalized to the loudness of the game's OPL render, Vorbis q6).

## Logo and intro recordings (music-v7)
The Family Production logo (cutscene 0, song 15) and the intro (song 3) play from the user's recordings: assets/music/song15.ogg (6.44 s) and song03.ogg (83.88 s = two identical passes of 41.94 s each; the intro runs about 60 s). The correspondence of songs to recordings was confirmed by matching tempo against the OPL render (song 15: offset 0; song 3: the start matches, the repeat structure in the recording differs from our event table). Recordings shorter than 10 seconds play once, because the logo cutscene (7.3 s) is longer than the recording. Songs 3 and 15 are not used in the levels (levels: 6, 14, 12, 10, 11, 9, 4); they are also heard on the music test screen (OPTION). The volume of the files was adjusted to the level of the game's OPL render. Not verified by ear.
