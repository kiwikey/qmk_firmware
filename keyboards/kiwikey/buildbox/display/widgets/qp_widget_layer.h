#pragma once

#include "quantum.h"
#include <qp.h>
#include "display/defines.h"
#include "display/qp_includes.h" // ico12_arrow_right, used by WIDGET_LAYER_NAV_POSX2
#include "widget_layout.h"       // WIDGET_LAYER_POSX/POSY/WIDTH/HEIGHT, shared with the keymap grid

#define WIDGET_LAYER_CORNER    5

#define WIDGET_LAYER_TEXT         HSV_BLACK
#define WIDGET_LAYER_BG           HSV_WHITE

#define WIDGET_LAYER_ICON_PADDING 6  // gap between the per-layer icon and the box's right edge

#define WIDGET_LAYER_NAV_PADDING  15
#define WIDGET_LAYER_NAV_POSX1    (WIDGET_LAYER_POSX + WIDGET_LAYER_WIDTH + WIDGET_LAYER_NAV_PADDING)
#define WIDGET_LAYER_NAV_POSY1    200
#define WIDGET_LAYER_NAV_POSX2    (DISPLAY_WIDTH - ico12_arrow_right->width - WIDGET_LAYER_NAV_PADDING)
#define WIDGET_LAYER_NAV_POSY2    220

#define WIDGET_LAYER_FONT      nanoplex32
#define WIDGET_LAYER_NAV_FONT  font16

void widget_layer_init(void);
void widget_layer_render_layername(uint8_t layer, uint16_t posx, uint16_t posy);
void widget_layer_render_navigation(uint8_t layer);

// Per-layer icon (drawn inside the box by widget_layer_render_layername() above), set from the web app.
#define LAYER_ICON_POOL_COUNT PAPIRUS_ICON_COUNT // the 108 Papirus 22x22 icons (qp_icons_papirus.def) - see layer_icon_pool_icon()'s definition (qp_widget_layer.c)

painter_image_handle_t layer_icon_pool_icon(uint8_t file_number);           // Papirus file number 1..LAYER_ICON_POOL_COUNT
uint8_t                layer_icon_get_choice(uint8_t layer);                // currently chosen icon (file number) for that layer
