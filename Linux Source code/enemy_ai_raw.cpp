// Auto-generated from Ghidra decompilation of P&G_SP.EXE (draft, not yet verified).
// Memory model: g_ds is the 64 KB data segment (DS) of the original game.
// Object (enemy) slot i: DS:0x3F86 + i*0x5E3 (1507 bytes); player i: DS:0x3474 + i*0x52F (1327 bytes).
#include <cstdint>
#include <cstring>
typedef unsigned int uint; typedef uint8_t undefined1; typedef uint16_t undefined2; typedef uint32_t undefined4; typedef uint8_t byte; typedef uint16_t word; typedef uint32_t dword;
extern uint8_t g_ds[65536];
void play_sound(int n); // original FUN_348d_023c: Sound Blaster DMA playback of sample n
void sb_stub();
#define DS8(a)  (*(uint8_t*)(g_ds+(a)))
#define DS16(a) (*(int16_t*)(g_ds+(a)))
#define OB8(i,o)  (*(uint8_t*)(g_ds+0x3F86+(i)*0x5E3+(o)))
#define OB16(i,o) (*(int16_t*)(g_ds+0x3F86+(i)*0x5E3+(o)))
#define PL8(i,o)  (*(uint8_t*)(g_ds+0x3474+(i)*0x52F+(o)))
#define PL16(i,o) (*(int16_t*)(g_ds+0x3474+(i)*0x52F+(o)))

// forward declarations
int  FUN_1750_3d1d(int param_1);
void  FUN_1750_03da(int param_1);
void  FUN_1750_07f5(int param_1);
void  FUN_1750_1303(int param_1);
void  FUN_1750_1a7f(int param_1);
void  FUN_1750_1da9(int param_1);
void  FUN_1750_234b(int param_1);
void  FUN_1750_2eac(void);
void  FUN_1750_308c(int param_1);
void  FUN_1750_34a7(int param_1);
void  FUN_1750_38ab(int param_1);
void  FUN_1750_41ad(int param_1);
void  FUN_1bac_0388(int param_1);
void  FUN_1bac_092b(int param_1);
void  FUN_1bac_0eea(int param_1);
void  FUN_1bac_1423(int param_1);
void  FUN_1bac_1901(int param_1);
void  FUN_1bac_1d93(int param_1);
void  FUN_1bac_2352(int param_1);
void  FUN_1bac_2a43(int param_1);
void  FUN_1bac_309b(int param_1);
void  FUN_1bac_31a2(int param_1);
void FUN_1750_2a08(undefined2 param_1,int param_2);

// ---- 1750:03da
void  FUN_1750_03da(int param_1)

{
  int16_t *piVar1;
  
  if ((PL16(OB16(param_1,1439),966) + -6
       < OB16(param_1,1465)) &&
     (OB16(param_1,1465) <
      PL16(OB16(param_1,1439),966) + 6))
  {
    if (((OB8(param_1,1) == 0) ||
        (OB8(param_1,1) == 0x03)) &&
       ((OB16(param_1,1441) == 1 || (OB16(param_1,1443) == 1)))) {
      piVar1 = &OB16(param_1,1459);
      *piVar1 = *piVar1 + 1;
      if (OB16(param_1,1461) <= OB16(param_1,1459)) {
        OB16(param_1,1459) = 0;
      }
      if (OB16(param_1,1459) % 2 == 0) {
        OB8(param_1,1) = 0;
        OB8(param_1,3) = 0;
      }
      else {
        OB8(param_1,1) = 0xf;
        OB8(param_1,12) = 0;
      }
    }
    else if ((((OB8(param_1,1) != 0x0f) &&
              (OB8(param_1,1) != 0x04)) &&
             (OB8(param_1,1) != 0x10)) &&
            (OB8(param_1,1) != 0x03)) {
      OB8(param_1,1) = 3;
      OB8(param_1,6) = 0;
    }
  }
  else if (OB16(param_1,1465) <
           PL16(OB16(param_1,1439),966)
           + -5) {
    if (OB8(param_1,1) == 0x0f) {
      OB8(param_1,1) = 0;
      OB8(param_1,3) = 0;
    }
    else if (OB8(param_1,1) != 0x03) {
      OB8(param_1,1) = 3;
      OB8(param_1,6) = 0;
    }
    if (OB8(param_1,1) == 0x03) {
      piVar1 = (int16_t *)&OB8(param_1,1465);
      *piVar1 = *piVar1 + 2;
    }
  }
  else if (PL16(OB16(param_1,1439),966)
           + 5 < OB16(param_1,1465)) {
    if (OB8(param_1,1) == 0x0f) {
      OB8(param_1,1) = 0;
      OB8(param_1,3) = 0;
    }
    else if (OB8(param_1,1) != 0x03) {
      OB8(param_1,1) = 3;
      OB8(param_1,6) = 0;
    }
    if (OB8(param_1,1) == 0x03) {
      piVar1 = (int16_t *)&OB8(param_1,1465);
      *piVar1 = *piVar1 + -2;
    }
  }
  return;
}

// ---- 1750:07f5
void  FUN_1750_07f5(int param_1)

{
  int16_t *piVar1;
  
  if ((OB16(param_1,1465) <
       PL16(OB16(param_1,1439),966) + -6
      ) || (PL16(OB16(param_1,1439),966)
            + 6 < OB16(param_1,1465))) {
    if ((OB16(param_1,1465) <
         PL16(OB16(param_1,1439),966) +
         -0x1e) ||
       (PL16(OB16(param_1,1439),966) +
        0x1e < OB16(param_1,1465))) {
      if (OB16(param_1,1465) + 0x1d <
          PL16(OB16(param_1,1439),966))
      {
        if (((OB8(param_1,1) != 0x0f) &&
            (OB8(param_1,1) != 0x10)) &&
           (OB8(param_1,1) != 0x03)) {
          OB8(param_1,1) = 3;
          OB8(param_1,6) = 0;
        }
        if (OB8(param_1,1) == 0x03) {
          piVar1 = (int16_t *)&OB8(param_1,1465);
          *piVar1 = *piVar1 + 4;
        }
      }
      else if (*(int16_t *)((int)(undefined2 *)&DS16(0x383A) +
                       OB16(param_1,1439) * 0x52f) <
               OB16(param_1,1465) + -0x1d) {
        if (((OB8(param_1,1) != 0x0f) &&
            (OB8(param_1,1) != 0x10)) &&
           (OB8(param_1,1) != 0x03)) {
          OB8(param_1,1) = 3;
          OB8(param_1,6) = 0;
        }
        if (OB8(param_1,1) == 0x03) {
          piVar1 = (int16_t *)&OB8(param_1,1465);
          *piVar1 = *piVar1 + -4;
        }
      }
    }
    else if (OB8(param_1,1) == 0) {
      piVar1 = &OB16(param_1,1459);
      *piVar1 = *piVar1 + 1;
      if (OB16(param_1,1459) == OB16(param_1,1461)) {
        OB16(param_1,1459) = 0;
      }
      if (param_1 < OB16(param_1,1459)) {
        OB8(param_1,1) = 0;
        OB8(param_1,3) = 0;
      }
      else {
        OB8(param_1,1) = 0x10;
        OB8(param_1,15) = 0;
        if ((OB16(param_1,1465) <
             *(int16_t *)((int)(undefined2 *)&DS16(0x383A) + OB16(param_1,1439) * 0x52f
                     ) + 0x14) ||
           (PL16(OB16(param_1,1439),966)
            + 0x1e <= OB16(param_1,1465))) {
          if ((OB16(param_1,1465) <
               *(int16_t *)((int)(undefined2 *)&DS16(0x383A) +
                       OB16(param_1,1439) * 0x52f) + 10) ||
             (*(int16_t *)((int)(undefined2 *)&DS16(0x383A) +
                      OB16(param_1,1439) * 0x52f) + 0x14 <=
              OB16(param_1,1465))) {
            if ((OB16(param_1,1465) <
                 *(int16_t *)((int)(undefined2 *)&DS16(0x383A) +
                         OB16(param_1,1439) * 0x52f) + 1) ||
               (*(int16_t *)((int)(undefined2 *)&DS16(0x383A) +
                        OB16(param_1,1439) * 0x52f) + 10 <=
                OB16(param_1,1465))) {
              if ((OB16(param_1,1465) <
                   *(int16_t *)((int)(undefined2 *)&DS16(0x383A) +
                           OB16(param_1,1439) * 0x52f) + -10) ||
                 (*(int16_t *)((int)(undefined2 *)&DS16(0x383A) +
                          OB16(param_1,1439) * 0x52f) <=
                  OB16(param_1,1465))) {
                if ((OB16(param_1,1465) <
                     *(int16_t *)((int)(undefined2 *)&DS16(0x383A) +
                             OB16(param_1,1439) * 0x52f) + -0x14) ||
                   (*(int16_t *)((int)(undefined2 *)&DS16(0x383A) +
                            OB16(param_1,1439) * 0x52f) + -10 <=
                    OB16(param_1,1465))) {
                  if ((*(int16_t *)((int)(undefined2 *)&DS16(0x383A) +
                               OB16(param_1,1439) * 0x52f) + -0x1e <=
                       OB16(param_1,1465)) &&
                     (OB16(param_1,1465) <
                      *(int16_t *)((int)(undefined2 *)&DS16(0x383A) +
                              OB16(param_1,1439) * 0x52f) + -0x14)) {
                    DS16(0x3468) = 3;
                  }
                }
                else {
                  DS16(0x3468) = 2;
                }
              }
              else {
                DS16(0x3468) = 1;
              }
            }
            else {
              DS16(0x3468) = 0xffff;
            }
          }
          else {
            DS16(0x3468) = 0xfffe;
          }
        }
        else {
          DS16(0x3468) = 0xfffd;
        }
      }
    }
    else if ((OB8(param_1,1) != 0x0f) &&
            (OB8(param_1,1) != 0x10)) {
      OB8(param_1,1) = 0;
      OB8(param_1,3) = 0;
    }
  }
  else if (((OB8(param_1,1) == 0) ||
           (OB8(param_1,1) == 0x03)) &&
          ((OB16(param_1,1441) == 1 || (OB16(param_1,1443) == 1))))
  {
    piVar1 = &OB16(param_1,1459);
    *piVar1 = *piVar1 + 1;
    if (OB16(param_1,1461) <= OB16(param_1,1459)) {
      OB16(param_1,1459) = 0;
    }
    if (OB16(param_1,1459) == 1) {
      OB8(param_1,1) = 0xf;
      OB8(param_1,12) = 0;
    }
    else if (OB16(param_1,1459) == 9) {
      OB8(param_1,1) = 0xf;
      OB8(param_1,12) = 0;
    }
    else if (((PL8(OB16(param_1,1439),2) == 0x0f)
             || (PL8(OB16(param_1,1439),2) ==
                 0x05)) ||
            (PL8(OB16(param_1,1439),2) == '\a')) {
      OB8(param_1,1) = 4;
      OB8(param_1,9) = 0;
    }
    else {
      OB8(param_1,1) = 0xf;
      OB8(param_1,12) = 0;
    }
  }
  else if (((OB8(param_1,1) == 0) ||
           (OB8(param_1,1) == 0x03)) &&
          ((OB16(param_1,1433) == 1 || (OB16(param_1,1435) == 1))))
  {
    OB8(param_1,1) = 0x10;
    OB8(param_1,15) = 0;
  }
  else if (((OB8(param_1,1) != 0x0f) &&
           (OB8(param_1,1) != 0x10)) &&
          (OB8(param_1,1) != 0x04)) {
    if ((param_1 < OB16(param_1,1459)) || (DS16(0x341F) == 1)) {
      if (OB8(param_1,1) == 0x03) {
        if (OB8(param_1,1) != 0x03) {
          piVar1 = &OB16(param_1,1459);
          *piVar1 = *piVar1 + 1;
          OB8(param_1,1) = 0;
          OB8(param_1,3) = 0;
        }
      }
      else {
        OB8(param_1,1) = 3;
        OB8(param_1,6) = 0;
      }
    }
    else {
      OB8(param_1,1) = 0x10;
      OB8(param_1,15) = 0;
    }
  }
  return;
}

