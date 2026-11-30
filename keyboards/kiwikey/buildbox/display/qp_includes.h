#pragma once

#include "quantum.h"
#include <qp.h>

/* FONTS */
	extern painter_font_handle_t thintel32;
	extern painter_font_handle_t font_oled;         // line_height =  8, width = 6
	extern painter_font_handle_t nanoplex16;
	extern painter_font_handle_t nanoplex32;
	extern painter_font_handle_t font16;

/* ICONS */
	extern painter_image_handle_t ico32_brightness;
	extern painter_image_handle_t ico16_arrow_up;   // All arrow icons are
	extern painter_image_handle_t ico16_arrow_down; // color inverted BLACK <-> WHITE
	extern painter_image_handle_t ico16_arrow_right;
	extern painter_image_handle_t ico12_arrow_left;
	extern painter_image_handle_t ico12_arrow_right;
	extern painter_image_handle_t ico22_gear;

	// Papirus 22x22 set, 103 icons: pap_<id> handles (pap_001_text_editor ... pap_103_retroarch), see qp_icons_papirus.def
	#include "qp_icons_papirus.h"

/* IMAGES & ANIMATIONS */
	extern painter_image_handle_t gif_bootup01; // only loaded while the boot animation plays (qp_graphics.c) - NULL otherwise
	extern painter_image_handle_t img_knob;
	extern painter_image_handle_t img_qr_inputzen_bb; // 120x120 QR code
	extern painter_image_handle_t img_qr_keygarden;   // 120x120 QR code
	extern deferred_token         bb_boot_anim;

void qp_init_load_files(void);
bool qp_all_files_loaded(void); // false if any font/image failed to load (logged via dprintf) - see qp_includes.c
