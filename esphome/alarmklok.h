#pragma once
// Hulpfuncties voor de alarmklok (gebruikt vanuit de lambda's in de YAML).
#include <algorithm>
#include <cctype>
#include <cmath>
#include <cstdint>
#include <cstdio>
#include <cstdlib>
#include <functional>
#include <string>
#include <utility>
#include <vector>

namespace alarmklok {

static const char *const DAGNAMEN[] = {"Zondag", "Maandag", "Dinsdag", "Woensdag",
                                       "Donderdag", "Vrijdag", "Zaterdag"};

// day_of_week volgt ESPTime: 1 = zondag ... 7 = zaterdag.
// Modus is een van de opties van "Wekker N dagen": Elke dag, Werkdagen,
// Weekend, Eenmalig (gaat één keer af en zet zichzelf dan uit) of een dagnaam;
// of "Dagen:0101010" (zondag eerst) voor "Eigen dagen", zie dagen_modus.
inline bool wekdag_actief(const std::string &modus, int day_of_week) {
  if (modus.compare(0, 6, "Dagen:") == 0 && modus.size() == 13)
    return modus[5 + day_of_week] == '1';
  if (modus == "Werkdagen")
    return day_of_week >= 2 && day_of_week <= 6;
  if (modus == "Weekend")
    return day_of_week == 1 || day_of_week == 7;
  for (int i = 0; i < 7; i++) {
    if (modus == DAGNAMEN[i])
      return day_of_week == i + 1;
  }
  return true;  // "Elke dag" en "Eenmalig"
}

// "Eigen dagen" met het masker van de aangetikte dagen (bit 0 = zondag) als
// modus. Een leeg masker telt als elke dag: liever een keer te vaak dan niet.
inline std::string dagen_modus(const std::string &keuze, int masker) {
  if (keuze != "Eigen dagen")
    return keuze;
  if ((masker & 127) == 0)
    return "Elke dag";
  std::string s = "Dagen:";
  for (int i = 0; i < 7; i++)
    s += (masker >> i) & 1 ? '1' : '0';
  return s;
}

// Welke dagen staan aan (bit 0 = zondag)? Eenmalig = geen vaste dagen.
inline int dagen_masker(const std::string &modus) {
  if (modus == "Eenmalig")
    return 0;
  int m = 0;
  for (int i = 0; i < 7; i++)
    m |= wekdag_actief(modus, i + 1) << i;
  return m;
}

// De keuze die bij een masker hoort: geen dag = Eenmalig. Ma-vr blijft
// "Werkdagen", zodat "Niet op feestdagen" daar blijft werken.
inline std::string dagen_keuze(int masker) {
  masker &= 127;
  if (masker == 0)
    return "Eenmalig";
  if (masker == 127)
    return "Elke dag";
  if (masker == 0x3E)
    return "Werkdagen";
  if (masker == 0x41)
    return "Weekend";
  for (int i = 0; i < 7; i++) {
    if (masker == 1 << i)
      return DAGNAMEN[i];
  }
  return "Eigen dagen";
}

// "Gaat af over 9 uur en 40 min"
inline std::string over_tekst(int minuten) {
  char buf[48];
  const int dagen = minuten / 1440, uren = minuten / 60, rest = minuten % 60;
  if (dagen >= 2)
    snprintf(buf, sizeof(buf), "Gaat af over %d dagen", dagen);
  else if (uren == 0)
    snprintf(buf, sizeof(buf), "Gaat af over %d min", rest);
  else if (rest == 0)
    snprintf(buf, sizeof(buf), "Gaat af over %d uur", uren);
  else
    snprintf(buf, sizeof(buf), "Gaat af over %d uur en %d min", uren, rest);
  return buf;
}

// Minuten tot de wekker de volgende keer afgaat (de huidige minuut telt niet
// mee), of -1 als hij nooit afgaat.
inline int minuten_tot_wekker(const std::string &modus, int wek_minuut, int nu_dag,
                              int nu_minuut) {
  for (int d = 0; d <= 7; d++) {
    const int delta = d * 1440 + wek_minuut - nu_minuut;
    if (delta > 0 && wekdag_actief(modus, (nu_dag - 1 + d) % 7 + 1))
      return delta;
  }
  return -1;
}

// Eén wekker als gewone gegevens, zodat de berekening los te testen is.
struct WekkerInfo {
  bool aan;
  std::string dagen;
  int minuut;  // wektijd als minuut van de dag
};

// Index van de eerstvolgende wekker, of -1. `minuten` krijgt de minuten tot dan.
// Bij gelijke tijd wint de laagste index.
inline int eerstvolgende_wekker(const WekkerInfo *wekkers, int aantal, int nu_dag, int nu_minuut,
                                int &minuten) {
  int beste = -1;
  minuten = -1;
  for (int i = 0; i < aantal; i++) {
    if (!wekkers[i].aan)
      continue;
    const int over = minuten_tot_wekker(wekkers[i].dagen, wekkers[i].minuut, nu_dag, nu_minuut);
    if (over >= 0 && (beste < 0 || over < minuten)) {
      beste = i;
      minuten = over;
    }
  }
  return beste;
}

// Als eerstvolgende_wekker, maar slaat de eerste over ("Volgende wekker
// overslaan"). Dat kan dezelfde wekker op een latere dag opleveren, behalve
// een eenmalige: die is met overslaan gebruikt en gaat daarna uit.
inline int wekker_na_overslaan(const WekkerInfo *wekkers, int aantal, int nu_dag, int nu_minuut,
                               int &minuten) {
  int eerste_minuten;
  const int eerste = eerstvolgende_wekker(wekkers, aantal, nu_dag, nu_minuut, eerste_minuten);
  minuten = -1;
  if (eerste < 0 || aantal > 8)
    return -1;
  WekkerInfo rest[8];
  for (int i = 0; i < aantal; i++)
    rest[i] = wekkers[i];
  if (rest[eerste].dagen == "Eenmalig")
    rest[eerste].aan = false;
  // Rekenen vanaf het moment dat de overgeslagen wekker af zou gaan
  const int totaal = nu_minuut + eerste_minuten;
  const int dag = (nu_dag - 1 + totaal / 1440) % 7 + 1;
  int verder;
  const int i = eerstvolgende_wekker(rest, aantal, dag, totaal % 1440, verder);
  if (i >= 0)
    minuten = eerste_minuten + verder;
  return i;
}

// Wekker die is gemist doordat de klok uit stond of geen tijd had (stroomstoring):
// de laatste die binnen `max` minuten geleden had moeten afgaan en die nog niet
// is afgehandeld. `afgehandeld` is het laatste moment waarop de wekkers klopten:
// een wekker gestopt of overgeslagen, of een instelling gewijzigd (0 = onbekend).
// Index of -1; `geleden` krijgt het aantal minuten.
inline int gemiste_wekker(const WekkerInfo *wekkers, int aantal, int nu_dag, int nu_minuut, int64_t nu,
                          int64_t afgehandeld, int max, int &geleden) {
  int beste = -1;
  geleden = -1;
  if (afgehandeld <= 0)
    return -1;
  const int64_t minuut_begin = nu - nu % 60;
  for (int i = 0; i < aantal; i++) {
    if (!wekkers[i].aan)
      continue;
    const int g = (nu_minuut - wekkers[i].minuut + 1440) % 1440;
    const int dag = wekkers[i].minuut > nu_minuut ? (nu_dag + 5) % 7 + 1 : nu_dag;  // gisteren of vandaag
    if (g > max || minuut_begin - (int64_t) g * 60 <= afgehandeld || !wekdag_actief(wekkers[i].dagen, dag))
      continue;
    if (beste < 0 || g < geleden) {
      beste = i;
      geleden = g;
    }
  }
  return beste;
}

// Feestdagen: een werkdagen-wekker gaat niet af als Home Assistant zegt dat
// het vandaag geen werkdag is. Onbekend (geen HA) = gewoon afgaan.
// werkdag: 1 = werkdag, 0 = geen werkdag, -1 = onbekend.
inline bool feestdag_overslaan(bool niet_op_feestdagen, const std::string &dagen, int werkdag) {
  return niet_op_feestdagen && dagen == "Werkdagen" && werkdag == 0;
}

// "Wekker 07:00", "Wekker morgen 07:00" of "Wekker do 07:00".
inline std::string volgende_wekker_tekst(int minuten_tot, int nu_dag, int nu_minuut, int uur,
                                         int minuut) {
  static const char *const KORT[] = {"zo", "ma", "di", "wo", "do", "vr", "za"};
  const int dagen_verder = (nu_minuut + minuten_tot) / 1440;
  char buf[40];
  if (dagen_verder == 0)
    snprintf(buf, sizeof(buf), "Wekker %02d:%02d", uur, minuut);
  else if (dagen_verder == 1)
    snprintf(buf, sizeof(buf), "Wekker morgen %02d:%02d", uur, minuut);
  else
    snprintf(buf, sizeof(buf), "Wekker %s %02d:%02d", KORT[(nu_dag - 1 + dagen_verder) % 7], uur,
             minuut);
  return buf;
}

// Valt minuut-van-de-dag `nu` binnen het venster [van, tot)? Werkt ook over middernacht.
inline bool in_venster(int nu, int van, int tot) {
  if (van == tot)
    return false;
  if (van < tot)
    return nu >= van && nu < tot;
  return nu >= van || nu < tot;
}

inline std::string datum_tekst(int day_of_week, int day_of_month, int month) {
  static const char *const DAGEN[] = {"zondag", "maandag", "dinsdag", "woensdag",
                                      "donderdag", "vrijdag", "zaterdag"};
  static const char *const MAANDEN[] = {"januari", "februari", "maart", "april",
                                        "mei", "juni", "juli", "augustus",
                                        "september", "oktober", "november", "december"};
  if (day_of_week < 1 || day_of_week > 7 || month < 1 || month > 12)
    return "";
  char buf[48];
  snprintf(buf, sizeof(buf), "%s %d %s", DAGEN[day_of_week - 1], day_of_month,
           MAANDEN[month - 1]);
  return buf;
}

// Iconen voor de tegels en meldingen: de naam uit Home Assistant (zoals op
// pictogrammers.com/library/mdi) en de code in het lettertype f_icoon
// (scherm.yaml en scherm-vierkant.yaml). Onbekend: `standaard`.
inline const char *icoon(const std::string &naam, const char *standaard = "\U000F0335") {
  static const char *const ICONEN[][2] = {
      {"lightbulb", "\U000F0335"},        {"lightbulb-on", "\U000F06E8"},
      {"lightbulb-group", "\U000F1253"},  {"ceiling-light", "\U000F0769"},
      {"floor-lamp", "\U000F08DD"},       {"desk-lamp", "\U000F095F"},
      {"lamp", "\U000F06B5"},             {"blinds", "\U000F00AC"},
      {"window-shutter", "\U000F111C"},   {"roller-shade", "\U000F1A6B"},
      {"curtains", "\U000F1846"},         {"music", "\U000F075A"},
      {"radio", "\U000F0439"},            {"radio-tower", "\U000F043B"},
      {"speaker", "\U000F04C3"},          {"television", "\U000F0502"},
      {"movie-open", "\U000F0FCE"},       {"fan", "\U000F0210"},
      {"radiator", "\U000F0438"},         {"thermostat", "\U000F0393"},
      {"power-sleep", "\U000F0904"},      {"weather-night", "\U000F0594"},
      {"weather-sunset-up", "\U000F059C"}, {"home", "\U000F02DC"},
      {"sofa", "\U000F04B9"},             {"bed", "\U000F02E3"},
      {"silverware-fork-knife", "\U000F0A70"}, {"lightning-bolt", "\U000F140B"},
      {"book", "\U000F05DA"},             {"power", "\U000F0425"},
      {"light-recessed", "\U000F179B"},   {"wall-sconce", "\U000F091C"},
      // Vooral voor meldingen
      {"bell", "\U000F009A"},             {"information", "\U000F02FC"},
      {"alert", "\U000F0026"},            {"door-open", "\U000F081C"},
      {"washing-machine", "\U000F072A"}, {"battery-alert", "\U000F0083"},
  };
  for (const auto &paar : ICONEN) {
    if (naam == paar[0])
      return paar[1];
  }
  return standaard;
}

// ---- Tegels met status ------------------------------------------------------

// "light.bedlamp" -> "light"
inline std::string domein(const std::string &entiteit) {
  const auto punt = entiteit.find('.');
  return punt == std::string::npos ? "" : entiteit.substr(0, punt);
}

// Is de gekozen mediaspeler de speaker van de klok zelf? Leeg = ja. HA zet soms
// de ruimte voor de naam (media_player.slaapkamer_alarmklok_4b_speaker). eigen
// is de naam zonder ruimte, of "" als de klok dit niet kan.
inline bool eigen_speaker(const std::string &speler, const std::string &eigen) {
  if (eigen.empty())
    return false;
  if (speler.empty() || speler == "media_player." + eigen)
    return true;
  const std::string staart = "_" + eigen;
  return domein(speler) == "media_player" && speler.size() > staart.size() &&
         speler.compare(speler.size() - staart.size(), staart.size(), staart) == 0;
}

// Het attribuut met een percentage voor de statusregel, of "" als er geen is
inline const char *waarde_attribuut(const std::string &domein) {
  if (domein == "light")
    return "brightness";
  if (domein == "cover")
    return "current_position";
  if (domein == "fan")
    return "percentage";
  return "";
}

// Kan deze lamp dimmen? "supported_color_modes" uit HA, bijvoorbeeld
// "[<ColorMode.ONOFF: 'onoff'>]"; "onoff" is altijd de enige als hij erin staat.
// Niets bekend = wel dimbaar.
inline bool lamp_dimbaar(const std::string &standen) { return standen.find("onoff") == std::string::npos; }

// Ruwe attribuutwaarde uit HA naar 0-100, of -1 als er geen is (lamp uit: "None")
inline int waarde_procent(const std::string &domein, const std::string &ruw) {
  char *eind = nullptr;
  const float x = std::strtof(ruw.c_str(), &eind);
  if (ruw.empty() || eind == ruw.c_str() || x != x)
    return -1;
  const float procent = domein == "light" ? x * 100.0f / 255.0f : x;
  if (procent < 0)
    return 0;
  return procent > 100 ? 100 : (int) (procent + 0.5f);
}

// Telt de status als "aan" (tegel licht op, schakelaartje aan)?
inline bool status_aan(const std::string &status) {
  return status == "on" || status == "open" || status == "opening" || status == "playing" ||
         status == "heat" || status == "cool" || status == "heat_cool" || status == "auto";
}

// Tweede regel van een tegel: "Aan · 80%", "Uit", "Open 50%", ...
// Tegels zonder schakelaar (scènes, scripts) tonen alleen wat ze zijn.
inline std::string tegel_status(const std::string &domein, const std::string &status,
                                int procent, bool schakelaar = true) {
  if (!schakelaar) {
    if (domein == "scene")
      return "Scène";
    if (domein == "script")
      return "Script";
    if (domein == "automation")
      return "Automatisering";
    return "";
  }
  if (status.empty())
    return "";
  if (status == "unavailable" || status == "unknown")
    return "Niet beschikbaar";
  char buf[32];
  if (domein == "cover") {
    if (status == "open") {
      if (procent >= 0 && procent < 100) {
        snprintf(buf, sizeof(buf), "Open %d%%", procent);
        return buf;
      }
      return "Open";
    }
    if (status == "closed")
      return "Dicht";
    if (status == "opening")
      return "Gaat open";
    if (status == "closing")
      return "Gaat dicht";
    return status;
  }
  if (domein == "media_player") {
    if (status == "playing")
      return "Speelt";
    if (status == "paused")
      return "Gepauzeerd";
    return "Uit";
  }
  if (status == "on") {
    if (procent >= 0) {
      snprintf(buf, sizeof(buf), "Aan · %d%%", procent);
      return buf;
    }
    return "Aan";
  }
  if (status == "off")
    return "Uit";
  return status;
}

// ---- Klokken in StandBy-stijl -------------------------------------------------

// Nachtstand bij weinig licht, met hysterese zodat het scherm niet knippert
// rond de drempel. NaN (geen sensor) = niet donker.
inline bool donker(float lux, float drempel, bool was_donker) {
  if (std::isnan(lux))
    return false;
  if (was_donker)
    return lux < drempel * 1.5f + 1.0f;
  return lux < drempel;
}

// Klokkleur (select "Klokkleur") als 0xRRGGBB; onbekend = wit
inline uint32_t klok_kleur(const std::string &naam) {
  static const struct { const char *naam; uint32_t kleur; } KLEUREN[] = {
      {"Wit", 0xFFFFFF},   {"Warm", 0xFFE2B8}, {"Oranje", 0xF5A623}, {"Rood", 0xFF5A4E},
      {"Roze", 0xFF7EB6},  {"Paars", 0xB48CFF}, {"Blauw", 0x5AB4FF},  {"Groen", 0x6EDC8C},
  };
  for (const auto &k : KLEUREN) {
    if (naam == k.naam)
      return k.kleur;
  }
  return 0xFFFFFF;
}

// Mengt kleur a met b: t = 0 geeft a, t = 1 geeft b
inline uint32_t meng(uint32_t a, uint32_t b, float t) {
  uint32_t uit = 0;
  for (int schuif = 0; schuif <= 16; schuif += 8) {
    const float ka = (a >> schuif) & 0xFF, kb = (b >> schuif) & 0xFF;
    uit |= (uint32_t) (ka + (kb - ka) * t + 0.5f) << schuif;
  }
  return uit;
}

// Klokkleur op de lcd-klok (Digitaal): "Wit" is daar koel, zoals een echte lcd
inline uint32_t lcd_kleur(const std::string &naam) {
  const uint32_t kleur = klok_kleur(naam);
  return kleur == 0xFFFFFF ? 0xDDF8FF : kleur;
}

// ---- Maan ------------------------------------------------------------------------

// Maanfase 0..1 (0 = nieuwe maan, 0.5 = volle maan) uit de Unix-tijd (UTC)
inline float maan_fase(double unix_utc) {
  const double SYNODISCH = 29.530588853 * 86400.0;
  const double NIEUW = 947182440.0;  // nieuwe maan 6 januari 2000 18:14 UTC
  double f = std::fmod((unix_utc - NIEUW) / SYNODISCH, 1.0);
  if (f < 0)
    f += 1.0;
  return (float) f;
}

// Welk deel van de schijf verlicht is (0..1)
inline float maan_verlicht(float fase) { return (1.0f - std::cos(2.0f * 3.14159265f * fase)) / 2.0f; }

inline const char *maan_fase_naam(float fase) {
  static const char *const NAMEN[] = {"Nieuwe maan",    "Wassende sikkel", "Eerste kwartier",
                                      "Wassende maan",  "Volle maan",      "Afnemende maan",
                                      "Laatste kwartier", "Afnemende sikkel"};
  int i = (int) std::floor(fase * 8.0f + 0.5f) % 8;
  return NAMEN[i < 0 ? 0 : i];
}

// Helderheid (0..1) van punt (nx, ny) op de maanschijf (straal 1, y omlaag),
// zoals vanaf het noordelijk halfrond: wassend licht rechts, afnemend links.
// Zachte terminator en een beetje aardschijn op de donkere kant.
inline float maan_licht(float fase, float nx, float ny) {
  const float r2 = nx * nx + ny * ny;
  if (r2 > 1.0f)
    return 0.0f;
  const float AARDSCHIJN = 0.06f;
  const float breedte = std::sqrt(1.0f - ny * ny);  // halve breedte van de schijf op deze hoogte
  if (breedte < 1e-4f)
    return AARDSCHIJN;
  // Terminator op x = cos(2*pi*fase) * breedte; verlicht aan de kant van de zon
  const float t = std::cos(2.0f * 3.14159265f * fase) * breedte;
  const float x = fase < 0.5f ? nx : -nx;  // wassend: rechts verlicht
  const float zacht = 0.12f;
  float licht = (x - t) / zacht + 0.5f;
  licht = licht < 0 ? 0 : (licht > 1 ? 1 : licht);
  return AARDSCHIJN + (1.0f - AARDSCHIJN) * licht;
}

// Tegen inbranden: verschuiving (dx, dy) voor stap n (dag of uur). Een vaste
// volgorde door de 9 punten van het raster {-max, 0, +max}^2: nooit twee keer
// achter elkaar hetzelfde punt, en elk punt even vaak.
inline void verschuiving(int stap, int max, int &dx, int &dy) {
  static const int VOLGORDE[9] = {4, 0, 8, 2, 6, 1, 7, 3, 5};
  const int i = VOLGORDE[((stap % 9) + 9) % 9];
  dx = (i % 3 - 1) * max;
  dy = (i / 3 - 1) * max;
}

// Digitaal: het blok met de cijfers zweeft omhoog en omlaag, -max tot max.
// Vijf standen: met een stap per uur staat hij elke dag op een andere hoogte.
inline int zweven(int stap, int max) {
  static const int HALVEN[5] = {0, -2, 1, -1, 2};
  return HALVEN[((stap % 5) + 5) % 5] * max / 2;
}

// Kleuren van de vierkante wijzerplaat (select "Wijzerplaat"): de plaat, de
// cijfers/streepjes/wijzers, de kleine tekst en hoe donker de schaduw is.
// Op een lichte plaat zijn cijfers en wijzers donker (zoals geblauwde wijzers).
struct Wijzerplaat {
  uint32_t plaat, merk, sub;
  uint8_t schaduw;  // dekking van de slagschaduw, 0-255
};

inline Wijzerplaat wijzerplaat(const std::string &naam) {
  if (naam == "Zwart")
    return {0x15171B, 0xE8E6E0, 0x8C93A3, 150};
  if (naam == "Zilver")
    return {0xC9CCD1, 0x23324F, 0x4A5163, 70};
  if (naam == "Zalm")
    return {0xE4B49E, 0x2C2A35, 0x6A4A42, 70};
  if (naam == "Groen")
    return {0x1F4A3A, 0xECE7DA, 0xA9C4B5, 130};
  if (naam == "Bordeaux")
    return {0x5A1F2B, 0xEFE6DA, 0xD2A9A9, 130};
  return {0x1D3068, 0xEDE9DD, 0x9FB0D8, 130};  // "Blauw"
}

// Weericoon (MDI) voor de toestand van een weerentiteit in Home Assistant
inline const char *weer_icoon(const std::string &toestand) {
  static const char *const ICONEN[][2] = {
      {"sunny", "\U000F0599"},          {"clear-night", "\U000F0594"},
      {"partlycloudy", "\U000F0595"},   {"cloudy", "\U000F0590"},
      {"rainy", "\U000F0597"},          {"pouring", "\U000F0596"},
      {"snowy", "\U000F0598"},          {"snowy-rainy", "\U000F067F"},
      {"hail", "\U000F0592"},           {"fog", "\U000F0591"},
      {"lightning", "\U000F0593"},      {"lightning-rainy", "\U000F067E"},
      {"windy", "\U000F059D"},          {"windy-variant", "\U000F059E"},
      {"exceptional", "\U000F0026"},
  };
  for (const auto &paar : ICONEN) {
    if (toestand == paar[0])
      return paar[1];
  }
  return "\U000F0590";  // onbekend: bewolkt
}

// Batterij-icoon (MDI) bij een percentage: alarm onder de 20%, anders in
// stappen leeg/half/vol. Zelfde glyphs als het lettertype f_batterij.
inline const char *batterij_icoon(float procent) {
  if (procent < 20)
    return "\U000F0083";  // battery-alert
  if (procent < 45)
    return "\U000F007C";  // battery-30
  if (procent < 75)
    return "\U000F007F";  // battery-60
  return "\U000F0079";    // battery
}

// Vierkante wijzerplaat: het punt op een vierkant (halve zijde `halve`, rond
// het middelpunt) in de richting van `hoek` graden (0 = 12 uur, met de klok mee).
inline void vierkant_rand(float hoek, float halve, float &x, float &y) {
  const float a = hoek * 3.14159265f / 180.0f;
  const float dx = std::sin(a), dy = -std::cos(a);
  const float m = std::fabs(dx) > std::fabs(dy) ? std::fabs(dx) : std::fabs(dy);
  x = dx * halve / m;
  y = dy * halve / m;
}

// Ster i van de vaste sterrenhemel (pseudo-willekeurig, steeds hetzelfde)
inline void ster(int i, int breedte, int hoogte, int &x, int &y, int &grootte) {
  uint32_t h = 2166136261u ^ (uint32_t) i;
  auto volgende = [&h]() {
    h ^= h << 13;
    h ^= h >> 17;
    h ^= h << 5;
    return h;
  };
  volgende();
  x = (int) (volgende() % (uint32_t) breedte);
  y = (int) (volgende() % (uint32_t) hoogte);
  grootte = 1 + (int) (volgende() % 3);
}

inline const char *melodie(const std::string &naam) {
  if (naam == "Mario")
    return "mario:d=4,o=5,b=100:16e6,16e6,32p,8e6,16c6,8e6,8g6,8p,8g,8p,8c6,16p,8g,16p,8e,16p,8a,8b,16a#,8a,16g.,16e6,16g6,8a6,16f6,8g6,8e6,16c6,16d6,8b";
  if (naam == "Zacht")
    return "zacht:d=4,o=5,b=60:8c,8e,8g,2c6,8p,8g,8e,2c";
  // "Klassiek" - het bekende piep-piep van een wekker
  return "klassiek:d=16,o=6,b=200:c,p,c,p,c,p,c,4p,c,p,c,p,c,p,c,4p";
}

// ---- Instelbare pagina's (fase 4) ---------------------------------------------

// Bestemmingen bij het swipen links/rechts. De klok is altijd de eerste.
enum Pagina : int { P_KLOK = 0, P_VERLICHTING, P_KLIMAAT, P_MUZIEK, P_SCENES, P_WEKKER, P_CAMERA, P_AANTAL };

// Optie uit "Pagina N" naar een bestemming, of -1 voor "Uit"/onbekend
inline int pagina_nummer(const std::string &optie) {
  if (optie == "Verlichting")
    return P_VERLICHTING;
  if (optie == "Klimaat")
    return P_KLIMAAT;
  if (optie == "Muziek")
    return P_MUZIEK;
  if (optie == "Scènes")
    return P_SCENES;
  if (optie == "Wekker")
    return P_WEKKER;
  if (optie == "Camera")
    return P_CAMERA;
  return -1;
}

// Volgorde van de pagina's: de klok, dan de gekozen pagina's (dubbele en "Uit"
// overgeslagen; Camera alleen als het bord een camera heeft). Geeft het aantal.
inline int pagina_volgorde(const std::string *opties, int n, bool camera, int *uit) {
  int aantal = 0;
  uit[aantal++] = P_KLOK;
  for (int i = 0; i < n; i++) {
    const int p = pagina_nummer(opties[i]);
    if (p < 0 || (p == P_CAMERA && !camera))
      continue;
    bool dubbel = false;
    for (int j = 0; j < aantal; j++)
      dubbel = dubbel || uit[j] == p;
    if (!dubbel)
      uit[aantal++] = p;
  }
  return aantal;
}

// Volgende (richting +1) of vorige (-1) index in de volgorde, zonder rondgaan
inline int pagina_stap(int index, int richting, int aantal) {
  const int nieuw = index + richting;
  return nieuw < 0 || nieuw >= aantal ? index : nieuw;
}

// Indeling van een tegelpagina: "Rijen" (5 brede, dimbare rijen onder elkaar),
// "Rijen + knoppen" (4 rijen en daaronder tegel 5-8 als knoppen naast elkaar),
// "4 tegels" (2x2), "6 tegels" (3x2), "9 tegels" (3x3).
// tegel_rijen: hoeveel tegels (vanaf de eerste) een brede rij zijn.
inline int tegel_rijen(const std::string &indeling) {
  if (indeling == "Rijen")
    return 5;
  if (indeling == "Rijen + knoppen")
    return 4;
  return 0;
}
inline int tegel_aantal(const std::string &indeling) {
  if (indeling == "Rijen")
    return 5;
  if (indeling == "Rijen + knoppen")
    return 8;
  if (indeling == "4 tegels")
    return 4;
  if (indeling == "9 tegels")
    return 9;
  return 6;
}
// Staand/vierkant scherm: 6 = 3 rijen x 2; liggend (7"): 6 = 2 rijen x 3.
// Rijen (5): 5 x 1.
inline void tegel_raster(int aantal, bool liggend, int &rijen, int &kolommen) {
  if (aantal == 5) {
    rijen = 5;
    kolommen = 1;
  } else if (aantal == 4) {
    rijen = kolommen = 2;
  } else if (aantal == 9) {
    rijen = kolommen = 3;
  } else {
    rijen = liggend ? 2 : 3;
    kolommen = liggend ? 3 : 2;
  }
}

// Vorm van tegel `index` (1-9) bij `rijen` rijen (tegel_rijen): een brede rij,
// een knop in de knoppenrij onder de rijen, of een gewone tegel in het raster.
enum TegelVorm { V_TEGEL = 0, V_RIJ = 1, V_KNOP = 2 };
inline TegelVorm tegel_vorm(int index, int rijen) {
  if (rijen <= 0)
    return V_TEGEL;
  return index <= rijen ? V_RIJ : V_KNOP;
}

// Gedraagt de tegel zich als schakelaar (status, aan/uit, lang drukken voor
// details) of als scène (alleen aanzetten)? "Automatisch": scènes, scripts,
// automatiseringen en knoppen zijn scènes, de rest schakelaars.
inline bool tegel_is_schakelaar(const std::string &soort, const std::string &entiteit) {
  if (soort == "Aan/uit")
    return true;
  if (soort == "Scène/script")
    return false;
  const std::string d = domein(entiteit);
  return !(d == "scene" || d == "script" || d == "automation" || d == "button" || d == "input_button");
}

// Klokontwerp na `huidig` in richting +1/-1, alleen ontwerpen die aan staan
// (actief[i]). Staat er geen enkele aan, dan alle ontwerpen.
inline int ontwerp_stap(int huidig, int richting, const bool *actief, int n) {
  bool een = false;
  for (int i = 0; i < n; i++)
    een = een || actief[i];
  for (int s = 1; s <= n; s++) {
    const int i = ((huidig + richting * s) % n + n) % n;
    if (!een || actief[i])
      return i;
  }
  return huidig;
}

// Kleurthema's: achtergrond van de pagina's, kaarten en tegels
struct Thema {
  uint32_t pagina, kaart, tegel, titel;
};
inline Thema thema(const std::string &naam) {
  if (naam == "Zwart")
    return {0x000000, 0x141414, 0x1C1C1C, 0x9A9A9A};
  if (naam == "Blauw")
    return {0x07101F, 0x13233D, 0x1A2E4F, 0xA8BEDF};
  if (naam == "Warm")
    return {0x120C08, 0x2A2019, 0x352820, 0xD2B8A0};
  return {0x0E1118, 0x262B36, 0x262B36, 0xF0F2F6};  // Donker (standaard, glaskaarten)
}
inline uint32_t accent_kleur(const std::string &naam) {
  if (naam == "Geel")
    return 0xF5C35A;
  if (naam == "Blauw")
    return 0x5AA9F5;
  if (naam == "Groen")
    return 0x5AD08A;
  if (naam == "Roze")
    return 0xF57AB4;
  if (naam == "Wit")
    return 0xFFFFFF;
  return 0xF5A623;  // Oranje (standaard)
}

// ---- Airco (bv. Daikin Perfera) -------------------------------------------------

// Knoppen op de klimaatkaart, in deze volgorde; de HA-stand (hvac_mode) erbij.
// Daikin noemt "automatisch" heat_cool.
static const char *const AIRCO_STANDEN[] = {"off", "heat_cool", "cool", "heat", "dry", "fan_only"};
static const int AIRCO_AANTAL = 6;

// Index van een HA-stand in AIRCO_STANDEN ("auto" telt als heat_cool), of -1
inline int airco_index(const std::string &stand) {
  const std::string s = stand == "auto" ? "heat_cool" : stand;
  for (int i = 0; i < AIRCO_AANTAL; i++)
    if (s == AIRCO_STANDEN[i])
      return i;
  return -1;
}

// Nederlandse naam van een stand ("cool" -> "Koelen")
inline const char *airco_naam(const std::string &stand) {
  switch (airco_index(stand)) {
    case 0: return "Uit";
    case 1: return "Automatisch";
    case 2: return "Koelen";
    case 3: return "Verwarmen";
    case 4: return "Drogen";
    case 5: return "Ventileren";
    default: return "";
  }
}

// Icoon (MDI) voor een stand: power, thermostat-auto, snowflake, fire, water-percent, fan
inline const char *airco_icoon(const std::string &stand) {
  static const char *const ICONEN[] = {"\U000F0425", "\U000F1B17", "\U000F0717",
                                       "\U000F0238", "\U000F058E", "\U000F0210"};
  const int i = airco_index(stand);
  return i < 0 ? "\U000F0393" : ICONEN[i];  // onbekend: thermostat
}

// "Koelen · nu 22,1°" (alleen de delen die er zijn)
inline std::string airco_status(const std::string &stand, float nu) {
  std::string tekst = airco_naam(stand);
  if (nu == nu) {
    char buf[24];
    snprintf(buf, sizeof(buf), "nu %.1f\u00B0", nu);
    for (char *c = buf; *c; c++)
      if (*c == '.')
        *c = ',';
    tekst += tekst.empty() ? buf : std::string(" \u00B7 ") + buf;
  }
  return tekst;
}

// "21,5\u00B0", of "--" als er geen temperatuur is
inline std::string graden(float t) {
  if (t != t)
    return "--";
  char buf[16];
  snprintf(buf, sizeof(buf), "%.1f\u00B0", t);
  std::string s = buf;
  const size_t punt = s.find('.');
  if (punt != std::string::npos)
    s[punt] = ',';
  return s;
}

// Lijst uit HA naar losse woorden: "['auto', '1']" of "[<HVACMode.OFF: 'off'>, ...]"
inline std::vector<std::string> lijst(const std::string &ruw) {
  std::vector<std::string> uit;
  size_t a = 0;
  while ((a = ruw.find_first_of("'\"", a)) != std::string::npos) {
    const size_t b = ruw.find(ruw[a], a + 1);
    if (b == std::string::npos)
      break;
    uit.push_back(ruw.substr(a + 1, b - a - 1));
    a = b + 1;
  }
  return uit;
}

// Heeft de airco knop `nr` (AIRCO_STANDEN)? Zolang HA niets heeft gemeld: ja
inline bool airco_heeft(int nr, const std::vector<std::string> &standen) {
  if (standen.empty())
    return true;
  for (const std::string &s : standen)
    if (airco_index(s) == nr)
      return true;
  return false;
}

// Zoals de airco stand `nr` zelf noemt (automatisch is "heat_cool" of "auto")
inline std::string airco_stand_ha(int nr, const std::vector<std::string> &standen) {
  bool auto_ = false;
  for (const std::string &s : standen) {
    if (s == AIRCO_STANDEN[nr])
      return s;
    auto_ = auto_ || s == "auto";
  }
  return nr == 1 && auto_ ? "auto" : AIRCO_STANDEN[nr];
}

// Een stap warmer of kouder, binnen wat de airco kan
inline float airco_stap(float doel, int richting, float stap, float min, float max) {
  if (stap <= 0)
    stap = 0.5f;
  const float nieuw = std::round((doel + richting * stap) / stap) * stap;
  return nieuw < min ? min : (nieuw > max ? max : nieuw);
}

inline std::string kleine_letter(std::string t) {
  if (!t.empty())
    t[0] = (char) std::tolower((unsigned char) t[0]);
  return t;
}

// Nederlandse naam van een ventilatorstand, luchtrichting of extra
inline std::string airco_optie(const std::string &waarde) {
  static const char *const NAMEN[][2] = {
      {"auto", "Auto"}, {"silence", "Stil"}, {"quiet", "Stil"}, {"low", "Laag"}, {"medium", "Midden"},
      {"middle", "Midden"}, {"high", "Hoog"}, {"off", "Uit"}, {"on", "Aan"}, {"vertical", "Verticaal"},
      {"horizontal", "Horizontaal"}, {"both", "Beide"}, {"3d", "3D"}, {"none", "Geen"}, {"away", "Afwezig"},
      {"eco", "Eco"}, {"boost", "Turbo"}, {"powerful", "Turbo"}, {"sleep", "Slapen"}, {"comfort", "Comfort"},
      {"home", "Thuis"}, {"activity", "Actief"}};
  std::string klein = waarde;
  for (char &c : klein)
    c = c == '_' ? ' ' : (char) std::tolower((unsigned char) c);
  for (const auto &n : NAMEN)
    if (klein == n[0])
      return n[1];
  if (!klein.empty())
    klein[0] = (char) std::toupper((unsigned char) klein[0]);
  return klein;
}

// "Open 60%", "Open", "Dicht" of "--"
inline std::string gordijn_stand(float x) {
  if (x != x)
    return "--";
  if (x < 1)
    return "Dicht";
  return x > 99 ? "Open" : "Open " + std::to_string((int) (x + 0.5f)) + "%";
}

// ---- Tijdlijn van de muziek --------------------------------------------------------

// "2026-12-25 09:00:00.12+00:00" naar Unix-tijd, of 0
inline int64_t iso_tijd(const std::string &t) {
  int j, m, d, u, min, s, zu = 0, zm = 0;
  if (std::sscanf(t.c_str(), "%d-%d-%d%*1[ T]%d:%d:%d", &j, &m, &d, &u, &min, &s) != 6)
    return 0;
  const size_t z = t.find_first_of("+-", 19);
  int zone = 0;
  if (z != std::string::npos && std::sscanf(t.c_str() + z + 1, "%d:%d", &zu, &zm) == 2)
    zone = (zu * 60 + zm) * (t[z] == '-' ? -60 : 60);
  // Dagen sinds 1-1-1970 (Howard Hinnant, days_from_civil)
  j -= m <= 2;
  const int64_t tijdperk = (j >= 0 ? j : j - 399) / 400;
  const int64_t jr = j - tijdperk * 400;
  const int64_t dag = (153 * (m + (m > 2 ? -3 : 9)) + 2) / 5 + d - 1;
  const int64_t dagen = tijdperk * 146097 + jr * 365 + jr / 4 - jr / 100 + dag - 719468;
  return dagen * 86400 + u * 3600 + min * 60 + s - zone;
}

// HA meldt af en toe waar het nummer was, en wanneer; ertussen telt de klok door
struct Tijdlijn {
  float duur = 0, positie = 0;
  int64_t sinds = 0;
  float laatst = 0;
  float nu(int64_t klok, bool speelt) {
    if (speelt && this->sinds > 0 && klok >= this->sinds)
      this->laatst = this->positie + (float) (klok - this->sinds);
    else if (this->laatst < this->positie || this->laatst_sinds != this->sinds)
      this->laatst = this->positie;
    this->laatst_sinds = this->sinds;
    if (this->laatst > this->duur)
      this->laatst = this->duur;
    return this->laatst < 0 ? this->laatst = 0 : this->laatst;
  }
  int64_t laatst_sinds = 0;
};
inline Tijdlijn tijdlijn;

// Seconden naar "3:07" of "1:02:03"
inline std::string minuten(float seconden) {
  const int s = seconden > 0 ? (int) seconden : 0;
  char buf[24];
  if (s >= 3600)
    snprintf(buf, sizeof(buf), "%d:%02d:%02d", s / 3600, s / 60 % 60, s % 60);
  else
    snprintf(buf, sizeof(buf), "%d:%02d", s / 60, s % 60);
  return buf;
}

// ---- Instellen op het scherm zelf (klok-instellen.yaml) ----------------------------

// Knoppen van "Helder na aanraken", in minuten (0 = altijd)
static const int FEL_KEUZES[6] = {1, 5, 15, 30, 60, 0};

inline int fel_keuze(int minuten) {
  for (int i = 0; i < 6; i++)
    if (FEL_KEUZES[i] == minuten)
      return i;
  return -1;
}

// Tijd (minuten na middernacht) eerder of later, op hele stappen en de klok rond
inline int klok_stap(int tijd, int stap) {
  const int s = stap < 0 ? -stap : stap;
  const int nieuw = stap > 0 ? tijd / s * s + s : (tijd + s - 1) / s * s - s;
  return (nieuw + 1440) % 1440;
}

inline std::string uur_minuut(int tijd) {
  char buf[16];
  snprintf(buf, sizeof(buf), "%02d:%02d", tijd / 60 % 24, tijd % 60);
  return buf;
}

// Koppelingen tussen onderdelen die elkaar niet kennen: het camerapakket (alleen
// P4) zet camera_tonen (true = camerapagina tonen, false = terug naar de
// hoofdpagina); de navigatie zet navigeer (+1/-1 = volgende/vorige pagina).
inline std::function<void(bool)> camera_tonen;
inline std::function<void(int)> navigeer;

// Camera-URL uit het attribuut entity_picture van een camera in HA
// ("/api/camera_proxy/camera.x?token=..."), met de breedte die HA moet leveren
inline std::string camera_url(const std::string &ha_url, const std::string &plaatje, int breedte) {
  if (plaatje.empty() || plaatje == "None")
    return "";
  std::string url = ha_url;
  while (!url.empty() && url.back() == '/')
    url.pop_back();
  url += plaatje;
  url += plaatje.find('?') == std::string::npos ? "?" : "&";
  url += "width=" + std::to_string(breedte);
  return url;
}

// Adres van de cover uit entity_picture en entity_picture_local. Liefst via HA
// ("/api/media_player_proxy/..."): dat is http in huis. Alleen als HA dat niet
// geeft het internetadres zelf. "" = geen cover.
inline std::string hoes_url(const std::string &ha_url, const std::string &plaatje, const std::string &lokaal) {
  if (plaatje.empty() || plaatje == "None")
    return "";
  const std::string &pad = plaatje[0] != '/' && !lokaal.empty() && lokaal[0] == '/' ? lokaal : plaatje;
  if (pad[0] != '/')
    return pad.compare(0, 4, "http") == 0 ? pad : "";
  std::string url = ha_url;
  while (!url.empty() && url.back() == '/')
    url.pop_back();
  return url + pad;
}

// Radiozenders die in HA zijn ingesteld (radio-namen.yaml); leeg = de
// zender uit instellingen.yaml
struct Radio {
  std::string naam, adres;
};
inline Radio radio[3];

inline std::string radio_adres(int nr, const std::string &standaard) {
  return nr < 0 || nr > 2 || radio[nr].adres.empty() ? standaard : radio[nr].adres;
}

// Welke van de drie zenders speelt een speaker in huis af? Te zien aan het
// adres dat HA meldt (media_content_id). Sonos zet er soms iets anders voor dan
// "https://", dus dat telt niet mee. -1 = iets anders.
inline int radio_van(const std::string &inhoud) {
  for (int i = 0; i < 3; i++) {
    const auto p = radio[i].adres.find("://");
    const std::string kaal = p == std::string::npos ? "" : radio[i].adres.substr(p + 3);
    const auto q = kaal.empty() ? std::string::npos : inhoud.find(kaal);
    // Niet ".../radio2" herkennen in ".../radio2-extra"
    if (q != std::string::npos && (q + kaal.size() == inhoud.size() || inhoud[q + kaal.size()] == '?'))
      return i;
  }
  return -1;
}

// Zonder spaties en regeleinden eromheen (geplakte tekst)
inline std::string bijgeknipt(const std::string &t) {
  const char *const wit = " \t\r\n";
  const auto a = t.find_first_not_of(wit);
  return a == std::string::npos ? "" : t.substr(a, t.find_last_not_of(wit) - a + 1);
}

// Staat pagina `p` nu in beeld?
inline bool op_pagina(const std::vector<int> &volgorde, int index, int p) {
  return index >= 0 && index < (int) volgorde.size() && volgorde[index] == p;
}

// ---- Slaaptimer (slaaptimer.yaml) ----

// Slaapgeluiden, in de volgorde van de tegels. De eerste vier maakt de klok zelf.
static const char *const SLAAPGELUIDEN[] = {"Regen", "Golven", "Bos", "Ruis", "Radio", "Muziek"};
constexpr int SLAAP_RADIO = 4, SLAAP_MUZIEK = 5;
constexpr int SLAAP_MINUTEN[] = {15, 30, 45, 60, 90};

inline int slaap_index(const std::string &naam) {
  for (int i = 0; i < 6; i++)
    if (naam == SLAAPGELUIDEN[i])
      return i;
  return SLAAP_RADIO;
}

// Hoe hard nog (0-1): aan het eind zakt het geluid langzaam weg, over de
// tweede helft van de tijd maar nooit langer dan een kwartier.
inline float slaap_sterkte(int over_s, int totaal_s) {
  const int weg = std::min(totaal_s / 2, 15 * 60);
  if (over_s <= 0)
    return 0;
  return over_s >= weg ? 1.0f : (float) over_s / weg;
}

// Dezelfde sterkte als demping in dB, 0-50. In het kwadraat: het oor hoort
// verhoudingen, dus zo zakt het gelijkmatig.
inline int slaap_demping(float sterkte) {
  if (sterkte <= 0.056f)
    return 50;
  return (int) std::lround(-40.0f * std::log10(std::min(sterkte, 1.0f)));
}

inline std::string slaap_tekst(const std::string &naam, int over_s) {
  return naam + " \u00B7 " + std::to_string(std::max(1, (over_s + 59) / 60)) + " min";
}

// ---- Ochtendscherm (ochtendscherm.yaml) ----

inline const char *groet(int uur) {
  return uur < 12 ? "Goedemorgen" : uur < 18 ? "Goedemiddag" : "Goedenavond";
}

inline const char *weer_naam(const std::string &toestand) {
  static const char *const NAMEN[][2] = {
      {"sunny", "Zonnig"},          {"clear-night", "Helder"},
      {"partlycloudy", "Half bewolkt"}, {"cloudy", "Bewolkt"},
      {"rainy", "Regen"},           {"pouring", "Zware regen"},
      {"snowy", "Sneeuw"},          {"snowy-rainy", "Natte sneeuw"},
      {"hail", "Hagel"},            {"fog", "Mist"},
      {"lightning", "Onweer"},      {"lightning-rainy", "Onweer met regen"},
      {"windy", "Veel wind"},       {"windy-variant", "Bewolkt met wind"},
      {"exceptional", "Bijzonder weer"},
  };
  for (const auto &paar : NAMEN)
    if (toestand == paar[0])
      return paar[1];
  return "";
}

// Plaatje bij het weer: 0 zon, 1 zon met wolk, 2 wolk, 3 regen, 4 sneeuw, 5 onweer, 6 maan
inline int weer_plaatje(const std::string &toestand) {
  if (toestand == "sunny")
    return 0;
  if (toestand == "clear-night")
    return 6;
  if (toestand == "partlycloudy" || toestand == "windy")
    return 1;
  if (toestand == "rainy" || toestand == "pouring")
    return 3;
  if (toestand == "snowy" || toestand == "snowy-rainy" || toestand == "hail")
    return 4;
  if (toestand == "lightning" || toestand == "lightning-rainy")
    return 5;
  return 2;
}

// Windkracht (Beaufort) uit de snelheid en eenheid van Home Assistant, of -1
inline int windkracht(float snelheid, const std::string &eenheid) {
  if (std::isnan(snelheid) || snelheid < 0)
    return -1;
  const float ms = eenheid == "m/s" ? snelheid : eenheid == "mph" ? snelheid * 0.44704f
                 : eenheid == "kn" ? snelheid * 0.51444f : eenheid == "ft/s" ? snelheid * 0.3048f
                 : snelheid / 3.6f;
  return std::min(12, (int) std::lround(std::pow(ms / 0.836f, 2.0f / 3.0f)));
}

inline std::vector<std::string> splits(const std::string &t, char teken) {
  std::vector<std::string> uit;
  size_t van = 0;
  while (true) {
    const size_t tot = t.find(teken, van);
    uit.push_back(t.substr(van, tot == std::string::npos ? tot : tot - van));
    if (tot == std::string::npos)
      return uit;
    van = tot + 1;
  }
}

// Getal, of NaN als er geen staat ("None", leeg)
inline float getal(const std::string &t) {
  char *eind = nullptr;
  const float x = std::strtof(t.c_str(), &eind);
  return eind == t.c_str() ? NAN : x;
}

// Wat het ochtendscherm laat zien. De teksten komen van de sjablonen in
// ochtendscherm.yaml:
//   dag     "D;max;min;wind;eenheid"
//   uren    "U;8:0.0;9:1.2;..."         regen in mm per uur
//   agenda  "A\n09:30|Overleg\n|Vrij"   zonder tijd = de hele dag
struct Ochtend {
  float max = NAN, min = NAN;
  int wind = -1;
  bool uren_bekend = false, agenda_bekend = false;
  float regen[24] = {};
  std::vector<std::pair<std::string, std::string>> agenda;

