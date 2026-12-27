// Test van de rekenlogica in esphome/alarmklok.h, zonder ESPHome of hardware.
// Draaien:  g++ -std=c++17 -Wall -Werror -o /tmp/test_alarmklok tests/test_alarmklok.cpp && /tmp/test_alarmklok
#include "../esphome/alarmklok.h"
#include "../esphome/hoes_cache.h"
#include "../esphome/radio_info.h"

#include <algorithm>
#include <cmath>
#include <cstdio>
#include <cstring>
#include <string>

static int fouten = 0;

#define CONTROLEER(x)                                                  \
  do {                                                                 \
    if (!(x)) {                                                        \
      std::printf("FOUT %s:%d: %s\n", __FILE__, __LINE__, #x);         \
      fouten++;                                                        \
    }                                                                  \
  } while (0)

using namespace alarmklok;

// Dagen volgen ESPTime: 1 = zondag ... 7 = zaterdag. Minuten = minuut van de dag.
static const int ZO = 1, MA = 2, DI = 3, VR = 6, ZA = 7;

int main() {
  // wekdag_actief
  CONTROLEER(wekdag_actief("Werkdagen", MA) && wekdag_actief("Werkdagen", VR));
  CONTROLEER(!wekdag_actief("Werkdagen", ZA) && !wekdag_actief("Werkdagen", ZO));
  CONTROLEER(wekdag_actief("Weekend", ZA) && wekdag_actief("Weekend", ZO));
  CONTROLEER(!wekdag_actief("Weekend", DI));
  CONTROLEER(wekdag_actief("Dinsdag", DI) && !wekdag_actief("Dinsdag", MA));
  CONTROLEER(wekdag_actief("Zondag", ZO) && !wekdag_actief("Zondag", ZA));
  CONTROLEER(wekdag_actief("Elke dag", VR) && wekdag_actief("Eenmalig", ZO));

  // minuten_tot_wekker: later vandaag, morgen, over het weekend, precies nu
  CONTROLEER(minuten_tot_wekker("Werkdagen", 7 * 60, MA, 6 * 60) == 60);
  CONTROLEER(minuten_tot_wekker("Werkdagen", 7 * 60, MA, 8 * 60) == 23 * 60);
  CONTROLEER(minuten_tot_wekker("Werkdagen", 7 * 60, VR, 8 * 60) == 3 * 1440 - 60);
  CONTROLEER(minuten_tot_wekker("Dinsdag", 7 * 60, DI, 7 * 60) == 7 * 1440);
  CONTROLEER(minuten_tot_wekker("Weekend", 8 * 60 + 30, ZA, 23 * 60 + 30) == 9 * 60);

  // volgende_wekker_tekst
  CONTROLEER(volgende_wekker_tekst(60, MA, 6 * 60, 7, 0) == "Wekker 07:00");
  CONTROLEER(volgende_wekker_tekst(23 * 60, MA, 8 * 60, 7, 0) == "Wekker morgen 07:00");
  CONTROLEER(volgende_wekker_tekst(3 * 1440 - 60, VR, 8 * 60, 7, 0) == "Wekker ma 07:00");

  // eerstvolgende_wekker en wekker_na_overslaan over drie wekkers
  {
    const WekkerInfo w[3] = {
        {true, "Werkdagen", 7 * 60},     // 1: werkdagen 07:00
        {true, "Weekend", 9 * 60},       // 2: weekend 09:00
        {false, "Elke dag", 6 * 60},     // 3: uit
    };
    int m = 0;
    // Maandag 06:00: wekker 1 over een uur
    CONTROLEER(eerstvolgende_wekker(w, 3, MA, 6 * 60, m) == 0 && m == 60);
    // Overslaan: daarna dinsdag 07:00
    CONTROLEER(wekker_na_overslaan(w, 3, MA, 6 * 60, m) == 0 && m == 60 + 1440);
    // Vrijdag 08:00: volgende is zaterdag 09:00 (wekker 2)
    CONTROLEER(eerstvolgende_wekker(w, 3, VR, 8 * 60, m) == 1 && m == 1440 + 60);
    // ...overslaan: zondag 09:00, ook wekker 2
    CONTROLEER(wekker_na_overslaan(w, 3, VR, 8 * 60, m) == 1 && m == 2 * 1440 + 60);
    // Zondag 10:00: overslaan van ma 07:00 geeft di 07:00
    CONTROLEER(wekker_na_overslaan(w, 3, ZO, 10 * 60, m) == 0 && m == 21 * 60 + 1440);
    // Alles uit: geen wekker
    const WekkerInfo uit[1] = {{false, "Elke dag", 7 * 60}};
    CONTROLEER(eerstvolgende_wekker(uit, 1, MA, 0, m) == -1 && m == -1);
    CONTROLEER(wekker_na_overslaan(uit, 1, MA, 0, m) == -1 && m == -1);
    // Eenmalige wekker overslaan: daarna is hij op, dus komt de andere wekker
    const WekkerInfo een[2] = {{true, "Eenmalig", 7 * 60}, {true, "Elke dag", 8 * 60}};
    CONTROLEER(wekker_na_overslaan(een, 2, MA, 6 * 60, m) == 1 && m == 2 * 60);
    const WekkerInfo alleen_een[1] = {{true, "Eenmalig", 7 * 60}};
    CONTROLEER(wekker_na_overslaan(alleen_een, 1, MA, 6 * 60, m) == -1 && m == -1);
  }

  // feestdag_overslaan: alleen werkdagen-wekkers, alleen als HA "geen werkdag" zegt
  CONTROLEER(feestdag_overslaan(true, "Werkdagen", 0));
  CONTROLEER(!feestdag_overslaan(true, "Werkdagen", 1));
  CONTROLEER(!feestdag_overslaan(true, "Werkdagen", -1));  // geen HA: gewoon afgaan
  CONTROLEER(!feestdag_overslaan(false, "Werkdagen", 0));
  CONTROLEER(!feestdag_overslaan(true, "Elke dag", 0));
  CONTROLEER(!feestdag_overslaan(true, "Maandag", 0));

  // in_venster (nachtstand), ook over middernacht
  CONTROLEER(in_venster(23 * 60, 22 * 60 + 30, 7 * 60));
  CONTROLEER(in_venster(3 * 60, 22 * 60 + 30, 7 * 60));
  CONTROLEER(!in_venster(12 * 60, 22 * 60 + 30, 7 * 60));
  CONTROLEER(!in_venster(5, 5, 5));

  // iconen en melodieën
  CONTROLEER(std::strcmp(icoon("fan"), "\U000F0210") == 0);
  CONTROLEER(std::strcmp(icoon("bestaat-niet"), "\U000F0335") == 0);
  CONTROLEER(std::strcmp(icoon("bell"), "\U000F009A") == 0);
  CONTROLEER(std::strcmp(icoon("bestaat-niet", "\U000F009A"), "\U000F009A") == 0);
  CONTROLEER(std::strncmp(melodie("Mario"), "mario:", 6) == 0);
  CONTROLEER(std::strncmp(melodie("iets anders"), "klassiek:", 9) == 0);

  // Tegels met status
  CONTROLEER(domein("light.bedlamp") == "light" && domein("geen_punt") == "");
  // Muziekpagina: de eigen speaker, ook met de ruimte ervoor, of een andere
  CONTROLEER(eigen_speaker("", "klok_speaker") && eigen_speaker("media_player.klok_speaker", "klok_speaker"));
  CONTROLEER(eigen_speaker("media_player.slaapkamer_klok_speaker", "klok_speaker"));
  CONTROLEER(!eigen_speaker("media_player.sonos", "klok_speaker") && !eigen_speaker("light.x_klok_speaker", "klok_speaker"));
  CONTROLEER(!eigen_speaker("media_player.anderklok_speaker", "klok_speaker"));
  CONTROLEER(!eigen_speaker("", "") && !eigen_speaker("media_player.klok_speaker", ""));
  CONTROLEER(std::strcmp(waarde_attribuut("cover"), "current_position") == 0);
  CONTROLEER(std::strcmp(waarde_attribuut("switch"), "") == 0);
  CONTROLEER(waarde_procent("light", "255") == 100 && waarde_procent("light", "128") == 50);
  CONTROLEER(waarde_procent("light", "None") == -1 && waarde_procent("light", "") == -1);
  CONTROLEER(waarde_procent("cover", "37") == 37 && waarde_procent("fan", "150") == 100);
  CONTROLEER(status_aan("on") && status_aan("open") && !status_aan("off") && !status_aan("closed"));
  CONTROLEER(tegel_status("light", "on", 80) == "Aan · 80%");
  CONTROLEER(tegel_status("light", "on", -1) == "Aan" && tegel_status("switch", "off", -1) == "Uit");
  CONTROLEER(tegel_status("cover", "open", 50) == "Open 50%" && tegel_status("cover", "open", 100) == "Open");
  CONTROLEER(tegel_status("cover", "closed", 0) == "Dicht");
  CONTROLEER(tegel_status("media_player", "playing", -1) == "Speelt");
  CONTROLEER(tegel_status("light", "unavailable", -1) == "Niet beschikbaar");
  CONTROLEER(tegel_status("scene", "2026-10-22T10:00:00", -1, false) == "Scène");
  CONTROLEER(tegel_status("light", "", -1) == "");

  // StandBy-klokken
  CONTROLEER(!donker(NAN, 5, false) && donker(3, 5, false) && !donker(6, 5, false));
  CONTROLEER(donker(7, 5, true) && !donker(9, 5, true));  // hysterese: uit pas boven 8.5
  CONTROLEER(klok_kleur("Oranje") == 0xF5A623 && klok_kleur("onbekend") == 0xFFFFFF);
  CONTROLEER(meng(0x000000, 0xFFFFFF, 0.5f) == 0x808080 && meng(0x102030, 0x102030, 0.3f) == 0x102030);
  CONTROLEER(lcd_kleur("Wit") == 0xDDF8FF && lcd_kleur("Oranje") == 0xF5A623);

  // Maan
  {
    // Volle maan 26 oktober 2026 ~05:12 UTC, nieuwe maan 10 oktober 2026 ~16:50 UTC
    const float vol = maan_fase(1792991520.0);
    const float nieuw = maan_fase(1791651000.0);
    CONTROLEER(std::fabs(vol - 0.5f) < 0.02f);
    CONTROLEER(nieuw < 0.03f || nieuw > 0.97f);  // gemiddelde maand: tot ~1 dag verschil
    CONTROLEER(std::strcmp(maan_fase_naam(0.5f), "Volle maan") == 0);
    CONTROLEER(std::strcmp(maan_fase_naam(0.26f), "Eerste kwartier") == 0);
    CONTROLEER(std::strcmp(maan_fase_naam(0.97f), "Nieuwe maan") == 0);
    CONTROLEER(std::fabs(maan_verlicht(0.5f) - 1.0f) < 1e-4f && maan_verlicht(0.0f) < 1e-4f);
    // Eerste kwartier: rechts licht, links donker; buiten de schijf niets
    CONTROLEER(maan_licht(0.25f, 0.5f, 0.0f) > 0.9f && maan_licht(0.25f, -0.5f, 0.0f) < 0.1f);
    CONTROLEER(maan_licht(0.75f, -0.5f, 0.0f) > 0.9f && maan_licht(0.75f, 0.5f, 0.0f) < 0.1f);
    CONTROLEER(maan_licht(0.5f, 0.0f, 0.0f) > 0.9f && maan_licht(0.0f, 0.0f, 0.0f) < 0.1f);
    CONTROLEER(maan_licht(0.5f, 0.9f, 0.9f) == 0.0f);
    int x, y, g, x2, y2, g2;
    ster(3, 100, 50, x, y, g);
    ster(3, 100, 50, x2, y2, g2);
    CONTROLEER(x == x2 && y == y2 && x < 100 && y < 50 && g >= 1 && g <= 3);
  }

  // Eigen dagen: ma, wo en vr (bit 0 = zondag)
  {
    const int mwv = 1 << 1 | 1 << 3 | 1 << 5;
    const std::string m = dagen_modus("Eigen dagen", mwv);
    CONTROLEER(m == "Dagen:0101010");
    CONTROLEER(!wekdag_actief(m, 1) && wekdag_actief(m, 2) && !wekdag_actief(m, 3) && wekdag_actief(m, 6) && !wekdag_actief(m, 7));
    CONTROLEER(minuten_tot_wekker(m, 7 * 60, 2, 8 * 60) == 2 * 1440 - 60);  // ma 08:00 -> wo 07:00
    CONTROLEER(minuten_tot_wekker(m, 7 * 60, 6, 8 * 60) == 3 * 1440 - 60);  // vr 08:00 -> ma 07:00
    CONTROLEER(dagen_masker(m) == mwv && dagen_keuze(mwv) == "Eigen dagen");
    CONTROLEER(dagen_modus("Eigen dagen", 0) == "Elke dag");
    CONTROLEER(dagen_modus("Werkdagen", mwv) == "Werkdagen");
    for (const char *k : {"Elke dag", "Werkdagen", "Weekend", "Eenmalig", "Dinsdag", "Zondag"})
      CONTROLEER(dagen_keuze(dagen_masker(k)) == k);
    CONTROLEER(over_tekst(580) == "Gaat af over 9 uur en 40 min");
    CONTROLEER(over_tekst(5) == "Gaat af over 5 min" && over_tekst(120) == "Gaat af over 2 uur");
    CONTROLEER(over_tekst(3000) == "Gaat af over 2 dagen");
    for (int n = 0; n < 12; n++) {
      CONTROLEER(zweven(n, 60) >= -60 && zweven(n, 60) <= 60);
      CONTROLEER(zweven(n, 60) != zweven(n + 1, 60));
      CONTROLEER(zweven(n, 60) != zweven(n + 24, 60));  // morgen op dit uur
    }
  }

  // Alleen een lamp met "onoff" kan niet dimmen
  CONTROLEER(!lamp_dimbaar("[<ColorMode.ONOFF: 'onoff'>]") && !lamp_dimbaar("['onoff']"));
  CONTROLEER(lamp_dimbaar("[<ColorMode.COLOR_TEMP: 'color_temp'>, <ColorMode.XY: 'xy'>]"));
  CONTROLEER(lamp_dimbaar("[<ColorMode.BRIGHTNESS: 'brightness'>]") && lamp_dimbaar("None") && lamp_dimbaar(""));

  // Verschuiving tegen inbranden: binnen het raster, 9 verschillende punten,
  // nooit twee keer achter elkaar hetzelfde (ook niet over de rand van 9)
  {
    bool gezien[3][3] = {};
    int vx = 0, vy = 0;
    verschuiving(-1, 8, vx, vy);
    for (int n = 0; n < 9; n++) {
      int dx, dy;
      verschuiving(n, 8, dx, dy);
      CONTROLEER(dx >= -8 && dx <= 8 && dy >= -8 && dy <= 8 && dx % 8 == 0 && dy % 8 == 0);
      CONTROLEER(dx != vx || dy != vy);
      gezien[dy / 8 + 1][dx / 8 + 1] = true;
      vx = dx;
      vy = dy;
    }
    int aantal = 0;
    for (auto &rij : gezien)
      for (bool g : rij)
        aantal += g;
    CONTROLEER(aantal == 9);
  }

  // Vierkante wijzerplaat: 12 uur boven, 3 uur rechts, 1:30 in de hoek
  {
    float x, y;
    vierkant_rand(0, 100, x, y);
    CONTROLEER(std::fabs(x) < 0.01f && std::fabs(y + 100) < 0.01f);
    vierkant_rand(90, 100, x, y);
    CONTROLEER(std::fabs(x - 100) < 0.01f && std::fabs(y) < 0.01f);
    vierkant_rand(45, 100, x, y);
    CONTROLEER(std::fabs(x - 100) < 0.01f && std::fabs(y + 100) < 0.01f);
    vierkant_rand(30, 100, x, y);  // 1 uur: op de bovenrand
    CONTROLEER(std::fabs(y + 100) < 0.01f && x > 57 && x < 58);
  }

  // Wijzerplaat en weer
  CONTROLEER(wijzerplaat("Blauw").plaat == 0x1D3068 && wijzerplaat("onbekend").plaat == 0x1D3068);
  CONTROLEER(wijzerplaat("Zilver").merk == 0x23324F);  // lichte plaat: donkere wijzers
  CONTROLEER(std::strcmp(weer_icoon("sunny"), "\U000F0599") == 0);
  CONTROLEER(std::strcmp(weer_icoon("rainy"), "\U000F0597") == 0);
  CONTROLEER(std::strcmp(weer_icoon("iets"), "\U000F0590") == 0);
  CONTROLEER(std::strcmp(batterij_icoon(5), "\U000F0083") == 0);
  CONTROLEER(std::strcmp(icoon("battery-alert"), "\U000F0083") == 0);
  CONTROLEER(std::strcmp(batterij_icoon(19.9f), "\U000F0083") == 0);
  CONTROLEER(std::strcmp(batterij_icoon(20), "\U000F007C") == 0);
  CONTROLEER(std::strcmp(batterij_icoon(60), "\U000F007F") == 0);
  CONTROLEER(std::strcmp(batterij_icoon(100), "\U000F0079") == 0);

  // Instelbare pagina's
  {
    const std::string opties[6] = {"Verlichting", "Uit", "Klimaat", "Verlichting", "Camera", "Wekker"};
    int v[P_AANTAL + 1];
    int n = pagina_volgorde(opties, 6, false, v);
    CONTROLEER(n == 4 && v[0] == P_KLOK && v[1] == P_VERLICHTING && v[2] == P_KLIMAAT && v[3] == P_WEKKER);
    n = pagina_volgorde(opties, 6, true, v);
    CONTROLEER(n == 5 && v[3] == P_CAMERA && v[4] == P_WEKKER);
    const std::string leeg[2] = {"Uit", "Uit"};
    CONTROLEER(pagina_volgorde(leeg, 2, true, v) == 1 && v[0] == P_KLOK);
    CONTROLEER(pagina_stap(0, -1, 4) == 0 && pagina_stap(0, 1, 4) == 1 && pagina_stap(3, 1, 4) == 3);
    CONTROLEER(pagina_nummer("Scènes") == P_SCENES && pagina_nummer("Iets") == -1);
  }
  {
    int r, k;
    CONTROLEER(tegel_aantal("4 tegels") == 4 && tegel_aantal("9 tegels") == 9 && tegel_aantal("x") == 6);
    tegel_raster(4, false, r, k);
    CONTROLEER(r == 2 && k == 2);
    tegel_raster(6, false, r, k);
    CONTROLEER(r == 3 && k == 2);
    tegel_raster(6, true, r, k);
    CONTROLEER(r == 2 && k == 3);
    tegel_raster(9, true, r, k);
    CONTROLEER(r == 3 && k == 3);
  }
  CONTROLEER(tegel_is_schakelaar("Automatisch", "light.bed"));
  CONTROLEER(!tegel_is_schakelaar("Automatisch", "scene.film") && !tegel_is_schakelaar("Automatisch", "script.x"));
  CONTROLEER(tegel_is_schakelaar("Aan/uit", "script.x") && !tegel_is_schakelaar("Scène/script", "light.bed"));
  {
    bool aan[8] = {true, false, false, true, false, false, false, true};
    CONTROLEER(ontwerp_stap(0, 1, aan, 8) == 3 && ontwerp_stap(3, 1, aan, 8) == 7 && ontwerp_stap(7, 1, aan, 8) == 0);
    CONTROLEER(ontwerp_stap(0, -1, aan, 8) == 7);
    bool geen[8] = {};
    CONTROLEER(ontwerp_stap(2, 1, geen, 8) == 3);
  }
  CONTROLEER(thema("Zwart").kaart == 0x141414 && thema("onbekend").kaart == 0x262B36);
  CONTROLEER(accent_kleur("Groen") == 0x5AD08A && accent_kleur("x") == 0xF5A623);
  CONTROLEER(camera_url("http://ha:8123/", "/api/camera_proxy/camera.d?token=ab", 800) ==
             "http://ha:8123/api/camera_proxy/camera.d?token=ab&width=800");
  CONTROLEER(hoes_url("http://ha:8123/", "/api/mp?token=a", "/api/oud") == "http://ha:8123/api/mp?token=a");
  CONTROLEER(hoes_url("http://ha:8123", "https://i.nl/x.jpg", "/api/mp?token=a") == "http://ha:8123/api/mp?token=a");
  CONTROLEER(hoes_url("http://ha:8123", "https://i.nl/x.jpg", "") == "https://i.nl/x.jpg");
  CONTROLEER(hoes_url("http://ha", "", "/api/oud").empty() && hoes_url("http://ha", "None", "").empty());
  CONTROLEER(bijgeknipt("  a b \n") == "a b" && bijgeknipt(" \n").empty() && bijgeknipt("x") == "x");
  CONTROLEER(radio_adres(1, "s") == "s" && radio_adres(7, "s") == "s");
  radio[1].adres = "http://x";
  CONTROLEER(radio_adres(1, "s") == "http://x" && radio_adres(0, "s") == "s");
  {
    const auto bewaard = radio[2];
    radio[2].adres = "https://ice.nl/radio2";
    CONTROLEER(radio_van("https://ice.nl/radio2") == 2 && radio_van("x-rincon-mp3radio://ice.nl/radio2") == 2);
    CONTROLEER(radio_van("aac://https://ice.nl/radio2?a=1") == 2);
    CONTROLEER(radio_van("https://ice.nl/radio2-extra") == -1 && radio_van("") == -1 && radio_van("x-sonos-spotify:abc") == -1);
    radio[2] = bewaard;
  }
  CONTROLEER(op_pagina({0, 3}, 1, P_MUZIEK) && !op_pagina({0, 3}, 0, P_MUZIEK) && !op_pagina({}, 0, P_MUZIEK));
  CONTROLEER(camera_url("http://ha:8123", "", 800).empty() && camera_url("http://ha", "None", 8).empty());

  // Titel van de radio (radio_info.h)
  {
    using namespace radioinfo;
    CONTROLEER(stream_titel("StreamTitle='De Dijk - Nergens goed voor';") == "De Dijk - Nergens goed voor");
    CONTROLEER(stream_titel("StreamTitle='Guns N' Roses - Don't Cry';StreamUrl='';") == "Guns N' Roses - Don't Cry");
    CONTROLEER(stream_titel("StreamTitle='';").empty() && stream_titel("onzin").empty() && stream_titel("StreamTitle='").empty());
    CONTROLEER(stream_titel("StreamTitle='Caf\xE9';") == "Caf\u00E9" && naar_utf8("Caf\u00E9") == "Caf\u00E9");
    std::string a, t;
    splits("A - B - C", a, t);
    CONTROLEER(a == "A" && t == "B - C");
    splits("Het nieuws", a, t);
    CONTROLEER(a.empty() && t == "Het nieuws");
    CONTROLEER(lijkt("The Kid LAROI & Justin Bieber", "The Kid Laroi") && !lijkt("U2", "Blau2u2x"));
    CONTROLEER(!lijkt("", "x") && lijkt("Feels, Pt. 2", "Feels Pt. 2") && !lijkt("Queen", "Abba"));
    CONTROLEER(norm("Beyonc\u00E9 & \u017Diga \u0141\u00F3d\u017A") == "beyonceandzigalodz" && norm("Zo\u00EB") == "zoe");
    // Andere spelling of ander schrift
    CONTROLEER(lijkt("Blof", "BL\u00D8F") && norm("\u00C6 \u0152 \u00DF \u00DE\u00F0") == "aeoessthd" && norm("\u00D7\u00F7").empty());
    CONTROLEER(norm("Merry X-Mas & XMAS") == "merrychristmasandchristmas" && norm("Xmass Xma") == "xmassxma" && norm("maxmas") == "maxmas");
    CONTROLEER(lijkt("Merry Christmas Everybody", "Merry Xmas Everybody") && norm("Don\u2019t \u2026") == "dont");
    CONTROLEER(lijkt("\u041A\u0438\u043D\u043E", "\u041A\u0418\u041D\u041E") && lijkt("\u0391\u03BB\u03AD\u03BE\u03B7\u03C2", "\u0391\u039B\u0395\u039E\u0397\u03A3"));
    CONTROLEER(!lijkt("\u041A\u0438\u043D\u043E", "\u041C\u0443\u043C\u0438\u0439 \u0422\u0440\u043E\u043B\u043B\u044C") && !lijkt("\u043D\u043E", "\u043A\u0438\u043D\u043E"));
    CONTROLEER(norm("\xC3") == "" && norm("a\xFF\xE2\x82") == "a");
    CONTROLEER(url_tekst("a & \u00E9") == "a%20%26%20%C3%A9");
    // Liedje, programma of reclame (voorbeelden uit de Volumio-plugin)
    for (const char *x : {"Queen - Radio Ga Ga", "Crowded House - Weather With You", "Mac Miller - Good News", "Adele - Spotlight"})
      CONTROLEER(is_liedje(x, "Radio 538"));
    for (const char *x : {"dynamic_break_1", "commercial-in", "ADBREAK_END", "Commercial", "Reclame", "Song - Spot", "Qmusic - Reclame"})
      CONTROLEER(is_reclame(x) && !is_liedje(x, "Qmusic"));
    for (const char *x : {"Jingle Qmusic", "Adele - Spotlight", "Qmusic", ""})
      CONTROLEER(!is_reclame(x));
    CONTROLEER(!is_liedje("NPO 3FM - 3FM Serious Request - BNNVARA", "NPO 3FM") && !is_liedje("Qmusic nieuws", "Qmusic"));
    CONTROLEER(net("PAUL MCCARTNEY") == "Paul McCartney" && net("SINEAD O'CONNOR") == "Sinead O'Connor");
    CONTROLEER(net("MACKLEMORE") == "Macklemore" && net("BEYONC\u00C9") == "Beyonc\u00E9" && net("a-ha") == "a-ha");
    CONTROLEER(splits_liedje("Shape of You - ED SHEERAN", a, t) && a == "Ed Sheeran" && t == "Shape of You");
    CONTROLEER(!splits_liedje("ABBA - Waterloo", a, t) && a == "ABBA" && t == "Waterloo");
    CONTROLEER(!splits_liedje("KELLY CLARKSON - UNDERNEATH THE TREE", a, t) && a == "Kelly Clarkson" && t == "Underneath The Tree");
    CONTROLEER(kaal("Heroes (2017 Remaster)") == "Heroes" && kaal("Heroes - 2017 Remaster") == "Heroes");
    CONTROLEER(kaal("Heroes (Live)") == "Heroes (Live)" && kaal("Stay (feat. X) [Radio Edit]") == "Stay" && kaal("A (B)", true) == "A");
    CONTROLEER(eerste_artiest("Hugel & Topic & Arash") == "Hugel" && eerste_artiest("Queen") == "Queen");
    // iTunes: omgekeerd gestuurd, en het eigen album boven een verzamelaar of live-versie
    const std::string it = R"x( { "resultCount":3, "results": [
      {"wrapperType":"track", "artistName":"Son Mieux", "collectionName":"Greatest Hits", "trackName":"Feels, Pt. 2", "artworkUrl100":"https://x/hits/100x100bb.jpg"},
      {"artistName":"Son Mieux", "collectionName":"Los", "trackName":"Feels, Pt. 2 (Live)", "artworkUrl100":"https://x/live/100x100bb.jpg", "n":[{"a":"}]\"" }]},
      {"artistName":"Son Mieux", "collectionName":"24 Hours", "trackName":"Feels, Pt. 2", "p":-1.5, "artworkUrl100":"https:\/\/x\/goed\/100x100bb.jpg"}] } )x";
    auto r = passend(itunes_lezen(it, 144), "Feels Pt. 2", "SON MIEUX");
    CONTROLEER(r.size() == 3 && r[0].omgekeerd && r[0].rang == 0 && r[2].rang >= ANDERE_OPNAME);
    Info i;
    splits("Feels Pt. 2 - SON MIEUX", i.artiest, i.titel);
    overnemen(r[0], i);
    CONTROLEER(i.artiest == "Son Mieux" && i.titel == "Feels, Pt. 2" && i.cover == "https://x/goed/144x144bb.jpg");
    CONTROLEER(passend(itunes_lezen(it, 144), "Queen", "Radio Ga Ga").empty() && itunes_lezen("", 1).empty() && itunes_lezen("{\"results\":[{\"a", 1).empty());
    // MusicBrainz: geen verzamelalbum, wel de single
    const std::string mb = R"x({"count":1,"recordings":[{"id":"r","score":100,"title":"Waterloo","artist-credit":[{"name":"ABBA","joinphrase":" & "},{"name":"X"}],
      "releases":[{"status":"Official","release-group":{"id":"g1","title":"Pop","primary-type":"Album","secondary-types":["Compilation"]}},
      {"status":"Bootleg","release-group":{"id":"g2","title":"B","primary-type":"Album"}},
      {"status":"Official","release-group":{"id":"g3","title":"Waterloo","primary-type":"Single"}}]}]})x";
    const auto m = mb_lezen(mb);
    CONTROLEER(m.size() == 1 && m[0].artiest == "ABBA & X" && m[0].cover == "https://coverartarchive.org/release-group/g3/front-250");
    // Volgorde per zender leren
    Volgorde v;
    leer(v, true), leer(v, true);
    CONTROLEER(geleerd(v) == -1);
    leer(v, true);
    CONTROLEER(geleerd(v) == 1);
    // Een leeg blokje, dan een titel van 16 bytes, in brokjes van 3
    TitelLezer l;
    const std::string s = std::string("mmmmm") + '\0' + "mmmmm" + '\1' + "StreamTitle='X';" + "mmm";
    for (size_t p = 0; p < s.size() && l.lees(s.data() + p, std::min<size_t>(3, s.size() - p), 5); p += 3) {
    }
    CONTROLEER(l.klaar && stream_titel(l.tekst) == "X");
  }

  // Covers in het geheugen
  {
    using namespace hoescache;
    // Zelfde album: zelfde naam, ook met een gast erbij
    CONTROLEER(sleutel("Back to Black", "Amy Winehouse", "Rehab") == sleutel("Back To Black", "Amy Winehouse, Gast", "X"));
    CONTROLEER(sleutel("Greatest Hits", "Queen", "") != sleutel("Greatest Hits", "ABBA", ""));
    CONTROLEER(sleutel("", "ABBA", "SOS") != sleutel("", "ABBA", "Fernando") && sleutel("X", "", "Y").empty());
    static int vrij;
    vrij = 2;
    static uint8_t ruimte[3][4];
    Cache c([](size_t) -> uint8_t * { return vrij > 0 ? ruimte[--vrij] : nullptr; }, 3);
    const uint8_t p1[4] = {1, 1, 1, 1}, p2[4] = {2, 2, 2, 2}, p3[4] = {3, 3, 3, 3};
    CONTROLEER(c.zoek("a") == nullptr && c.bewaar("", p1, 4) == nullptr);
    CONTROLEER(c.bewaar("a", p1, 4) && c.bewaar("b", p2, 4) && c.zoek("a")[0] == 1);
    // Geheugen op: de langst niet gebruikte (b) gaat eruit
    CONTROLEER(c.bewaar("c", p3, 4)[0] == 3 && c.aantal() == 2);
    CONTROLEER(c.zoek("b") == nullptr && c.zoek("a")[0] == 1 && c.zoek("c")[3] == 3);
    CONTROLEER(c.bewaar("d", p1, 3) == nullptr);
    // Aantal bereikt
    vrij = 3;
    Cache e([](size_t) -> uint8_t * { return ruimte[--vrij]; }, 1);
    CONTROLEER(e.bewaar("a", p1, 4) && e.bewaar("b", p2, 4) && e.aantal() == 1 && e.zoek("b")[0] == 2);
  }

  // Rijen en airco
  CONTROLEER(tegel_rijen("Rijen") == 5 && tegel_rijen("6 tegels") == 0 && tegel_aantal("Rijen") == 5);
  CONTROLEER(tegel_rijen("Rijen + knoppen") == 4 && tegel_aantal("Rijen + knoppen") == 8);
  CONTROLEER(tegel_vorm(4, 4) == V_RIJ && tegel_vorm(5, 4) == V_KNOP && tegel_vorm(8, 4) == V_KNOP);
  CONTROLEER(tegel_vorm(5, 5) == V_RIJ && tegel_vorm(1, 0) == V_TEGEL && tegel_vorm(9, 0) == V_TEGEL);
  {
    int r, k;
    tegel_raster(5, false, r, k);
    CONTROLEER(r == 5 && k == 1);
  }
  CONTROLEER(airco_index("cool") == 2 && airco_index("auto") == 1 && airco_index("x") == -1);
  CONTROLEER(std::string(airco_naam("heat")) == "Verwarmen" && std::string(airco_naam("iets")).empty());
  CONTROLEER(std::strcmp(airco_icoon("cool"), "\U000F0717") == 0 && std::strcmp(airco_icoon("?"), "\U000F0393") == 0);
  CONTROLEER(airco_status("cool", 22.1f) == "Koelen \u00B7 nu 22,1\u00B0");
  CONTROLEER(airco_status("", 21.0f) == "nu 21,0\u00B0" && airco_status("off", NAN) == "Uit");

  // Aircopagina
  {
    const auto s = lijst("[<HVACMode.OFF: 'off'>, <HVACMode.COOL: 'cool'>, <HVACMode.AUTO: 'auto'>]");
    CONTROLEER(s.size() == 3 && s[0] == "off" && s[2] == "auto");
    CONTROLEER(lijst("['Auto', '1']").size() == 2 && lijst("None").empty() && lijst("['half").empty());
    CONTROLEER(airco_heeft(2, s) && !airco_heeft(3, s) && airco_heeft(1, s) && airco_heeft(3, {}));
    CONTROLEER(airco_stand_ha(1, s) == "auto" && airco_stand_ha(1, {}) == "heat_cool" && airco_stand_ha(2, s) == "cool");
  }
  CONTROLEER(airco_stap(21.5f, 1, 0.5f, 10, 32) == 22 && airco_stap(32, 1, 0.5f, 10, 32) == 32);
  CONTROLEER(airco_stap(10, -1, 1, 10, 32) == 10 && airco_stap(20, 1, 0, 10, 32) == 20.5f);
  CONTROLEER(airco_optie("Silence") == "Stil" && airco_optie("boost") == "Turbo" && airco_optie("extra_hard") == "Extra hard");
  CONTROLEER(graden(21.5f) == "21,5\u00B0" && graden(NAN) == "--" && kleine_letter("Auto") == "auto");
  CONTROLEER(gordijn_stand(60) == "Open 60%" && gordijn_stand(0) == "Dicht" && gordijn_stand(100) == "Open");

  // Instellen op het scherm
  CONTROLEER(fel_keuze(30) == 3 && fel_keuze(0) == 5 && fel_keuze(7) == -1);
  CONTROLEER(klok_stap(1350, 15) == 1365 && klok_stap(1430, 15) == 0 && klok_stap(0, -15) == 1425 && klok_stap(422, -15) == 420);
  CONTROLEER(uur_minuut(1350) == "22:30" && uur_minuut(5) == "00:05");

  // Tijdlijn van de muziek
  CONTROLEER(iso_tijd("2026-12-25 09:00:00.123456+00:00") == 1798189200);
  CONTROLEER(iso_tijd("2026-12-25T10:00:00+01:00") == 1798189200 && iso_tijd("None") == 0 && iso_tijd("1970-01-01 00:00:09") == 9);
  CONTROLEER(minuten(105) == "1:45" && minuten(3723) == "1:02:03" && minuten(-4) == "0:00");
  {
    Tijdlijn t;
    t.duur = 240;
    t.positie = 10;
    t.sinds = 1000;
    CONTROLEER(t.nu(1030, true) == 40 && t.nu(1050, false) == 40);  // pauze: blijft staan
    t.positie = 42;
    t.sinds = 1032;
    CONTROLEER(t.nu(1090, false) == 42 && t.nu(1040, true) == 50 && t.nu(9999, true) == 240);
    t.positie = 0;  // volgend nummer
    t.sinds = 10000;
    CONTROLEER(t.nu(10001, true) == 1);
  }

  // Gemiste wekker (dag 5 = donderdag, 07:20:30)
  {
    const int64_t nu = 1792732830, wek = nu - 30 - 20 * 60;  // 07:00:00
    WekkerInfo w[3] = {{true, "Werkdagen", 420}, {false, "Elke dag", 430}, {true, "Weekend", 435}};
    int g;
    CONTROLEER(gemiste_wekker(w, 3, 5, 440, nu, wek - 3600, 60, g) == 0 && g == 20);
    CONTROLEER(gemiste_wekker(w, 3, 5, 440, nu, wek, 60, g) == -1);       // al afgehandeld
    CONTROLEER(gemiste_wekker(w, 3, 5, 440, nu, 0, 60, g) == -1);         // net geflasht
    CONTROLEER(gemiste_wekker(w, 3, 5, 440, nu, wek - 3600, 15, g) == -1);  // te lang geleden
    CONTROLEER(gemiste_wekker(w, 3, 7, 440, nu, wek - 3600, 60, g) == 2 && g == 5);  // zaterdag
    w[1].aan = true;
    CONTROLEER(gemiste_wekker(w, 3, 5, 440, nu, wek - 3600, 60, g) == 1 && g == 10);  // de laatste
    // Deze minuut zelf, en over middernacht (vrijdag 00:10, wekker van donderdag 23:50)
    WekkerInfo n[1] = {{true, "Donderdag", 1430}};
    CONTROLEER(gemiste_wekker(n, 1, 6, 10, nu, 1, 60, g) == 0 && g == 20);
    CONTROLEER(gemiste_wekker(n, 1, 5, 10, nu, 1, 60, g) == -1);
    CONTROLEER(gemiste_wekker(n, 1, 5, 1430, nu, 1, 60, g) == 0 && g == 0);
    CONTROLEER(gemiste_wekker(n, 1, 5, 1429, nu, 1, 60, g) == -1);
    WekkerInfo z[1] = {{true, "Zaterdag", 1430}};
    CONTROLEER(gemiste_wekker(z, 1, 1, 10, nu, 1, 60, g) == 0);  // zondag na middernacht
  }

  // Slaaptimer
  CONTROLEER(slaap_index("Bos") == 2 && slaap_index("Muziek") == SLAAP_MUZIEK && slaap_index("?") == SLAAP_RADIO);
  CONTROLEER(slaap_sterkte(1800, 1800) == 1 && slaap_sterkte(900, 1800) == 1 && slaap_sterkte(450, 1800) == 0.5f);
  CONTROLEER(slaap_sterkte(900, 5400) == 1 && slaap_sterkte(0, 1800) == 0 && slaap_sterkte(-5, 0) == 0);
  CONTROLEER(slaap_demping(1) == 0 && slaap_demping(0.5f) == 12 && slaap_demping(0) == 50 && slaap_demping(0.06f) <= 50);
  CONTROLEER(slaap_tekst("Regen", 1440) == "Regen \u00B7 24 min" && slaap_tekst("Bos", 5) == "Bos \u00B7 1 min");

  // Ochtendscherm
  CONTROLEER(std::string(groet(7)) == "Goedemorgen" && std::string(groet(12)) == "Goedemiddag");
  CONTROLEER(windkracht(18, "km/h") == 3 && windkracht(5, "m/s") == 3 && windkracht(NAN, "") == -1 && windkracht(130, "km/h") == 12);
  CONTROLEER(std::string(weer_naam("rainy")) == "Regen" && weer_plaatje("fog") == 2 && weer_plaatje("sunny") == 0);
  {
    Ochtend o;
    CONTROLEER(!o.lees_dag("None") && !o.lees_uren("") && !o.lees_agenda("None"));
    CONTROLEER(o.lees_dag("D;14.2;None;18;km/h") && o.max == 14.2f && std::isnan(o.min) && o.wind == 3);
    CONTROLEER(o.lees_uren("U;7:0.0;11:0.5;12:3;24:9;x") && o.uren_bekend);
    CONTROLEER(o.regen_tekst(7) == "Regen vanaf 11:00" && o.regen_tekst(11) == "Regen tot 13:00" && o.regen_tekst(13) == "Droog vandaag");
    CONTROLEER(o.regen_totaal(7) == 3.5f && o.regen_totaal(12) == 3);
    CONTROLEER(o.lees_uren("U;23:2") && o.regen_tekst(23) == "De hele dag regen");
    CONTROLEER(o.lees_agenda("A\n|Vrij\n09:30|Overleg | zaal 2") && o.agenda.size() == 2);
    CONTROLEER(o.agenda[0].first.empty() && o.agenda[1].first == "09:30" && o.agenda[1].second == "Overleg | zaal 2");
    CONTROLEER(o.lees_agenda("A") && o.agenda.empty() && o.agenda_bekend);
  }
  CONTROLEER(millimeter(0) == "0 mm" && millimeter(0.04f) == "0,1 mm" && millimeter(3.6f) == "4 mm");

  if (fouten == 0)
    std::printf("Alle tests geslaagd\n");
  return fouten == 0 ? 0 : 1;
}
