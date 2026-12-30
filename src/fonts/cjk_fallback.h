#pragma once

#include <lvgl.h>
#include <stdbool.h>
#include <stdint.h>

#ifdef __cplusplus
extern "C" {
#endif

// Runtime fallback fonts behind the static Chinese fonts:
//   ui_font_<size> -> ui_font_cyrillic_<size> -> ui_font_cjk_<size>
//     -> ui_font_cjk_fallback_<size> (tiny_ttf, glyphs from TTF on LittleFS).
//
// The static Chinese fonts are const tables, so their `.fallback` has to be a
// link-time symbol. These mutable placeholders are that symbol: they behave as
// "no glyph" until cjk_font_fallback_init() copies the live tiny_ttf fonts into
// them. Without a TTF the chain ends exactly as before.
extern lv_font_t ui_font_cjk_fallback_12;
extern lv_font_t ui_font_cjk_fallback_14;
extern lv_font_t ui_font_cjk_fallback_16;
extern lv_font_t ui_font_cjk_fallback_20;
extern lv_font_t ui_font_cjk_fallback_24;
extern lv_font_t ui_font_cjk_fallback_28;
extern lv_font_t ui_font_cjk_fallback_32;
extern lv_font_t ui_font_cjk_fallback_40;
extern lv_font_t ui_font_cjk_fallback_48;
extern lv_font_t ui_font_cjk_fallback_56;
extern lv_font_t ui_font_cjk_fallback_64;
extern lv_font_t ui_font_cjk_fallback_72;

// Loads /fonts/zh_fallback.ttf from the mounted LittleFS and attaches one
// tiny_ttf font per panel text size. Safe to call once after lv_init() and the
// LittleFS mount; a missing file leaves the static fonts untouched.
void cjk_font_fallback_init(void);

// True when the runtime TTF fallback for that pixel size is active.
bool cjk_font_fallback_ready(uint8_t size);

#ifdef __cplusplus
}
#endif