// ---- 1750:1303
void  FUN_1750_1303(int param_1)

{
  int16_t *piVar1;
  uint uVar2;
  uint uVar3;
  
  if ((OB16(param_1,1465) <
       PL16(OB16(param_1,1439),966) + -6
      ) || (PL16(OB16(param_1,1439),966)
            + 6 < OB16(param_1,1465))) {
    if ((OB16(param_1,1465) <
         PL16(OB16(param_1,1439),966) +
         -0x1e) ||
       (PL16(OB16(param_1,1439),966) +
        0x1e < OB16(param_1,1465))) {
      if (OB16(param_1,1465) + 0x1d <
          PL16(OB16(param_1,1439),966))
      {
        if (((OB8(param_1,1) != 0x0f) &&
            (OB8(param_1,1) != 0x10)) &&
           (OB8(param_1,1) != 0x03)) {
          OB8(param_1,1) = 3;
          OB8(param_1,6) = 0;
        }
        if (OB8(param_1,1) == 0x03) {
          piVar1 = (int16_t *)&OB8(param_1,1465);
          *piVar1 = *piVar1 + 4;
        }
      }
      else if (*(int16_t *)((int)(undefined2 *)&DS16(0x383A) +
                       OB16(param_1,1439) * 0x52f) <
               OB16(param_1,1465) + -0x1d) {
        if (((OB8(param_1,1) != 0x0f) &&
            (OB8(param_1,1) != 0x10)) &&
           (OB8(param_1,1) != 0x03)) {
          OB8(param_1,1) = 3;
          OB8(param_1,6) = 0;
        }
        if (OB8(param_1,1) == 0x03) {
          piVar1 = (int16_t *)&OB8(param_1,1465);
          *piVar1 = *piVar1 + -4;
        }
      }
    }
    else if ((OB8(param_1,1) == 0) ||
            (OB8(param_1,1) == 0x03)) {
      piVar1 = &OB16(param_1,1459);
      *piVar1 = *piVar1 + 1;
      if (OB16(param_1,1459) == OB16(param_1,1461)) {
        OB16(param_1,1459) = 0;
      }
      uVar2 = *(int16_t *)((int)(undefined2 *)&DS16(0x383A) +
                      OB16(param_1,1439) * 0x52f) -
              OB16(param_1,1465);
      uVar3 = (int)uVar2 >> 0xf;
      if ((int)((uVar2 ^ uVar3) - uVar3) < 0xb) {
        OB8(param_1,1) = 0x10;
        OB8(param_1,15) = 0;
        if (OB16(param_1,1465) <
            PL16(OB16(param_1,1439),966)
           ) {
          DS16(0x3468) = 2;
        }
        else {
          DS16(0x3468) = 0xfffe;
        }
      }
      else {
        if (OB8(param_1,1) == 0) {
          OB8(param_1,1) = 3;
          OB8(param_1,6) = 0;
        }
        uVar2 = *(int16_t *)((int)(undefined2 *)&DS16(0x3838) +
                        OB16(param_1,1439) * 0x52f) -
                OB16(param_1,1463);
        uVar3 = (int)uVar2 >> 0xf;
        if (((int)((uVar2 ^ uVar3) - uVar3) < 0x65) &&
           (OB8(param_1,1) == 0x03)) {
          if (*(int16_t *)((int)(undefined2 *)&DS16(0x383A) +
                      OB16(param_1,1439) * 0x52f) <
              OB16(param_1,1465)) {
            piVar1 = (int16_t *)&OB8(param_1,1465);
            *piVar1 = *piVar1 + -2;
          }
          else {
            piVar1 = (int16_t *)&OB8(param_1,1465);
            *piVar1 = *piVar1 + 2;
          }
        }
      }
    }
    else if (((OB8(param_1,1) != 0x0f) &&
             (OB8(param_1,1) != 0x10)) &&
            (OB8(param_1,1) == 0)) {
      OB8(param_1,1) = 3;
      OB8(param_1,6) = 0;
    }
  }
  else if ((OB16(param_1,1441) == 1) || (OB16(param_1,1443) == 1)) {
    piVar1 = &OB16(param_1,1459);
    *piVar1 = *piVar1 + 1;
    if (OB16(param_1,1461) <= OB16(param_1,1459)) {
      OB16(param_1,1459) = 0;
    }
    OB8(param_1,1) = 0xf;
    OB8(param_1,12) = 0;
  }
  else if (((OB8(param_1,1) != 0x0f) &&
           (OB8(param_1,1) != 0x10)) &&
          (OB8(param_1,1) != 0x04)) {
    if (OB8(param_1,1) == 0x03) {
      uVar2 = *(int16_t *)((int)(undefined2 *)&DS16(0x3838) +
                      OB16(param_1,1439) * 0x52f) -
              OB16(param_1,1463);
      uVar3 = (int)uVar2 >> 0xf;
      if (99 < (int)((uVar2 ^ uVar3) - uVar3)) {
        if (OB16(param_1,1465) <
            PL16(OB16(param_1,1439),966)
           ) {
          piVar1 = (int16_t *)&OB8(param_1,1465);
          *piVar1 = *piVar1 + -2;
        }
        else {
          piVar1 = (int16_t *)&OB8(param_1,1465);
          *piVar1 = *piVar1 + 2;
        }
      }
    }
    else {
      OB8(param_1,1) = 3;
      OB8(param_1,6) = 0;
    }
  }
  return;
}

// ---- 1750:1a7f
void  FUN_1750_1a7f(int param_1)

