/* fake_port.h - test controls for fake_port.c */
#ifndef FAKE_PORT_H
#define FAKE_PORT_H

#include "../app/port.h"

extern uint8_t g_fram[32768];
extern uint32_t g_fake_ms;
extern int g_fram_fail_reads;
extern long g_fram_write_limit;

void fake_port_reset(void);

extern uint8_t g_mcp[4096];
extern uint32_t g_mcp_writes;
extern bool g_mcp_loopback;
void fake_mcp_reset(void);

extern uint8_t g_flash[16u * 1024u * 1024u];
extern long g_flash_bad_addr;
extern bool g_flash_busy;
extern int g_flash_fail_xfers;
void fake_flash_reset(void);

#endif
