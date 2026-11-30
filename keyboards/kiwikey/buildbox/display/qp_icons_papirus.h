#pragma once

#include <qp.h>

// Papirus 22x22 icon set (display/resources/icons/papirus_set_22x22/): one resident painter_image_handle_t per icon,
// named pap_<id> (pap_001_text_editor, pap_012_mail, ... pap_103_retroarch), loaded by qp_init_load_files() (qp_includes.c).
// The full list is in qp_icons_papirus.def. Not wired into the layer icon pool (qp_widget_layer.c) - that is a separate choice.

#define PAP_ICON(id) extern painter_image_handle_t pap_##id;
#include "qp_icons_papirus.def"
#undef PAP_ICON

#define PAPIRUS_ICON_COUNT 103 // QUANTUM_PAINTER_NUM_IMAGES (config.h) must cover these as well
