#pragma once
// De cover als vage, donkere achtergrond van de muziekpagina (4B).
//
// LVGL kan een afbeelding niet zelf snel vervagen. Daarom wordt de cover eerst
// verkleind tot een paar vakjes, en daarna vloeiend uitgerekt tot het hele
// scherm. Dat gaat in stukjes, zodat de klok intussen blijft reageren, en in
// een tweede buffer, zodat de vorige achtergrond blijft staan tot de nieuwe
// klaar is.

#include <algorithm>
#include <cstdint>

#include "esphome/components/lvgl/lvgl_esphome.h"
#include "esphome/core/helpers.h"

namespace waas {

constexpr int N = 12;            // zoveel vakjes breed en hoog: minder = vager
constexpr float LICHT = 0.42f;   // donkerder, zodat witte tekst leesbaar blijft

inline float vak[N][N][3];
inline uint16_t *buf[2] = {nullptr, nullptr};
inline lv_image_dsc_t beeld[2] = {};
inline int zijde = 0, rij = 0, doel = 0;
inline lv_obj_t *img = nullptr;

// Eén keer: het beeld helemaal achterin de pagina
inline void maken(lv_obj_t *pagina) {
  zijde = lv_display_get_horizontal_resolution(nullptr);
  img = lv_image_create(pagina);
  lv_obj_set_pos(img, 0, 0);
  lv_obj_move_to_index(img, 0);
  lv_obj_add_flag(img, LV_OBJ_FLAG_HIDDEN);
}

// Kaarten op de pagina doorschijnend zolang de achtergrond er is
inline void tonen(bool aan) {
  if (img == nullptr || aan == !lv_obj_has_flag(img, LV_OBJ_FLAG_HIDDEN))
    return;
  if (aan)
    lv_obj_clear_flag(img, LV_OBJ_FLAG_HIDDEN);
  else
    lv_obj_add_flag(img, LV_OBJ_FLAG_HIDDEN);
  lv_obj_t *pagina = lv_obj_get_parent(img);
  for (uint32_t i = 1; i < lv_obj_get_child_count(pagina); i++) {
    lv_obj_t *o = lv_obj_get_child(pagina, i);
    // Alleen de kaarten; een vak zonder eigen achtergrond blijft onzichtbaar
    if (!aan)
      lv_obj_remove_local_style_prop(o, LV_STYLE_BG_OPA, 0);
    else if (lv_obj_get_style_bg_opa(o, LV_PART_MAIN) == LV_OPA_COVER)
      lv_obj_set_style_bg_opa(o, LV_OPA_50, 0);
  }
}

// Cover (RGB565) verkleinen en vervagen; false = kan niet
inline bool beginnen(const lv_image_dsc_t *cover) {
  if (img == nullptr || cover == nullptr || cover->header.cf != LV_COLOR_FORMAT_RGB565 || cover->header.w < N ||
      cover->header.h < N)
    return false;
  // De buffer die nu niet in beeld is
  doel = lv_image_get_src(img) == &beeld[0] ? 1 : 0;
  if (buf[doel] == nullptr) {
    buf[doel] = esphome::RAMAllocator<uint16_t>(esphome::RAMAllocator<uint16_t>::ALLOC_EXTERNAL).allocate(zijde * zijde);
    if (buf[doel] == nullptr)
      return false;
  }
  const int b = cover->header.w, h = cover->header.h;
  for (int y = 0; y < N; y++) {
    for (int x = 0; x < N; x++) {
      const int x0 = x * b / N, x1 = (x + 1) * b / N, y0 = y * h / N, y1 = (y + 1) * h / N;
      uint32_t som[3] = {0, 0, 0};
      for (int j = y0; j < y1; j++) {
        const uint16_t *p = reinterpret_cast<const uint16_t *>(cover->data + j * cover->header.stride);
        for (int i = x0; i < x1; i++) {
          som[0] += (p[i] >> 11) << 3;
          som[1] += ((p[i] >> 5) & 0x3F) << 2;
          som[2] += (p[i] & 0x1F) << 3;
        }
      }
      for (int c = 0; c < 3; c++)
        vak[y][x][c] = LICHT * som[c] / ((x1 - x0) * (y1 - y0));
    }
  }
  // Twee keer middelen met de buren
  for (int keer = 0; keer < 2; keer++) {
    static float oud[N][N][3];
    std::copy(&vak[0][0][0], &vak[0][0][0] + N * N * 3, &oud[0][0][0]);
    for (int y = 0; y < N; y++)
      for (int x = 0; x < N; x++)
        for (int c = 0; c < 3; c++) {
          float som = 0;
          for (int j = -1; j <= 1; j++)
            for (int i = -1; i <= 1; i++)
              som += oud[std::clamp(y + j, 0, N - 1)][std::clamp(x + i, 0, N - 1)][c];
          vak[y][x][c] = som / 9;
        }
  }
  rij = 0;
  return true;
}

// Een aantal regels tekenen; true = klaar, en de achtergrond staat er
inline bool verder(int regels) {
  // Rasteren: RGB565 heeft te weinig kleuren voor een vloeiend verloop
  static const uint8_t RASTER[4][4] = {{0, 8, 2, 10}, {12, 4, 14, 6}, {3, 11, 1, 9}, {15, 7, 13, 5}};
  const float stap = (float) N / zijde;
  for (; regels > 0 && rij < zijde; regels--, rij++) {
    const float fy = std::clamp((rij + 0.5f) * stap - 0.5f, 0.0f, N - 1.001f);
    const int y = (int) fy;
    float ty = fy - y;
    ty = ty * ty * (3 - 2 * ty);
    float regel[N][3];
    for (int x = 0; x < N; x++)
      for (int c = 0; c < 3; c++)
        regel[x][c] = vak[y][x][c] + (vak[y + 1][x][c] - vak[y][x][c]) * ty;
    uint16_t *uit = buf[doel] + rij * zijde;
    for (int i = 0; i < zijde; i++) {
      const float fx = std::clamp((i + 0.5f) * stap - 0.5f, 0.0f, N - 1.001f);
      const int x = (int) fx;
      float tx = fx - x;
      tx = tx * tx * (3 - 2 * tx);
      const float r = RASTER[rij & 3][i & 3] / 16.0f;
      const int rood = (int) ((regel[x][0] + (regel[x + 1][0] - regel[x][0]) * tx) / 8 + r);
      const int groen = (int) ((regel[x][1] + (regel[x + 1][1] - regel[x][1]) * tx) / 4 + r);
      const int blauw = (int) ((regel[x][2] + (regel[x + 1][2] - regel[x][2]) * tx) / 8 + r);
      uit[i] = (uint16_t) (std::min(rood, 31) << 11 | std::min(groen, 63) << 5 | std::min(blauw, 31));
    }
  }
  if (rij < zijde)
    return false;
  lv_image_dsc_t &d = beeld[doel];
  d.header.magic = LV_IMAGE_HEADER_MAGIC;
  d.header.cf = LV_COLOR_FORMAT_RGB565;
  d.header.w = d.header.h = zijde;
  d.header.stride = zijde * 2;
  d.data_size = zijde * zijde * 2;
  d.data = reinterpret_cast<const uint8_t *>(buf[doel]);
  lv_image_set_src(img, &d);
  tonen(true);
  return true;
}

}  // namespace waas
