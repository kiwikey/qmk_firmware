#include "buildbox.h"

#include <qp.h>
#include "via.h"
#include "keymap_introspection.h" // keycode_at_keymap_location()
#include "print.h"
#include "sensor/sensors_handler.h"
#include "features/eeprom_custom.h"
#include "features/knob_custom.h"
#include "features/via_extra.h"

#if defined(QUANTUM_PAINTER_ENABLE)
	#include "display/defines.h"
	#include "display/qp_graphics.h"
	#include "display/qp_includes.h"
	#include "display/qp_custom_api.h"
	#include "display/widgets/qp_widget_matrix.h"
	#include "display/widgets/qp_widget_layer.h"
	#include "display/widgets/qp_widget_knob.h"
	#include "display/widgets/qp_menu.h"
	#include "display/widgets/qp_widget_breakout.h"
	#include "display/widgets/qp_widget_screensaver.h"
	#include "display/widgets/tutorial.h"
#endif // defined(QUANTUM_PAINTER_ENABLE)

// QMK calls this first thing in via_init() (keyboard_init(), long before keyboard_post_init_kb()), before it checks
// its own EEPROM magic and maybe resets the keymap and macros.
void via_init_kb(void) {
	via_extra_storage_migrate(); // a board last flashed with 4 layers has its keymap/macros/settings moved to the 8-layer layout (one time)
}

void keyboard_post_init_kb(void) {

	eeprom_custom_load(); // BuildBox's own settings (eepdata) - refer to 'eeprom_custom.h' for detail
	via_extra_init();           // layer names - before the display is drawn (keyboard_post_init_display() below)

	// Runs before the display exists - layer_state_set_kb() skips drawing until
	// display_ready, and ui_refresh() later draws this layer from the start.
	layer_move(eepdata.active_layer);

	keyboard_post_init_sensors_handler();
	keyboard_post_init_display();

	#if defined(BACKLIGHT_ENABLE)
		backlight_enable(); // TFT backlight - after display init, so the panel is already showing a clean frame
		// eepdata.display_brightness is the one saved copy of the LCD brightness -
		// every backlight call in this firmware is _noeeprom, so QMK's own backlight
		// EEPROM level (only written by VIA's built-in brightness "save") is just
		// overridden here at boot.
		backlight_level_noeeprom(eepdata.display_brightness);
	#endif // defined(BACKLIGHT_ENABLE)

	keyboard_post_init_user();
}

void housekeeping_task_kb(void) {
	if (ui_get_mode() != UI_MODE_BOOT) { // all housekeeping waits for the boot animation
		housekeeping_task_display();
		housekeeping_task_sensors_handler();
		housekeeping_task_breakout();
		housekeeping_task_screensaver();
	}
	housekeeping_task_user();
}

bool process_record_kb(uint16_t keycode, keyrecord_t *record) {
	if (!process_record_display(keycode, record)) {
		return false;
	}
	if (!process_record_user(keycode, record)) {
		return false;
	}

	// Shortcut keycodes offered in VIA's "customKeycodes" (buildbox_via.json) - sent on press
	uint16_t shortcut = KC_NO;
	switch (keycode) {
		case KC_WIN_CUT:     shortcut = LCTL(KC_X);       break;
		case KC_WIN_COPY:    shortcut = LCTL(KC_C);       break;
		case KC_WIN_PASTE:   shortcut = LCTL(KC_V);       break;
		case KC_WIN_DESKTOP: shortcut = LGUI(KC_D);       break;
		case KC_WIN_SNIP:    shortcut = LGUI(LSFT(KC_S)); break;
		case KC_MAC_CUT:     shortcut = LGUI(KC_X);       break;
		case KC_MAC_COPY:    shortcut = LGUI(KC_C);       break;
		case KC_MAC_PASTE:   shortcut = LGUI(KC_V);       break;
		default:             return true;
	}
	if (record->event.pressed) {
		tap_code16(shortcut);
	}
	return false;
}

// The 2 buttons below the screen (the last matrix row, columns 0 and 1) change layers and open the menu, so they must work
// on EVERY layer. A layer added in the customized VIA app starts out blank, and a blank (KC_NO) button there would leave
// the keyboard stuck on that layer. So a KC_NO on a button position means its own function. (KC_TRNS needs no help: it falls
// through to a lower layer, and layers 0-3 of the default keymap have the buttons.) Otherwise this is QMK's own lookup.
uint16_t keymap_key_to_keycode(uint8_t layer, keypos_t key) {
	uint16_t keycode = KC_NO;
	if (key.row < MATRIX_ROWS && key.col < MATRIX_COLS) {
		keycode = keycode_at_keymap_location(layer, key.row, key.col);
	}
	if (keycode == KC_NO && key.row == MATRIX_ROWS - 1 && key.col < 2) {
		keycode = KC_BUTTON_1 + key.col; // KC_BUTTON_2 follows KC_BUTTON_1 (buildbox.h)
	}
	return keycode;
}

