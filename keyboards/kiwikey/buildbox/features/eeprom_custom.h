#pragma once

/*
 * BuildBox's own settings, stored in the VIA "custom config" EEPROM block
 * (VIA_EEPROM_CUSTOM_CONFIG_ADDR, VIA_EEPROM_CUSTOM_CONFIG_SIZE bytes - config.h).
 * Everything that reads or writes that block goes through this module:
 *   eeprom_custom_load()     - once at boot (keyboard_post_init_kb(), buildbox.c)
 *   eeprom_custom_save()     - menu exit, VIA "save", tutorial finish, ...
 *   eeprom_custom_validate() - clamps every field into its valid range
 */

#include "quantum.h"
#include "eeprom.h"
#include "nvm_eeprom_via_internal.h"
#include "nvm_eeprom_eeconfig_internal.h"

// Size of the per-layer arrays below. Deliberately a fixed number, not
// DYNAMIC_KEYMAP_LAYER_COUNT: tying them to the layer count would shift every
// later field's EEPROM offset the moment the layer count changes. Raising this
// is a layout change (see EEPROM_CUSTOM_LAYOUT_VERSION).
#define EEPROM_CUSTOM_MAX_LAYERS 8
_Static_assert(DYNAMIC_KEYMAP_LAYER_COUNT <= EEPROM_CUSTOM_MAX_LAYERS, "DYNAMIC_KEYMAP_LAYER_COUNT exceeds EEPROM_CUSTOM_MAX_LAYERS - raise it (layout change)");

#define LAYER_COUNT_DEFAULT 4 // layers a new/reset keyboard has (the default keymap has this many)
#define LAYER_COUNT_MIN     1

// Stored in the struct's last byte and compared at boot (eeprom_custom_load()):
// a mismatch resets everything to eepdata_default. Bump it whenever
// the layout changes (a field added, removed, resized or moved), so a board with
// the old layout gets one clean reset instead of reading old bytes at new offsets.
// History: was a fixed "checksum = 7" sentinel, so 7 was the layout before 8.
// 8 added screensaver_idle_min and dial_hold_100ms; eeprom_custom_load() upgrades a version-7 block
// in place (keeps the user's settings) instead of resetting it.
// 9: the per-layer arrays grew from 4 to 8 entries and layer_count was added. This moved the keymap and the macro
// buffer too, so version 8 is upgraded by via_extra_storage_migrate() (features/via_extra.c), which runs before this
// block is read; a version-7 block is no longer upgraded (the board is reset to defaults).
// 10: layer_icon[] now holds the Papirus file number (1..108) instead of the 0-based pool index; same layout, so
// eeprom_custom_load() upgrades a version-9 block in place (every icon + 1).
#define EEPROM_CUSTOM_LAYOUT_VERSION 10

typedef struct {
	uint8_t active_layer;
	uint8_t display_bootanim;
	uint8_t display_timeout;
	uint8_t display_brightness;
	uint8_t lighting_layers; // 0 = OFF; 1 = ON
	uint8_t layer_hue[EEPROM_CUSTOM_MAX_LAYERS];
	uint8_t layer_sat[EEPROM_CUSTOM_MAX_LAYERS];
	uint8_t knob_effect;
	uint8_t knob_func;
	uint8_t theme_hue;
	uint8_t knob_sensitivity; // LOW/MEDIUM/HIGH index, see KNOB_SENSITIVITY_* and knob_sensitivity_step[] (sensors_handler.h)
	uint8_t unbox_tutorial;   // 1 = show the first-boot tutorial (display/widgets/tutorial.c), 0 = already shown/dismissed
	uint8_t screensaver_effect; // 0 = OFF, 1.. = selected effect; see SCREEN_SAVER_MAXITEMS/screen_saver_effect_list[] (display/widgets/qp_menu.h)
	uint8_t layer_icon[EEPROM_CUSTOM_MAX_LAYERS]; // Papirus file number (1..LAYER_ICON_POOL_COUNT) for layer_icon_pool_icon() (display/widgets/qp_widget_layer.c) - set from the web app (features/via_extra.c)
	uint8_t screensaver_idle_min; // minutes of no input before the screensaver starts, SCREENSAVER_IDLE_MIN_MIN..MAX - see screensaver_idle_ms()
	uint8_t dial_hold_100ms;      // how long Button 1 is held to open "DIAL SETTINGS", in 0.1 s units, DIAL_HOLD_MIN..MAX - see dial_settings_hold_ms()
	uint8_t layer_count;          // layers that exist right now, LAYER_COUNT_MIN..EEPROM_CUSTOM_MAX_LAYERS - see layer_active_count(); changed only by via_extra's SAVE
	// New fields go here, directly above layout_version - never in the middle (shifts every later field)
	uint8_t layout_version; // EEPROM_CUSTOM_LAYOUT_VERSION - must stay the last field
} eeprom_custom_t;

extern eeprom_custom_t       eepdata;          // live settings - read/written directly everywhere
extern const eeprom_custom_t eepdata_default;  // factory defaults (eeprom_custom.c)

// How many layers exist (the committed count - an add/remove the web app has not saved yet is not counted, see via_extra.c).
// Anything that wraps around the layers or checks "does this layer exist" uses this; arrays stay sized by
// DYNAMIC_KEYMAP_LAYER_COUNT / EEPROM_CUSTOM_MAX_LAYERS (the maximum).
static inline uint8_t layer_active_count(void) { return eepdata.layer_count; }

// User-changeable timeouts (VIA custom values id_screensaver_idle / id_dial_hold, see via_custom.h).
// Valid ranges are enforced by eeprom_custom_validate().
#define SCREENSAVER_IDLE_MIN_DEFAULT 10 // minutes
#define SCREENSAVER_IDLE_MIN_MIN     1
#define SCREENSAVER_IDLE_MIN_MAX     60
#define DIAL_HOLD_DEFAULT            30 // x 0.1 s = 3 s
#define DIAL_HOLD_MIN                5  // 0.5 s
#define DIAL_HOLD_MAX                50 // 5 s

// ms of no input before the screensaver kicks in (see qp_widget_screensaver.c)
static inline uint32_t screensaver_idle_ms(void) { return (uint32_t)eepdata.screensaver_idle_min * 60000UL; }
// ms Button 1 must be held on the idle screen to jump to "DIAL SETTINGS" (see qp_graphics.c)
static inline uint32_t dial_settings_hold_ms(void) { return (uint32_t)eepdata.dial_hold_100ms * 100UL; }

void eeprom_custom_load(void);     // read from EEPROM; reset to defaults on a layout_version mismatch; then validate
void eeprom_custom_save(void);     // write eepdata back (only changed bytes are actually written)
void eeprom_custom_reset(void);    // eepdata = defaults, and save
void eeprom_custom_save_active_layer(void); // write only eepdata.active_layer (other unsaved eepdata changes stay unsaved)
bool eeprom_custom_validate(void); // clamp every out-of-range field back to its default - returns true if anything changed
