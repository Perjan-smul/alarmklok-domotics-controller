#pragma once
// Keuzerijen op de aircopagina (kamer.yaml): ventilator, luchtrichting en extra.
// Welke keuzes er zijn vertelt Home Assistant; een rij zonder keuzes blijft weg.
#include <functional>
#include <string>
#include <vector>

#include "alarmklok.h"
#include "esphome/components/lvgl/lvgl_esphome.h"

namespace aircoui {

struct Rij {
  lv_obj_t *vak = nullptr, *knoppen = nullptr;
  std::vector<std::string> waarden, namen;
  std::vector<const char *> kaart;  // voor LVGL: moet blijven bestaan
  std::string nu;
};
inline Rij rijen[3];
inline std::function<void(int, const std::string &)> kies;  // soort, waarde voor HA

inline const std::string &gekozen(int soort) { return rijen[soort].nu; }

inline void kleuren(Rij &r) {
  if (r.knoppen == nullptr || r.waarden.empty())
    return;
  lv_buttonmatrix_clear_button_ctrl_all(r.knoppen, LV_BUTTONMATRIX_CTRL_CHECKED);
  for (size_t i = 0; i < r.waarden.size(); i++)
    if (r.waarden[i] == r.nu)
      lv_buttonmatrix_set_button_ctrl(r.knoppen, i, LV_BUTTONMATRIX_CTRL_CHECKED);
}

inline void tekenen(Rij &r) {
  if (r.vak == nullptr)
    return;
  if (r.waarden.empty()) {
    lv_obj_add_flag(r.vak, LV_OBJ_FLAG_HIDDEN);
    return;
  }
  r.namen.clear();
  for (const std::string &w : r.waarden)
    r.namen.push_back(alarmklok::airco_optie(w));
  r.kaart.clear();
  for (const std::string &n : r.namen)
    r.kaart.push_back(n.c_str());
  r.kaart.push_back("");
  lv_buttonmatrix_set_map(r.knoppen, r.kaart.data());
  kleuren(r);
  lv_obj_clear_flag(r.vak, LV_OBJ_FLAG_HIDDEN);
}

inline void opties(int soort, const std::vector<std::string> &waarden) {
  Rij &r = rijen[soort];
  if (waarden == r.waarden)
    return;
  r.waarden = waarden;
  if (r.waarden.size() > 8)
    r.waarden.resize(8);  // meer past er niet naast elkaar
  tekenen(r);
}

inline void nu(int soort, const std::string &waarde) {
  rijen[soort].nu = waarde;
  kleuren(rijen[soort]);
}

inline void koppelen(int soort, lv_obj_t *vak, lv_obj_t *knoppen) {
  Rij &r = rijen[soort];
  r.vak = vak;
  r.knoppen = knoppen;
  lv_obj_add_event_cb(knoppen, [](lv_event_t *e) {
    const int soort = (int) (intptr_t) lv_event_get_user_data(e);
    Rij &r = rijen[soort];
    const uint32_t i = lv_buttonmatrix_get_selected_button(r.knoppen);
    if (i >= r.waarden.size() || !kies)
      return;
    // Alvast laten zien; Home Assistant bevestigt het
    nu(soort, r.waarden[i]);
    kies(soort, r.waarden[i]);
  }, LV_EVENT_VALUE_CHANGED, (void *) (intptr_t) soort);
  tekenen(r);
}

}  // namespace aircoui