/*** The keyboard starts on the layer it was last on (eepdata.active_layer, applied in keyboard_post_init_kb()).
	A layer change is saved LAYER_SAVE_DELAY_MS after the layers stop changing, and only while no key is held, so
	a layer that is only on while a key is held down (MO(), LT()) is not saved, and quick switching costs no writes.
	While a layer add/remove is staged, the layer numbers are about to change: SAVE (layer_edit_commit()) sets it then.
***/
#define LAYER_SAVE_DELAY_MS 3000
static deferred_token layer_save_token = INVALID_DEFERRED_TOKEN;

static bool any_key_held(void) {
	for (uint8_t row = 0; row < MATRIX_ROWS; row++) {
		if (matrix_get_row(row)) return true;
	}
	return false;
}

static uint32_t layer_save_callback(uint32_t trigger_time, void *cb_arg) {
	if (any_key_held()) return LAYER_SAVE_DELAY_MS; // try again later
	layer_save_token = INVALID_DEFERRED_TOKEN;
	uint8_t layer = get_highest_layer(layer_state);
	if (!via_extra_layer_edit_pending() && layer < layer_active_count() && layer != eepdata.active_layer) {
		eepdata.active_layer = layer;
		eeprom_custom_save_active_layer();
	}
	return 0;
}

static void layer_save_later(void) {
	if (layer_save_token == INVALID_DEFERRED_TOKEN || !extend_deferred_exec(layer_save_token, LAYER_SAVE_DELAY_MS)) {
		layer_save_token = defer_exec(LAYER_SAVE_DELAY_MS, layer_save_callback, NULL);
	}
}

layer_state_t layer_state_set_kb(layer_state_t state) {
	state = layer_state_set_user(state);

	// Only the layers that exist can be active: a key that goes to a removed (or never added) layer, e.g. MO(6) with 4 layers,
	// does nothing instead of switching to a layer whose keys are all blank
	state &= ((layer_state_t)1 << layer_active_count()) - 1;

	layer_save_later();

	// Only redraw the layer/matrix widgets while the idle screen is actually
	// showing (see ui_idle_screen_visible(), qp_graphics.c) - e.g. VIA's "Active
	// Layer" dropdown can change the layer while the menu/Breakout/tutorial/
	// screensaver is up, and must not draw over it. Also false before the display
	// exists (keyboard_post_init_kb()'s layer_move() runs before display init).
	uint8_t layer = get_highest_layer(state);
	if (ui_idle_screen_visible() && layer < layer_active_count()) {
		widget_layer_render_layername(layer, WIDGET_LAYER_POSX, WIDGET_LAYER_POSY);
		widget_layer_render_navigation(layer);
		widget_matrix_keymap_render(layer);
	}
	return state;
}

bool rgb_matrix_indicators_advanced_kb(uint8_t led_min, uint8_t led_max) { // Lighting Layers
	if (!rgb_matrix_indicators_advanced_user(led_min, led_max)) {
		return false;
	}

	uint8_t layer = get_highest_layer(layer_state|default_layer_state); // same layer pick as knob_effect() (knob_custom.c)
	if (eepdata.lighting_layers != 0 && layer < layer_active_count()) { // If Lighting Layers is off, there's nothing to do here
		HSV hsv = {
			eepdata.layer_hue[layer],
			eepdata.layer_sat[layer],
			rgb_matrix_get_val() // VAL = current RGBMatrix's brightness
		};
		if (hsv.s == 0) hsv.v = 0;
		RGB rgb = hsv_to_rgb(hsv);

		for (uint8_t i = led_min; i < led_max; i++) {
			if (HAS_FLAGS(g_led_config.flags[i], LED_FLAG_INDICATOR)) {
				rgb_matrix_set_color(i, rgb.r, rgb.g, rgb.b);
			}
		}
	}

	knob_effect(); // independent of Lighting Layers; runs last so it wins on the ring LEDs

	return false;
}

// QMK calls suspend_power_down_kb() over and over (about every 17 ms) for as long as the host is
// suspended, not once - so the panel's "display off" command is sent only on the first call.
static bool display_suspended = false;

void suspend_power_down_kb(void) {
	if (!display_suspended) {
		qp_power(bb_display, false);
		display_suspended = true;
	}
	suspend_power_down_user();
}

void suspend_wakeup_init_kb(void) {
	qp_power(bb_display, true);
	display_suspended = false;
	#if defined(BACKLIGHT_ENABLE)
		// QMK's own resume (suspend_wakeup_init_quantum()) has just restored the
		// backlight from its saved level - re-apply ours, so the panel stays dark
		// if the LCD Timeout had already put it to sleep (display_is_asleep()).
		backlight_level_noeeprom(display_is_asleep() ? 0 : eepdata.display_brightness);
	#endif // defined(BACKLIGHT_ENABLE)
	suspend_wakeup_init_user();
}