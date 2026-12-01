#include <stdint.h>
#include "inc/firmware_language.h"

typedef struct { uint32_t address; const char *text; } EnglishText;

/* English UI replacement strings, keyed by the PC12M-2 display address.
 * Rows marked keep-original in the delivery CSV are intentionally omitted
 * so ASCII/blank fonts fall back to their original bytes. */
static const EnglishText english_texts[] = {
  {0x0704,"FAULT ST"},{0x0710,"CPU ERR "},{0x071c,"CAL MODE"},{0x0728,"V OUT 50%  "},
  {0x0734,"PARAM:"},{0x0740,"  STATUS: STOP  "},{0x42c8,"INPUT:        % "},{0x42dc,"V OUT:        V "},
  {0x42f0,"I OUT:        A "},{0x4304,"    MODE:       "},{0x4334,"FAULT "},{0x4340,"STOP  "},
  {0x4348,"RUN   "},{0x4354,"CV  "},{0x435c,"CC  "},{0x4364,"OPEN"},
  {0x436c,"1.BASIC SET     "},{0x437c,"2.PROTECT SET   "},{0x438c,"3.COMM SET      "},{0x439c,"4.FACT RESET    "},
  {0x43ac,"1.IU:          c"},{0x43c0,"2.IV:          c"},{0x43d4,"3.IW:          c"},{0x43e8,"4.IOUT:        c"},
  {0x4ca0,"1.RUN TIME:     "},{0x4cb4,"   60000H30M    "},{0x4cc8,"2.TOTAL TIME:   "},{0x4cf4,"  PWD: ------   "},
  {0x4d0c,"  INIT SET      "},{0x4d20,"  PWD: ------   "},{0x4d6c,"RESET "},{0x4d7c,"RSTART"},
  {0x5210,"PWD ERR "},{0x564c,"5.VOUT:        c"},{0x5660,"6.E-STOP:       "},{0x5674,"7.RESET:        "},
  {0x5688,"8.FDBK:         "},{0x569c,"9.INPUT:        "},{0x56b0,"10.CTRL:        "},{0x56c4,"11.AMAX LIM     "},
  {0x5b2c," ESTP"},{0x5b34," MODE"},{0x5b3c," FREE"},{0x5f48,"RESET"},
  {0x5f54,"  OFF"},{0x5f5c,"  CHK"},{0x5f68,"    V"},{0x5f70,"    I"},
  {0x5f7c,"   FC"},{0x5f84,"   HC"},{0x5fac,"1.BASIC SET     "},{0x5fc0,"2.PROTECT SET   "},
  {0x5fd4,"3.COMM SET      "},{0x5fe8,"4.FACT RESET    "},{0x5ffc,"5.PID SET       "},{0x6010,"6.SYNC CAL      "},
  {0x6024,"7.RUN TIME      "},{0x6038,"8.VERSION       "},{0x604c,"9.CUR BAL       "},{0x647c,"1.MODE:         "},
  {0x6490,"2.V RANGE:     V"},{0x64a4,"3.I RANGE:     A"},{0x64b8,"4.CT RATIO:    A"},{0x64d0,"   CV"},
  {0x64d8,"   CC"},{0x64e0,"   OL"},{0x64f8,"1.OVP:         V"},{0x650c,"2.OV TIME:     S"},
  {0x6520,"3.UVP:         V"},{0x6534,"4.UV TIME:     S"},{0x6558,"1.ADDR:         "},{0x656c,"2.BAUD:         "},
  {0x6580,"3.PARITY:       "},{0x6594,"4.COMM CHK:     "},{0x65b8,"NONE  "},{0x65c0,"ODD   "},
  {0x65c8,"EVEN  "},{0x65d4,"   ON"},{0x65e4,"1.PID MODE:     "},{0x65f8,"2.KP:           "},
  {0x660c,"3.KI:           "},{0x6620,"4.KD:           "},{0x6638," FAST"},{0x6648,"  MED"},
  {0x6654," SLOW"},{0x6664," CUST"},{0x6a80,"SYNC CAL"},{0x6a8c,"V OUT 50%  "},
  {0x6a98,"PARAM:"},{0x6aa4,"  STATUS: STOP  "},{0x6acc,"MODEL:PC12M-2   "},{0x6ad8,"VER:V2.0        "},
  {0x6ae8,"MFR:XIANPOWER   "},{0x6af8,"TEL:02984205750 "},{0x6b0c,"PARAM SET"},{0x6b28,"5.V LIM:       V"},
  {0x6b3c,"6.I LIM:       A"},{0x6b50,"7.SOFT ST:     S"},{0x6b64,"8.SOFT SP:     S"},{0x6b78,"9.AMIN LIM      "},
  {0x6b8c,"10.PH SFT:      "},{0x6ba0,"11.CTRL:        "},{0x6bb4,"12.START:       "},{0x6bc8,"13.E-STOP:      "},
  {0x6bdc,"14.FDBK:        "},{0x6bf0,"15.INPUT:       "},{0x6c04,"16.AMAX LIM     "},{0x78ac,"  REM"},
  {0x78b4,"  LOC"},{0x78bc,"  PAN"},{0x78c8,"  JOG"},{0x78d0," HOLD"},
  {0x7d30,"IF OVLD:       A"},{0x7d44,"IF OVLD T:     S"},{0x7d58,"CT OVLD:       A"},{0x7d6c,"CT OVLD T:     S"},
  {0x7d80,"9.PH LOSS:      "},{0x7d94,"10.3PH BAL:    %"},{0x8a98,"   RESTORING    "},{0x8ea8,"   COMPLETE     "},
  {0x8eb8,"   RESTART      "},{0x8ee0,"   FACT RESET   "},{0x9348,"5.START PT:     "},{0x935c,"6.END PT:       "},
  {0x9370,"7.FAST STP:     "},{0x9384,"8.MED STEP:     "},{0x9398,"9.SLOW STP:     "},{0xa070,"9.CUR BAL       "},
  {0xa0b0,"FAULT ST"},{0xa0c0,"     NONE       "},{0xa0d4,"    PH LOSS     "},{0xa0e8,"    IF OVLD     "},
  {0xa0fc,"    OVP TRIP    "},{0xa110,"    UVP TRIP    "},{0xa124,"    CT OVLD     "},{0xa138,"    PH SEQ ERR  "},
  {0xa14c,"    3PH IMBAL   "},{0xa160,"    IF OC TRIP  "},{0xa174,"    CT OC TRIP  "},{0xa188,"    FB FAIL     "},
  {0xa19c,"    BAT REV     "},{0xa1b0,"     OT TRIP    "},{0xa1c4,"    COMM ERR    "},{0xa1d8,"    FREQ ERR    "},
  {0xa98c,"STOP"},{0xffff0001,"10.LANGUAGE     "},{0xffff0002,"SELECT LANGUAGE"},{0xffff0003,"1.CHINESE"},
  {0xffff0004,"2.ENGLISH"}
};

uint32_t ui_language_translate(uint32_t canonical_address, uint32_t chinese_address)
{
  uint32_t i;
  if (ui_language_get() != UI_LANGUAGE_ENGLISH) return chinese_address;
  for (i = 0; i < sizeof(english_texts) / sizeof(english_texts[0]); ++i)
    if (english_texts[i].address == canonical_address) return (uint32_t)english_texts[i].text;
  return chinese_address;
}
