/* fram_map.h - FM25V02A (32 KB) address map. Each record has two copies (A/B). */
#ifndef APP_FRAM_MAP_H
#define APP_FRAM_MAP_H

#define FRAM_SETTINGS_A   0x0000u  /* 256 B */
#define FRAM_SETTINGS_B   0x0100u  /* 256 B */
#define FRAM_ODO_A        0x0200u  /* 128 B */
#define FRAM_ODO_B        0x0280u  /* 128 B */
/* 0x0300..0x7FFF free (fault log, OTA state, ... later) */

#define FRAM_SETTINGS_SLOT 0x0100u
#define FRAM_ODO_SLOT      0x0080u

#endif /* APP_FRAM_MAP_H */
