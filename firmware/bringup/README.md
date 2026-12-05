# Bring-up firmware

A separate build of the brain firmware that checks a freshly assembled board.

It runs nine automatic checks: clocks, 3.3 V, VIN, FRAM, flash, the CAN controller, its interrupt line, the CAN bus
and BLE. Then it prints a live monitor of every input over the UART (TP5, 115200 8N1). The status LED shows the
result:
- **On:** all checks passed.
- **N blinks then a pause:** check N failed.

The step-by-step procedure and expected readings are in **[CHECKLIST.md](CHECKLIST.md)**.

## Files

| File | What |
|---|---|
| `bringup.c/.h` | The checks, the report, the LED codes and the live monitor. Portable: uses `app/port.h`, the app drivers and `bringup_hw.h`. |
| `bringup_hw.h` | Extra board hooks the bring-up needs: LED, clock status and LSE measurement, ADC pass, raw pin levels, TIM2 counter, BLE start. |
| `CHECKLIST.md` | Bring-up procedure and board record. |

The portable part is covered by the host tests (`make -C ../tests`). They use emulated FRAM, flash and CAN
loopback, plus a fake `bringup_hw`.

## Setting it up in CubeIDE (once the project exists)

Still to do once the project in `../cb750_brain/` exists:
- `bringup_hw_stm32.c`, which implements `bringup_hw.h`.
- The board's `port_stm32.c`.

Then:

1. **Project → Build Configurations → Manage → New:** name it `BRINGUP` and copy settings from `Debug`.
2. In `BRINGUP` only:
   - Add the preprocessor symbol `BRINGUP`.
   - Add `bringup/` as a linked source folder and as an include path.
   - Include `bringup_hw_stm32.c`.
3. In `Debug` and `Release`, exclude `bringup/` and `bringup_hw_stm32.c` from the build.
4. `main.c`, in `USER CODE BEGIN 2` (after all `MX_*_Init()` calls and the BLE init):
   ```c
   #ifdef BRINGUP
     bringup_main();   /* never returns */
   #endif
   ```
5. TIM2 capture callback:
   ```c
   #ifdef BRINGUP
     bringup_on_capture(htim->Channel == HAL_TIM_ACTIVE_CHANNEL_1 ? 1 : 2, captured_value);
   #endif
   ```

The SPI, FRAM, flash and CAN code is the same code the normal firmware uses, so a PASS here also checks those
drivers on the real hardware.

## Safe on a used board

The FRAM check uses 0x7F00–0x7FFF, which is free in `app/storage/fram_map.h`. The flash check uses the last 4 KB
sector. Both save the original contents and put them back afterwards, so settings, the odometer and any stored
images survive.

The CAN bus test frame uses ID 0x150, in the project's spare ID block. The loopback test runs inside the
controller and never reaches the bus.
