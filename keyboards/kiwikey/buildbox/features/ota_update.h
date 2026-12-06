#pragma once
/*
 * In-firmware updater ("OTA" over USB, no bootloader drive and no driver).
 * The web page (webusb3/) sends a new firmware image over the VIA raw HID channel, the keyboard stages it in spare
 * flash, verifies it, and on request copies it over the running firmware and restarts.
 *
 * Wire protocol: webusb3/PROTOCOL.md. It rides on via_extra's channel (VIA_EXTRA_CMD 0xE0) with its own ops 0x80..0x86.
 *
 * This feature is self-contained so it can be removed in one step:
 *   - features/ota_update.c / .h  (this feature)
 *   - rules.mk: the "OTA UPDATE" block        (builds it in, defines OTA_UPDATE_ENABLE)
 *   - via_custom.c: the #ifdef OTA_UPDATE_ENABLE block at the top of via_command_kb()
 * Without OTA_UPDATE_ENABLE nothing of it is compiled.
 */

#include <stdint.h>
#include <stdbool.h>

#define OTA_PROTO_VERSION 1

#define OTA_OP_INFO   0x80
#define OTA_OP_BEGIN  0x81
#define OTA_OP_WRITE  0x82
#define OTA_OP_FINISH 0x83
#define OTA_OP_STATUS 0x84
#define OTA_OP_APPLY  0x85
#define OTA_OP_ABORT  0x86

// Status codes: 0x00..0x05 are via_extra's own (VIA_EXTRA_STATUS_*), these are new.
#define OTA_STATUS_BAD_STATE    0x10
#define OTA_STATUS_BAD_OFFSET   0x11
#define OTA_STATUS_TOO_BIG      0x12
#define OTA_STATUS_FLASH_ERROR  0x13
#define OTA_STATUS_CRC_MISMATCH 0x14

#define OTA_STATE_IDLE      0
#define OTA_STATE_RECEIVING 1
#define OTA_STATE_STAGED    2
#define OTA_STATE_APPLYING  3

// Flash layout (offsets from the start of flash, 0x10000000 in the address space):
//   [0 .. OTA_STAGING_OFFSET)                       running firmware (must stay below the staging area)
//   [OTA_STAGING_OFFSET .. emulated EEPROM)         staging area for the new image
//   [flash size - WEAR_LEVELING_BACKING_SIZE .. end) emulated EEPROM - never touched by the updater
// The flash size used is the chip's REAL size (JEDEC ID), not the pico-sdk's 2 MB assumption: on a 1 MB chip every
// address wraps around, which is why the staging area sits at 512 KB and not higher (it must work on a 1 MB chip too).
// Resulting maximum image: 512 KB on a 2 MB chip, 448 KB on a 1 MB chip (today's firmware is ~230 KB).
#define OTA_STAGING_OFFSET 0x80000u // 512 KB

/**
 * Handles one VIA raw HID packet. Returns true when it was an updater request (cmd 0xE0, op 0x80..0x86): the reply is
 * built in place in `data`, the caller must send it back (raw_hid_send) and not process the packet further.
 * Returns false for every other packet.
 */
bool ota_update_command(uint8_t *data, uint8_t length);

/**
 * True from the moment the reply to APPLY is sent until the keyboard restarts. Other features may use it to stop
 * writing to flash (EEPROM saves) or to show an "updating" screen. Optional.
 */
bool ota_update_applying(void);
