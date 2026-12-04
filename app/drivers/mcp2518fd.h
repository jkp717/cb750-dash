/*
 * mcp2518fd.h - MCP2518FD CAN-FD controller on SPI1 (CS = PA4, nINT = PA12), 40 MHz crystal,
 * MCP2542FD transceiver with STBY driven by INT0/GPIO0 (XSTBY). Written from datasheet DS20006027B.
 *
 * Bus: 500 kbps nominal, 2 Mbps data phase (only used by CAN-FD frames with BRS).
 * Controller runs in Normal CAN FD mode, which also sends/receives classic CAN 2.0 frames.
 *
 * RAM layout (2 KB message RAM, ~1 KB used):
 *   TXQ    8 x  8-byte payload  classic frames, sent lowest-ID first, 3 retransmission attempts
 *   FIFO1  TX 4 x 64-byte       CAN-FD frames (firmware relay)
 *   FIFO2  RX 16 x 8-byte       classic frames from the gauge (0x120-0x13F) and later the ECU
 *   FIFO3  RX 4 x 64-byte       CAN-FD frames (FW_ACK 0x142)
 *
 * Usage: the PA12 EXTI ISR only sets a flag; the task calls mcp_service() and then mcp_receive()
 * until it returns APP_ERR_EMPTY. nINT stays low while any RX FIFO is not empty, and the EXTI is
 * edge-triggered, so the task must drain completely and should also check the PA12 level every
 * ~10 ms as a fallback. All calls are task context (shares SPI1 with FRAM and flash).
 *
 * Bus-off recovery is automatic in the controller (CiBDIAG1.TXBOERR records it).
 * On a system error (SERRIF, e.g. SPI too fast) re-run mcp_init().
 */
#ifndef APP_MCP2518FD_H
#define APP_MCP2518FD_H

#include "../can/can_msgs.h"
#include "../port.h"

typedef struct {
    uint32_t id;      /* 11-bit (ext = false) or 29-bit */
    bool ext;
    bool fdf;         /* CAN-FD frame */
    bool brs;         /* bit-rate switch (FD only) */
    uint8_t len;      /* payload bytes: 0-8, or FD sizes 12/16/20/24/32/48/64 */
    uint8_t data[64];
} mcp_frame_t;

typedef struct {
    uint32_t int_flags;  /* last CiINT read */
    uint8_t tec;         /* transmit error counter */
    uint8_t rec;         /* receive error counter */
    bool bus_off;
    bool error_passive;
    uint32_t rx_overflows;
    uint32_t sys_errors;
    uint32_t ecc_errors;
    uint32_t bus_errors;
} mcp_status_t;

/* Reset, check oscillator and SPI, set up RAM/FIFOs/filters/bit timing/IO and go to Normal FD mode. */
app_status_t mcp_init(void);

/* Same as mcp_init but ends in internal loopback (bring-up test: frames sent are received locally). */
app_status_t mcp_init_loopback(void);

/* Queue a classic frame in the TXQ. APP_ERR if the queue is full (frame dropped). */
app_status_t mcp_send(const can_msg_t *m);

/* Queue an FD frame in FIFO1. */
app_status_t mcp_send_fd(const mcp_frame_t *f);

/* Pop one received frame (FIFO2 first, then FIFO3). APP_ERR_EMPTY if none. */
app_status_t mcp_receive(mcp_frame_t *f);

/* Read and clear interrupt causes, update error counters. Call when nINT is low (or periodically). */
app_status_t mcp_service(mcp_status_t *st);

/* Debug: raw register access (32-bit, little-endian). */
app_status_t mcp_read32(uint16_t addr, uint32_t *v);
app_status_t mcp_write32(uint16_t addr, uint32_t v);

/* FD length <-> DLC code. */
uint8_t mcp_len_to_dlc(uint8_t len);  /* rounds up to the next valid FD length */
uint8_t mcp_dlc_to_len(uint8_t dlc);

#endif /* APP_MCP2518FD_H */
