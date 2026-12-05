/* flash_map.h - W25Q128JV (16 MB) address map. */
#ifndef APP_FLASH_MAP_H
#define APP_FLASH_MAP_H

/* 0x000000..0xFFEFFF free (OTA images for the brain and the gauge, later). */

/* Last 4 KB sector: reserved for the bring-up flash check, which erases and programs it freely.
 * Never store anything here. */
#define FLASH_TEST_SECTOR 0xFFF000u

#endif /* APP_FLASH_MAP_H */
