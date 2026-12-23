#pragma once
// De laatst getoonde covers in het werkgeheugen (4B), klaar voor het scherm.
// Bij Music Assistant op album en artiest: elk nummer van een album kan daar een
// ander adres voor dezelfde hoes geven. Vol = de langst niet gebruikte eruit.
// Na een herstart is hij leeg.

#include <algorithm>
#include <cctype>
#include <cstdint>
#include <cstring>
#include <string>
#include <vector>

namespace hoescache {

constexpr size_t AANTAL = 100;  // 144x144 punten: ruim 40 kB per cover

// Naam van een cover. Bij een album telt alleen de eerste artiest: gasten
// verschillen per nummer. Zonder album: artiest en titel. "" = niet te bewaren
inline std::string sleutel(const std::string &album, const std::string &artiest, const std::string &titel) {
  auto klein = [](std::string t) {
    for (char &c : t)
      c = (char) std::tolower((unsigned char) c);
    return t;
  };
  const std::string a = klein(artiest);
  if (a.empty())
    return "";
  if (album.empty())
    return titel.empty() ? "" : "n\n" + a + "\n" + klein(titel);
  size_t eind = a.size();
  for (const char *s : {",", ";", "/", " feat", " ft", " & "})
    eind = std::min(eind, a.find(s));
  return "a\n" + a.substr(0, eind) + "\n" + klein(album);
}

struct Cover {
  std::string naam;
  uint8_t *punten = nullptr;
  uint32_t gebruikt = 0;
};

class Cache {
 public:
  // pak: geheugen vragen, nullptr = er is niet genoeg vrij
  Cache(uint8_t *(*pak)(size_t), size_t aantal = AANTAL) : pak_(pak), aantal_(aantal) {}

  const uint8_t *zoek(const std::string &naam) {
    for (Cover &c : this->covers_) {
      if (!naam.empty() && c.naam == naam) {
        c.gebruikt = ++this->teller_;
        return c.punten;
      }
    }
    return nullptr;
  }

  // Alle covers zijn even groot. nullptr = niet bewaard
  const uint8_t *bewaar(const std::string &naam, const uint8_t *punten, size_t grootte) {
    if (naam.empty() || punten == nullptr || grootte == 0 || (this->grootte_ != 0 && grootte != this->grootte_))
      return nullptr;
    this->grootte_ = grootte;
    Cover *plek = nullptr;
    for (Cover &c : this->covers_) {
      if (c.naam == naam)
        plek = &c;
    }
    if (plek == nullptr && this->covers_.size() < this->aantal_) {
      if (uint8_t *nieuw = this->pak_(grootte)) {
        this->covers_.push_back({naam, nieuw, 0});
        plek = &this->covers_.back();
      }
    }
    if (plek == nullptr) {
      if (this->covers_.empty())
        return nullptr;
      plek = &*std::min_element(this->covers_.begin(), this->covers_.end(),
                                [](const Cover &a, const Cover &b) { return a.gebruikt < b.gebruikt; });
    }
    plek->naam = naam;
    plek->gebruikt = ++this->teller_;
    std::memcpy(plek->punten, punten, grootte);
    return plek->punten;
  }

  size_t aantal() const { return this->covers_.size(); }

 protected:
  uint8_t *(*pak_)(size_t);
  size_t aantal_, grootte_ = 0;
  uint32_t teller_ = 0;
  std::vector<Cover> covers_;
};

}  // namespace hoescache
