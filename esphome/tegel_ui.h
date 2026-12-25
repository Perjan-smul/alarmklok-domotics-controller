#pragma once
// Uiterlijk van de bedieningstegels (stijl D) en dimmen door te slepen.
// Gebruikt vanuit tegel-instellingen.yaml; LVGL 9.
//
// Een tegel heeft: een vulling (achter alles, tot de helderheid), een rond
// vierkant "chip" met het icoon, de naam, een statusregel en rechts het
// percentage. Twee vormen:
//   rij   - breed, alles op één regel; gevuld tot de helderheid; links/rechts
//           slepen dimt (alleen lampen, ventilatoren en gordijnen)
//   tegel - blokje in een raster: chip linksboven, naam en status onderaan
#include <cstdlib>
#include <functional>
#include <string>
#include <vector>

namespace tegelui {

// Kleuren van stijl D
constexpr uint32_t OKER = 0xE8B23C;      // aan
constexpr uint32_t CHIP = 0x3E4350;      // icoonvlak (uit)
constexpr uint32_t VUL = 0x6F5E35;       // gevuld deel van een rij (oker over de kaart)
constexpr uint32_t TEKST_UIT = 0xA8AEBA; // statusregel en icoon als iets uit staat
constexpr uint32_t TEKST_DONKER = 0x1E1E22;

struct Delen {
  lv_obj_t *tegel, *vul, *chip, *icoon, *naam, *status, *pct;
};

// ---- Kamerstijl (vierkante schermen) ----------------------------------------
// Zoals de kaarten op de kamerpagina: een getekend plaatje, een warme kaart als
// iets aan staat en op een rij een balk (dimbaar) of een schakelaar. De 7" houdt de
// gevulde rijen. Aan te zetten vóór de eerste opmaak (scherm-vierkant.yaml).
inline bool kamerstijl = false;
inline lv_obj_t *teller = nullptr;       // "3 aan" rechtsboven
inline lv_obj_t *teller_raster = nullptr;  // telt de tegels in dit raster
constexpr uint32_t KAART_AAN = 0x5E4B22;
constexpr uint32_t BAAN = 0x1D2028;

inline lv_obj_t *vlakje(lv_obj_t *ouder, uint32_t kleur) {
  lv_obj_t *o = lv_obj_create(ouder);
  lv_obj_remove_style_all(o);
  lv_obj_remove_flag(o, LV_OBJ_FLAG_CLICKABLE);
  lv_obj_remove_flag(o, LV_OBJ_FLAG_SCROLLABLE);
  lv_obj_set_style_radius(o, LV_RADIUS_CIRCLE, 0);
  lv_obj_set_style_bg_opa(o, LV_OPA_COVER, 0);
  lv_obj_set_style_bg_color(o, lv_color_hex(kleur), 0);
  return o;
}

inline void zichtbaar(lv_obj_t *o, bool aan) {
  if (aan)
    lv_obj_remove_flag(o, LV_OBJ_FLAG_HIDDEN);
  else
    lv_obj_add_flag(o, LV_OBJ_FLAG_HIDDEN);
}

// Getekend plaatje bij een icoonnaam (plaatjes.yaml); groot = voor de detailpagina
struct Plaatje {
  const char *naam;
  const lv_image_dsc_t *klein, *groot;
};
inline std::vector<Plaatje> plaatjes;

inline const Plaatje *plaatje(const std::string &naam) {
  for (const auto &p : plaatjes) {
    if (naam == p.naam)
      return &p;
  }
  return nullptr;
}

constexpr int PLAAT = 60;  // maat van een plaatje bij k = 1

inline void opmaak_kamer(const Delen &d, int vorm, bool aan, int procent, bool dimbaar, bool schakelaar,
                         const std::string &icoon, std::string status, float k) {
  auto px = [k](int v) { return (int32_t) (v * k); };
  const bool rij = vorm == 1, knop = vorm == 2;
  // Eén keer: het plaatje (kind 5), de schakelaar (kind 6) en het gevulde deel van de balk
  if (lv_obj_get_child_count(d.tegel) < 6) {
    lv_image_create(d.tegel);
    lv_obj_t *nieuw = vlakje(d.tegel, CHIP);
    lv_obj_set_size(nieuw, px(56), px(30));
    lv_obj_set_style_radius(nieuw, LV_RADIUS_CIRCLE, 0);
    lv_obj_t *bol = vlakje(nieuw, 0xFFFFFF);
    lv_obj_set_size(bol, px(24), px(24));
    lv_obj_set_style_radius(bol, LV_RADIUS_CIRCLE, 0);
    lv_obj_t *deel = vlakje(d.vul, 0xDB9628);
    lv_obj_set_style_bg_grad_color(deel, lv_color_hex(0xF5C450), 0);
    lv_obj_set_style_bg_grad_dir(deel, LV_GRAD_DIR_HOR, 0);
    lv_obj_set_style_radius(deel, px(13), 0);
    lv_obj_set_style_radius(d.vul, px(13), 0);
    lv_obj_set_style_pad_all(d.vul, 0, 0);
    lv_obj_set_style_bg_color(d.vul, lv_color_hex(BAAN), 0);
    lv_obj_set_style_bg_color(d.tegel, lv_color_hex(KAART_AAN), LV_STATE_CHECKED);
    lv_obj_set_style_bg_color(d.tegel, lv_color_hex(KAART_AAN), LV_STATE_PRESSED);
    lv_obj_add_flag(d.pct, LV_OBJ_FLAG_HIDDEN);
  }
  lv_obj_t *plaat = lv_obj_get_child(d.tegel, 5), *pil = lv_obj_get_child(d.tegel, 6),
           *deel = lv_obj_get_child(d.vul, 0);
  // Onbekend icoon: het gewone icoonvlak
  const Plaatje *beeld = plaatje(icoon);
  zichtbaar(plaat, beeld != nullptr);
  zichtbaar(d.chip, beeld == nullptr);
  if (beeld != nullptr && lv_image_get_src(plaat) != beeld->klein)
    lv_image_set_src(plaat, beeld->klein);
  lv_obj_t *kop = beeld != nullptr ? plaat : d.chip;
  // Uit: het plaatje gedimd
  lv_obj_set_style_image_opa(plaat, schakelaar && !aan ? LV_OPA_40 : LV_OPA_COVER, 0);
  lv_image_set_scale(plaat, knop ? 180 : 256);
  lv_obj_update_layout(d.tegel);
  const int32_t b = lv_obj_get_width(d.tegel);
  const bool klein = !rij && !knop && b < px(180);
  const bool balk = rij && dimbaar && schakelaar;
  // Een rij die alleen aan of uit kan: een schakelaar in plaats van de balk
  const bool alleen_aan_uit = rij && schakelaar && !dimbaar;
  zichtbaar(pil, alleen_aan_uit);
  if (alleen_aan_uit) {
    lv_obj_align(pil, LV_ALIGN_RIGHT_MID, px(-16), 0);
    lv_obj_set_style_bg_color(pil, lv_color_hex(aan ? OKER : CHIP), 0);
    lv_obj_align(lv_obj_get_child(pil, 0), aan ? LV_ALIGN_RIGHT_MID : LV_ALIGN_LEFT_MID, px(aan ? -3 : 3), 0);
  }
  const int32_t chip = px(knop ? 38 : 46);
  lv_obj_set_size(d.chip, chip, chip);
  // De warme kaart zegt al "Aan": dan alleen het percentage
  static const std::string AAN = "Aan \u00B7 ";
  if (status.compare(0, AAN.size(), AAN) == 0)
    status = status.substr(AAN.size());
  lv_obj_set_style_text_align(d.naam, knop ? LV_TEXT_ALIGN_CENTER : LV_TEXT_ALIGN_LEFT, 0);
  // Eén regel; een te lange naam eindigt op puntjes in plaats van over de status
  // te lopen
  for (lv_obj_t *o : {d.naam, d.status})
    lv_obj_set_height(o, lv_font_get_line_height(lv_obj_get_style_text_font(o, LV_PART_MAIN)));
  zichtbaar(d.status, schakelaar && !knop);
  zichtbaar(d.vul, balk);
  if (knop) {
    lv_obj_align(kop, LV_ALIGN_TOP_MID, 0, px(beeld != nullptr ? -2 : 8));
    lv_obj_set_width(d.naam, b - px(12));
    lv_obj_align(d.naam, LV_ALIGN_BOTTOM_MID, 0, px(-7));
  } else if (rij) {
    const int32_t tekst = balk ? px(158) : b - px(84) - px(schakelaar ? 84 : 16);
    lv_obj_align(kop, LV_ALIGN_LEFT_MID, px(12), 0);
    lv_obj_align(d.naam, LV_ALIGN_LEFT_MID, px(84), px(schakelaar ? -11 : 0));
    lv_obj_align(d.status, LV_ALIGN_LEFT_MID, px(84), px(12));
    lv_obj_set_width(d.naam, tekst);
    lv_obj_set_width(d.status, tekst);
    if (balk) {
      const int32_t baan = b - px(250) - px(16);
      lv_obj_set_size(d.vul, baan, px(42));
      lv_obj_align(d.vul, LV_ALIGN_LEFT_MID, px(250), 0);
      const int pct = aan ? (procent < 0 ? 100 : procent) : 0;
      zichtbaar(deel, pct > 0);
      const int32_t w = baan * pct / 100;
      lv_obj_set_size(deel, w < px(26) ? px(26) : w, px(42));
    }
  } else {
    const int32_t links = px(klein ? 12 : 18), onder = px(klein ? 7 : 14);
    lv_obj_align(kop, LV_ALIGN_TOP_LEFT, px(klein ? 6 : 12), px(klein ? 1 : 10));
    lv_obj_align(d.status, LV_ALIGN_BOTTOM_LEFT, links, -onder);
    lv_obj_align(d.naam, LV_ALIGN_BOTTOM_LEFT, links, -onder - (schakelaar ? px(klein ? 19 : 21) : 0));
    lv_obj_set_width(d.naam, b - px(28));
    lv_obj_set_width(d.status, b - px(28));
  }
  lv_obj_set_style_bg_color(d.chip, lv_color_hex(aan ? OKER : CHIP), 0);
  lv_obj_set_style_text_color(d.icoon, lv_color_hex(aan ? TEKST_DONKER : 0xF0F2F6), 0);
  lv_obj_set_style_text_color(d.status, lv_color_hex(0xC4C8D0), 0);
  lv_label_set_text(d.status, status.c_str());
  if (aan)
    lv_obj_add_state(d.tegel, LV_STATE_CHECKED);
  else
    lv_obj_remove_state(d.tegel, LV_STATE_CHECKED);
  if (teller != nullptr && lv_obj_get_parent(d.tegel) == teller_raster) {
    int n = 0;
    for (uint32_t i = 0; i < lv_obj_get_child_count(teller_raster); i++) {
      lv_obj_t *o = lv_obj_get_child(teller_raster, i);
      n += lv_obj_has_state(o, LV_STATE_CHECKED) && !lv_obj_has_flag(o, LV_OBJ_FLAG_HIDDEN);
    }
    if (n > 0)
      lv_label_set_text_fmt(teller, "%d aan", n);
    else
      lv_label_set_text(teller, "");
  }
}

// Zet de onderdelen op hun plek en in de juiste kleur. k = schaal (480x480 = 1).
// vorm: alarmklok::TegelVorm (0 = tegel, 1 = rij, 2 = knop)
inline void opmaak(const Delen &d, int vorm, bool aan, int procent, bool dimbaar, const char *status, float k) {
  auto px = [k](int v) { return (int32_t) (v * k); };
  const bool rij = vorm == 1, knop = vorm == 2;
  const bool toon_pct = rij && aan && dimbaar && procent >= 0;
  lv_obj_update_layout(d.tegel);
  const int32_t b = lv_obj_get_width(d.tegel);
  // Knop (smal, naast elkaar): kleiner icoonvlak midden boven, naam eronder,
  // geen statusregel. Past dat niet in de hoogte (7", liggend): het icoonvlak
  // links en de tekst ernaast
  const int32_t h = lv_obj_get_height(d.tegel);
  const bool knop_laag = knop && h < px(70), tegel_laag = !knop && !rij && h < px(98);
  const int32_t chip = px(knop ? 38 : 46);
  lv_obj_set_size(d.chip, chip, chip);
  if (knop)
    lv_obj_add_flag(d.status, LV_OBJ_FLAG_HIDDEN);
  else
    lv_obj_clear_flag(d.status, LV_OBJ_FLAG_HIDDEN);
  lv_obj_set_style_text_align(d.naam, knop && !knop_laag ? LV_TEXT_ALIGN_CENTER : LV_TEXT_ALIGN_LEFT, 0);
  if (knop_laag) {
    lv_obj_align(d.chip, LV_ALIGN_LEFT_MID, px(12), 0);
    lv_obj_set_width(d.naam, b - px(76));
    lv_obj_align(d.naam, LV_ALIGN_LEFT_MID, px(64), 0);
  } else if (tegel_laag) {
    lv_obj_align(d.chip, LV_ALIGN_LEFT_MID, px(12), 0);
    lv_obj_align(d.naam, LV_ALIGN_LEFT_MID, px(72), px(-11));
    lv_obj_align(d.status, LV_ALIGN_LEFT_MID, px(72), px(12));
    lv_obj_set_width(d.naam, b - px(84));
    lv_obj_set_width(d.status, b - px(84));
  } else if (knop) {
    lv_obj_align(d.chip, LV_ALIGN_TOP_MID, 0, px(8));
    lv_obj_set_width(d.naam, b - px(12));
    lv_obj_align(d.naam, LV_ALIGN_BOTTOM_MID, 0, px(-7));
  } else if (rij) {
    lv_obj_align(d.chip, LV_ALIGN_LEFT_MID, px(12), 0);
    lv_obj_align(d.naam, LV_ALIGN_LEFT_MID, px(72), px(-11));
    lv_obj_align(d.status, LV_ALIGN_LEFT_MID, px(72), px(12));
    lv_obj_set_width(d.naam, b - px(72) - px(84));
    lv_obj_set_width(d.status, b - px(72) - px(84));
    lv_obj_align(d.pct, LV_ALIGN_RIGHT_MID, px(-16), 0);
  } else {
    // Kleine tegels (9 op een pagina): alles iets dichter naar de rand
    const bool klein = h < px(118);
    lv_obj_align(d.chip, LV_ALIGN_TOP_LEFT, px(klein ? 8 : 12), px(klein ? 8 : 12));
    lv_obj_align(d.naam, LV_ALIGN_BOTTOM_LEFT, px(12), px(klein ? -26 : -32));
    lv_obj_align(d.status, LV_ALIGN_BOTTOM_LEFT, px(12), px(klein ? -7 : -12));
    lv_obj_set_width(d.naam, b - px(28));
    lv_obj_set_width(d.status, b - px(28));
  }
  if (toon_pct) {
    lv_obj_clear_flag(d.pct, LV_OBJ_FLAG_HIDDEN);
    lv_label_set_text_fmt(d.pct, "%d%%", procent);
  } else {
    lv_obj_add_flag(d.pct, LV_OBJ_FLAG_HIDDEN);
  }
  if (toon_pct && procent > 0) {
    lv_obj_clear_flag(d.vul, LV_OBJ_FLAG_HIDDEN);
    const int32_t w = b * procent / 100;
    lv_obj_set_width(d.vul, w < px(60) ? px(60) : w);
  } else {
    lv_obj_add_flag(d.vul, LV_OBJ_FLAG_HIDDEN);
  }
  lv_obj_set_style_bg_color(d.chip, lv_color_hex(aan ? OKER : CHIP), 0);
  lv_obj_set_style_text_color(d.icoon, lv_color_hex(aan ? TEKST_DONKER : TEKST_UIT), 0);
  lv_obj_set_style_text_color(d.status, lv_color_hex(aan ? OKER : TEKST_UIT), 0);
  lv_label_set_text(d.status, status);
  if (aan)
    lv_obj_add_state(d.tegel, LV_STATE_CHECKED);
  else
    lv_obj_clear_state(d.tegel, LV_STATE_CHECKED);
}

// ---- Dimmen door horizontaal te slepen ----------------------------------------
// Verticaal vegen blijft voor het wisselen van pagina (paginas.yaml): pas bij
// een duidelijk horizontale beweging (> 14 px, meer dan verticaal) wordt het
// dimmen; daarna telt een tik niet meer als aan/uit.
struct Slepen {
  lv_obj_t *tegel = nullptr;
  std::function<bool()> mag;           // dimbaar en in rij-vorm?
  std::function<int()> procent;        // huidige helderheid (-1 = onbekend/uit)
  std::function<void(int)> tonen;      // tijdens het slepen: vulling en percentage
  std::function<void(int)> klaar;      // losgelaten: naar Home Assistant
  lv_point_t start{};
  int start_pct = 0, nieuw = -1;
  bool bezig = false;
  // Kamerstijl: op de balk zelf begonnen (dan telt de plek van de vinger)
  bool op_balk = false, lang = false;
};

// Kamerstijl: plek van de vinger op de balk in procenten
inline int balk_procent(lv_obj_t *balk, int32_t x) {
  lv_area_t a;
  lv_obj_get_coords(balk, &a);
  const int32_t b = lv_area_get_width(&a);
  const int n = b > 0 ? (x - a.x1) * 100 / b : 0;
  return n < 1 ? 1 : (n > 100 ? 100 : n);
}

inline void slepen_cb(lv_event_t *e) {
  auto *s = static_cast<Slepen *>(lv_event_get_user_data(e));
  lv_indev_t *indev = lv_indev_active();
  if (s == nullptr || indev == nullptr)
    return;
  const lv_event_code_t code = lv_event_get_code(e);
  lv_point_t p;
  if (code == LV_EVENT_PRESSED) {
    lv_indev_get_point(indev, &s->start);
    s->bezig = false;
    s->nieuw = -1;
    s->start_pct = s->procent ? s->procent() : 0;
    if (s->start_pct < 0)
      s->start_pct = 0;
    s->lang = s->op_balk = false;
    if (kamerstijl && s->mag && s->mag()) {
      lv_area_t a;
      lv_obj_get_coords(lv_obj_get_child(s->tegel, 0), &a);
      s->op_balk = s->start.x >= a.x1 && s->start.x <= a.x2 && s->start.y >= a.y1 && s->start.y <= a.y2;
      if (s->op_balk)
        s->start_pct = balk_procent(lv_obj_get_child(s->tegel, 0), s->start.x);
    }
  } else if (code == LV_EVENT_PRESSING) {
    if (!s->mag || !s->mag())
      return;
    lv_indev_get_point(indev, &p);
    const int dx = p.x - s->start.x, dy = p.y - s->start.y;
    if (!s->bezig && std::abs(dx) > 14 && std::abs(dx) > std::abs(dy))
      s->bezig = true;
    if (s->bezig) {
      const int32_t b = lv_obj_get_width(kamerstijl ? lv_obj_get_child(s->tegel, 0) : s->tegel);
      int n = s->start_pct + (b > 0 ? dx * 100 / b : 0);
      n = n < 1 ? 1 : (n > 100 ? 100 : n);
      if (n != s->nieuw) {
        s->nieuw = n;
        if (s->tonen)
          s->tonen(n);
      }
    }
  } else if (code == LV_EVENT_LONG_PRESSED) {
    s->lang = true;
  } else if (code == LV_EVENT_RELEASED || code == LV_EVENT_PRESS_LOST) {
    // Tik op de balk: meteen naar die stand (en niet aan/uit)
    if (code == LV_EVENT_RELEASED && s->op_balk && !s->bezig && !s->lang &&
        lv_indev_get_gesture_dir(indev) == LV_DIR_NONE) {
      s->bezig = true;
      s->nieuw = s->start_pct;
      if (s->tonen)
        s->tonen(s->nieuw);
    }
    if (s->bezig && s->nieuw > 0 && s->klaar)
      s->klaar(s->nieuw);
  }
}

inline void slepen_koppelen(Slepen *s) { lv_obj_add_event_cb(s->tegel, slepen_cb, LV_EVENT_ALL, s); }

// Telt de tik als aan/uit? Niet na slepen en niet na een veeggebaar.
inline bool klik_mag(const void *ptr) {
  const auto *s = static_cast<const Slepen *>(ptr);
  if (s != nullptr && s->bezig)
    return false;
  lv_indev_t *indev = lv_indev_active();
  return indev == nullptr || lv_indev_get_gesture_dir(indev) == LV_DIR_NONE;
}

// ---- Bladerstippen ----------------------------------------------------------
// Een donker capsuletje met stippen; de actieve is een langwerpig streepje.
// Alleen te zien tijdens het bladeren (en na een tik op de klok), daarna
// vervaagt het. Doorzichtig in plaats van verborgen: HIDDEN is van de
// nachtstand, de wekker en de detailpagina.
constexpr uint32_t STIPPEN_IN_BEELD_MS = 1500;
constexpr uint32_t STIPPEN_VERVAGEN_MS = 400;

inline void stippen_tonen(lv_obj_t *vlak) {
  // Begint opnieuw: lv_anim_start vervangt een lopende vervaging
  lv_obj_set_style_opa(vlak, LV_OPA_COVER, 0);
  lv_obj_fade_out(vlak, STIPPEN_VERVAGEN_MS, STIPPEN_IN_BEELD_MS);
}

// Zet het aantal stippen en de actieve; toont ze alleen als er iets verandert.
inline void stippen(lv_obj_t *vlak, int actief, int aantal, bool staand, float k) {
  auto px = [k](float v) { return (int32_t) (v * k + 0.5f); };
  const int32_t dik = px(5), lang = px(16), tussen = px(5), rand = px(6);
  const bool nieuw = lv_obj_get_child_count(vlak) == 0;
  if (!nieuw && (int) lv_obj_get_child_count(vlak) == aantal && actief >= 0 && actief < aantal &&
      lv_obj_has_flag(lv_obj_get_child(vlak, actief), LV_OBJ_FLAG_USER_1))
    return;
  while ((int) lv_obj_get_child_count(vlak) > aantal)
    lv_obj_delete(lv_obj_get_child(vlak, -1));
  while ((int) lv_obj_get_child_count(vlak) < aantal) {
    lv_obj_t *s = lv_obj_create(vlak);
    lv_obj_remove_style_all(s);
    lv_obj_remove_flag(s, LV_OBJ_FLAG_CLICKABLE);
    lv_obj_remove_flag(s, LV_OBJ_FLAG_SCROLLABLE);
    lv_obj_set_style_radius(s, LV_RADIUS_CIRCLE, 0);
    lv_obj_set_style_bg_color(s, lv_color_white(), 0);
  }
  int32_t pos = rand;
  for (int i = 0; i < aantal; i++) {
    lv_obj_t *s = lv_obj_get_child(vlak, i);
    const bool aan = i == actief;
    const int32_t lengte = aan ? lang : dik;
    if (aan)
      lv_obj_add_flag(s, LV_OBJ_FLAG_USER_1);
    else
      lv_obj_remove_flag(s, LV_OBJ_FLAG_USER_1);
    lv_obj_set_style_bg_opa(s, aan ? LV_OPA_COVER : LV_OPA_40, 0);
    lv_obj_set_pos(s, staand ? rand : pos, staand ? pos : rand);
    lv_obj_set_size(s, staand ? dik : lengte, staand ? lengte : dik);
    pos += lengte + tussen;
  }
  const int32_t langs = pos - tussen + rand, dwars = dik + 2 * rand;
  lv_obj_set_size(vlak, staand ? dwars : langs, staand ? langs : dwars);
  if (nieuw)
    lv_obj_set_style_opa(vlak, LV_OPA_TRANSP, 0);  // bij het opstarten niet tonen
  else
    stippen_tonen(vlak);
}

}  // namespace tegelui
