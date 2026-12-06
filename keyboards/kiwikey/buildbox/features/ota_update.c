#include "ota_update.h"

#if defined(OTA_UPDATE_ENABLE)

#include <string.h>
#include "quantum.h"
#include "deferred_exec.h"
#include "via_extra.h"

// pico-sdk: the same headers wear_leveling_rp2040_flash.c uses for the emulated EEPROM
#include "hardware/flash.h"
#include "hardware/sync.h"
#include "hardware/regs/addressmap.h"
#include "hardware/regs/watchdog.h"
#include "hardware/structs/watchdog.h"

// ---------------------------------------------------------------------------------------------------------------------
// Layout
// ---------------------------------------------------------------------------------------------------------------------

#define OTA_MAX_WRITE_BYTES 23 // 32-byte report - 3 header - 5 write header - 1 status byte
#define OTA_VIA_EXTRA_VER   1
#define OTA_STAGED_PTR      ((const uint8_t *)(XIP_BASE + OTA_STAGING_OFFSET))

_Static_assert(OTA_STAGING_OFFSET % FLASH_SECTOR_SIZE == 0, "staging area must be sector aligned");

extern uint8_t __flash_binary_end[]; // linker symbol: end of the running firmware in flash

// The REAL size of the flash chip, from its JEDEC ID (command 0x9F: manufacturer, type, capacity = log2 of the size).
// The pico-sdk size (PICO_FLASH_SIZE_BYTES, 2 MB) is only an assumption: on a smaller chip every address wraps around
// (aliases), so a write "past the end" would land on the firmware itself. 0 = unknown chip: the updater refuses to run.
static uint32_t ota_flash_size(void) {
	static uint32_t size = 0xFFFFFFFF; // not read yet
	if (size == 0xFFFFFFFF) {
		uint8_t  tx[4] = {0x9F, 0, 0, 0};
		uint8_t  rx[4] = {0};
		uint32_t irq   = save_and_disable_interrupts();
		flash_do_cmd(tx, rx, sizeof tx);
		restore_interrupts(irq);
		uint8_t capacity = rx[3];
		size             = (rx[1] != 0x00 && rx[1] != 0xFF && capacity >= 0x14 && capacity <= 0x18) ? (1u << capacity) : 0; // 1 MB .. 16 MB
	}
	return size;
}

// Largest image the staging area can take, or 0 when updating is not safe on this board.
// The staged image is copied over the running one starting at flash offset 0, so it must not be longer than the
// distance to the staging area, and the staging area must end before the emulated EEPROM, wherever that physically is.
static uint32_t ota_max_image(void) {
	uint32_t real = ota_flash_size();
	if (real == 0) return 0;
	uint32_t eeprom = (uint32_t)(PICO_FLASH_SIZE_BYTES) - (uint32_t)(WEAR_LEVELING_BACKING_SIZE); // where the EEPROM driver believes it is
	if (real < (uint32_t)(PICO_FLASH_SIZE_BYTES)) eeprom &= (real - 1);                           // smaller chip: the address wraps around
	if (eeprom <= OTA_STAGING_OFFSET) return 0;
	uint32_t room = eeprom - OTA_STAGING_OFFSET;
	return room < OTA_STAGING_OFFSET ? room : OTA_STAGING_OFFSET;
}

// ---------------------------------------------------------------------------------------------------------------------
// State
// ---------------------------------------------------------------------------------------------------------------------

static struct {
	uint8_t  state;
	uint32_t size;      // image size announced by BEGIN (multiple of 256)
	uint32_t crc;       // CRC-32 announced by BEGIN
	uint32_t next;      // next expected offset = bytes accepted so far
	uint16_t page_fill; // bytes waiting in page_buf
} ota;

static uint8_t page_buf[FLASH_PAGE_SIZE]; // assembles one page for programming, also the copy buffer while applying

// ---------------------------------------------------------------------------------------------------------------------
// Small helpers
// ---------------------------------------------------------------------------------------------------------------------

static uint32_t rd32(const uint8_t *p) {
	return (uint32_t)p[0] | ((uint32_t)p[1] << 8) | ((uint32_t)p[2] << 16) | ((uint32_t)p[3] << 24);
}

static void wr32(uint8_t *p, uint32_t v) {
	p[0] = v & 0xFF;
	p[1] = (v >> 8) & 0xFF;
	p[2] = (v >> 16) & 0xFF;
	p[3] = (v >> 24) & 0xFF;
}