{
  int16_t *piVar1;
  uint uVar2;
  uint uVar3;
  
  uVar2 = PL16(OB16(param_1,1439),966) -
          OB16(param_1,1465);
  uVar3 = (int)uVar2 >> 0xf;
  if (((int)((uVar2 ^ uVar3) - uVar3) < 0xb) &&
     (uVar2 = *(int16_t *)((int)(undefined2 *)&DS16(0x3838) +
                      OB16(param_1,1439) * 0x52f) -
              OB16(param_1,1463),
     uVar3 = (int)uVar2 >> 0xf, (int)((uVar2 ^ uVar3) - uVar3) < 0x65)) {
    if (OB8(param_1,1) == 0) {
      OB8(param_1,1) = 4;
      OB8(param_1,9) = 0;
    }
    if ((OB16(param_1,1441) == 1) || (OB16(param_1,1443) == 1)) {
      OB8(param_1,1) = 0xf;
      OB8(param_1,12) = 0;
    }
  }
  else {
    uVar2 = PL16(OB16(param_1,1439),966)
            - OB16(param_1,1465);
    uVar3 = (int)uVar2 >> 0xf;
    if (((int)((uVar2 ^ uVar3) - uVar3) < 0x14) ||
       (uVar2 = *(int16_t *)((int)(undefined2 *)&DS16(0x3838) +
                        OB16(param_1,1439) * 0x52f) -
                OB16(param_1,1463),
       uVar3 = (int)uVar2 >> 0xf, (int)((uVar2 ^ uVar3) - uVar3) < 0x96)) {
      if (OB8(param_1,1) == 0) {
        piVar1 = &OB16(param_1,1459);
        *piVar1 = *piVar1 + 1;
        if (0xe < OB16(param_1,1459)) {
          OB16(param_1,1459) = 0;
          OB8(param_1,1) = 0x10;
          OB8(param_1,15) = 0;
          if (OB16(param_1,1465) <
              *(int16_t *)((int)(undefined2 *)&DS16(0x383A) +
                      OB16(param_1,1439) * 0x52f)) {
            DS16(0x3468) = 2;
          }
          else {
            DS16(0x3468) = 0xfffe;
          }
        }
      }
      else if (OB8(param_1,1) == 0x03) {
        OB8(param_1,1) = 0;
        OB8(param_1,6) = 0;
        OB16(param_1,1459) = 0;
      }
    }
    else if (OB8(param_1,1) == 0) {
      OB8(param_1,1) = 3;
      OB8(param_1,6) = 0;
    }
  }
  return;
}

// ---- 1750:1da9
void  FUN_1750_1da9(int param_1)

{
  int16_t *piVar1;
  uint uVar2;
  uint uVar3;
  
  uVar2 = PL16(OB16(param_1,1439),964) -
          OB16(param_1,1463);
  uVar3 = (int)uVar2 >> 0xf;
  if ((int)((uVar2 ^ uVar3) - uVar3) < 0x47) {
    if (OB8(param_1,1) == 0x03) {
      if (OB16(param_1,1465) <
          PL16(OB16(param_1,1439),966))
      {
        piVar1 = (int16_t *)&OB8(param_1,1465);
        *piVar1 = *piVar1 + 3;
      }
      else {
        piVar1 = (int16_t *)&OB8(param_1,1465);
        *piVar1 = *piVar1 + -3;
      }
    }
    if ((OB16(param_1,1441) == 1) || (OB16(param_1,1443) == 1)) {
      OB8(param_1,1) = 0xf;
      OB8(param_1,12) = 0;
    }
    else if ((OB16(param_1,1433) == 1) || (OB16(param_1,1435) == 1))
    {
      OB8(param_1,1) = 0x10;
      OB8(param_1,15) = 0;
    }
    else if (OB8(param_1,1) == 0) {
      OB8(param_1,1) = 3;
      OB8(param_1,6) = 0;
    }
  }
  else if (OB16(param_1,1465) <
           PL16(OB16(param_1,1439),966)
           + -0xf) {
    if (OB8(param_1,1) == 0) {
      OB8(param_1,1) = 3;
      OB8(param_1,6) = 0;
      piVar1 = (int16_t *)&OB8(param_1,1465);
      *piVar1 = *piVar1 + 3;
    }
    else if (OB8(param_1,1) == 0x03) {
      piVar1 = (int16_t *)&OB8(param_1,1465);
      *piVar1 = *piVar1 + 3;
    }
  }
  else if ((PL16(OB16(param_1,1439),966)
            + -10 < OB16(param_1,1465)) &&
          (OB16(param_1,1465) <
           PL16(OB16(param_1,1439),966)
           + -1)) {
    if (OB8(param_1,1) == 0) {
      OB8(param_1,1) = 3;
      OB8(param_1,6) = 0;
      piVar1 = (int16_t *)&OB8(param_1,1465);
      *piVar1 = *piVar1 + -3;
    }
    else if (OB8(param_1,1) == 0x03) {
      piVar1 = (int16_t *)&OB8(param_1,1465);
      *piVar1 = *piVar1 + -3;
    }
  }
  else if (PL16(OB16(param_1,1439),966)
           + 0xf < OB16(param_1,1465)) {
    if (OB8(param_1,1) == 0) {
      OB8(param_1,1) = 3;
      OB8(param_1,6) = 0;
      piVar1 = (int16_t *)&OB8(param_1,1465);
      *piVar1 = *piVar1 + -3;
    }
    else if (OB8(param_1,1) == 0x03) {
      piVar1 = (int16_t *)&OB8(param_1,1465);
      *piVar1 = *piVar1 + -3;
    }
  }
  else if ((OB16(param_1,1465) <
            PL16(OB16(param_1,1439),966)
            + 10) &&
          (PL16(OB16(param_1,1439),966)
           + 1 < OB16(param_1,1465))) {
    if (OB8(param_1,1) == 0) {
      OB8(param_1,1) = 3;
      OB8(param_1,6) = 0;
      piVar1 = (int16_t *)&OB8(param_1,1465);
      *piVar1 = *piVar1 + 3;
    }
    else if (OB8(param_1,1) == 0x03) {
      piVar1 = (int16_t *)&OB8(param_1,1465);
      *piVar1 = *piVar1 + 3;
    }
  }
  else if (OB8(param_1,1) == 0) {
    OB8(param_1,1) = 3;
    OB8(param_1,6) = 0;
  }
  return;
}

// ---- 1750:234b
void  FUN_1750_234b(int param_1)

{
  int16_t *piVar1;
  
  if ((OB16(param_1,1465) <
       PL16(OB16(param_1,1439),966) + -6
      ) || (PL16(OB16(param_1,1439),966)
            + 6 < OB16(param_1,1465))) {
    if (OB16(param_1,1465) <
        PL16(OB16(param_1,1439),966) +
        -6) {
      if (OB8(param_1,1) == 0x0f) {
        OB8(param_1,1) = 0;
        OB8(param_1,3) = 0;
      }
      else if (OB8(param_1,1) != 0x03) {
        piVar1 = &OB16(param_1,1459);
        *piVar1 = *piVar1 + 1;
        OB8(param_1,1) = 3;
        OB8(param_1,6) = 0;
        if (OB16(param_1,1459) % 2 == 1) {
          piVar1 = (int16_t *)&OB8(param_1,1465);
          *piVar1 = *piVar1 + 3;
        }
      }
      if (OB8(param_1,1) == 0x03) {
        piVar1 = (int16_t *)&OB8(param_1,1465);
        *piVar1 = *piVar1 + 3;
      }
    }
    else if (*(int16_t *)((int)(undefined2 *)&DS16(0x383A) + OB16(param_1,1439) * 0x52f
                     ) + 6 < OB16(param_1,1465)) {
      if (OB8(param_1,1) == 0x0f) {
        OB8(param_1,1) = 0;
        OB8(param_1,3) = 0;
      }
      else if (OB8(param_1,1) != 0x03) {
        piVar1 = &OB16(param_1,1459);
        *piVar1 = *piVar1 + 1;
        OB8(param_1,1) = 3;
        OB8(param_1,6) = 0;
        if (OB16(param_1,1459) % 2 == 1) {
          piVar1 = (int16_t *)&OB8(param_1,1465);
          *piVar1 = *piVar1 + -3;
        }
      }
      if (OB8(param_1,1) == 0x03) {
        piVar1 = (int16_t *)&OB8(param_1,1465);
        *piVar1 = *piVar1 + -3;
      }
    }
  }
  else {
    if ((OB8(param_1,1) == 0) ||
       (OB8(param_1,1) == 0x03)) {
      if ((OB16(param_1,1433) == 1) || (OB16(param_1,1435) == 1)) {
        if (((PL8(OB16(param_1,1439),2) == 0x0f)
            || (((PL8(OB16(param_1,1439),2) ==
                  0x05 ||
                 (PL8(OB16(param_1,1439),2) ==
                  0x01)) ||
                (PL8(OB16(param_1,1439),2) == '\a')
                ))) &&
           (PL8(OB16(param_1,1439),3) !=
            OB8(param_1,2))) {
          OB8(param_1,1) = 4;
          OB8(param_1,9) = 0;
        }
        else {
          OB8(param_1,1) = 0x10;
          OB8(param_1,15) = 0;
        }
      }
      if (((OB8(param_1,1) == 0) ||
          (OB8(param_1,1) == 0x03)) &&
         ((OB16(param_1,1441) == 1 || (OB16(param_1,1443) == 1)))) {
        if ((((PL8(OB16(param_1,1439),2) == 0x0f)
             || (PL8(OB16(param_1,1439),2) ==
                 0x05)) ||
            ((PL8(OB16(param_1,1439),2) == 0x01
             || (PL8(OB16(param_1,1439),2) == '\a')
             ))) && (PL8(OB16(param_1,1439),3) !=
                     OB8(param_1,2))) {
          OB8(param_1,1) = 4;
          OB8(param_1,9) = 0;
        }
        else {
          OB8(param_1,1) = 0xf;
          OB8(param_1,12) = 0;
        }
      }
    }
    if (((OB8(param_1,1) != 0x0f) &&
        (OB8(param_1,1) != 0x10)) &&
       (OB8(param_1,1) != 0x04)) {
      if (OB8(param_1,1) != 0x03) {
        OB8(param_1,1) = 3;
        OB8(param_1,6) = 0;
      }
      piVar1 = &OB16(param_1,1459);
      *piVar1 = *piVar1 + 1;
    }
  }
  return;
}