  bool lees_dag(const std::string &t) {
    const auto d = splits(t, ';');
    if (d.size() < 5 || d[0] != "D")
      return false;
    max = getal(d[1]);
    min = getal(d[2]);
    wind = windkracht(getal(d[3]), d[4]);
    return true;
  }

  bool lees_uren(const std::string &t) {
    const auto d = splits(t, ';');
    if (d.size() < 2 || d[0] != "U")
      return false;
    std::fill(std::begin(regen), std::end(regen), 0.0f);
    for (size_t i = 1; i < d.size(); i++) {
      const auto deel = splits(d[i], ':');
      const float uur = getal(deel[0]), mm = deel.size() > 1 ? getal(deel[1]) : NAN;
      if (uur >= 0 && uur < 24 && mm > 0)
        regen[(int) uur] = mm;
    }
    return uren_bekend = true;
  }

  bool lees_agenda(const std::string &t) {
    if (t.empty() || t[0] != 'A')
      return false;
    agenda.clear();
    const auto d = splits(t, '\n');
    for (size_t i = 1; i < d.size(); i++) {
      const size_t streep = d[i].find('|');
      if (streep != std::string::npos)
        agenda.push_back({bijgeknipt(d[i].substr(0, streep)), bijgeknipt(d[i].substr(streep + 1))});
    }
    return agenda_bekend = true;
  }

  float regen_totaal(int vanaf) const {
    float som = 0;
    for (int u = std::max(0, vanaf); u < 24; u++)
      som += regen[u];
    return som;
  }

  // "Regen vanaf 11:00", "Regen tot 10:00", "Droog vandaag", ...
  std::string regen_tekst(int nu_uur) const {
    constexpr float NAT = 0.1f;
    nu_uur = std::clamp(nu_uur, 0, 23);
    int u = nu_uur;
    const bool nat = regen[u] >= NAT;
    while (u < 24 && (regen[u] >= NAT) == nat)
      u++;
    char buf[32];
    if (u == 24)
      return nat ? "De hele dag regen" : "Droog vandaag";
    snprintf(buf, sizeof(buf), nat ? "Regen tot %02d:00" : "Regen vanaf %02d:00", u);
    return buf;
  }
};

inline Ochtend ochtend;

inline std::string millimeter(float mm) {
  char buf[16];
  if (mm > 0 && mm < 1)
    snprintf(buf, sizeof(buf), "0,%d mm", std::clamp((int) std::lround(mm * 10), 1, 9));
  else
    snprintf(buf, sizeof(buf), "%d mm", (int) std::lround(mm));
  return buf;
}

}  // namespace alarmklok
