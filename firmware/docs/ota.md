# Firmware updates over the air (design, not built yet)

Decided 2027-01-02. Both boards are updated from the iPhone with ST's **ST BLE Sensor** app (iOS 15+), which
speaks ST's STM32WB OTA protocol (AN5247). No app of our own.

## How it works

1. The brain firmware has a "reboot request" characteristic (ST's `BLE_CFG_OTA_REBOOT_CHAR`) and ST's OTA-reboot
   flag in its advertising data. ST BLE Sensor writes to it; the brain reboots into the loader.
2. The **loader** (our copy of ST's `BLE_Ota`, CubeWB 1.25.0, `Projects/NUCLEO-WB15CC/Applications/BLE/BLE_Ota`)
   advertises "STM_OTA". The phone connects and uploads the file.
3. The loader reads the file's header (below) and routes it:
   - **Brain image:** written into internal flash at 0x08007000.
   - **Gauge image:** written to the W25Q128; the brain firmware later relays it to the gauge over CAN-FD.
   - **Anything else:** refused. Nothing erased, back to the current firmware.
4. The loader then restarts the brain firmware.

## Flash layout (CPU1, STM32WB15, 2 KB pages)

| Range | What |
|---|---|
| 0x08000000–0x08006FFF (28 KB, pages 0–13) | Loader. Write-protected by option bytes (WRP). |
| 0x08007000–0x080227FF (110 KB) | Brain firmware (today's 138 KB less the loader). Release build 2026-12-31: 49 KB. |
| 0x08022800– | BLE stack (CPU2), as today. |

- The brain firmware's linker script moves to 0x08007000 and gets ST's `TAG_OTA_START` / `TAG_OTA_END`
  sections: the loader starts it only if the magic word 0x94448A29, placed at the **end** of the image, is there.
  A partial upload has no magic word, so the loader stays in update mode.
- RAM: the first 8 bytes of SRAM1 (0x20000000) carry the reboot message between firmware and loader. The brain's
  linker script already leaves them out (RAM starts at 0x20000008).

## Update file header

A post-build step puts a 64-byte header in front of each image: `<target>_<version>.ota.bin`. Little-endian.

| Offset | Size | Field |
|---|---|---|
| 0 | 4 | Magic `"CB75"` |
| 4 | 1 | Header version (1) |
| 5 | 1 | Target: 1 brain firmware, 2 gauge firmware, 3 gauge graphics (later) |
| 6 | 1 | Hardware revision the image is for (Rev A = 1) |
| 7 | 1 | Reserved (0) |
| 8 | 4 | Firmware version (major << 16, minor << 8, patch) |
| 12 | 4 | Image length in bytes (after the header) |
| 16 | 4 | Image CRC-32 (`app/util/crc32`) |
| 20 | 4 | Load address (brain: 0x08007000; gauge: its own) |
| 24 | 36 | Reserved (0) |
| 60 | 4 | Header CRC-32 (bytes 0–59) |

## Changes to ST's loader

- **Board:** clocks for the brain (32 MHz HSE, LSE), its pins, no Nucleo BSP.
- **Erase only what is being written.** ST's loader erases the application area as it reboots into update mode,
  before any data comes. Ours holds the first block, checks the header, then erases each page just before writing
  it. A gauge or wrong file never touches the brain firmware.
- **Routing by header:** target, hardware revision and header CRC must check out. Brain: write at the header's load
  address, which must be 0x08007000; after the last byte, check the image CRC in flash, and erase its first page
  if it fails (so it counts as invalid). Gauge: write to its W25Q128 slot and check the CRC there.
- **Address:** ST BLE Sensor asks for an address; the loader accepts only 0x007000 and refuses anything else.
- **Radio-stack (FUS) updates over the air: off.** Stack updates stay on SWD, on the bench.
- **Timeout:** no connection within 2 minutes → back to the brain firmware (if valid).
- **Rescue entry, independent of the firmware:**
  - After a watchdog reset, stay in update mode instead of starting the firmware again. The brain firmware runs the
    IWDG.
  - At key-on: neutral **and** high beam on **and** the left turn signal flashing within the first 3 s → update
    mode. (A combination nobody uses by accident; all three inputs are read directly by the loader.)
- **Who can start it:** the firmware's reboot-request characteristic needs an encrypted link, so only the bonded
  phone. The firmware also refuses it unless the bike is stopped and in neutral.

## Gauge relay (brain firmware)

- At boot the brain checks the W25Q128 gauge slot: valid header and CRC, newer than the version the gauge
  reports → relay it when the bike is stopped and in neutral, over CAN-FD (0x140–0x142, `can_protocol.md`).
- The gauge's bootloader checks the header and CRC again before installing. The brain keeps the image, so an
  interrupted relay can be retried.

## W25Q128 layout (proposed)

| Range | What |
|---|---|
| 0x000000–0x0FFFFF | Gauge firmware slot (header + image) |
| 0x100000–0xFFEFFF | Free (gauge graphics later) |
| 0xFFF000 | Bring-up test sector (`app/storage/flash_map.h`) |

## Risks and what covers them

| Case | Result |
|---|---|
| Upload interrupted (phone, range, key-off) | No magic word → loader stays in update mode; retry. |
| Wrong file, wrong board revision, wrong address | Refused before anything is erased. |
| Power loss at any point | The loader is never erased or rewritten. |
| New firmware installs but crashes or hangs | Watchdog reset → update mode. |
| New firmware runs but its BLE or reboot request is broken | Key-on rescue combination. |
| Loader damaged | Only through SWD (WRP stops firmware bugs). Box must stay openable. |

Test every new image on the bench over SWD before sending it over the air.

## To check first (bench)

1. ST BLE Sensor on iOS offers the upgrade for our board (not one of ST's): flash the loader plus a minimal test
   firmware over SWD, see whether the phone shows the upgrade. If not, the loader stays; only the phone side
   changes.
2. ST's licence for the `BLE_Ota` sources allows them in this public repository.
3. AN5247 lists two characteristic properties wrongly (base address is write-without-response); follow ST's
   example code, not the note.
