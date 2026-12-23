#pragma once
// Wat speelt er op de radio? Zenders sturen titel en artiest mee in hun stream
// ("ICY"-metadata). De mediaspeler van ESPHome slaat die over, dus halen we ze
// apart op: kort verbinden, het eerste blokje lezen en weer ophangen. De cover
// en de juiste schrijfwijze komen van de zoekdienst van Apple (geen account).
//
// Alles met netwerk draait in een eigen taak, zodat het scherm niet hapert:
//   vraag(...)   vanuit de hoofdlus: haal op voor deze zender
//   antwoord(..) vanuit de hoofdlus: is er iets binnen?
// Gebruikt vanuit onderdelen/media-eigen.yaml.
#include <cctype>
#include <cstdint>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <functional>
#include <mutex>
#include <string>

#ifdef USE_ESP32
#include <esp_crt_bundle.h>
#include <esp_http_client.h>
#include <esp_timer.h>
#include <freertos/FreeRTOS.h>
#include <freertos/task.h>
#else
#include <thread>
#endif

namespace radioinfo {

struct Info {
  bool gelukt = false;  // er was contact met de zender
  bool heeft = true;    // de zender stuurt titels mee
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
  const std::string t = knip(naar_utf8(meta.substr(begin, eind - begin)));
  // Qmusic zet zijn reclameblok met een code in de titel
  return t.compare(0, 11, "commercial-") == 0 ? "" : t;
}

// "Artiest - Titel" -> twee delen; zonder streepje is alles de titel
inline void splits(const std::string &ruw, std::string &artiest, std::string &titel) {
  const auto p = ruw.find(" - ");
  artiest = p == std::string::npos ? "" : knip(ruw.substr(0, p));
  titel = p == std::string::npos ? ruw : knip(ruw.substr(p + 3));
}

// Om te vergelijken: kleine letters en cijfers, zonder "ft. ..." en "(...)"
inline std::string kern(const std::string &t) {
  std::string laag;
  for (char c : t)
    laag += (uint8_t) c < 0x80 ? (char) std::tolower((unsigned char) c) : c;
  for (const char *stop : {" ft.", " ft ", " feat", " (", " ["}) {
    const auto p = laag.find(stop);
    if (p != std::string::npos && p > 0)
      laag.resize(p);
  }
  std::string uit;
  for (char c : laag)
    if (std::isalnum((unsigned char) c))
      uit += c;
  return uit;
}

inline bool lijkt(const std::string &a, const std::string &b) {
  const std::string x = kern(a), y = kern(b);
  if (x.empty() || y.empty())
    return false;
  if (x == y)
    return true;
  // "Son Mieux" in "Son Mieux & ...", maar niet "U2" in "Blauwu2..."
  const std::string &kort = x.size() < y.size() ? x : y, &lang = x.size() < y.size() ? y : x;
  return kort.size() >= 4 && lang.find(kort) != std::string::npos;
}

inline std::string url_tekst(const std::string &t) {
  std::string uit;
  char h[4];
  for (char c : t) {
    if (std::isalnum((unsigned char) c)) {
      uit += c;
    } else if ((uint8_t) c < 0x80) {
      // Leestekens (&, /, ') storen bij het zoeken
      if (!uit.empty() && uit.back() != '+')
        uit += '+';
    } else {
      std::snprintf(h, sizeof(h), "%%%02X", (unsigned) (uint8_t) c);
      uit += h;
    }
  }
  while (!uit.empty() && uit.back() == '+')
    uit.pop_back();
  return uit;
}

inline std::string zoek_url(const std::string &artiest, const std::string &titel) {
  return "https://itunes.apple.com/search?entity=song&country=NL&limit=5&term=" + url_tekst(artiest + " " + titel);
}

// Tekstveld uit één JSON-object: "naam":"waarde"
inline std::string json_veld(const std::string &j, const std::string &naam) {
  const std::string sleutel = "\"" + naam + "\":\"";
  auto i = j.find(sleutel);
  if (i == std::string::npos)
    return "";
  std::string uit;
  for (i += sleutel.size(); i < j.size() && j[i] != '"'; i++) {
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

// Zoekt in het antwoord van Apple het nummer dat er echt op lijkt. Sommige
// zenders sturen "Titel - Artiest"; dan draait dit de twee om.
inline void cover_kiezen(const std::string &json, int px, Info &info) {
  for (size_t p = json.find('{', 1); p != std::string::npos;) {
    auto eind = json.find("\"wrapperType\":", p + 1);
    const auto volgend = eind == std::string::npos ? eind : json.find("\"wrapperType\":", eind + 1);
    const std::string stuk = json.substr(p, volgend == std::string::npos ? std::string::npos : volgend - p);
    p = volgend == std::string::npos ? volgend : volgend - 1;
    const std::string artiest = json_veld(stuk, "artistName"), titel = json_veld(stuk, "trackName");
    const bool gewoon = lijkt(artiest, info.artiest) && lijkt(titel, info.titel);
    const bool omgekeerd = lijkt(artiest, info.titel) && lijkt(titel, info.artiest);
    if (!gewoon && !omgekeerd)
      continue;
    std::string cover = json_veld(stuk, "artworkUrl100");
    const auto m = cover.rfind("100x100bb");
    if (m != std::string::npos)
      cover.replace(m, 9, std::to_string(px) + "x" + std::to_string(px) + "bb");
    // Van Apple alleen de schrijfwijze overnemen, niet "(Remastered 2011)"
    if (omgekeerd)
      std::swap(info.artiest, info.titel);
    if (kern(artiest) == kern(info.artiest) && info.artiest.find(" (") == std::string::npos)
      info.artiest = artiest;
    if (kern(titel) == kern(info.titel) && titel.find(" (") == std::string::npos)
      info.titel = titel;
    info.cover = cover;
    return;
  }
}

// ---- Ophalen ------------------------------------------------------------------

// Leest een adres. blok(data, lengte, metaint) geeft false als het genoeg is;
// metaint = om de hoeveel bytes er een titelblokje komt (0 = nooit).
using Blok = std::function<bool(const char *, int, int)>;

#ifdef USE_ESP32
inline esp_err_t kop_cb(esp_http_client_event_t *e) {
  if (e->event_id == HTTP_EVENT_ON_HEADER && strcasecmp(e->header_key, "icy-metaint") == 0)
    *static_cast<int *>(e->user_data) = std::atoi(e->header_value);
  return ESP_OK;
}

inline bool haal(const std::string &adres, bool icy, const Blok &blok) {
  int metaint = 0;
  esp_http_client_config_t cfg = {};
  cfg.url = adres.c_str();
  cfg.event_handler = kop_cb;
  cfg.user_data = &metaint;
  cfg.timeout_ms = 6000;
  cfg.buffer_size = 1024;
  cfg.buffer_size_tx = 1024;
#if CONFIG_MBEDTLS_CERTIFICATE_BUNDLE
  if (adres.compare(0, 6, "https:") == 0)
    cfg.crt_bundle_attach = esp_crt_bundle_attach;
#endif
  esp_http_client_handle_t c = esp_http_client_init(&cfg);
  if (c == nullptr)
    return false;
  if (icy)
    esp_http_client_set_header(c, "Icy-MetaData", "1");
  bool ok = false;
  for (int keer = 0; keer < 5; keer++) {
    metaint = 0;
    if (esp_http_client_open(c, 0) != ESP_OK || esp_http_client_fetch_headers(c) < 0)
      break;
    const int status = esp_http_client_get_status_code(c);
    if (status == 200) {
      ok = true;
      break;
    }
    if (status < 300 || status > 399 || esp_http_client_set_redirection(c) != ESP_OK)
      break;
  }
  if (ok) {
    char buf[1024];
    const int64_t tot = esp_timer_get_time() + 12 * 1000000LL;
    while (esp_timer_get_time() < tot) {
      const int n = esp_http_client_read(c, buf, sizeof(buf));
      if (n <= 0 || !blok(buf, n, metaint))
        break;
    }
  }
  esp_http_client_close(c);
  esp_http_client_cleanup(c);
  return ok;
}
#else
// Op de computer: alleen als een test er iets voor invult
inline std::function<bool(const std::string &, bool, const Blok &)> haal =
    [](const std::string &, bool, const Blok &) { return false; };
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

inline Info ophalen(const std::string &adres, const std::string &vorige, bool zoeken, int px) {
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
  });
  if (!info.gelukt || !info.heeft)
    return info;
  // Lege blokjes: er is nu geen titel (nieuws, reclame)
  info.ruw = stream_titel(lezer.tekst);
  if (info.ruw == vorige)
    return info;  // nog hetzelfde nummer: niet opnieuw zoeken
  splits(info.ruw, info.artiest, info.titel);
  if (zoeken && !info.artiest.empty() && !info.titel.empty()) {
    std::string json;
    if (haal(zoek_url(info.artiest, info.titel), false, [&](const char *d, int n, int) {
          json.append(d, n);
          return json.size() < 24000;
        }))
      cover_kiezen(json, px, info);
  }
  return info;
}

// ---- Tussen de hoofdlus en de taak ----------------------------------------------

inline std::mutex slot;
inline Info resultaat;
inline bool binnen = false, bezig = false;
struct Opdracht {
  std::string adres, vorige;
  bool zoeken = false;
  int px = 96;
};
inline Opdracht opdracht;

inline void uitvoeren() {
  Opdracht o;
  {
    std::lock_guard<std::mutex> l(slot);
    o = opdracht;
  }
  Info i = ophalen(o.adres, o.vorige, o.zoeken, o.px);
  std::lock_guard<std::mutex> l(slot);
  resultaat = std::move(i);
  binnen = true;
  bezig = false;
}

// false: er loopt nog een aanvraag
inline bool vraag(const std::string &adres, const std::string &vorige, bool zoeken, int px) {
  {
    std::lock_guard<std::mutex> l(slot);
    if (bezig)
      return false;
    bezig = true;
    opdracht = {adres, vorige, zoeken, px};
  }
#ifdef USE_ESP32
  // Blijvende taak met lage prioriteit: de muziek gaat voor
  static TaskHandle_t taak = nullptr;
  if (taak == nullptr &&
      xTaskCreate(
          [](void *) {
            while (true) {
              ulTaskNotifyTake(pdTRUE, portMAX_DELAY);
              uitvoeren();
            }
          },
          "radioinfo", 8192, nullptr, 1, &taak) != pdPASS) {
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

inline bool antwoord(Info &uit) {
  std::lock_guard<std::mutex> l(slot);
  if (!binnen)
    return false;
  binnen = false;
  uit = std::move(resultaat);
  return true;
}

}  // namespace radioinfo