// Standard CRC-32 (zlib / IEEE), nibble table: small, and fast enough (~230 KB in well under a second).
static uint32_t ota_crc32(const uint8_t *p, uint32_t n) {
	static const uint32_t t[16] = {
		0x00000000, 0x1DB71064, 0x3B6E20C8, 0x26D930AC, 0x76DC4190, 0x6B6B51F4, 0x4DB26158, 0x5005713C,
		0xEDB88320, 0xF00F9344, 0xD6D6A3E8, 0xCB61B38C, 0x9B64C2B0, 0x86D3D2D4, 0xA00AE278, 0xBDBDF21C};
	uint32_t crc = 0xFFFFFFFF;
	while (n--) {
		crc ^= *p++;
		crc = (crc >> 4) ^ t[crc & 0x0F];
		crc = (crc >> 4) ^ t[crc & 0x0F];
	}
	return ~crc;
}

// The RP2040 boot ROM only runs a program whose first 256 bytes end with this checksum (CRC-32/MPEG-2 of the first 252).
static uint32_t ota_boot2_crc(const uint8_t *p) {
	uint32_t crc = 0xFFFFFFFF;
	for (int i = 0; i < 252; i++) {
		crc ^= (uint32_t)p[i] << 24;
		for (int k = 0; k < 8; k++) crc = (crc & 0x80000000) ? (crc << 1) ^ 0x04C11DB7 : (crc << 1);
	}
	return crc;
}

// Is the staged image something the RP2040 can boot? (checked again right before applying)
static bool ota_image_bootable(uint32_t size) {
	const uint8_t *img = OTA_STAGED_PTR;
	if (ota_boot2_crc(img) != rd32(&img[252])) return false;
	uint32_t sp    = rd32(&img[256]);
	uint32_t reset = rd32(&img[260]) & ~1u;
	if (sp < 0x20000000 || sp > 0x20042000) return false;
	if (reset < XIP_BASE + 256 || reset >= XIP_BASE + size) return false;
	return true;
}

// The running firmware has to end below the staging area, or staging would overwrite it.
static bool ota_running_fits(void) {
	return (uint32_t)(uintptr_t)__flash_binary_end <= XIP_BASE + OTA_STAGING_OFFSET;
}

// ---------------------------------------------------------------------------------------------------------------------
// Staging (the old firmware keeps running; only the staging area is written)
// ---------------------------------------------------------------------------------------------------------------------

// Writes page_buf to staging offset `off` (a multiple of 256). The first page of every 4 KB sector erases that sector.
static bool ota_program_page(uint32_t off) {
	uint32_t flash_off = OTA_STAGING_OFFSET + off;
	uint32_t irq;
	if (off % FLASH_SECTOR_SIZE == 0) {
		irq = save_and_disable_interrupts();
		flash_range_erase(flash_off, FLASH_SECTOR_SIZE);
		restore_interrupts(irq);
	}
	irq = save_and_disable_interrupts();
	flash_range_program(flash_off, page_buf, FLASH_PAGE_SIZE);
	restore_interrupts(irq);
	return memcmp((const void *)(XIP_BASE + flash_off), page_buf, FLASH_PAGE_SIZE) == 0; // read back
}

// ---------------------------------------------------------------------------------------------------------------------
// Applying: copy the staged image over the running firmware, then restart.
// Everything between the first erase and the restart must run from RAM: the code in flash is being rewritten.
// The pico-sdk flash functions are RAM functions already; the page copy is written as a forced-inline volatile loop
// so that the compiler cannot turn it into a call to memcpy (which lives in flash).
//
// Power-loss safety: sector 0 (boot2 + vector table) is erased FIRST and written LAST. In between the boot2 checksum
// is invalid, so the boot ROM starts its USB bootloader (the RPI-RP2 drive) instead of running half a firmware.
//
// Read-back compare: before the boot page (page 0) is written, everything else that was just programmed is compared with
// the staged copy. If anything differs, page 0 is never written and the keyboard comes up as the RPI-RP2 drive instead of
// running a damaged firmware. Page 0 itself is compared right after it is written; if it differs, sector 0 is erased again.
// ---------------------------------------------------------------------------------------------------------------------

static inline __attribute__((always_inline)) void ota_copy_page_from_flash(uint32_t flash_off) {
	const volatile uint32_t *src = (const volatile uint32_t *)(XIP_BASE + flash_off);
	volatile uint32_t       *dst = (volatile uint32_t *)page_buf;
	for (int i = 0; i < FLASH_PAGE_SIZE / 4; i++) dst[i] = src[i];
}

// True when `bytes` bytes of flash at offset `a_off` equal those at `b_off` (both read through XIP). Same forced-inline
// volatile word loop as above: no call into flash-resident code (memcmp) while the flash is being rewritten.
static inline __attribute__((always_inline)) bool ota_flash_equal(uint32_t a_off, uint32_t b_off, uint32_t bytes) {
	const volatile uint32_t *a = (const volatile uint32_t *)(XIP_BASE + a_off);
	const volatile uint32_t *b = (const volatile uint32_t *)(XIP_BASE + b_off);
	for (uint32_t i = 0; i < bytes / 4; i++) {
		if (a[i] != b[i]) return false;
	}
	return true;
}

