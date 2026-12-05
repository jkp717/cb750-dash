# CAN protocol — brain ↔ gauge

Status: **approved 2026-12-04** (rev 1; rev 1.1 2026-12-05 adds SETTING_SET key 8). Implemented in `app/can/can_msgs.{h,c}`; keep the two in step.

## Bus

- 500 kbps arbitration (matches most aftermarket ECUs, i.e. rusEFI, Speeduino ECU, etc...).
- **Periodic and event frames: classic CAN 2.0, 11-bit IDs, ≤ 8 bytes.** Works with any USB-CAN tool and with the ECU.
- **Firmware relay only: CAN-FD, 64-byte frames, BRS 2 Mbps data phase** (gauge STM32U599 FDCAN supports it). If a tool can't
  do FD it simply won't see those frames.
- Byte order: **little-endian** for all multi-byte fields. Unused bits/bytes are sent as 0 and ignored on receive.
- Every periodic frame carries a 4-bit **rolling counter** (bits 7..4 of the last byte) so a stuck sender is detectable.
- Estimated bus load: ~110 frames/s → about 3 % at 500 kbps.

## ID plan

Lower ID = higher priority. Turn-signal mirroring is the most latency-sensitive, so the Status frame gets the lowest ID.

| Range | Use |
|---|---|
| 0x100–0x11F | Brain → gauge data |
| 0x120–0x12F | Gauge → brain commands/events |
| 0x130–0x13F | Heartbeats (both ways) |
| 0x140–0x14F | Firmware update (CAN-FD) |
| 0x150–0x1FF | Spare for this project |
| 0x200–0x2FF | **Kept free for the ECU** (rusEFI's default broadcast base is 0x200, configurable) |
| 0x7DF, 0x7E0–0x7EF | Kept free (OBD diagnostics) |

## Message list

| ID | Name | Dir | Rate | DLC |
|---|---|---|---|---|
| 0x100 | STATUS | B→G | 20 Hz + immediately on any bit change | 8 |
| 0x101 | SPEED_RPM | B→G | 50 Hz | 8 |
| 0x102 | ELECTRICAL | B→G | 2 Hz | 8 |
| 0x103 | ENGINE_CLOCK | B→G | 1 Hz + on clock sync | 8 |
| 0x104 | ODO | B→G | 1 Hz | 8 |
| 0x105 | TRIP | B→G | 1 Hz | 8 |
| 0x106 | MAINT | B→G | One frame per item at key-on, on change, then one item every 2 s | 8 |
| 0x107 | SETTINGS | B→G | 1 Hz + on change | 8 |
| 0x110 | PHONE_ALERT | B→G | On event (segmented) | 8 |
| 0x120 | GAUGE_EVENT | G→B | On event | 8 |
| 0x121 | SETTING_SET | G→B | On event | 8 |
| 0x130 | BRAIN_HB | B→G | 10 Hz | 8 |
| 0x131 | GAUGE_HB | G→B | 10 Hz | 8 |
| 0x140 | FW_CTRL | B→G | On demand | FD ≤ 64 |
| 0x141 | FW_DATA | B→G | On demand | FD 64 |
| 0x142 | FW_ACK | G→B | On demand | FD ≤ 64 |

Timeouts: the gauge shows **NO DATA** if SPEED_RPM or BRAIN_HB is missing for > 500 ms (bar-end running lights stay on,
turn mirroring stops). The brain flags "gauge missing" if GAUGE_HB is missing for > 500 ms.

---

## Frame layouts

### 0x100 STATUS (B→G, 20 Hz + on change)
| Byte | Field | Notes |
|---|---|---|
| 0–1 | warn_bits (u16) | Bits as `app/logic/warnings.h`: 0 neutral, 1 high beam, 2 turn L (held), 3 turn R (held), 4 oil lamp, 5 oil pressure warning, 6 batt low, 7 not charging, 8 overcharge, 9 oil cold, 10 oil hot, 11 oil-temp sensor fault, 12 cranking |
| 2 | turn_raw | bit0 = left lamp lit now, bit1 = right lamp lit now (**for bar-end mirroring**) |
| 3 | sys_flags | bit0 clock synced, bit1 phone connected, bit2 phone bonded, bit3 FRAM fault, bit4 flash fault, bit5 gauge missing, bit6 OTA in progress |
| 4–6 | reserved | |
| 7 | counter | bits 7..4 rolling counter |

### 0x101 SPEED_RPM (B→G, 50 Hz)
| Byte | Field | Notes |
|---|---|---|
| 0–1 | speed (u16) | **0.1 km/h**. The gauge converts to mph using SETTINGS.units (one unit on the wire avoids rounding twice). |
| 2–3 | rpm (u16) | rev/min |
| 4 | flags | bit0 speed valid (sensor seen this key-on), bit1 rpm valid, bit2 riding lockout active (speed above lockout) |
| 5–6 | reserved | |
| 7 | counter | |

### 0x102 ELECTRICAL (B→G, 2 Hz)
| Byte | Field | Notes |
|---|---|---|
| 0–1 | vin_mv (u16) | Supply (VIN_RP), ~1 s filtered |
| 2–3 | vdda_mv (u16) | 3.3 V rail measured via VREFINT (Garage page) |
| 4–5 | aux_mv (u16) | AUX_IO pin voltage (spare) |
| 6 | reserved | |
| 7 | counter | |

### 0x103 ENGINE_CLOCK (B→G, 1 Hz + on sync)
| Byte | Field | Notes |
|---|---|---|
| 0–1 | oil_temp (i16) | 0.1 °C |
| 2 | oilt_status | 0 ok, 1 open, 2 short |
| 3 | hour | 0–23 (gauge formats 12/24 h); 0xFF = not synced → "--:--" |
| 4 | minute | 0–59 |
| 5 | second | 0–59 |
| 6 | reserved | |
| 7 | counter | |

### 0x104 ODO (B→G, 1 Hz)
| Byte | Field | Notes |
|---|---|---|
| 0–3 | odo_m (u32) | metres |
| 4–6 | reserved | |
| 7 | counter | |

### 0x105 TRIP (B→G, 1 Hz)
| Byte | Field | Notes |
|---|---|---|
| 0–2 | trip_a (u24) | units of 10 m (max 167 772 km) |
| 3–5 | trip_b (u24) | units of 10 m |
| 6 | reserved | |
| 7 | counter | |

### 0x106 MAINT (B→G)
| Byte | Field | Notes |
|---|---|---|
| 0 | item | 0–3 |
| 1 | state | 0 disabled, 1 ok, 2 due soon (< 10 % of interval left), 3 overdue |
| 2–5 | remaining_m (i32) | metres; negative = overdue |
| 6 | reserved | |
| 7 | counter | |
Items and default intervals: `app/storage/maint_items.h` (0 oil + filter, 1 chain, 2 valves, 3 spark plugs). The gauge
should use the same table.

### 0x107 SETTINGS (B→G, 1 Hz + on change)
The display-relevant subset, so the gauge always shows what the brain has stored.
| Byte | Field | Notes |
|---|---|---|
| 0 | units | 0 mph, 1 km/h |
| 1 | clock_24h | 0/1 |
| 2 | layout | layout index |
| 3–4 | oil_hot (i16) | 0.1 °C (for gauge colouring) |
| 5 | reserved | |
| 6 | settings_seq | low byte of the FRAM record sequence; changes on every save |
| 7 | counter | |

### 0x110 PHONE_ALERT (B→G, on event, segmented)
UTF-8 name/text split over up to 13 frames. A new alert_id restarts reassembly; the gauge drops an alert that is not complete
within 200 ms.
| Byte | Field | Notes |
|---|---|---|
| 0 | hdr | bits 7..4 alert_id (rolling), bits 3..0 frame index |
| **Frame 0:** 1 | type | 1 incoming call, 2 missed call, 3 text, 4 call ended / dismiss (no text), 5 other |
| 2 | total_len | text bytes (0–88) |
| 3 | n_frames | including frame 0 |
| 4–7 | text[0..3] | |
| **Frame n ≥ 1:** 1–7 | text | next 7 bytes |
Max text 4 + 12 × 7 = 88 bytes in 13 frames (names are truncated to fit; the gauge can't show more on a 480 px round screen anyway).

### 0x120 GAUGE_EVENT (G→B, on event)
| Byte | Field | Notes |
|---|---|---|
| 0 | event | 1 A short, 2 A long, 3 B short, 4 B long, 5 A+B, 10 reset trip, 11 reset maint item, 12 decline call, 13 dismiss alert |
| 1 | arg | trip index / maint item / alert_id |
| 2–6 | reserved | |
| 7 | counter | |
The brain rejects resets while the riding lockout is active.

### 0x121 SETTING_SET (G→B, on event)
| Byte | Field | Notes |
|---|---|---|
| 0 | key | 1 units, 2 clock_24h, 3 layout, 4 tyre_circ_mm, 5 oil_hot_dc, 6 lockout_dkmh, 7 odo_set_km, 8 speed_magnets (1–64), 10–13 maint interval item 0–3 (km) |
| 1–4 | value (i32) | |
| 5–6 | reserved | |
| 7 | counter | |
The brain range-checks, saves, and answers with a new SETTINGS frame (settings_seq changes). Rejected while the riding lockout is active.

### 0x130 BRAIN_HB / 0x131 GAUGE_HB (10 Hz each)
| Byte | Field | Notes |
|---|---|---|
| 0–2 | fw_version | major, minor, patch |
| 3 | state | 0 boot, 1 run, 2 OTA, 3 fault |
| 4–5 | fault_bits (u16) | sender-specific |
| 6 | extra | brain: reserved. Gauge: ambient light, log scale 0–255 |
| 7 | counter | |

### 0x140–0x142 Firmware update (CAN-FD, outline only)
Brain relays a gauge image from W25Q128 to the gauge bootloader: FW_CTRL (start: image size, CRC-32, version; commit; abort),
FW_DATA (4-byte offset + 60 bytes), FW_ACK (last good offset / error). Stop-and-wait per block or a small window; full
design later. Only allowed with the bike stopped, in neutral.

---

## Decisions (2026-12-04)

1. Speed on the wire in 0.1 km/h; the gauge converts for display.
2. Classic CAN for everything except the firmware relay (CAN-FD).
3. Maintenance items/defaults in `app/storage/maint_items.h` (typical values; check the service manual).
4. ID block 0x100–0x14F; 0x200–0x2FF kept free for the ECU.
5. (2026-12-05) SETTING_SET key 8 = speed sensor magnets per wheel rev (1–64), so magnets can be added without a firmware change.
