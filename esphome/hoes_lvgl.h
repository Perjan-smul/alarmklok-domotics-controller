#pragma once
// Koppelt hoes_cache.h aan ESPHome en LVGL

#include "hoes_cache.h"

#include "esphome/components/lvgl/lvgl_esphome.h"
#include "esphome/core/helpers.h"
#ifdef USE_ESP32
#include <esp_heap_caps.h>
#endif

namespace hoescache {

inline uint8_t *pak(size_t grootte) {
#ifdef USE_ESP32
  // Ruimte overlaten voor muziek, plaatjes en updates
  if (heap_caps_get_free_size(MALLOC_CAP_SPIRAM) < 6 * 1024 * 1024)
    return nullptr;
#endif
  return esphome::RAMAllocator<uint8_t>(esphome::RAMAllocator<uint8_t>::ALLOC_EXTERNAL).allocate(grootte);
}
inline Cache cache(pak);

// Beschrijvingen voor LVGL; om en om, zodat die van het vorige beeld blijft staan
inline lv_image_dsc_t *beeld(const uint8_t *punten, const lv_image_dsc_t *vorm) {
  static lv_image_dsc_t dsc[2] = {};
  static int nr = 0;
  static lv_image_header_t kop = {};
  static uint32_t grootte = 0;
  if (vorm != nullptr) {
    kop = vorm->header;
    grootte = vorm->data_size;
  }
  nr ^= 1;
  dsc[nr].header = kop;
  dsc[nr].data_size = grootte;
  dsc[nr].data = punten;
  return &dsc[nr];
}

}  // namespace hoescache