// ---- 1750:2a08
void FUN_1750_2a08(undefined2 param_1,int param_2)

{
  int16_t *piVar1;
  
  if (OB16(param_2,1465) <
      PL16(OB16(param_2,1439),966) + -6)
  {
    FUN_1750_2eac();
    return;
  }
  if (OB16(param_2,1465) <=
      PL16(OB16(param_2,1439),966) + 6)
  {
    if ((OB8(param_2,1) == 0) ||
       (OB8(param_2,1) == 0x03)) {
      piVar1 = &OB16(param_2,1459);
      *piVar1 = *piVar1 + 1;
      if (OB16(param_2,1461) <= OB16(param_2,1459)) {
        OB16(param_2,1459) = 0;
      }
      if ((OB16(param_2,1441) == 1) || (OB16(param_2,1443) == 1)) {
        if (OB16(param_2,1459) == param_2) {
          OB8(param_2,1) = 0xf;
          OB8(param_2,12) = 0;
        }
        else if (((PL8(OB16(param_2,1439),2) ==
                   0x0f) ||
                 (PL8(OB16(param_2,1439),2) ==
                  0x05)) ||
                (PL8(OB16(param_2,1439),2) == '\a')
                ) {
          OB8(param_2,1) = 4;
          OB8(param_2,9) = 0;
        }
        else if (((OB16(param_2,1459) == param_2) &&
                 (DS16(0x26EE) + -0x96 <=
                  OB16(param_2,1463))) &&
                (OB16(param_2,1463) <
                 DS16(0x26EE) + 0x140)) {
          OB8(param_2,1) = 0x10;
          OB8(param_2,15) = 0;
        }
      }
      else {
        piVar1 = &OB16(param_2,1459);
        *piVar1 = *piVar1 + 1;
        if (OB16(param_2,1461) <= OB16(param_2,1459)) {
          OB16(param_2,1459) = 0;
        }
        if ((OB16(param_2,1463) < DS16(0x26EE) + -0x96)
           || (DS16(0x26EE) + 0x140 < OB16(param_2,1463)
              )) {
          OB8(param_2,1) = 3;
        }
        else if ((OB16(param_2,1459) < 1) ||
                (3 < OB16(param_2,1459))) {
          OB8(param_2,1) = 0;
          OB8(param_2,3) = 0;
        }
        else if ((DS16(0x26EE) + -0x96 <=
                  OB16(param_2,1463)) &&
                (OB16(param_2,1463) <=
                 DS16(0x26EE) + 0x140)) {
          OB8(param_2,1) = 0x10;
          OB8(param_2,15) = 0;
        }
      }
    }
    else if ((OB8(param_2,1) != 0x0f) &&
            (((OB8(param_2,1) != 0x04 &&
              (OB8(param_2,1) != 0x10)) &&
             (OB8(param_2,1) != 0x03)))) {
      OB8(param_2,1) = 3;
      OB8(param_2,6) = 0;
    }
    return;
  }
  FUN_1750_2eac();
  return;
}

// ---- 1750:2eac
void  FUN_1750_2eac(void)

{
  int16_t *piVar1;
  int unaff_SI;
  
  if (PL16(OB16(unaff_SI,1439),966) + -6
      < OB16(unaff_SI,1465)) {
    if (PL16(OB16(unaff_SI,1439),966) +
        6 <= OB16(unaff_SI,1465)) {
      if (OB8(unaff_SI,1) == 0x0f) {
        OB8(unaff_SI,1) = 0;
        OB8(unaff_SI,3) = 0;
      }
      else if (OB8(unaff_SI,1) != 0x03) {
        OB8(unaff_SI,1) = 3;
        OB8(unaff_SI,6) = 0;
      }
      if (OB8(unaff_SI,1) == 0x03) {
        piVar1 = (int16_t *)&OB8(unaff_SI,1465);
        *piVar1 = *piVar1 + -3;
      }
    }
  }
  else {
    if (OB8(unaff_SI,1) == 0x0f) {
      OB8(unaff_SI,1) = 0;
      OB8(unaff_SI,3) = 0;
    }
    else if (OB8(unaff_SI,1) != 0x03) {
      OB8(unaff_SI,1) = 3;
      OB8(unaff_SI,6) = 0;
    }
    if (OB8(unaff_SI,1) == 0x03) {
      piVar1 = (int16_t *)&OB8(unaff_SI,1465);
      *piVar1 = *piVar1 + 3;
    }
  }
  return;
}

// ---- 1750:308c
void  FUN_1750_308c(int param_1)

{
  int16_t *piVar1;
  
  if ((OB16(param_1,1465) <
       PL16(OB16(param_1,1439),966) + -6
      ) || (PL16(OB16(param_1,1439),966)
            + 6 < OB16(param_1,1465))) {
    if (PL16(OB16(param_1,1439),966) +
        -6 < OB16(param_1,1465)) {
      if (PL16(OB16(param_1,1439),966) +
          6 <= OB16(param_1,1465)) {
        if (OB8(param_1,1) == 0x0f) {
          OB8(param_1,1) = 0;
          OB8(param_1,3) = 0;
        }
        else if (OB8(param_1,1) != 0x03) {
          OB8(param_1,1) = 3;
          OB8(param_1,6) = 0;
        }
        if (OB8(param_1,1) == 0x03) {
          piVar1 = (int16_t *)&OB8(param_1,1465);
          *piVar1 = *piVar1 + -3;
        }
      }
    }
    else {
      if (OB8(param_1,1) == 0x0f) {
        OB8(param_1,1) = 0;
        OB8(param_1,3) = 0;
      }
      else if (OB8(param_1,1) != 0x03) {
        OB8(param_1,1) = 3;
        OB8(param_1,6) = 0;
      }
      if (OB8(param_1,1) == 0x03) {
        piVar1 = (int16_t *)&OB8(param_1,1465);
        *piVar1 = *piVar1 + 3;
      }
    }
  }
  else if (((OB8(param_1,1) == 0) ||
           (OB8(param_1,1) == 0x03)) &&
          ((OB16(param_1,1441) == 1 || (OB16(param_1,1443) == 1))))
  {
    piVar1 = &OB16(param_1,1459);
    *piVar1 = *piVar1 + 1;
    if (OB16(param_1,1461) <= OB16(param_1,1459)) {
      OB16(param_1,1459) = 0;
    }
    if (OB16(param_1,1459) % 2 == 0) {
      OB8(param_1,1) = 0xf;
      OB8(param_1,12) = 0;
    }
    else {
      OB8(param_1,1) = 0;
      OB8(param_1,3) = 0;
    }
  }
  else if ((((OB8(param_1,1) != 0x0f) &&
            (OB8(param_1,1) != 0x04)) &&
           (OB8(param_1,1) != 0x10)) &&
          (OB8(param_1,1) != 0x03)) {
    OB8(param_1,1) = 3;
    OB8(param_1,6) = 0;
  }
  return;
}

// ---- 1750:34a7
void  FUN_1750_34a7(int param_1)

{
  int16_t *piVar1;
  
  if ((OB16(param_1,1465) <
       PL16(OB16(param_1,1439),966) + -6
      ) || (PL16(OB16(param_1,1439),966)
            + 6 < OB16(param_1,1465))) {
    if (PL16(OB16(param_1,1439),966) +
        -6 < OB16(param_1,1465)) {
      if (PL16(OB16(param_1,1439),966) +
          6 <= OB16(param_1,1465)) {
        if (OB8(param_1,1) == 0x0f) {
          OB8(param_1,1) = 0;
          OB8(param_1,3) = 0;
        }
        else if (OB8(param_1,1) != 0x03) {
          OB8(param_1,1) = 3;
          OB8(param_1,6) = 0;
        }
        if (OB8(param_1,1) == 0x03) {
          piVar1 = (int16_t *)&OB8(param_1,1465);
          *piVar1 = *piVar1 + -3;
        }
      }
    }
    else {
      if (OB8(param_1,1) == 0x0f) {
        OB8(param_1,1) = 0;
        OB8(param_1,3) = 0;
      }
      else if (OB8(param_1,1) != 0x03) {
        OB8(param_1,1) = 3;
        OB8(param_1,6) = 0;
      }
      if (OB8(param_1,1) == 0x03) {
        piVar1 = (int16_t *)&OB8(param_1,1465);
        *piVar1 = *piVar1 + 3;
      }
    }
  }
  else if (((OB8(param_1,1) == 0) ||
           (OB8(param_1,1) == 0x03)) &&
          ((OB16(param_1,1441) == 1 || (OB16(param_1,1443) == 1))))
  {
    piVar1 = &OB16(param_1,1459);
    *piVar1 = *piVar1 + 1;
    if (OB16(param_1,1461) <= OB16(param_1,1459)) {
      OB16(param_1,1459) = 0;
    }
    if (OB16(param_1,1459) % 2 == 0) {
      OB8(param_1,1) = 0xf;
      OB8(param_1,12) = 0;
    }
    else {
      OB8(param_1,1) = 0;
      OB8(param_1,3) = 0;
    }
  }
  else if (((OB8(param_1,1) != 0x0f) &&
           (OB8(param_1,1) != 0x04)) &&
          (OB8(param_1,1) != 0x03)) {
    OB8(param_1,1) = 3;
    OB8(param_1,6) = 0;
  }
  return;
}

