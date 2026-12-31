// Sounds of P&G Special. Source: 348D:002B (loading), 348D:023C (playback).
#pragma once
enum PgSound {
  SND_HIT = 0,        // 1.VOC       normal hit (on enemy and on player), enemy projectile
  SND_VOICE_PEE = 1,  // PEE01.VOC   hero shout (punches, jump, grab, menu)
  SND_HIT_HEAVY = 2,  // 3.VOC       heavy hit (special move, heavy enemy attacks)
  SND_SPECIAL_P2 = 3, // GITY02.VOC  Gity shout during special move (player 2)
  SND_SPECIAL_P1 = 4, // PEE04.VOC   Pee shout during special move (player 1)
  SND_ENEMY_DEAD = 5, // DEAD01.VOC  enemy death
  SND_ITEM = 6,       // ITEM.VOC    item pickup (raw PCM)
  SND_CRASH = 7,      // TITLE5.VOC  (WAVE) broken item/container; also the cutscene signal on level 1
  SND_BIG = 8,        // ST6.VOC     (WAVE) big effect: boss, type 99 (explosion/hit), blocks other sounds
  SND_ST4 = 9,        // ST4.VOC     (WAVE) background cutscene (2E89:0019)
  SND_DOOR = 10,      // OPENDOOR.VOC(WAVE) a door opens in the level 1 cutscene
  SND_COUNT = 11
};
static const char* const PG_SOUND_FILE[SND_COUNT] = {
  "1.VOC", "PEE01.VOC", "3.VOC", "GITY02.VOC", "PEE04.VOC", "DEAD01.VOC",
  "ITEM.VOC", "TITLE5.VOC", "ST6.VOC", "ST4.VOC", "OPENDOOR.VOC"
};
static const int PG_SOUND_RATE = 8192;  // Hz, 348D:0001 -> 34B8:04B6(0x2000)
// Rules of 348D:023C: a sound plays only if enabled (DS:95E8 > 0 and DS:099E == 1) and there is no lock DS:137A.
// Indices >= 8 set the lock for 5 ticks (DS:137C = 5): during that time other sounds are discarded.
// There is one channel; a new sound cuts off the previous one.
