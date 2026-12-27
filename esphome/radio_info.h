#pragma once
// Wat speelt er op de radio? Zenders sturen titel en artiest mee in hun stream
// ("ICY"-metadata). De mediaspeler van ESPHome slaat die over, dus halen we ze
// apart op: kort verbinden, het eerste blokje lezen en weer ophangen. De cover
// en de juiste schrijfwijze komen van iTunes, en anders van MusicBrainz met zijn
// Cover Art Archive (geen account nodig).
//
// Alles met netwerk draait in een eigen taak, zodat het scherm niet hapert:
//   vraag(...)   vanuit de hoofdlus: haal op voor deze zender
//   antwoord(..) vanuit de hoofdlus: is er iets binnen?
// Gebruikt vanuit onderdelen/media-eigen.yaml (4B) en radio-ha.yaml (4").
#include <algorithm>
#include <cctype>
#include <cstdint>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <functional>
#include <initializer_list>
#include <mutex>
#include <string>
#include <vector>

#ifdef USE_ESP32
#include <esp_crt_bundle.h>
#include <esp_http_client.h>
#include <esp_timer.h>
#include <freertos/FreeRTOS.h>
#include <freertos/idf_additions.h>
#include <freertos/task.h>
#else
#include <thread>
#endif

namespace radioinfo {

struct Info {
  bool gelukt = false;  // er was contact met de zender
  bool heeft = true;    // de zender stuurt titels mee
  bool nieuw = false;   // titel, artiest en cover zijn ingevuld
  bool druk = false;    // geen cover, maar een catalogus gaf geen antwoord: later nog eens
  std::string adres, ruw, titel, artiest, cover;
};

// ---- Tekst (getest in tests/test_alarmklok.cpp) -------------------------------

inline void utf8_erbij(std::string &uit, uint32_t c) {
  if (c < 0x80) {
    uit += (char) c;
  } else if (c < 0x800) {
    uit += (char) (0xC0 | (c >> 6));
    uit += (char) (0x80 | (c & 0x3F));
  } else if (c < 0x10000) {
    uit += (char) (0xE0 | (c >> 12));
    uit += (char) (0x80 | ((c >> 6) & 0x3F));
    uit += (char) (0x80 | (c & 0x3F));
  } else {
    uit += (char) (0xF0 | (c >> 18));
    uit += (char) (0x80 | ((c >> 12) & 0x3F));
    uit += (char) (0x80 | ((c >> 6) & 0x3F));
    uit += (char) (0x80 | (c & 0x3F));
  }
}

// Sommige zenders sturen Latin-1 in plaats van UTF-8
inline std::string naar_utf8(const std::string &t) {
  bool goed = true;
  for (size_t i = 0; i < t.size() && goed;) {
    const uint8_t c = t[i];
    const int n = c < 0x80 ? 0 : (c >> 5) == 6 ? 1 : (c >> 4) == 14 ? 2 : (c >> 3) == 30 ? 3 : -1;
    goed = n >= 0 && i + n < t.size();
    for (int j = 1; goed && j <= n; j++)
      goed = ((uint8_t) t[i + j] >> 6) == 2;
    i += n + 1;
  }
  if (goed)
    return t;
  std::string uit;
  for (char c : t)
    utf8_erbij(uit, (uint8_t) c);
  return uit;
}

inline std::string knip(const std::string &t) {
  const char *const wit = " \t\r\n";
  const auto a = t.find_first_not_of(wit);
  return a == std::string::npos ? "" : t.substr(a, t.find_last_not_of(wit) - a + 1);
}

// "StreamTitle='Artiest - Titel';StreamUrl='';" -> "Artiest - Titel"
inline std::string stream_titel(const std::string &meta) {
  const std::string sleutel = "StreamTitle='";
  const auto a = meta.find(sleutel);
  if (a == std::string::npos)
    return "";
  const auto begin = a + sleutel.size();
  auto eind = meta.find("';", begin);  // in de titel zelf mag een ' staan
  if (eind == std::string::npos)
    eind = meta.rfind('\'');
  if (eind == std::string::npos || eind < begin)
    return "";
  return knip(naar_utf8(meta.substr(begin, eind - begin)));
}

// "Artiest - Titel" -> twee delen; zonder streepje is alles de titel
inline void splits(const std::string &ruw, std::string &artiest, std::string &titel) {
  const auto p = ruw.find(" - ");
  artiest = p == std::string::npos ? "" : knip(ruw.substr(0, p));
  titel = p == std::string::npos ? ruw : knip(ruw.substr(p + 3));
}

// ---- Is het een liedje? --------------------------------------------------------
// Regels en zoekvolgorde komen uit de Volumio-plugin "Extended Cover Finder"
// (github.com/Perjan-smul/volumio-radio-covers, branch musicbrainz).

inline std::string klein(const std::string &t) {
  std::string uit = t;
  for (size_t i = 0; i < uit.size(); i++) {
    const uint8_t c = uit[i];
    if (c < 0x80)
      uit[i] = (char) std::tolower(c);
    else if (c == 0xC3 && i + 1 < uit.size()) {
      const uint8_t d = uit[++i];
      if (d >= 0x80 && d <= 0x9E && d != 0x97)
        uit[i] = (char) (d + 0x20);
    }
  }
  return uit;
}

using Woorden = std::initializer_list<const char *>;
inline bool heeft(const std::string &t, Woorden w) {
  for (const char *x : w)
    if (t.find(x) != std::string::npos)
      return true;
  return false;
}
// Als los woord
inline bool woord(const std::string &t, Woorden w) {
  for (const char *x : w) {
    const size_t n = std::strlen(x);
    for (size_t p = t.find(x); p != std::string::npos; p = t.find(x, p + 1)) {
      const bool links = p == 0 || !(std::isalnum((unsigned char) t[p - 1]) || (uint8_t) t[p - 1] >= 0x80);
      const bool rechts = p + n >= t.size() || !(std::isalnum((unsigned char) t[p + n]) || (uint8_t) t[p + n] >= 0x80);
      if (links && rechts)
        return true;
    }
  }
  return false;
}

// Code van de zenderautomaat: "dynamic_break_1", "commercial-in"
inline bool is_code(const std::string &t) {
  return t.find(' ') == std::string::npos &&
         (t.find('_') != std::string::npos || (t.find('-') != std::string::npos && t == klein(t)));
}

inline bool is_reclame(const std::string &ruw) {
  const std::string t = klein(ruw);
  if (t.empty())
    return false;
  if (is_code(ruw) || t == "ad" || (t.size() > 3 && t.compare(t.size() - 3, 3, " ad") == 0) ||
      heeft(t, {"adbreak", "ad break", "advert", "commercial"}))
    return true;
  const auto p = t.find(" - ");
  const std::string deel = p == std::string::npos ? t : t.substr(p + 3);
  return heeft(deel, {"pubblicit", "werbung", "publicit", "publicidad", "reklame", "reclame"}) ||
         woord(deel, {"spot", "spots"});
}

// Weer, verkeer en nieuws tellen niet als "geen liedje": "Good News" bestaat ook.
// Dat beslist de catalogus.
inline bool is_liedje(const std::string &ruw, const std::string &zender) {
  const std::string t = klein(ruw), z = klein(zender);
  const auto p = t.find(" - ");
  if (p == std::string::npos || t.size() < 5 || is_reclame(ruw) || t.find("~~~") != std::string::npos ||
      heeft(t, {"fund raising", "fund raiser", "pledge drive"}))
    return false;
  for (const char *w : {"jingle", "promo", "stationid"})
    if (t.compare(0, std::strlen(w), w) == 0)
      return false;
  // De naam van de zender (60 % van de woorden) in de titel: een programma
  int woorden = 0, raak = 0;
  for (size_t i = 0; i < z.size();) {
    const size_t e = std::min(z.find(' ', i), z.size());
    if (e > i) {
      woorden++;
      raak += woord(t, {z.substr(i, e - i).c_str()});
    }
    i = e + 1;
  }
  return woorden == 0 || raak * 10 < woorden * 6;
}

// ---- Schrijfwijze ----------------------------------------------------------------

inline bool hoofdletters(const std::string &t) {
  bool twee = false;
  for (size_t i = 0; i + 1 < t.size(); i++)
    twee |= std::isupper((unsigned char) t[i]) && std::isupper((unsigned char) t[i + 1]);
  for (char c : t)
    if (std::islower((unsigned char) c))
      return false;
  return twee;
}

// "ED SHEERAN" -> "Ed Sheeran"; "PAUL MCCARTNEY" -> "Paul McCartney"
inline std::string net(const std::string &t) {
  if (!hoofdletters(t))
    return t;
  std::string uit = klein(t);
  auto groot = [&](size_t i) {
    if (i >= uit.size())
      return;
    const uint8_t c = uit[i];
    if (c < 0x80)
      uit[i] = (char) std::toupper(c);
    else if (c == 0xC3 && i + 1 < uit.size() && (uint8_t) uit[i + 1] >= 0xA0 && (uint8_t) uit[i + 1] != 0xB7)
      uit[i + 1] = (char) ((uint8_t) uit[i + 1] - 0x20);
  };
  for (size_t i = 0; i < uit.size(); i++) {
    if (i > 0 && std::strchr(" (&/-", uit[i - 1]) == nullptr)
      continue;
    const std::string kop = uit.substr(i, 2);
    groot(i);
    if (kop == "mc" || kop == "o'" || kop == "d'")
      groot(i + 2);
  }
  return uit;
}

// "Artiest - Titel", of "Titel - ARTIEST" zoals Qmusic (dan is geraden waar)
inline bool splits_liedje(const std::string &ruw, std::string &artiest, std::string &titel) {
  splits(ruw, artiest, titel);
  if (artiest.empty())
    return false;
  const bool a = hoofdletters(artiest), t = hoofdletters(titel);
  if (t && !a) {
    std::swap(artiest, titel);
    artiest = net(artiest);
    return true;
  }
  // Alles in hoofdletters (538); een korte naam als ABBA blijft staan
  if (a && t) {
    if (artiest.size() > 4)
      artiest = net(artiest);
    titel = net(titel);
  }
  return false;
}

// ---- Vergelijken -------------------------------------------------------------------

// Om te vergelijken: letters en cijfers van elk schrift, klein, zonder accenten en
// leestekens. BLØF = BLOF, en Xmas = Christmas.
inline std::string norm(const std::string &t) {
  // '.' = geen losse letter: hieronder apart, of geen letter (\u00D7 en \u00F7)
  static const char *const L1 = "aaaaaa.ceeeeiiiidnooooo.ouuuuy..aaaaaa.ceeeeiiiidnooooo.ouuuuy.y";
  static const char *const L2 = "aaaaaaccccccccddddeeeeeeeeeegggggggghhhhiiiiiiiiii..jjkk.lllllll"
                                "lllnnnnnnn..oooooo..rrrrrrssssssssttttttuuuuuuuuuuuuwwyyyzzzzzzs";
  std::string uit;
  for (size_t i = 0; i < t.size();) {
    const uint8_t c = t[i];
    if (c < 0x80) {
      const bool begin = i == 0 || !(std::isalnum((unsigned char) t[i - 1]) || t[i - 1] == '_');
      if (begin && (c == 'x' || c == 'X')) {
        const size_t m = i + (i + 1 < t.size() && t[i + 1] == '-' ? 2 : 1);
        if (klein(t.substr(m, 3)) == "mas" && (m + 3 >= t.size() || !(std::isalnum((unsigned char) t[m + 3]) || t[m + 3] == '_'))) {
          uit += "christmas";
          i = m + 3;
          continue;
        }
      }
      if (std::isalnum(c))
        uit += (char) std::tolower(c);
      else if (c == '&')
        uit += "and";
      i++;
      continue;
    }
    const int n = c >= 0xF0 ? 4 : c >= 0xE0 ? 3 : 2;
    if (c < 0xC2 || i + n > t.size()) {
      i++;  // geen geldige utf-8
      continue;
    }
    uint32_t u = c & (0xFF >> (n + 1));
    for (int k = 1; k < n; k++)
      u = (u << 6) | ((uint8_t) t[i + k] & 0x3F);
    i += n;
    if (u == 0xC6 || u == 0xE6) {
      uit += "ae";
    } else if (u == 0xDF || u == 0x1E9E) {
      uit += "ss";
    } else if (u == 0xDE || u == 0xFE) {
      uit += "th";
    } else if (u == 0x152 || u == 0x153) {
      uit += "oe";
    } else if (u == 0x132 || u == 0x133) {
      uit += "ij";
    } else if (u >= 0xC0 && u < 0x180) {
      const char d = u < 0x100 ? L1[u - 0xC0] : L2[u - 0x100];
      if (d != '.')
        uit += d;
    } else if (u < 0xC0 || (u >= 0x2B0 && u < 0x370) || (u >= 0x2000 && u < 0x2C00) || (u >= 0x3000 && u <= 0x3004) ||
               (u >= 0x3008 && u <= 0x3020) || u == 0x30FB || (u >= 0xFE00 && u < 0xFE70) || (u >= 0xFF00 && u <= 0xFF0F) ||
               u == 0xFEFF || (u >= 0x1F000 && u < 0x20000)) {
      // leestekens, losse accenten, symbolen en emoji
    } else {
      // Grieks en Cyrillisch: ook klein en zonder accent
      static const uint16_t los[][2] = {{0x386, 0x3B1}, {0x388, 0x3B5}, {0x389, 0x3B7}, {0x38A, 0x3B9}, {0x38C, 0x3BF},
                                        {0x38E, 0x3C5}, {0x38F, 0x3C9}, {0x3AC, 0x3B1}, {0x3AD, 0x3B5}, {0x3AE, 0x3B7},
                                        {0x3AF, 0x3B9}, {0x3CC, 0x3BF}, {0x3CD, 0x3C5}, {0x3CE, 0x3C9}, {0x3C2, 0x3C3},
                                        {0x401, 0x435}, {0x451, 0x435}, {0x419, 0x438}, {0x439, 0x438}, {0x407, 0x456},
                                        {0x457, 0x456}};
      bool klaar = false;
      for (const auto &l : los)
        if (!klaar && u == l[0]) {
          u = l[1];
          klaar = true;
        }
      if (!klaar && ((u >= 0x391 && u <= 0x3A9) || (u >= 0x410 && u <= 0x42F)))
        u += 0x20;
      else if (!klaar && u >= 0x400 && u <= 0x40F)
        u += 0x50;
      utf8_erbij(uit, u);
    }
  }
  return uit;
}

inline bool lijkt(const std::string &a, const std::string &b) {
  const std::string x = norm(a), y = norm(b);
  if (x.empty() || y.empty())
    return false;
  const std::string &kort = x.size() < y.size() ? x : y, &lang = x.size() < y.size() ? y : x;
  int letters = 0;
  for (char c : kort)
    letters += ((uint8_t) c & 0xC0) != 0x80;
  return x == y || (letters >= 4 && lang.find(kort) != std::string::npos);
}

inline bool andere_opname(const std::string &t) {
  return woord(t, {"live", "remix", "acoustic", "demo", "instrumental", "mix"});
}

// Zonder "(Radio Edit)", "(feat. ...)" en "- 2011 Remaster"; "(Live)" en "(Remix)"
// blijven staan, dat zijn andere opnames. alles = elk stuk tussen haakjes weg.
inline std::string kaal(const std::string &t, bool alles = false) {
  std::string uit = t;
  for (size_t p = 0; (p = uit.find_first_of("([", p)) != std::string::npos;) {
    const auto e = uit.find_first_of(")]", p);
    if (e == std::string::npos)
      break;
    const std::string in = klein(uit.substr(p + 1, e - p - 1));
    const bool gast = in.compare(0, 4, "feat") == 0 || in.compare(0, 3, "ft.") == 0 || in.compare(0, 3, "ft ") == 0 ||
                      in.compare(0, 5, "with ") == 0;
    const bool versie = woord(in, {"version", "edit", "remaster", "remastered", "mono", "stereo"}) && !andere_opname(in);
    if (alles || gast || versie)
      uit.erase(p, e - p + 1);
    else
      p = e;
  }
  const std::string laag = klein(uit);
  size_t eind = uit.size();
  for (const char *w : {" feat ", " feat. ", " ft ", " ft. ", " featuring "})
    eind = std::min(eind, laag.find(w));
  const auto s = laag.rfind(" - ");
  if (s != std::string::npos) {
    const std::string staart = laag.substr(s);
    if (woord(staart, {"version", "edit", "remaster", "remastered", "mono", "stereo"}) && !andere_opname(staart))
      eind = std::min(eind, s);
  }
  return knip(uit.substr(0, eind));
}

// "Hugel & Topic & Arash" -> "Hugel": catalogi noemen de rest vaak anders
inline std::string eerste_artiest(const std::string &t) {
  const std::string laag = klein(t);
  size_t eind = t.size();
  for (const char *w : {" & ", " and ", " x ", " vs ", " vs. ", " feat ", " feat. ", " ft ", " ft. ", " featuring ", " with ", ","})
    eind = std::min(eind, laag.find(w));
  const std::string e = knip(t.substr(0, eind));
  return e.size() > 1 ? e : t;
}

struct Treffer {
  std::string artiest, titel, album, cover;
  bool verzamel = false, omgekeerd = false;
  int rang = 99;
};
constexpr int ANDERE_OPNAME = 4;

// Lager is beter: het nummer zelf, van de artiest zelf, op zijn eigen album
inline int rang(const Treffer &r, const std::string &artiest, const std::string &titel) {
  const std::string album = klein(r.album);
  int n = 0;
  if (norm(kaal(r.titel)) != norm(kaal(titel)))
    n += 4;
  if (norm(r.artiest) != norm(artiest))
    n += 3;
  if (r.verzamel || woord(album, {"singles", "best of", "greatest", "hits", "collection", "anthology", "essential", "essentials", "live"}))
    n += 2;
  if (woord(album, {"deluxe", "anniversary", "remaster", "remastered", "expanded", "edition"}))
    n += 1;
  return n;
}

// Alleen wat op artiest én titel past, de beste eerst; pas als er niets past ook andersom
inline std::vector<Treffer> passend(const std::vector<Treffer> &alles, const std::string &artiest, const std::string &titel) {
  std::vector<Treffer> uit;
  for (int om = 0; om < 2 && uit.empty(); om++) {
    const std::string &a = om ? titel : artiest, &t = om ? artiest : titel;
    for (const Treffer &r : alles) {
      if (!lijkt(r.artiest, a) || !lijkt(r.titel, t))
        continue;
      uit.push_back(r);
      uit.back().omgekeerd = om;
      uit.back().rang = rang(r, a, t);
    }
  }
  std::stable_sort(uit.begin(), uit.end(), [](const Treffer &x, const Treffer &y) { return x.rang < y.rang; });
  return uit;
}

// ---- JSON: alleen lezen, zonder alles in het geheugen uit te pakken ------------------

inline size_t json_wit(const std::string &j, size_t p) {
  while (p < j.size() && std::strchr(" \t\r\n,:", j[p]) != nullptr)
    p++;
  return p;
}
// Eind van de waarde die op p begint
inline size_t json_eind(const std::string &j, size_t p) {
  int diep = 0;
  bool tekst = false;
  for (; p < j.size(); p++) {
    const char c = j[p];
    if (tekst) {
      if (c == '\\')
        p++;
      else if (c == '"') {
        tekst = false;
        if (diep == 0)
          return p + 1;
      }
    } else if (c == '"') {
      tekst = true;
    } else if (c == '{' || c == '[') {
      diep++;
    } else if (c == '}' || c == ']') {
      if (diep == 0)
        return p;  // na een getal
      if (--diep == 0)
        return p + 1;
    } else if (diep == 0 && (c == ',' || std::isspace((unsigned char) c))) {
      return p;
    }
  }
  return std::string::npos;
}
// Plek van de waarde van `naam` in het object op p; npos = is er niet
inline size_t json_bij(const std::string &j, size_t p, const char *naam) {
  if (p >= j.size() || j[p] != '{')
    return std::string::npos;
  const std::string sleutel = std::string("\"") + naam + "\"";
  for (p = json_wit(j, p + 1); p < j.size() && j[p] == '"';) {
    const size_t e = json_eind(j, p);
    if (e == std::string::npos)
      return e;
    const size_t w = json_wit(j, e);
    if (j.compare(p, e - p, sleutel) == 0)
      return w;
    const size_t we = json_eind(j, w);
    if (we == std::string::npos)
      return we;
    p = json_wit(j, we);
  }
  return std::string::npos;
}
// Elk onderdeel van de lijst op p (een afgekapt laatste onderdeel telt niet mee)
template<typename F> void json_lijst(const std::string &j, size_t p, F &&doe) {
  if (p >= j.size() || j[p] != '[')
    return;
  for (p = json_wit(j, p + 1); p < j.size() && j[p] != ']';) {
    const size_t e = json_eind(j, p);
    if (e == std::string::npos || e == p)
      return;
    doe(p);
    p = json_wit(j, e);
  }
}
inline std::string json_tekst(const std::string &j, size_t p) {
  std::string uit;
  if (p >= j.size() || j[p] != '"')
    return uit;
  for (size_t i = p + 1; i < j.size() && j[i] != '"'; i++) {
    if (j[i] != '\\' || i + 1 >= j.size()) {
      uit += j[i];
      continue;
    }
    const char c = j[++i];
    if (c == 'u' && i + 4 < j.size()) {
      uint32_t u = std::strtoul(j.substr(i + 1, 4).c_str(), nullptr, 16);
      i += 4;
      if (u >= 0xD800 && u < 0xDC00 && i + 6 < j.size() && j[i + 1] == '\\' && j[i + 2] == 'u') {
        u = 0x10000 + ((u - 0xD800) << 10) + (std::strtoul(j.substr(i + 3, 4).c_str(), nullptr, 16) - 0xDC00);
        i += 6;
      }
      utf8_erbij(uit, u);
    } else {
      uit += c == 'n' || c == 't' || c == 'r' ? ' ' : c;
    }
  }
  return uit;
}
inline std::string json_veld(const std::string &j, size_t p, const char *naam) {
  return json_tekst(j, json_bij(j, p, naam));
}

// ---- De catalogi ---------------------------------------------------------------------

inline std::string url_tekst(const std::string &t) {
  std::string uit;
  char h[4];
  for (char c : t) {
    if (std::isalnum((unsigned char) c)) {
      uit += c;
    } else {
      std::snprintf(h, sizeof(h), "%%%02X", (unsigned) (uint8_t) c);
      uit += h;
    }
  }
  return uit;
}

inline std::string itunes_url(const std::string &artiest, const std::string &titel) {
  return "https://itunes.apple.com/search?media=music&entity=song&country=NL&limit=10&term=" + url_tekst(artiest + " " + titel);
}

inline std::vector<Treffer> itunes_lezen(const std::string &j, int px) {
  std::vector<Treffer> uit;
  json_lijst(j, json_bij(j, json_wit(j, 0), "results"), [&](size_t p) {
    Treffer r;
    r.artiest = json_veld(j, p, "artistName");
    r.titel = json_veld(j, p, "trackName");
    r.album = json_veld(j, p, "collectionName");
    r.cover = json_veld(j, p, "artworkUrl100");
    const std::string van = json_veld(j, p, "collectionArtistName");
    r.verzamel = !van.empty() && van != r.artiest;
    const auto m = r.cover.rfind("100x100bb");
    if (m == std::string::npos)
      return;
    r.cover.replace(m, 9, std::to_string(px) + "x" + std::to_string(px) + "bb");
    uit.push_back(r);
  });
  return uit;
}

inline std::string aanhaling(std::string t) {
  for (char &c : t)
    if (c == '"' || c == '\\')
      c = ' ';
  return "\"" + t + "\"";
}

// Eén vraag voor alles: de artiest zoals gestuurd, alleen de eerste, en andersom
inline std::string mb_url(const std::string &artiest, const std::string &titel) {
  auto paar = [](const std::string &a, const std::string &t) {
    return "(artist:" + aanhaling(a) + " AND recording:" + aanhaling(t) + ")";
  };
  std::string q = paar(artiest, titel);
  const std::string eerste = eerste_artiest(artiest);
  if (eerste != artiest)
    q += " OR " + paar(eerste, titel);
  q += " OR " + paar(titel, artiest);
  return "https://musicbrainz.org/ws/2/recording?fmt=json&limit=25&query=" + url_tekst(q);
}

// Alleen een eigen single, EP of album: MusicBrainz geeft verzamelalbums zelf aan
inline std::vector<Treffer> mb_lezen(const std::string &j) {
  std::vector<Treffer> uit;
  json_lijst(j, json_bij(j, json_wit(j, 0), "recordings"), [&](size_t rec) {
    Treffer r;
    r.titel = json_veld(j, rec, "title");
    json_lijst(j, json_bij(j, rec, "artist-credit"),
               [&](size_t a) { r.artiest += json_veld(j, a, "name") + json_veld(j, a, "joinphrase"); });
    json_lijst(j, json_bij(j, rec, "releases"), [&](size_t rel) {
      const size_t rg = json_bij(j, rel, "release-group");
      const std::string status = json_veld(j, rel, "status"), soort = json_veld(j, rg, "primary-type"),
                        id = json_veld(j, rg, "id");
      int extra = 0;
      json_lijst(j, json_bij(j, rg, "secondary-types"), [&](size_t) { extra++; });
      if (id.empty() || extra > 0 || (soort != "Album" && soort != "Single" && soort != "EP") ||
          (!status.empty() && status != "Official") || uit.size() >= 60)
        return;
      r.album = json_veld(j, rg, "title");
      r.cover = "https://coverartarchive.org/release-group/" + id + "/front-250";
      uit.push_back(r);
    });
  });
  return uit;
}

// Volgorde en schrijfwijze uit de catalogus overnemen
inline void overnemen(const Treffer &r, Info &info) {
  if (r.omgekeerd)
    std::swap(info.artiest, info.titel);
  if (norm(r.artiest) == norm(info.artiest))
    info.artiest = r.artiest;
  if (norm(kaal(r.titel)) == norm(kaal(info.titel)))
    info.titel = kaal(r.titel);
  info.cover = r.cover;
}

// Per zender: staat de artiest voorop? Geleerd van gevonden nummers (minstens 3, 80 %)
struct Volgorde {
  std::string adres;
  int gewoon = 0, om = 0;
};
inline Volgorde volgordes[3];
inline Volgorde &volgorde_van(const std::string &adres) {
  static int volgende = 0;
  for (Volgorde &v : volgordes)
    if (v.adres == adres)
      return v;
  Volgorde &v = volgordes[volgende++ % 3];
  v = {};
  v.adres = adres;
  return v;
}
inline void leer(Volgorde &v, bool om) {
  (om ? v.om : v.gewoon)++;
  if (v.gewoon + v.om > 40) {
    v.gewoon /= 2;
    v.om /= 2;
  }
}
// 1 = titel eerst, 0 = artiest eerst, -1 = nog onbekend
inline int geleerd(const Volgorde &v) {
  const int n = v.gewoon + v.om;
  return n < 3 ? -1 : v.om * 10 >= n * 8 ? 1 : v.gewoon * 10 >= n * 8 ? 0 : -1;
}

// ---- Ophalen ------------------------------------------------------------------

// Leest een adres en geeft de http-status (0 = geen contact). blok(data, lengte,
// metaint) geeft false als het genoeg is; metaint = om de hoeveel bytes er een
// titelblokje komt (0 = nooit).
using Blok = std::function<bool(const char *, int, int)>;

#ifdef USE_ESP32
inline esp_err_t kop_cb(esp_http_client_event_t *e) {
  if (e->event_id == HTTP_EVENT_ON_HEADER && strcasecmp(e->header_key, "icy-metaint") == 0)
    *static_cast<int *>(e->user_data) = std::atoi(e->header_value);
  return ESP_OK;
}

inline int haal(const std::string &adres, bool icy, const Blok &blok, int geduld_s = 6) {
  int metaint = 0;
  esp_http_client_config_t cfg = {};
  cfg.url = adres.c_str();
  cfg.event_handler = kop_cb;
  cfg.user_data = &metaint;
  cfg.timeout_ms = geduld_s * 1000;
  // MusicBrainz vraagt om een naam met een adres: dat van dit project
  cfg.user_agent = "Alarmklok/1.0 ( https://github.com/Perjan-smul/alarmklok-domotics-controller )";
  cfg.buffer_size = 2048;
  cfg.buffer_size_tx = 2048;
#if CONFIG_MBEDTLS_CERTIFICATE_BUNDLE
  if (adres.compare(0, 6, "https:") == 0)
    cfg.crt_bundle_attach = esp_crt_bundle_attach;
#endif
  esp_http_client_handle_t c = esp_http_client_init(&cfg);
  if (c == nullptr)
    return 0;
  if (icy)
    esp_http_client_set_header(c, "Icy-MetaData", "1");
  int status = 0;
  for (int keer = 0; keer < 5; keer++) {
    metaint = 0;
    status = 0;
    if (esp_http_client_open(c, 0) != ESP_OK || esp_http_client_fetch_headers(c) < 0)
      break;
    status = esp_http_client_get_status_code(c);
    if (status < 300 || status > 399 || esp_http_client_set_redirection(c) != ESP_OK)
      break;
  }
  if (status == 200) {
    char buf[1024];
    const int64_t tot = esp_timer_get_time() + 2 * geduld_s * 1000000LL;
    while (esp_timer_get_time() < tot) {
      const int n = esp_http_client_read(c, buf, sizeof(buf));
      if (n <= 0 || !blok(buf, n, metaint))
        break;
    }
  }
  esp_http_client_close(c);
  esp_http_client_cleanup(c);
  return status;
}
#else
// Op de computer: alleen als een test er iets voor invult
inline std::function<int(const std::string &, bool, const Blok &)> haal_test;
inline int haal(const std::string &adres, bool icy, const Blok &blok, int = 6) {
  return haal_test ? haal_test(adres, icy, blok) : 0;
}
#endif

// Titelblokje uit de stream halen: metaint bytes muziek, 1 byte lengte / 16, tekst
struct TitelLezer {
  int over = -1, meta = 0;
  std::string tekst;
  bool klaar = false;
  bool lees(const char *d, int n, int metaint) {
    if (over < 0)
      over = metaint;
    for (int i = 0; i < n && !klaar;) {
      if (over > 0) {
        const int stap = over < n - i ? over : n - i;
        over -= stap;
        i += stap;
        if (over == 0)
          meta = -1;
      } else if (meta < 0) {
        meta = (uint8_t) d[i++] * 16;
        if (meta == 0)
          over = metaint;  // geen titel in dit blokje
      } else {
        tekst += d[i++];
        klaar = --meta == 0;
      }
    }
    return !klaar;
  }
};

// Tekst van een adres; status 0 bij geen contact
inline int tekst_van(const std::string &adres, std::string &uit, size_t max, int geduld_s) {
  uit.clear();
  return haal(adres, false, [&](const char *d, int n, int) {
    uit.append(d, n);
    return uit.size() < max;
  }, geduld_s);
}

inline void cover_zoeken(Info &info, int px) {
  const std::string artiest = kaal(info.artiest, true), titel = kaal(info.titel, true), eerste = eerste_artiest(artiest);
  if (artiest.empty() || titel.empty())
    return;
  std::string j;
  // iTunes, zo nodig nog eens met alleen de eerste artiest
  Treffer beste;
  for (const std::string &a : {artiest, eerste}) {
    const int status = tekst_van(itunes_url(a, titel), j, 60000, 6);
    info.druk |= status != 200;
    const auto r = passend(itunes_lezen(j, px), a, titel);
    if (!r.empty()) {
      beste = r[0];
      break;
    }
    if (eerste == artiest)
      break;
  }
  // Niets, of alleen een live-versie of remix: dan heeft MusicBrainz misschien het nummer zelf
  if (beste.rang >= ANDERE_OPNAME) {
    const int status = tekst_van(mb_url(artiest, titel), j, 400000, 15);
    info.druk |= status != 200;
    const auto alles = mb_lezen(j);
    std::string().swap(j);
    std::vector<Treffer> r = passend(alles, artiest, titel);
    if (r.empty() && eerste != artiest)
      r = passend(alles, eerste, titel);
    std::string gehad;
    for (int i = 0, keer = 0; i < (int) r.size() && keer < 3 && r[i].rang < beste.rang; i++) {
      if (gehad.find(r[i].cover) != std::string::npos)
        continue;
      gehad += r[i].cover;
      keer++;
      // Niet elk album heeft er een afbeelding; geen contact (0) komt daar vaker voor
      int status = 0;
      for (int nog = 0; nog < 2 && status == 0; nog++)
        status = haal(r[i].cover, false, [](const char *, int, int) { return false; });
      info.druk |= status != 200 && status != 404;
      if (status == 200) {
        beste = r[i];
        break;
      }
    }
  }
  if (beste.cover.empty())
    return;
  info.druk = false;
  overnemen(beste, info);
}

// tussen() krijgt de titel alvast; de cover kan even duren
inline Info ophalen(const std::string &adres, const std::string &zender, const std::string &vorige, bool zoeken, int px,
                    const std::function<void(const Info &)> &tussen) {
  Info info;
  info.adres = adres;
  TitelLezer lezer;
  int gelezen = 0;
  info.gelukt = haal(adres, true, [&](const char *d, int n, int metaint) {
    if (metaint <= 0) {
      info.heeft = false;
      return false;
    }
    gelezen += n;
    return lezer.lees(d, n, metaint) && gelezen < 2 * metaint + 8192;
  }) == 200;
  if (!info.gelukt || !info.heeft)
    return info;
  // Lege blokjes: er is nu geen titel (nieuws, reclame)
  info.ruw = stream_titel(lezer.tekst);
  if (info.ruw == vorige)
    return info;  // nog hetzelfde nummer: niet opnieuw zoeken
  info.nieuw = true;
  if (is_reclame(info.ruw)) {
    info.titel = "Reclame";
    return info;
  }
  if (!is_liedje(info.ruw, zender)) {
    splits(info.ruw, info.artiest, info.titel);
    return info;
  }
  Volgorde &v = volgorde_van(adres);
  bool om = splits_liedje(info.ruw, info.artiest, info.titel);
  const int weet = geleerd(v);
  if (weet >= 0 && om != (weet == 1)) {
    std::swap(info.artiest, info.titel);
    om = !om;
  }
  if (!zoeken)
    return info;
  tussen(info);
  const std::string a = info.artiest, t = info.titel;
  cover_zoeken(info, px);
  if (!info.cover.empty() && norm(a) != norm(t))
    leer(v, lijkt(info.artiest, a) ? om : !om);
  return info;
}

// ---- Tussen de hoofdlus en de taak ----------------------------------------------

inline std::mutex slot;
inline Info resultaat;
inline bool binnen = false, bezig = false;
struct Opdracht {
  std::string adres, zender, vorige;
  bool zoeken = false;
  int px = 96;
  std::string artiest, titel;  // ingevuld: alleen de cover van dit nummer
};
inline Opdracht opdracht;

// Zo heet het antwoord op vraag_lied (in Info::ruw; Info::adres is dan leeg)
inline std::string lied(const std::string &artiest, const std::string &titel) { return artiest + "\n" + titel; }

inline void uitvoeren() {
  Opdracht o;
  {
    std::lock_guard<std::mutex> l(slot);
    o = opdracht;
  }
  if (!o.titel.empty()) {
    Info i;
    i.artiest = o.artiest;
    i.titel = o.titel;
    i.ruw = lied(o.artiest, o.titel);
    cover_zoeken(i, o.px);
    std::lock_guard<std::mutex> l(slot);
    resultaat = std::move(i);
    binnen = true;
    bezig = false;
    return;
  }
  Info i = ophalen(o.adres, o.zender, o.vorige, o.zoeken, o.px, [](const Info &t) {
    std::lock_guard<std::mutex> l(slot);
    resultaat = t;
    binnen = true;
  });
  std::lock_guard<std::mutex> l(slot);
  resultaat = std::move(i);
  binnen = true;
  bezig = false;
}

// false: er loopt nog een aanvraag
inline bool starten(const Opdracht &o) {
  {
    std::lock_guard<std::mutex> l(slot);
    if (bezig)
      return false;
    bezig = true;
    opdracht = o;
  }
#ifdef USE_ESP32
  // Blijvende taak met lage prioriteit: de muziek gaat voor
  static TaskHandle_t taak = nullptr;
#if CONFIG_IDF_TARGET_ESP32S3
  // 4": weinig intern geheugen, dus de stapel van de taak in PSRAM
  const uint32_t soort = MALLOC_CAP_SPIRAM | MALLOC_CAP_8BIT;
#else
  const uint32_t soort = MALLOC_CAP_INTERNAL | MALLOC_CAP_8BIT;
#endif
  if (taak == nullptr &&
      xTaskCreateWithCaps(
          [](void *) {
            while (true) {
              ulTaskNotifyTake(pdTRUE, portMAX_DELAY);
              uitvoeren();
            }
          },
          "radioinfo", 10240, nullptr, 1, &taak, soort) != pdPASS) {
    taak = nullptr;
    std::lock_guard<std::mutex> l(slot);
    bezig = false;
    return false;
  }
  xTaskNotifyGive(taak);
#else
  std::thread(uitvoeren).detach();
#endif
  return true;
}

// Wat speelt er op deze zender?
inline bool vraag(const std::string &adres, const std::string &zender, const std::string &vorige, bool zoeken, int px) {
  return starten({adres, zender, vorige, zoeken, px, "", ""});
}
// Alleen de cover van een nummer (Music Assistant)
inline bool vraag_lied(const std::string &artiest, const std::string &titel, int px) {
  return starten({"", "", "", true, px, artiest, titel});
}

inline bool antwoord(Info &uit) {
  std::lock_guard<std::mutex> l(slot);
  if (!binnen)
    return false;
  binnen = false;
  uit = std::move(resultaat);
  return true;
}

}  // namespace radioinfo
