/* fram_map.h - FM25V02A (32 KB) address map. Each record has two copies (A/B). */
#ifndef APP_FRAM_MAP_H
#define APP_FRAM_MAP_H

#define FRAM_SETTINGS_A   0x0000u  /* 256 B */
#define FRAM_SETTINGS_B   0x0100u  /* 256 B */
#define FRAM_ODO_A        0x0200u  /* 128 B */
#define FRAM_ODO_B        0x0280u  /* 128 B */
#define FRAM_FAULTLOG     0x0300u  /* 192 B: 16 x 12 B ring (fault_log.h) */
/* 0x03C0..0x7FFF free (OTA state, ... later) */

#define FRAM_SETTINGS_SLOT 0x0100u
#define FRAM_ODO_SLOT      0x0080u
#define FRAM_FAULTLOG_BYTES 0x00C0u

#endif /* APP_FRAM_MAP_H */