// ---- 1750:38ab
void  FUN_1750_38ab(int param_1)

{
  int16_t *piVar1;
  
  if ((OB16(param_1,1465) <
       PL16(OB16(param_1,1439),966) + -6
      ) || (PL16(OB16(param_1,1439),966)
            + 6 < OB16(param_1,1465))) {
    if (PL16(OB16(param_1,1439),966) +
        -6 < OB16(param_1,1465)) {
      if (PL16(OB16(param_1,1439),966) +
          6 <= OB16(param_1,1465)) {
        if (OB8(param_1,1) == 0x0f) {
          OB8(param_1,1) = 0;
          OB8(param_1,3) = 0;
        }
        else if (OB8(param_1,1) != 0x03) {
          OB8(param_1,1) = 3;
          OB8(param_1,6) = 0;
        }
        if (OB8(param_1,1) == 0x03) {
          piVar1 = (int16_t *)&OB8(param_1,1465);
          *piVar1 = *piVar1 + -3;
        }
      }
    }
    else {
      if (OB8(param_1,1) == 0x0f) {
        OB8(param_1,1) = 0;
        OB8(param_1,3) = 0;
      }
      else if (OB8(param_1,1) != 0x03) {
        OB8(param_1,1) = 3;
        OB8(param_1,6) = 0;
      }
      if (OB8(param_1,1) == 0x03) {
        piVar1 = (int16_t *)&OB8(param_1,1465);
        *piVar1 = *piVar1 + 3;
      }
    }
  }
  else if (((OB8(param_1,1) == 0) ||
           (OB8(param_1,1) == 0x03)) &&
          ((OB16(param_1,1441) == 1 || (OB16(param_1,1443) == 1))))
  {
    piVar1 = &OB16(param_1,1459);
    *piVar1 = *piVar1 + 1;
    if (OB16(param_1,1461) <= OB16(param_1,1459)) {
      OB16(param_1,1459) = 0;
    }
    if (OB16(param_1,1459) % 2 == 0) {
      OB8(param_1,1) = 0xf;
      OB8(param_1,12) = 0;
    }
    else {
      OB8(param_1,1) = 0;
      OB8(param_1,3) = 0;
    }
  }
  else if ((OB8(param_1,1) == 0) ||
          (OB8(param_1,1) == 0x03)) {
    OB8(param_1,1) = 0x10;
    OB8(param_1,15) = 0;
  }
  else if ((((OB8(param_1,1) != 0x0f) &&
            (OB8(param_1,1) != 0x04)) &&
           (OB8(param_1,1) != 0x10)) &&
          (OB8(param_1,1) != 0x03)) {
    OB8(param_1,1) = 3;
    OB8(param_1,6) = 0;
  }
  return;
}

// ---- 1750:3d1d
int  FUN_1750_3d1d(int param_1)

{
  int16_t *piVar1;
  int iVar2;
  int iVar3;
  
  if ((PL16(OB16(param_1,1439),966) + -6
       < OB16(param_1,1465)) &&
     (OB16(param_1,1465) <
      PL16(OB16(param_1,1439),966) + 6))
  {
    if (((OB8(param_1,1) == 0) ||
        (OB8(param_1,1) == 0x03)) &&
       ((OB16(param_1,1433) == 1 || (OB16(param_1,1435) == 1)))) {
      piVar1 = &OB16(param_1,1459);
      *piVar1 = *piVar1 + 1;
      if (OB16(param_1,1461) <= OB16(param_1,1459)) {
        OB16(param_1,1459) = 0;
      }
      if (OB16(param_1,1459) % 2 == 0) {
        OB8(param_1,1) = 0;
        OB8(param_1,3) = 0;
      }
      else {
        OB8(param_1,1) = 0x10;
        OB8(param_1,15) = 0;
      }
      iVar3 = param_1 * 0x5e3;
    }
    else if ((OB8(param_1,1) == 0) ||
            (OB8(param_1,1) == 0x03)) {
      iVar2 = OB16(param_1,1459);
      iVar3 = iVar2 / 2;
      if (iVar2 % 2 != 0) {
        OB8(param_1,1) = 0xf;
        iVar3 = param_1 * 0x5e3;
        *(undefined1 *)(iVar3 + 0x3f92) = 0;
      }
    }
    else {
      iVar3 = param_1 * 0x5e3;
      if ((((((undefined1 *)&DS16(0x3F87))[iVar3] != 0x0f) &&
           (iVar3 = param_1 * 0x5e3, ((undefined1 *)&DS16(0x3F87))[iVar3] != 0x04)) &&
          (iVar3 = param_1 * 0x5e3, ((undefined1 *)&DS16(0x3F87))[iVar3] != 0x10)) &&
         (iVar3 = param_1 * 0x5e3, ((undefined1 *)&DS16(0x3F87))[iVar3] != 0x03)) {
        OB8(param_1,1) = 3;
        iVar3 = param_1 * 0x5e3;
        *(undefined1 *)(iVar3 + 0x3f8c) = 0;
      }
    }
  }
  else if (OB16(param_1,1465) <
           PL16(OB16(param_1,1439),966)
           + -5) {
    if (OB8(param_1,1) == 0x0f) {
      OB8(param_1,1) = 0;
      OB8(param_1,3) = 0;
    }
    else if (OB8(param_1,1) != 0x03) {
      OB8(param_1,1) = 3;
      OB8(param_1,6) = 0;
    }
    if (OB8(param_1,1) == 0x03) {
      piVar1 = (int16_t *)&OB8(param_1,1465);
      *piVar1 = *piVar1 + 2;
    }
    iVar3 = param_1 * 0x5e3;
  }
  else {
    iVar3 = PL16(OB16(param_1,1439),966)
            + 5;
    if (iVar3 < OB16(param_1,1465)) {
      if (OB8(param_1,1) == 0x0f) {
        OB8(param_1,1) = 0;
        OB8(param_1,3) = 0;
      }
      else if (OB8(param_1,1) != 0x03) {
        OB8(param_1,1) = 3;
        OB8(param_1,6) = 0;
      }
      iVar3 = param_1 * 0x5e3;
      if (((undefined1 *)&DS16(0x3F87))[iVar3] == 0x03) {
        iVar3 = param_1 * 0x5e3;
        piVar1 = (int16_t *)((int)(undefined2 *)&DS16(0x453F) + iVar3);
        *piVar1 = *piVar1 + -2;
      }
    }
  }
  return iVar3;
}

// ---- 1750:41ad
void  FUN_1750_41ad(int param_1)

{
  int16_t *piVar1;
  
  if ((PL16(OB16(param_1,1439),966) + -6
       < OB16(param_1,1465)) &&
     (OB16(param_1,1465) <
      PL16(OB16(param_1,1439),966) + 6))
  {
    if (((OB8(param_1,1) == 0) ||
        (OB8(param_1,1) == 0x03)) &&
       ((OB16(param_1,1433) == 1 || (OB16(param_1,1435) == 1)))) {
      piVar1 = &OB16(param_1,1459);
      *piVar1 = *piVar1 + 1;
      if (OB16(param_1,1461) <= OB16(param_1,1459)) {
        OB16(param_1,1459) = 0;
      }
      if (OB16(param_1,1459) % 2 == 0) {
        OB8(param_1,1) = 0;
        OB8(param_1,3) = 0;
      }
      else {
        OB8(param_1,1) = 0x10;
        OB8(param_1,15) = 0;
      }
    }
    else if ((((OB8(param_1,1) != 0x0f) &&
              (OB8(param_1,1) != 0x04)) &&
             (OB8(param_1,1) != 0x10)) &&
            (OB8(param_1,1) != 0x03)) {
      OB8(param_1,1) = 3;
      OB8(param_1,6) = 0;
    }
  }
  else if (OB16(param_1,1465) <
           PL16(OB16(param_1,1439),966)
           + -5) {
    if (OB8(param_1,1) == 0x10) {
      OB8(param_1,1) = 0;
      OB8(param_1,3) = 0;
    }
    else if (OB8(param_1,1) != 0x03) {
      OB8(param_1,1) = 3;
      OB8(param_1,6) = 0;
    }
    if (OB8(param_1,1) == 0x03) {
      piVar1 = (int16_t *)&OB8(param_1,1465);
      *piVar1 = *piVar1 + 2;
    }
  }
  else if (PL16(OB16(param_1,1439),966)
           + 5 < OB16(param_1,1465)) {
    if (OB8(param_1,1) == 0x10) {
      OB8(param_1,1) = 0;
      OB8(param_1,3) = 0;
    }
    else if (OB8(param_1,1) != 0x03) {
      OB8(param_1,1) = 3;
      OB8(param_1,6) = 0;
    }
    if (OB8(param_1,1) == 0x03) {
      piVar1 = (int16_t *)&OB8(param_1,1465);
      *piVar1 = *piVar1 + -2;
    }
  }
  return;
}

// ---- 1bac:0388
void  FUN_1bac_0388(int param_1)