static void __no_inline_not_in_flash_func(ota_apply_ram)(uint32_t size) {
	const uint32_t pages = size / FLASH_PAGE_SIZE;
	const uint32_t first = pages < 16 ? pages : 16; // pages of sector 0

	(void)save_and_disable_interrupts(); // never restored, we reset below

	flash_range_erase(0, FLASH_SECTOR_SIZE); // boot2 is now invalid: a power cut from here on lands in the boot ROM

	for (uint32_t p = 16; p < pages; p++) { // sectors 1..N-1
		if (p % 16 == 0) flash_range_erase(p * FLASH_PAGE_SIZE, FLASH_SECTOR_SIZE);
		ota_copy_page_from_flash(OTA_STAGING_OFFSET + p * FLASH_PAGE_SIZE);
		flash_range_program(p * FLASH_PAGE_SIZE, page_buf, FLASH_PAGE_SIZE);
	}

	// Sector 0 last, and inside it page 0 (boot2, the only page the boot ROM validates) very last: until that page is
	// written the chip cannot boot, whatever else has been written. Vector table and code in pages 1..15 come first.
	for (uint32_t p = 1; p < first; p++) {
		ota_copy_page_from_flash(OTA_STAGING_OFFSET + p * FLASH_PAGE_SIZE);
		flash_range_program(p * FLASH_PAGE_SIZE, page_buf, FLASH_PAGE_SIZE);
	}

	// Read-back compare of everything but page 0. On a mismatch the boot page is not written: boot2 stays blank and the
	// boot ROM starts its USB bootloader (RPI-RP2) after the reset below.
	if (ota_flash_equal(FLASH_PAGE_SIZE, OTA_STAGING_OFFSET + FLASH_PAGE_SIZE, size - FLASH_PAGE_SIZE)) {
		ota_copy_page_from_flash(OTA_STAGING_OFFSET);
		flash_range_program(0, page_buf, FLASH_PAGE_SIZE); // the boot page, last
		if (!ota_flash_equal(0, OTA_STAGING_OFFSET, FLASH_PAGE_SIZE)) {
			flash_range_erase(0, FLASH_SECTOR_SIZE); // the boot page did not come out right: blank boot sector again
		}
	}

	hw_set_bits(&watchdog_hw->ctrl, WATCHDOG_CTRL_TRIGGER_BITS); // chip reset, the boot ROM starts the new firmware
	for (;;) {
	}
}

static uint32_t ota_apply_callback(uint32_t trigger_time, void *cb_arg) {
	ota_apply_ram(ota.size); // does not return
	return 0;
}

// ---------------------------------------------------------------------------------------------------------------------
// Protocol
// ---------------------------------------------------------------------------------------------------------------------

// The reply is the request echoed back, then the status byte at index 3 + nargs, then data (see PROTOCOL.md).
static bool ota_reply(uint8_t *d, uint8_t nargs, uint8_t status) {
	d[3 + nargs] = status;
	return true;
}

bool ota_update_applying(void) {
	return ota.state == OTA_STATE_APPLYING;
}

