#pragma once
// Achtergrond van de pagina's op de vierkante schermen.
//
// Het verloop staat klein opgeslagen (96x96). Bij het opstarten rekt de klok het
// één keer uit tot het hele scherm, in het werkgeheugen. Dat scheelt op de 4B
// 1 MB opslag, en met rasteren is het verloop vloeiender dan RGB565 kan opslaan.

#include <algorithm>
#include <cstdint>
#include <initializer_list>

#include "esphome/components/lvgl/lvgl_esphome.h"
#include "esphome/core/helpers.h"

namespace achtergrond {

inline lv_image_dsc_t beeld = {};

// Te weinig geheugen? Dan houden de pagina's hun effen kleur
inline void zetten(const lv_image_dsc_t *klein, std::initializer_list<lv_obj_t *> paginas) {
  static const uint8_t RASTER[4][4] = {{0, 8, 2, 10}, {12, 4, 14, 6}, {3, 11, 1, 9}, {15, 7, 13, 5}};
  const int zijde = lv_display_get_horizontal_resolution(nullptr);
  if (klein == nullptr || klein->header.cf != LV_COLOR_FORMAT_RGB888)
    return;
  auto *buf = esphome::RAMAllocator<uint16_t>(esphome::RAMAllocator<uint16_t>::ALLOC_EXTERNAL).allocate(zijde * zijde);
  if (buf == nullptr)
    return;
  // Per pixel in 1/256 van een vakje; kleur in 1/65536
  const int n = klein->header.w, stap = n * 65536 / zijde;
  auto plek = [&](int i) { return std::clamp((i * stap + stap / 2 - 32768) >> 8, 0, (n - 1) * 256 - 1); };
  for (int y = 0; y < zijde; y++) {
    const int py = plek(y), ty = py & 255;
    const uint8_t *a = klein->data + (py >> 8) * klein->header.stride, *b = a + klein->header.stride;
    for (int x = 0; x < zijde; x++) {
      const int px = plek(x), tx = px & 255, i = (px >> 8) * 3;
      const int r = RASTER[y & 3][x & 3];
      int kleur[3];
      for (int c = 0; c < 3; c++)
        kleur[c] = (a[i + c] * (256 - tx) + a[i + 3 + c] * tx) * (256 - ty) +
                   (b[i + c] * (256 - tx) + b[i + 3 + c] * tx) * ty;
      // LVGL bewaart RGB888 als blauw, groen, rood
      const int blauw = std::min(31, (kleur[0] + r * 32768) >> 19);
      const int groen = std::min(63, (kleur[1] + r * 16384) >> 18);
      const int rood = std::min(31, (kleur[2] + r * 32768) >> 19);
      buf[y * zijde + x] = (uint16_t) (rood << 11 | groen << 5 | blauw);
    }
  }
  beeld.header.magic = LV_IMAGE_HEADER_MAGIC;
  beeld.header.cf = LV_COLOR_FORMAT_RGB565;
  beeld.header.w = beeld.header.h = zijde;
  beeld.header.stride = zijde * 2;
  beeld.data_size = zijde * zijde * 2;
  beeld.data = reinterpret_cast<const uint8_t *>(buf);
  for (auto *pagina : paginas)
    lv_obj_set_style_bg_image_src(pagina, &beeld, 0);
}

}  // namespace achtergrond