{
  int16_t *piVar1;
  
  if ((OB16(param_1,1465) <
       PL16(OB16(param_1,1439),966) + -6
      ) || (PL16(OB16(param_1,1439),966)
            + 6 < OB16(param_1,1465))) {
    if (PL16(OB16(param_1,1439),966) +
        -6 < OB16(param_1,1465)) {
      if (PL16(OB16(param_1,1439),966) +
          6 <= OB16(param_1,1465)) {
        if (OB8(param_1,1) == 0x0f) {
          OB8(param_1,1) = 0;
          OB8(param_1,3) = 0;
        }
        else if (OB8(param_1,1) != 0x03) {
          piVar1 = &OB16(param_1,1459);
          *piVar1 = *piVar1 + 1;
          if (OB16(param_1,1461) <= OB16(param_1,1459)) {
            OB16(param_1,1459) = 0;
          }
          if ((OB16(param_1,1459) < 0) || (5 < OB16(param_1,1459)))
          {
            if (OB8(param_1,1) != 0x03) {
              OB8(param_1,1) = 3;
              OB8(param_1,6) = 0;
            }
          }
          else {
            OB8(param_1,1) = 0x11;
            OB8(param_1,18) = 1;
          }
        }
        if (OB8(param_1,1) == 0x03) {
          piVar1 = (int16_t *)&OB8(param_1,1465);
          *piVar1 = *piVar1 + -5;
        }
      }
    }
    else {
      if (OB8(param_1,1) == 0x0f) {
        OB8(param_1,1) = 0;
        OB8(param_1,3) = 0;
      }
      else if (OB8(param_1,1) != 0x03) {
        piVar1 = &OB16(param_1,1459);
        *piVar1 = *piVar1 + 1;
        if (OB16(param_1,1461) <= OB16(param_1,1459)) {
          OB16(param_1,1459) = 0;
        }
        if ((OB16(param_1,1459) < 0) || (5 < OB16(param_1,1459))) {
          if (OB8(param_1,1) != 0x03) {
            OB8(param_1,1) = 3;
            OB8(param_1,6) = 0;
          }
        }
        else {
          OB8(param_1,1) = 0x11;
          OB8(param_1,18) = 1;
        }
      }
      if (OB8(param_1,1) == 0x03) {
        piVar1 = (int16_t *)&OB8(param_1,1465);
        *piVar1 = *piVar1 + 5;
      }
    }
  }
  else if ((OB8(param_1,1) == 0) ||
          (OB8(param_1,1) == 0x03)) {
    piVar1 = &OB16(param_1,1459);
    *piVar1 = *piVar1 + 1;
    if (OB16(param_1,1461) <= OB16(param_1,1459)) {
      OB16(param_1,1459) = 0;
    }
    if ((OB16(param_1,1441) == 1) || (OB16(param_1,1443) == 1)) {
      OB8(param_1,1) = 4;
      OB8(param_1,9) = 0;
    }
    else {
      OB8(param_1,1) = 0x10;
      OB8(param_1,15) = 0;
    }
  }
  else if ((((OB8(param_1,1) != 0x0f) &&
            (OB8(param_1,1) != 0x04)) &&
           (OB8(param_1,1) != 0x10)) &&
          ((OB8(param_1,1) != 0x11 &&
           (OB8(param_1,1) != 0x03)))) {
    OB8(param_1,1) = 3;
    OB8(param_1,6) = 0;
  }
  return;
}

// ---- 1bac:092b
void  FUN_1bac_092b(int param_1)

{
  int16_t *piVar1;
  
  if ((OB16(param_1,1465) <
       PL16(OB16(param_1,1439),966) + -6
      ) || (PL16(OB16(param_1,1439),966)
            + 6 < OB16(param_1,1465))) {
    if (PL16(OB16(param_1,1439),966) +
        -6 < OB16(param_1,1465)) {
      if (PL16(OB16(param_1,1439),966) +
          6 <= OB16(param_1,1465)) {
        if (OB8(param_1,1) == 0x0f) {
          OB8(param_1,1) = 0;
          OB8(param_1,3) = 0;
        }
        else if (OB8(param_1,1) != 0x03) {
          piVar1 = &OB16(param_1,1459);
          *piVar1 = *piVar1 + 1;
          if (OB16(param_1,1461) <= OB16(param_1,1459)) {
            OB16(param_1,1459) = 0;
          }
          if ((OB16(param_1,1459) < 4) || (6 < OB16(param_1,1459)))
          {
            OB8(param_1,1) = 3;
            OB8(param_1,6) = 0;
          }
          else {
            OB8(param_1,1) = 0x15;
            OB8(param_1,45) = 1;
          }
        }
        if (OB8(param_1,1) == 0x03) {
          piVar1 = (int16_t *)&OB8(param_1,1465);
          *piVar1 = *piVar1 + -5;
        }
      }
    }
    else {
      if (OB8(param_1,1) == 0x0f) {
        OB8(param_1,1) = 0;
        OB8(param_1,3) = 0;
      }
      else if (OB8(param_1,1) != 0x03) {
        piVar1 = &OB16(param_1,1459);
        *piVar1 = *piVar1 + 1;
        if (OB16(param_1,1461) <= OB16(param_1,1459)) {
          OB16(param_1,1459) = 0;
        }
        if ((OB16(param_1,1459) < 4) || (6 < OB16(param_1,1459))) {
          OB8(param_1,1) = 3;
          OB8(param_1,6) = 0;
        }
        else {
          OB8(param_1,1) = 0x15;
          OB8(param_1,45) = 1;
        }
      }
      if (OB8(param_1,1) == 0x03) {
        piVar1 = (int16_t *)&OB8(param_1,1465);
        *piVar1 = *piVar1 + 5;
      }
    }
  }
  else if ((OB8(param_1,1) == 0) ||
          (OB8(param_1,1) == 0x03)) {
    piVar1 = &OB16(param_1,1459);
    *piVar1 = *piVar1 + 1;
    if (OB16(param_1,1461) <= OB16(param_1,1459)) {
      OB16(param_1,1459) = 0;
    }
    if ((OB16(param_1,1441) == 1) || (OB16(param_1,1443) == 1)) {
      if (OB16(param_1,1459) % 3 == 0) {
        OB8(param_1,1) = 0xf;
        OB8(param_1,12) = 0;
      }
      else {
        OB8(param_1,1) = 0;
        OB8(param_1,3) = 0;
      }
    }
    else {
      OB8(param_1,1) = 0x10;
      OB8(param_1,15) = 0;
    }
  }
  else if ((((OB8(param_1,1) != 0x0f) &&
            (OB8(param_1,1) != 0x04)) &&
           (OB8(param_1,1) != 0x10)) &&
          ((OB8(param_1,1) != 0x11 &&
           (OB8(param_1,1) != 0x03)))) {
    OB8(param_1,1) = 3;
    OB8(param_1,6) = 0;
  }
  return;
}

// ---- 1bac:0eea
void  FUN_1bac_0eea(int param_1)

{
  int16_t *piVar1;
  
  if ((OB16(param_1,1465) <
       PL16(OB16(param_1,1439),966) + -6
      ) || (PL16(OB16(param_1,1439),966)
            + 6 < OB16(param_1,1465))) {
    if (PL16(OB16(param_1,1439),966) +
        -6 < OB16(param_1,1465)) {
      if (PL16(OB16(param_1,1439),966) +
          6 <= OB16(param_1,1465)) {
        if (OB8(param_1,1) == 0x0f) {
          OB8(param_1,1) = 0;
          OB8(param_1,3) = 0;
        }
        else if (OB8(param_1,1) != 0x03) {
          if (OB16(param_1,1465) <
              *(int16_t *)((int)(undefined2 *)&DS16(0x383A) +
                      OB16(param_1,1439) * 0x52f) + 0xc) {
            OB8(param_1,1) = 3;
            OB8(param_1,6) = 0;
          }
          else {
            OB8(param_1,1) = 0x15;
            OB8(param_1,45) = 1;
          }
        }
        if (OB8(param_1,1) == 0x03) {
          piVar1 = (int16_t *)&OB8(param_1,1465);
          *piVar1 = *piVar1 + -3;
        }
      }
    }
    else {
      if (OB8(param_1,1) == 0x0f) {
        OB8(param_1,1) = 0;
        OB8(param_1,3) = 0;
      }
      else if (OB8(param_1,1) != 0x03) {
        if (PL16(OB16(param_1,1439),966)
            + -0xc < OB16(param_1,1465)) {
          OB8(param_1,1) = 3;
          OB8(param_1,6) = 0;
        }
        else {
          OB8(param_1,1) = 0x15;
          OB8(param_1,45) = 1;
        }
      }
      if (OB8(param_1,1) == 0x03) {
        piVar1 = (int16_t *)&OB8(param_1,1465);
        *piVar1 = *piVar1 + 3;
      }
    }
  }
  else if ((OB8(param_1,1) == 0) ||
          (OB8(param_1,1) == 0x03)) {
    piVar1 = &OB16(param_1,1459);
    *piVar1 = *piVar1 + 1;
    if (OB16(param_1,1461) <= OB16(param_1,1459)) {
      OB16(param_1,1459) = 0;
    }
    if ((OB16(param_1,1441) == 1) || (OB16(param_1,1443) == 1)) {
      if (OB16(param_1,1459) % 3 == 0) {
        OB8(param_1,1) = 0xf;
        OB8(param_1,12) = 0;
      }
      else {
        OB8(param_1,1) = 0;
        OB8(param_1,3) = 0;
      }
    }
    else {
      OB8(param_1,1) = 0x10;
      OB8(param_1,15) = 0;
    }
  }
  else if ((((OB8(param_1,1) != 0x0f) &&
            (OB8(param_1,1) != 0x04)) &&
           (OB8(param_1,1) != 0x10)) &&
          ((OB8(param_1,1) != 0x11 &&
           (OB8(param_1,1) != 0x03)))) {
    OB8(param_1,1) = 3;
    OB8(param_1,6) = 0;
  }
  return;
}