bool ota_update_command(uint8_t *d, uint8_t length) {
	if (length < 32 || d[0] != VIA_EXTRA_CMD || d[2] < OTA_OP_INFO || d[2] > OTA_OP_ABORT) return false;
	if (d[1] != OTA_VIA_EXTRA_VER) return ota_reply(d, 0, VIA_EXTRA_STATUS_UNSUPPORTED_VERSION);

	switch (d[2]) {
		case OTA_OP_INFO: {
			bool     fits = ota_running_fits();
			uint32_t kb   = ota_flash_size() / 1024; // the chip's real size, 0 if its ID is not recognised
			memset(&d[4], 0, 32 - 4);
			d[4] = OTA_PROTO_VERSION;
			d[5] = ota.state;
			wr32(&d[6], fits ? ota_max_image() : 0); // 0 = updating is not possible/safe here (no room, or unknown chip)
			d[10] = OTA_MAX_WRITE_BYTES;
			d[11] = kb & 0xFF;
			d[12] = (kb >> 8) & 0xFF;
			return ota_reply(d, 0, VIA_EXTRA_STATUS_OK);
		}

		case OTA_OP_BEGIN: { // size u32, crc32 u32
			if (ota.state == OTA_STATE_APPLYING) return ota_reply(d, 8, OTA_STATUS_BAD_STATE);
			uint32_t size = rd32(&d[3]);
			if (size < 512 || size % FLASH_PAGE_SIZE != 0) return ota_reply(d, 8, VIA_EXTRA_STATUS_BAD_ARGS);
			if (size > ota_max_image() || !ota_running_fits()) return ota_reply(d, 8, OTA_STATUS_TOO_BIG);
			ota.size      = size;
			ota.crc       = rd32(&d[7]);
			ota.next      = 0;
			ota.page_fill = 0;
			ota.state     = OTA_STATE_RECEIVING;
			return ota_reply(d, 8, VIA_EXTRA_STATUS_OK);
		}

		case OTA_OP_WRITE: { // offset u32, len u8, data[len]
			uint8_t len = d[7];
			if (len == 0 || len > OTA_MAX_WRITE_BYTES) return ota_reply(d, 5, VIA_EXTRA_STATUS_BAD_ARGS);
			uint8_t nargs = 5 + len;
			if (ota.state != OTA_STATE_RECEIVING) return ota_reply(d, nargs, OTA_STATUS_BAD_STATE);
			uint32_t offset = rd32(&d[3]);
			if (offset + len <= ota.next) return ota_reply(d, nargs, VIA_EXTRA_STATUS_OK); // repeat of data we already have
			if (offset != ota.next) return ota_reply(d, nargs, OTA_STATUS_BAD_OFFSET);
			if (offset + len > ota.size) return ota_reply(d, nargs, OTA_STATUS_TOO_BIG);
			for (uint8_t i = 0; i < len; i++) {
				page_buf[ota.page_fill++] = d[8 + i];
				ota.next++;
				if (ota.page_fill == FLASH_PAGE_SIZE) {
					bool ok       = ota_program_page(ota.next - FLASH_PAGE_SIZE);
					ota.page_fill = 0;
					if (!ok) {
						ota.state = OTA_STATE_IDLE; // start over
						return ota_reply(d, nargs, OTA_STATUS_FLASH_ERROR);
					}
				}
			}
			return ota_reply(d, nargs, VIA_EXTRA_STATUS_OK);
		}

		case OTA_OP_FINISH: {
			if (ota.state != OTA_STATE_RECEIVING && ota.state != OTA_STATE_STAGED) return ota_reply(d, 0, OTA_STATUS_BAD_STATE);
			if (ota.next != ota.size || ota.page_fill != 0) return ota_reply(d, 0, OTA_STATUS_BAD_OFFSET);
			uint32_t crc = ota_crc32(OTA_STAGED_PTR, ota.size);
			memset(&d[4], 0, 32 - 4);
			wr32(&d[4], crc);
			if (crc != ota.crc) return ota_reply(d, 0, OTA_STATUS_CRC_MISMATCH);
			if (!ota_image_bootable(ota.size)) return ota_reply(d, 0, VIA_EXTRA_STATUS_BAD_ARGS); // not a firmware the RP2040 can boot
			ota.state = OTA_STATE_STAGED;
			return ota_reply(d, 0, VIA_EXTRA_STATUS_OK);
		}

		case OTA_OP_STATUS:
			memset(&d[4], 0, 32 - 4);
			d[4] = ota.state;
			wr32(&d[5], ota.next);
			return ota_reply(d, 0, VIA_EXTRA_STATUS_OK);

		case OTA_OP_APPLY: { // size u32, 0xA5, 0x5A
			if (ota.state != OTA_STATE_STAGED) return ota_reply(d, 6, OTA_STATUS_BAD_STATE);
			if (rd32(&d[3]) != ota.size || d[7] != 0xA5 || d[8] != 0x5A) return ota_reply(d, 6, VIA_EXTRA_STATUS_BAD_ARGS);
			// Last checks before the running firmware is overwritten
			if (ota_crc32(OTA_STAGED_PTR, ota.size) != ota.crc || !ota_image_bootable(ota.size)) {
				ota.state = OTA_STATE_IDLE;
				return ota_reply(d, 6, OTA_STATUS_CRC_MISMATCH);
			}
			ota.state = OTA_STATE_APPLYING;
			if (defer_exec(200, ota_apply_callback, NULL) == INVALID_DEFERRED_TOKEN) { // let the reply go out first
				ota.state = OTA_STATE_STAGED;
				return ota_reply(d, 6, VIA_EXTRA_STATUS_BUSY);
			}
			return ota_reply(d, 6, VIA_EXTRA_STATUS_OK);
		}

		case OTA_OP_ABORT:
			if (ota.state == OTA_STATE_APPLYING) return ota_reply(d, 0, OTA_STATUS_BAD_STATE);
			ota.state     = OTA_STATE_IDLE;
			ota.size      = 0;
			ota.next      = 0;
			ota.page_fill = 0;
			return ota_reply(d, 0, VIA_EXTRA_STATUS_OK);
	}
	return false;
}

#else // !OTA_UPDATE_ENABLE: the feature is compiled out

bool ota_update_command(uint8_t *data, uint8_t length) {
	return false;
}

bool ota_update_applying(void) {
	return false;
}

#endif // defined(OTA_UPDATE_ENABLE)
