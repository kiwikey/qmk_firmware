#if defined(QUANTUM_PAINTER_ENABLE)

#include "quantum.h"
#include "qp_widget_layer.h"

#include "features/eeprom_custom.h"
#include "features/via_extra.h"
#include "display/qp_graphics.h"
#include "display/qp_includes.h"
#include "display/qp_custom_api.h"
#include "display/defines.h"

// Built-in names by position. Layers 4-7 only exist once added in the customized VIA app, where they can be renamed.
const char * const layer_names[] = {
	"Default",
	"Media",
	"Mouse",
	"RGB LED",
	"Layer 4",
	"Layer 5",
	"Layer 6",
	"Layer 7"
};
_Static_assert(sizeof(layer_names) / sizeof(layer_names[0]) == (DYNAMIC_KEYMAP_LAYER_COUNT), "layer_names must have exactly DYNAMIC_KEYMAP_LAYER_COUNT entries");


void widget_layer_init(void) {
	widget_layer_render_layername(get_highest_layer(layer_state), WIDGET_LAYER_POSX, WIDGET_LAYER_POSY);

	// WIDGET_LAYER_NAV_POSX2 and widget_layer_render_navigation() read the arrows'
	// ->width directly - skip the whole nav row if either failed to load (qp_includes.c)
	if (!ico12_arrow_left || !ico12_arrow_right) return;

	qp_drawimage_recolor(bb_display,
						WIDGET_LAYER_NAV_POSX1,
						WIDGET_LAYER_NAV_POSY1,
						ico12_arrow_left, GLOBAL_BG_COLOR, HSV_WHITE);
	qp_drawimage_recolor(bb_display,
						WIDGET_LAYER_NAV_POSX2,
						WIDGET_LAYER_NAV_POSY2,
						ico12_arrow_right, GLOBAL_BG_COLOR, HSV_WHITE);
	widget_layer_render_navigation(get_highest_layer(layer_state));
}

void widget_layer_render_layername(uint8_t layer, uint16_t posx, uint16_t posy) { // BIG LAYER NAME
	if (layer >= DYNAMIC_KEYMAP_LAYER_COUNT) return; // no layer_names[] entry for it

	// Layer's name background
	bb_roundrect(bb_display,
				posx,
				posy,
				posx + WIDGET_MATRIX_WIDTH,
				posy + WIDGET_LAYER_HEIGHT,
				WIDGET_LAYER_BG, true,
				WIDGET_LAYER_CORNER, true, true
				);
	char layer_name_upper[16];
	to_uppercase(via_extra_layer_name(layer), layer_name_upper, sizeof(layer_name_upper));
	bb_drawtext_recolor_center(bb_display,
							   posx + WIDGET_LAYER_WIDTH/2,
							   posy + WIDGET_LAYER_HEIGHT/2 +2,
							   WIDGET_LAYER_FONT,
							   layer_name_upper,
							   WIDGET_LAYER_TEXT,
							   WIDGET_LAYER_BG);

	// Chosen icon for this layer, next to the name text but still inside the box -
	// set from the web app (features/via_extra.c) and persisted in eepdata.layer_icon[].
	painter_image_handle_t icon = layer_icon_pool_icon(layer_icon_get_choice(layer));
	if (icon) { // NULL if it failed to load (qp_includes.c) - its height is read directly below
		qp_drawimage(bb_display,
		             posx + WIDGET_LAYER_ICON_PADDING,
		             posy + (WIDGET_LAYER_HEIGHT - icon->height)/2 +1,
		             icon);
	}
}

// The pool is the Papirus 22x22 set (display/resources/icons/papirus_set_22x22/, list in qp_icons_papirus.def, handles
// pap_<id> from qp_includes.c) in file order: the number stored per layer = protocol icon id = file number (1..108).
// The table holds the ADDRESSES of the handles (constant, so it lives in flash); the handles themselves are
// filled in by qp_init_load_files() - hence the dereference below.
painter_image_handle_t layer_icon_pool_icon(uint8_t file_number) { // Papirus file number 1..LAYER_ICON_POOL_COUNT (0 or above: wraps)
	uint8_t pool_index = file_number ? file_number - 1 : 0;
	#define PAP_ICON(id) &pap_##id,
	static painter_image_handle_t *const pool[] = {
		#include "display/qp_icons_papirus.def"
	};
	#undef PAP_ICON
	_Static_assert(sizeof(pool) / sizeof(pool[0]) == LAYER_ICON_POOL_COUNT, "pool[] must have exactly LAYER_ICON_POOL_COUNT icons");
	return *pool[pool_index % LAYER_ICON_POOL_COUNT];
}