// ---- 1bac:1423
void  FUN_1bac_1423(int param_1)

{
  int16_t *piVar1;
  
  if ((OB16(param_1,1465) <
       PL16(OB16(param_1,1439),966) + -6
      ) || (PL16(OB16(param_1,1439),966)
            + 6 < OB16(param_1,1465))) {
    if (PL16(OB16(param_1,1439),966) +
        -6 < OB16(param_1,1465)) {
      if (PL16(OB16(param_1,1439),966) +
          6 <= OB16(param_1,1465)) {
        if (OB8(param_1,1) == 0x0f) {
          OB8(param_1,1) = 0;
          OB8(param_1,3) = 0;
        }
        else if (OB8(param_1,1) != 0x03) {
          OB8(param_1,1) = 3;
          OB8(param_1,6) = 0;
        }
        if (OB8(param_1,1) == 0x03) {
          piVar1 = (int16_t *)&OB8(param_1,1465);
          *piVar1 = *piVar1 + -6;
        }
      }
    }
    else {
      if (OB8(param_1,1) == 0x0f) {
        OB8(param_1,1) = 0;
        OB8(param_1,3) = 0;
      }
      else if (OB8(param_1,1) != 0x03) {
        OB8(param_1,1) = 3;
        OB8(param_1,6) = 0;
      }
      if (OB8(param_1,1) == 0x03) {
        piVar1 = (int16_t *)&OB8(param_1,1465);
        *piVar1 = *piVar1 + 6;
      }
    }
  }
  else if ((OB8(param_1,1) == 0) ||
          (OB8(param_1,1) == 0x03)) {
    piVar1 = &OB16(param_1,1459);
    *piVar1 = *piVar1 + 1;
    if (OB16(param_1,1461) <= OB16(param_1,1459)) {
      OB16(param_1,1459) = 0;
    }
    if ((OB16(param_1,1441) == 1) || (OB16(param_1,1443) == 1)) {
      if (OB16(param_1,1459) % 3 == 0) {
        OB8(param_1,1) = 0xf;
        OB8(param_1,12) = 0;
      }
      else {
        OB8(param_1,1) = 0;
        OB8(param_1,3) = 0;
      }
    }
    else if ((OB16(param_1,1459) < 6) || (10 < OB16(param_1,1459)))
    {
      if (OB8(param_1,1) != 0x03) {
        OB8(param_1,1) = 3;
        OB8(param_1,6) = 0;
      }
    }
    else {
      piVar1 = &OB16(param_1,1459);
      *piVar1 = *piVar1 + 1;
      OB8(param_1,1) = 0x11;
      OB8(param_1,18) = 0;
    }
  }
  else if ((((OB8(param_1,1) != 0x0f) &&
            (OB8(param_1,1) != 0x04)) &&
           (OB8(param_1,1) != 0x10)) &&
          ((OB8(param_1,1) != 0x11 &&
           (OB8(param_1,1) != 0x03)))) {
    OB8(param_1,1) = 3;
    OB8(param_1,6) = 0;
  }
  return;
}

// ---- 1bac:1901
void  FUN_1bac_1901(int param_1)

{
  int16_t *piVar1;
  
  if ((OB16(param_1,1465) <
       PL16(OB16(param_1,1439),966) + -6
      ) || (PL16(OB16(param_1,1439),966)
            + 6 < OB16(param_1,1465))) {
    if (PL16(OB16(param_1,1439),966) +
        -6 < OB16(param_1,1465)) {
      if (PL16(OB16(param_1,1439),966) +
          6 <= OB16(param_1,1465)) {
        if (OB8(param_1,1) == 0x0f) {
          OB8(param_1,1) = 0;
          OB8(param_1,3) = 0;
        }
        else if (OB8(param_1,1) != 0x03) {
          OB8(param_1,1) = 3;
          OB8(param_1,6) = 0;
        }
        if (OB8(param_1,1) == 0x03) {
          piVar1 = (int16_t *)&OB8(param_1,1465);
          *piVar1 = *piVar1 + -5;
        }
      }
    }
    else {
      if (OB8(param_1,1) == 0x0f) {
        OB8(param_1,1) = 0;
        OB8(param_1,3) = 0;
      }
      else if (OB8(param_1,1) != 0x03) {
        OB8(param_1,1) = 3;
        OB8(param_1,6) = 0;
      }
      if (OB8(param_1,1) == 0x03) {
        piVar1 = (int16_t *)&OB8(param_1,1465);
        *piVar1 = *piVar1 + 5;
      }
    }
  }
  else if ((OB8(param_1,1) == 0) ||
          (OB8(param_1,1) == 0x03)) {
    piVar1 = &OB16(param_1,1459);
    *piVar1 = *piVar1 + 1;
    if (OB16(param_1,1461) <= OB16(param_1,1459)) {
      OB16(param_1,1459) = 0;
    }
    if ((OB16(param_1,1441) == 1) || (OB16(param_1,1443) == 1)) {
      OB8(param_1,1) = 0xf;
      OB8(param_1,12) = 0;
    }
    else if ((OB16(param_1,1463) < DS16(0x26EE) + -0x96)
            || (DS16(0x26EE) + 0x14a <
                OB16(param_1,1463))) {
      OB8(param_1,1) = 3;
    }
    else if (OB16(param_1,1459) == 9) {
      OB8(param_1,1) = 0x10;
      OB8(param_1,15) = 0;
    }
    else {
      OB8(param_1,1) = 0;
      OB8(param_1,3) = 0;
    }
  }
  else if ((((OB8(param_1,1) != 0x0f) &&
            (OB8(param_1,1) != 0x04)) &&
           (OB8(param_1,1) != 0x10)) &&
          (OB8(param_1,1) != 0x03)) {
    OB8(param_1,1) = 3;
    OB8(param_1,6) = 0;
  }
  return;
}

// ---- 1bac:1d93
void  FUN_1bac_1d93(int param_1)

{
  int16_t *piVar1;
  
  if ((OB16(param_1,1465) <
       PL16(OB16(param_1,1439),966) + -6
      ) || (PL16(OB16(param_1,1439),966)
            + 6 < OB16(param_1,1465))) {
    if (PL16(OB16(param_1,1439),966) +
        -6 < OB16(param_1,1465)) {
      if (PL16(OB16(param_1,1439),966) +
          6 <= OB16(param_1,1465)) {
        if (OB8(param_1,1) == 0x0f) {
          OB8(param_1,1) = 0;
          OB8(param_1,3) = 0;
        }
        else if (OB8(param_1,1) != 0x03) {
          piVar1 = &OB16(param_1,1459);
          *piVar1 = *piVar1 + 1;
          if (OB16(param_1,1461) <= OB16(param_1,1459)) {
            OB16(param_1,1459) = 0;
          }
          if ((OB16(param_1,1459) < 4) || (6 < OB16(param_1,1459)))
          {
            OB8(param_1,1) = 3;
            OB8(param_1,6) = 0;
          }
          else {
            OB8(param_1,1) = 0x11;
            OB8(param_1,18) = 1;
          }
        }
        if (OB8(param_1,1) == 0x03) {
          piVar1 = (int16_t *)&OB8(param_1,1465);
          *piVar1 = *piVar1 + -5;
        }
      }
    }
    else {
      if (OB8(param_1,1) == 0x0f) {
        OB8(param_1,1) = 0;
        OB8(param_1,3) = 0;
      }
      else if (OB8(param_1,1) != 0x03) {
        piVar1 = &OB16(param_1,1459);
        *piVar1 = *piVar1 + 1;
        if (OB16(param_1,1461) <= OB16(param_1,1459)) {
          OB16(param_1,1459) = 0;
        }
        if ((OB16(param_1,1459) < 4) || (6 < OB16(param_1,1459))) {
          OB8(param_1,1) = 3;
          OB8(param_1,6) = 0;
        }
        else {
          OB8(param_1,1) = 0x11;
          OB8(param_1,18) = 1;
        }
      }
      if (OB8(param_1,1) == 0x03) {
        piVar1 = (int16_t *)&OB8(param_1,1465);
        *piVar1 = *piVar1 + 5;
      }
    }
  }
  else if ((OB8(param_1,1) == 0) ||
          (OB8(param_1,1) == 0x03)) {
    piVar1 = &OB16(param_1,1459);
    *piVar1 = *piVar1 + 1;
    if (OB16(param_1,1461) <= OB16(param_1,1459)) {
      OB16(param_1,1459) = 0;
    }
    if ((OB16(param_1,1441) == 1) || (OB16(param_1,1443) == 1)) {
      if (OB16(param_1,1459) % 3 == 0) {
        OB8(param_1,1) = 0xf;
        OB8(param_1,12) = 0;
      }
      else {
        OB8(param_1,1) = 0;
        OB8(param_1,3) = 0;
      }
    }
    else {
      OB8(param_1,1) = 0x10;
      OB8(param_1,15) = 0;
    }
  }
  else if ((((OB8(param_1,1) != 0x0f) &&
            (OB8(param_1,1) != 0x04)) &&
           (OB8(param_1,1) != 0x10)) &&
          ((OB8(param_1,1) != 0x11 &&
           (OB8(param_1,1) != 0x03)))) {
    OB8(param_1,1) = 3;
    OB8(param_1,6) = 0;
  }
  return;
}

