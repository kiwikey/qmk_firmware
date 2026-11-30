#if defined(QUANTUM_PAINTER_ENABLE)

#include <qp.h>
#include "debug.h" // dprintf()
#include "qp_includes.h"

/* FONTS */
	#include "resources/fonts/thintel32.qff.h"
	#include "resources/fonts/font_oled.qff.h"
	#include "resources/fonts/nanoplex16.qff.h"
	#include "resources/fonts/nanoplex32.qff.h"
	#include "resources/fonts/font16.qff.h"
	painter_font_handle_t  thintel32;
	painter_font_handle_t  font_oled;
	painter_font_handle_t  nanoplex16;
	painter_font_handle_t  nanoplex32;
	painter_font_handle_t  font16;

/* ICONS */
	#include "resources/icons/ico32_brightness.qgf.h"
	#include "resources/icons/ico16_arrow_up.qgf.h"
	#include "resources/icons/ico16_arrow_down.qgf.h"
	#include "resources/icons/ico16_arrow_right.qgf.h"
	#include "resources/icons/ico12_arrow_left.qgf.h"
	#include "resources/icons/ico12_arrow_right.qgf.h"
	#include "resources/icons/ico22_gear.qgf.h"

	// Papirus 22x22 set (display/resources/icons/papirus_set_22x22/, list in qp_icons_papirus.def)
	#include "qp_icons_papirus_data.h"
	painter_image_handle_t ico32_brightness;
	painter_image_handle_t ico16_arrow_up;
	painter_image_handle_t ico16_arrow_down;
	painter_image_handle_t ico16_arrow_right;
	painter_image_handle_t ico12_arrow_left;
	painter_image_handle_t ico12_arrow_right;
	painter_image_handle_t ico22_gear;

	// Papirus 22x22 set: one handle pap_<id> per entry of qp_icons_papirus.def
	#define PAP_ICON(id) painter_image_handle_t pap_##id;
	#include "qp_icons_papirus.def"
	#undef PAP_ICON

/* IMAGES & ANIMATIONS */
	#include "resources/graphics/knob.qgf.h"
	#include "resources/graphics/qr_inputzen_bb_120px.qgf.h"
	#include "resources/graphics/qr_keygarden_120px.qgf.h"
	painter_image_handle_t gif_bootup01;
	painter_image_handle_t img_knob;
	painter_image_handle_t img_qr_inputzen_bb;
	painter_image_handle_t img_qr_keygarden;
	deferred_token         bb_boot_anim;

// Every font/image is loaded once here and kept resident. qp_load_*_mem() returns
// NULL when the data is invalid or QP's fixed pool is full (QUANTUM_PAINTER_NUM_FONTS/
// QUANTUM_PAINTER_NUM_IMAGES in config.h) - log which one, and count it, instead of
// failing silently. QP's own draw calls ignore a NULL handle, but code that reads
// ->width/->height/->line_height directly must check it (see qp_all_files_loaded()).
static uint8_t qp_load_failures = 0;

#define QP_LOAD_FONT(handle, data) do { \
		handle = qp_load_font_mem(data); \
		if (!handle) { qp_load_failures++; dprintf("qp_init_load_files: font " #data " failed to load\n"); } \
	} while (0)

#define QP_LOAD_IMAGE(handle, data) do { \
		handle = qp_load_image_mem(data); \
		if (!handle) { qp_load_failures++; dprintf("qp_init_load_files: image " #data " failed to load - QUANTUM_PAINTER_NUM_IMAGES too small?\n"); } \
	} while (0)

bool qp_all_files_loaded(void) {
	return qp_load_failures == 0;
}

void qp_init_load_files(void) {
	qp_load_failures = 0;
	/* FONTS */
		QP_LOAD_FONT(thintel32,         font_thintel32);
		QP_LOAD_FONT(font_oled,         font_oled_font);
		QP_LOAD_FONT(nanoplex16,        font_nanoplex16);
		QP_LOAD_FONT(nanoplex32,        font_nanoplex32);
		QP_LOAD_FONT(font16,            font_font16);

	/* ICONS */
		QP_LOAD_IMAGE(ico32_brightness,  gfx_ico32_brightness);
		QP_LOAD_IMAGE(ico16_arrow_up,    gfx_ico16_arrow_up);
		QP_LOAD_IMAGE(ico16_arrow_down,  gfx_ico16_arrow_down);
		QP_LOAD_IMAGE(ico16_arrow_right, gfx_ico16_arrow_right);
		QP_LOAD_IMAGE(ico12_arrow_left,  gfx_ico12_arrow_left);
		QP_LOAD_IMAGE(ico12_arrow_right, gfx_ico12_arrow_right);
		QP_LOAD_IMAGE(ico22_gear,        gfx_ico22_gear);

		// Papirus 22x22 set: pap_<id> <- gfx_<id>
		#define PAP_ICON(id) QP_LOAD_IMAGE(pap_##id, gfx_##id);
		#include "qp_icons_papirus.def"
		#undef PAP_ICON

	/* IMAGES & ANIMATIONS */
		// gif_bootup01 is NOT loaded here - keyboard_post_init_display() (qp_graphics.c) loads it on demand and closes it after the boot animation
		QP_LOAD_IMAGE(img_knob,          gfx_knob);
		QP_LOAD_IMAGE(img_qr_inputzen_bb, gfx_qr_inputzen_bb_120px);
		QP_LOAD_IMAGE(img_qr_keygarden,   gfx_qr_keygarden_120px);
}

#endif // defined(QUANTUM_PAINTER_ENABLE)