// Per-layer chosen icon (Papirus file number) - backed by eepdata.layer_icon[] (features/
// eeprom_custom.h), so it survives a reboot like every other setting.
uint8_t layer_icon_get_choice(uint8_t layer) {
	return eepdata.layer_icon[layer % DYNAMIC_KEYMAP_LAYER_COUNT];
}

// The previous/next-layer names sit in the narrow strip right of the big box. A custom name can be wider
// than it, so draw only as many of its first characters as fit in 'max_width' pixels (the stored name is untouched).
static const char *layer_name_clipped(const char *name, uint16_t max_width, char *out, size_t out_size) {
	size_t len = strnlen(name, out_size - 1);
	memcpy(out, name, len);
	out[len] = '\0';
	while (len > 0 && qp_textwidth(WIDGET_LAYER_NAV_FONT, out) > max_width) {
		out[--len] = '\0';
	}
	return out;
}

void widget_layer_render_navigation(uint8_t layer) {
	uint8_t prev_layer;
	uint8_t next_layer;

	if (layer >= layer_active_count()) return; // not an existing layer
	if (!ico12_arrow_left || !ico12_arrow_right) return; // their ->width is read below - NULL if they failed to load (qp_includes.c)

	if (layer <= 0) // layer 0
		prev_layer = layer_active_count()-1;
	else prev_layer = layer - 1;

	if (layer >= layer_active_count()-1) // last layer
		next_layer = 0;
	else next_layer = layer + 1;

	uint16_t textnav1_posx = WIDGET_LAYER_NAV_POSX1 + ico12_arrow_left->width + 5;
	char     prev_name[17]; // longest custom name (16-byte field) + NUL
	char     next_name[17];
	layer_name_clipped(via_extra_layer_name(prev_layer), DISPLAY_WIDTH - textnav1_posx,                  prev_name, sizeof(prev_name));
	layer_name_clipped(via_extra_layer_name(next_layer), WIDGET_LAYER_NAV_POSX2 - 5 - textnav1_posx,     next_name, sizeof(next_name));
	uint16_t textnav2_posx = WIDGET_LAYER_NAV_POSX2 - qp_textwidth(WIDGET_LAYER_NAV_FONT, next_name) - 5;

	qp_rect(bb_display,
			textnav1_posx,
			WIDGET_LAYER_NAV_POSY1 -2,
			DISPLAY_WIDTH - 1,
			WIDGET_LAYER_NAV_POSY1 + WIDGET_LAYER_NAV_FONT->line_height,
			GLOBAL_BG_COLOR, true
	);
	qp_rect(bb_display,
			textnav1_posx,
			WIDGET_LAYER_NAV_POSY2 -2,
			WIDGET_LAYER_NAV_POSX2 - 5,
			WIDGET_LAYER_NAV_POSY2 + WIDGET_LAYER_NAV_FONT->line_height,
			GLOBAL_BG_COLOR, true
	);

	qp_drawtext_recolor(bb_display,
						textnav1_posx,
						WIDGET_LAYER_NAV_POSY1 -2, // Better alignment
						WIDGET_LAYER_NAV_FONT,
						prev_name,
						HSV_CYAN,
						GLOBAL_BG_COLOR);
	qp_drawtext_recolor(bb_display,
						textnav2_posx,
						WIDGET_LAYER_NAV_POSY2 -2, // Better alignment
						WIDGET_LAYER_NAV_FONT,
						next_name,
						HSV_CYAN,
						GLOBAL_BG_COLOR);
}

#endif // defined(QUANTUM_PAINTER_ENABLE)
