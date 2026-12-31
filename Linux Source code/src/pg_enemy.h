#pragma once
#include <stdint.h>
// Enemy field offsets (1507-byte structure, DS:0x3F86 + i*0x5E3)
enum PgEnemyOff {
  E_ACTIVE=0, E_STATE=1, E_DIR=2,
  E_CTR_IDLE=3, E_LEN_IDLE=5, E_CTR_WALK=6, E_LEN_WALK=8,
  E_CTR_ATK=0x0C, E_LEN_ATK=0x0E,       // state 0xF
  E_CTR_S10=0x0F, E_LEN_S10=0x11,
  E_CTR_S11=0x12, E_LEN_S11=0x14,
  E_CTR_S14=0x2A, E_LEN_S14=0x2C,
  E_CTR_S15=0x2D, E_LEN_S15=0x2F,
  E_CTR_S16=0x30, E_LEN_S16=0x32,
  E_CTR_S17=0x33, E_LEN_S17=0x35,
  E_CTR_DEAD=0x24, E_LEN_DEAD=0x26,
  E_DMG=0x5AB, E_SLOT=0x5AF, E_TYPE=0x5B1, E_X=0x5B7, E_Y=0x5B9, E_Z=0x5DF, E_TARGET=0x59F
};
enum PgEnemyState { ES_IDLE=0, ES_WALK=3, ES_BLOCK=4, ES_HIT=9, ES_FALL_C=0xC, ES_FALL_D=0xD, ES_FALL_E=0xE,
  ES_ATK=0xF, ES_ATK2=0x10, ES_SPECIAL=0x11, ES_JUMP=0x14, ES_DASH=0x15, ES_S16=0x16, ES_S17=0x17, ES_DEAD=0x65 };
#pragma pack(push,1)
struct PgAnimRec3 { int8_t frame, dx, dy; };           // states 0,3,4,9,C,D,E,0x65,0x32,0x33
struct PgAnimRec6 { int16_t frame, dx, dy; };          // states 0xF-0x17
struct PgEnemyProjectile {                              // 0x12 bytes, DS:0x3ED2, 10 of them
  int16_t active, frame, base, length, x, y, z, dir /* 3 = stationary */, speed;
};
#pragma pack(pop)
// Projectile frame: slot 7, frame = frame + base + 0x39