// ---- 1bac:2352
void  FUN_1bac_2352(int param_1)

{
  int16_t *piVar1;
  
  if ((OB16(param_1,1465) <
       PL16(OB16(param_1,1439),966) + -6
      ) || (PL16(OB16(param_1,1439),966)
            + 6 < OB16(param_1,1465))) {
    if (((PL16(OB16(param_1,1439),966) +
          -0xc < OB16(param_1,1465)) &&
        (OB16(param_1,1465) <
         PL16(OB16(param_1,1439),966) +
         0xc)) &&
       ((OB16(param_1,1463) <
         PL16(OB16(param_1,1439),964) +
         0x32 && (*(int16_t *)((int)(undefined2 *)&DS16(0x3838) +
                          OB16(param_1,1439) * 0x52f) + 0x32 <
                  OB16(param_1,1463) + 100)))) {
      OB8(param_1,1) = 0x10;
      OB8(param_1,15) = 0;
    }
    else if (*(int16_t *)((int)(undefined2 *)&DS16(0x383A) + OB16(param_1,1439) * 0x52f
                     ) + -6 < OB16(param_1,1465)) {
      if (PL16(OB16(param_1,1439),966) +
          6 <= OB16(param_1,1465)) {
        if (OB8(param_1,1) == 0x0f) {
          OB8(param_1,1) = 0;
          OB8(param_1,3) = 0;
        }
        else if (OB8(param_1,1) != 0x03) {
          piVar1 = &OB16(param_1,1459);
          *piVar1 = *piVar1 + 1;
          if (OB16(param_1,1461) <= OB16(param_1,1459)) {
            OB16(param_1,1459) = 0;
          }
          if (OB16(param_1,1459) % 2 == 1) {
            OB8(param_1,1) = 0x15;
            OB8(param_1,45) = 0;
          }
          else {
            OB8(param_1,1) = 3;
            OB8(param_1,6) = 0;
          }
        }
        if (OB8(param_1,1) == 0x03) {
          piVar1 = (int16_t *)&OB8(param_1,1465);
          *piVar1 = *piVar1 + -3;
        }
      }
    }
    else {
      if (OB8(param_1,1) == 0x0f) {
        OB8(param_1,1) = 0;
        OB8(param_1,3) = 0;
      }
      else if (OB8(param_1,1) != 0x03) {
        piVar1 = &OB16(param_1,1459);
        *piVar1 = *piVar1 + 1;
        if (OB16(param_1,1461) <= OB16(param_1,1459)) {
          OB16(param_1,1459) = 0;
        }
        if (OB16(param_1,1459) % 2 == 1) {
          OB8(param_1,1) = 0x15;
          OB8(param_1,45) = 0;
          OB16(param_1,1459) = 1;
        }
        else {
          OB8(param_1,1) = 3;
          OB8(param_1,6) = 0;
        }
      }
      if (OB8(param_1,1) == 0x03) {
        piVar1 = (int16_t *)&OB8(param_1,1465);
        *piVar1 = *piVar1 + 3;
      }
    }
  }
  else if ((OB8(param_1,1) == 0) ||
          (OB8(param_1,1) == 0x03)) {
    piVar1 = &OB16(param_1,1459);
    *piVar1 = *piVar1 + 1;
    if (OB16(param_1,1461) <= OB16(param_1,1459)) {
      OB16(param_1,1459) = 0;
    }
    if ((OB16(param_1,1441) == 1) || (OB16(param_1,1443) == 1)) {
      if (OB16(param_1,1459) % 3 == 0) {
        OB8(param_1,1) = 0xf;
        OB8(param_1,12) = 0;
      }
      else {
        OB8(param_1,1) = 0;
        OB8(param_1,3) = 0;
      }
    }
    else {
      OB8(param_1,1) = 0x11;
      OB8(param_1,18) = 0;
    }
  }
  else if ((((OB8(param_1,1) != 0x0f) &&
            (OB8(param_1,1) != 0x04)) &&
           (OB8(param_1,1) != 0x10)) &&
          ((OB8(param_1,1) != 0x11 &&
           (OB8(param_1,1) != 0x03)))) {
    OB8(param_1,1) = 3;
    OB8(param_1,6) = 0;
  }
  return;
}

// ---- 1bac:2a43
void  FUN_1bac_2a43(int param_1)

{
  int16_t *piVar1;
  
  if ((OB16(param_1,1465) <
       PL16(OB16(param_1,1439),966) + -6
      ) || (PL16(OB16(param_1,1439),966)
            + 6 < OB16(param_1,1465))) {
    if (PL16(OB16(param_1,1439),966) +
        -6 < OB16(param_1,1465)) {
      if (PL16(OB16(param_1,1439),966) +
          6 <= OB16(param_1,1465)) {
        if (OB8(param_1,1) == 0x0f) {
          OB8(param_1,1) = 0;
          OB8(param_1,3) = 0;
        }
        else if (OB8(param_1,1) != 0x03) {
          piVar1 = &OB16(param_1,1459);
          *piVar1 = *piVar1 + 1;
          if (OB16(param_1,1461) <= OB16(param_1,1459)) {
            OB16(param_1,1459) = 0;
          }
          if (OB16(param_1,1459) % 2 == 1) {
            OB8(param_1,1) = 0x14;
            OB8(param_1,42) = 0;
          }
          else {
            OB8(param_1,1) = 3;
            OB8(param_1,6) = 0;
          }
        }
        if (OB8(param_1,1) == 0x03) {
          piVar1 = (int16_t *)&OB8(param_1,1465);
          *piVar1 = *piVar1 + -4;
        }
      }
    }
    else {
      if (OB8(param_1,1) == 0x0f) {
        OB8(param_1,1) = 0;
        OB8(param_1,3) = 0;
      }
      else if (OB8(param_1,1) != 0x03) {
        piVar1 = &OB16(param_1,1459);
        *piVar1 = *piVar1 + 1;
        if (OB16(param_1,1461) <= OB16(param_1,1459)) {
          OB16(param_1,1459) = 0;
        }
        if (OB16(param_1,1459) % 2 == 1) {
          OB8(param_1,1) = 0x14;
          OB8(param_1,42) = 0;
          OB16(param_1,1459) = 1;
        }
        else {
          OB8(param_1,1) = 3;
          OB8(param_1,6) = 0;
        }
      }
      if (OB8(param_1,1) == 0x03) {
        piVar1 = (int16_t *)&OB8(param_1,1465);
        *piVar1 = *piVar1 + 4;
      }
    }
  }
  else if ((OB8(param_1,1) == 0) ||
          (OB8(param_1,1) == 0x03)) {
    piVar1 = &OB16(param_1,1459);
    *piVar1 = *piVar1 + 1;
    if (OB16(param_1,1461) <= OB16(param_1,1459)) {
      OB16(param_1,1459) = 0;
    }
    if ((OB16(param_1,1441) == 1) || (OB16(param_1,1443) == 1)) {
      if (OB16(param_1,1459) % 3 == 0) {
        OB8(param_1,1) = 0xf;
        OB8(param_1,12) = 0;
      }
      else {
        OB8(param_1,1) = 0;
        OB8(param_1,3) = 0;
      }
    }
    else if ((OB16(param_1,1433) == 1) || (OB16(param_1,1435) == 1))
    {
      if (OB16(param_1,1459) % 3 == 0) {
        OB8(param_1,1) = 0x10;
        OB8(param_1,15) = 0;
      }
      else {
        OB8(param_1,1) = 0;
        OB8(param_1,3) = 0;
      }
    }
    else {
      OB8(param_1,1) = 0x11;
      OB8(param_1,18) = 0;
    }
  }
  else if ((((OB8(param_1,1) != 0x0f) &&
            (OB8(param_1,1) != 0x04)) &&
           (OB8(param_1,1) != 0x10)) &&
          ((OB8(param_1,1) != 0x11 &&
           (OB8(param_1,1) != 0x03)))) {
    OB8(param_1,1) = 3;
    OB8(param_1,6) = 0;
  }
  return;
}

// ---- 1bac:309b
void  FUN_1bac_309b(int param_1)

{
  if (OB8(param_1,1) == 0) {
    OB8(param_1,1) = 0xf;
    OB8(param_1,12) = 0;
    OB16(param_1,1465) =
         *(undefined2 *)
          &PL8(OB16(param_1,1439),966);
    play_sound(8);
  }
  if (DS16(0x26EE) + -100 < OB16(param_1,1463)) {
    if (DS16(0x26EE) + 0x15e <= OB16(param_1,1463)) {
      OB16(param_1,1463) = DS16(0x26EE) + 0x15e;
    }
  }
  else {
    OB16(param_1,1463) = DS16(0x26EE) + -100;
  }
  return;
}

// ---- 1bac:31a2
void  FUN_1bac_31a2(int param_1)

{
  if ((OB8(param_1,1) != 9) &&
     (OB8(param_1,1) != 12)) {
    OB8(param_1,1) = 0;
    OB8(param_1,3) = 0;
  }
  OB8(param_1,2) = 0xff;
  return;
}
