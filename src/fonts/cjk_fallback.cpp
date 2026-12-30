#include "src/fonts/cjk_fallback.h"

#include <Arduino.h>
#include <LittleFS.h>
#include <lvgl.h>

#include "src/fonts/ui_fonts.h"

namespace {

// LittleFS path (mounted at /littlefs) and its LVGL drive-A spelling
// (LV_USE_FS_POSIX with LV_FS_POSIX_LETTER 'A', LV_FS_POSIX_PATH "/littlefs").
constexpr const char* kFontFsPath = "/fonts/zh_fallback.ttf";
constexpr const char* kFontLvglPath = "A:/fonts/zh_fallback.ttf";

// Only glyphs outside the static Chinese subset hit this font; a modest LRU
// per size is enough and keeps the PSRAM cache small across all 12 sizes.
constexpr size_t kGlyphCacheEntries = 128;

bool emptyGlyphDsc(const lv_font_t*, lv_font_glyph_dsc_t*, uint32_t, uint32_t) {
  return false;
}

const void* emptyGlyphBitmap(lv_font_glyph_dsc_t*, lv_draw_buf_t*) {
  return nullptr;
}

lv_font_t makeEmptyFont() {
  lv_font_t font = {};
  font.get_glyph_dsc = emptyGlyphDsc;
  font.get_glyph_bitmap = emptyGlyphBitmap;
  font.line_height = 16;
  font.base_line = 4;
  font.fallback = nullptr;
  return font;
}

}  // namespace

extern "C" {

lv_font_t ui_font_cjk_fallback_12 = makeEmptyFont();
lv_font_t ui_font_cjk_fallback_14 = makeEmptyFont();
lv_font_t ui_font_cjk_fallback_16 = makeEmptyFont();
lv_font_t ui_font_cjk_fallback_20 = makeEmptyFont();
lv_font_t ui_font_cjk_fallback_24 = makeEmptyFont();
lv_font_t ui_font_cjk_fallback_28 = makeEmptyFont();
lv_font_t ui_font_cjk_fallback_32 = makeEmptyFont();
lv_font_t ui_font_cjk_fallback_40 = makeEmptyFont();
lv_font_t ui_font_cjk_fallback_48 = makeEmptyFont();
lv_font_t ui_font_cjk_fallback_56 = makeEmptyFont();
lv_font_t ui_font_cjk_fallback_64 = makeEmptyFont();
lv_font_t ui_font_cjk_fallback_72 = makeEmptyFont();

}  // extern "C"

namespace {

struct FallbackSlot {
  uint8_t size;
  lv_font_t* target;
};

const FallbackSlot kSlots[] = {
    {12, &ui_font_cjk_fallback_12},
    {14, &ui_font_cjk_fallback_14},
    {16, &ui_font_cjk_fallback_16},
    {20, &ui_font_cjk_fallback_20},
    {24, &ui_font_cjk_fallback_24},
    {28, &ui_font_cjk_fallback_28},
    {32, &ui_font_cjk_fallback_32},
    {40, &ui_font_cjk_fallback_40},
    {48, &ui_font_cjk_fallback_48},
    {56, &ui_font_cjk_fallback_56},
    {64, &ui_font_cjk_fallback_64},
    {72, &ui_font_cjk_fallback_72},
};

// Owned tiny_ttf wrappers; kept alive for the life of the device. Each size
// opens its own LittleFS stream, hence LittleFS max_files must cover all of
// them (see DeviceAvattoHaXs01::initLittleFS).
lv_font_t* g_runtime_fonts[sizeof(kSlots) / sizeof(kSlots[0])] = {};
bool g_ready[sizeof(kSlots) / sizeof(kSlots[0])] = {};
bool g_initialised = false;

}  // namespace

extern "C" void cjk_font_fallback_init(void) {
  if (g_initialised) return;
  g_initialised = true;

  if (!LittleFS.exists(kFontFsPath)) {
    Serial.printf("[CJK fallback] %s missing, static glyph coverage only\n", kFontFsPath);
    return;
  }

  const uint32_t start_us = micros();
  size_t ready_count = 0;
  for (size_t i = 0; i < sizeof(kSlots) / sizeof(kSlots[0]); ++i) {
    lv_font_t* created = lv_tiny_ttf_create_file_ex(
        kFontLvglPath, kSlots[i].size, LV_FONT_KERNING_NORMAL, kGlyphCacheEntries);
    if (!created) {
      Serial.printf("[CJK fallback] size %u: tiny_ttf open failed\n",
                    static_cast<unsigned>(kSlots[i].size));
      continue;
    }
    // Copy the descriptor into the link-time placeholder referenced by the
    // const static font chain; keep the heap wrapper alive for the caches.
    *kSlots[i].target = *created;
    g_runtime_fonts[i] = created;
    g_ready[i] = true;
    ++ready_count;
  }
  const uint32_t init_ms = (micros() - start_us) / 1000;
  Serial.printf("[CJK fallback] TTF %s attached for %u/%u sizes in %u ms\n",
                kFontFsPath, static_cast<unsigned>(ready_count),
                static_cast<unsigned>(sizeof(kSlots) / sizeof(kSlots[0])),
                static_cast<unsigned>(init_ms));

  // Self-test: 全屋温度 needs 屋 (U+5C4B), which is not in the static subset.
  // Check the full const chain (ui_font_<size> -> ... -> placeholder) as well.
  lv_font_glyph_dsc_t glyph = {};
  const bool found = lv_font_get_glyph_dsc(&ui_font_cjk_fallback_24, &glyph, 0x5C4B, 0);
  Serial.printf("[CJK fallback] self-test U+5C4B: %s adv_w=%u box=%ux%u\n",
                found ? "OK" : "MISSING", static_cast<unsigned>(glyph.adv_w),
                static_cast<unsigned>(glyph.box_w), static_cast<unsigned>(glyph.box_h));
  lv_font_glyph_dsc_t chain = {};
  const bool chain_found = lv_font_get_glyph_dsc(&ui_font_24, &chain, 0x5C4B, 0);
  Serial.printf("[CJK fallback] chain ui_font_24 U+5C4B: %s via %s\n",
                chain_found ? "OK" : "MISSING",
                chain.resolved_font == &ui_font_cjk_fallback_24 ? "ttf-fallback" :
                (chain.resolved_font ? "other" : "none"));
}

extern "C" bool cjk_font_fallback_ready(uint8_t size) {
  for (size_t i = 0; i < sizeof(kSlots) / sizeof(kSlots[0]); ++i) {
    if (kSlots[i].size == size) return g_ready[i];
  }
  return false;
}
