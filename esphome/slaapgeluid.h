#pragma once
// Slaapgeluiden van de slaaptimer: regen, golven, bos en ruis (slaapgeluid.yaml).
//
// Het zijn geen opnames; de klok maakt ze zelf uit gefilterde ruis. Dat kost
// geen opslag, en er zit nooit een hoorbare lus in. Het rekenwerk loopt in een
// eigen taak, zodat het scherm er niets van merkt.

#include <algorithm>
#include <atomic>
#include <cmath>
#include <cstdint>

namespace slaapgeluid {

constexpr int SNELHEID = 48000;  // zoals de speaker: niet omzetten
constexpr float TAU = 6.2831853f;

// Eenvoudig laagdoorlaatfilter
struct Laag {
  float y = 0;
  float stap(float x, float a) { return y += a * (x - y); }
};
inline float hoek(float hz) { return 1.0f - std::exp(-TAU * hz / SNELHEID); }

class Maker {
 public:
  // 0 regen, 1 golven, 2 bos, 3 ruis
  void kies(int nr) {
    nr_ = nr;
    fase_ = 0;
    golf_[0] = {0.0f, 11.0f, 1.0f};
    golf_[1] = {0.55f, 14.5f, 0.8f};
  }

  // Volgend stukje geluid, `n` samples van ongeveer -1 tot 1
  void vul(float *uit, int n) {
    for (int i = 0; i < n; i += BLOK) {
      const int m = std::min(BLOK, n - i);
      if (nr_ == 0)
        regen_(uit + i, m);
      else if (nr_ == 1)
        golven_(uit + i, m);
      else if (nr_ == 2)
        bos_(uit + i, m);
      else
        ruis_(uit + i, m);
    }
  }

 private:
  static constexpr int BLOK = 64;  // zo vaak (750 keer per seconde) verandert de regeling
  struct Golf {
    float t, duur, hoog;  // plek in de golf (0-1), seconden, hoogte
  };
  struct Druppel {
    float sterk = 0, demp = 0, fase = 0, stap = 0;
  };

  float toeval_() {  // 0-1
    zaad_ ^= zaad_ << 13;
    zaad_ ^= zaad_ >> 17;
    zaad_ ^= zaad_ << 5;
    return (zaad_ >> 8) * (1.0f / 16777216.0f);
  }
  float wit_() { return toeval_() * 2 - 1; }

  // Roze ruis: elke octaaf even sterk (Paul Kellet)
  float roze_() {
    const float w = wit_();
    r_[0] = 0.99765f * r_[0] + w * 0.0990460f;
    r_[1] = 0.96300f * r_[1] + w * 0.2965164f;
    r_[2] = 0.57000f * r_[2] + w * 1.0526913f;
    return (r_[0] + r_[1] + r_[2] + w * 0.1848f) * 0.2f;
  }

  // Langzaam heen en weer tussen 0 en 1, nooit twee keer hetzelfde
  float deining_(float s) {
    fase_ += (float) BLOK / SNELHEID / s;
    return 0.5f + 0.25f * std::sin(TAU * fase_) + 0.25f * std::sin(TAU * fase_ * 0.377f + 1.3f);
  }

  void ruis_(float *uit, int n) {
    static const float A = hoek(2600);
    for (int i = 0; i < n; i++)
      uit[i] = a_.stap(roze_(), A) * 0.65f;
  }

  void regen_(float *uit, int n) {
    static const float DIEP = hoek(350), HOOG = hoek(7500);
    const float sterk = 0.40f + 0.12f * deining_(23);
    // Losse druppels: korte tikken die snel wegsterven
    if (toeval_() < 0.055f) {
      Druppel &d = druppel_[druppel_nr_++ % 6];
      const float hz = 900 + 2600 * toeval_();
      d = {0.03f + 0.10f * toeval_() * toeval_(), 1.0f - 1.0f / (SNELHEID * (0.004f + 0.008f * toeval_())), 0,
           TAU * hz / SNELHEID};
    }
    for (int i = 0; i < n; i++) {
      const float x = b_.stap(roze_(), HOOG);
      float y = (x - 0.75f * a_.stap(x, DIEP)) * sterk * 2.0f;
      for (auto &d : druppel_) {
        if (d.sterk < 0.0005f)
          continue;
        y += d.sterk * std::sin(d.fase);
        d.fase += d.stap;
        d.sterk *= d.demp;
      }
      uit[i] = y;
    }
  }

  void golven_(float *uit, int n) {
    static const float BASIS = hoek(420);
    // Twee golven door elkaar: opkomen, omslaan en ruisend teruglopen
    float sterk = 0, open = 0;
    for (auto &g : golf_) {
      g.t += (float) BLOK / SNELHEID / g.duur;
      if (g.t >= 1) {
        g.t -= 1;
        g.duur = 9 + 7 * toeval_();
        g.hoog = 0.6f + 0.4f * toeval_();
      }
      const float e = g.t < 0.35f ? g.t / 0.35f : 1 - (g.t - 0.35f) / 0.65f;
      const float v = e * e * (3 - 2 * e) * g.hoog;
      sterk += v;
      open = std::max(open, v * (0.75f + 0.25f * std::clamp((g.t - 0.30f) * 12, 0.0f, 1.0f)));
    }
    const float a = hoek(500 + 3800 * open * open);
    for (int i = 0; i < n; i++) {
      const float x = roze_();
      const float onder = c_.stap(x, BASIS) * 0.55f;
      uit[i] = onder * (0.32f + 0.25f * sterk) + b_.stap(a_.stap(x, a), a) * sterk * 0.5f;
    }
  }

  void bos_(float *uit, int n) {
    static const float DIEP = hoek(300);
    // Wind door de bladeren
    const float wind = deining_(9);
    const float a = hoek(900 + 2200 * wind);
    const float sterk = 0.20f + 0.60f * wind * wind;
    // Af en toe een vogel in de verte: een paar korte, dalende fluittonen
    stilte_ -= (float) BLOK / SNELHEID;
    if (stilte_ <= 0) {
      if (tonen_ <= 0) {
        tonen_ = 2 + (int) (3 * toeval_());
        toon_hz_ = 2300 + 1300 * toeval_();
        ver_ = 0.018f + 0.03f * toeval_();
      }
      fluit_t_ = 0;
      fluit_duur_ = 0.07f + 0.08f * toeval_();
      stilte_ = --tonen_ > 0 ? fluit_duur_ + 0.05f + 0.07f * toeval_() : 5 + 11 * toeval_();
    }
    for (int i = 0; i < n; i++) {
      const float x = b_.stap(roze_(), a);
      float y = (x - 0.6f * a_.stap(x, DIEP)) * sterk * 1.6f;
      if (fluit_t_ < fluit_duur_) {
        const float t = fluit_t_ / fluit_duur_;
        fluit_fase_ += TAU * toon_hz_ * (1.12f - 0.24f * t) / SNELHEID;
        if (fluit_fase_ > TAU)
          fluit_fase_ -= TAU;
        const float e = std::sin(3.14159265f * t);
        y += ver_ * e * e * std::sin(fluit_fase_);
        fluit_t_ += 1.0f / SNELHEID;
      }
      uit[i] = y;
    }
  }

  int nr_ = 3;
  uint32_t zaad_ = 0x9E3779B9;
  float r_[3] = {};
  Laag a_, b_, c_;
  float fase_ = 0;
  Golf golf_[2] = {};
  Druppel druppel_[6];
  uint32_t druppel_nr_ = 0;
  float stilte_ = 4, toon_hz_ = 2800, ver_ = 0, fluit_t_ = 1, fluit_duur_ = 0, fluit_fase_ = 0;
  int tonen_ = 0;
};

// Naar 16 bit; te harde pieken worden rond afgekapt
inline int16_t sample(float x) {
  x = std::clamp(x, -1.5f, 1.5f);
  return (int16_t) (32000.0f * (x - x * x * x * (4.0f / 27.0f)));
}

}  // namespace slaapgeluid

#ifdef USE_ESP32
#include <freertos/FreeRTOS.h>
#include <freertos/task.h>

#include "esphome/components/speaker/speaker.h"
#include "esphome/core/log.h"

namespace slaapgeluid {

inline std::atomic<int> gekozen{-1};      // -1 = stil
inline std::atomic<float> sterkte{0.0f};  // 0-1
inline esphome::speaker::Speaker *speaker = nullptr;
inline TaskHandle_t taak = nullptr;

inline void loop(void *) {
  static Maker maker;
  static float blok[480];
  static int16_t klank[480];
  int nu = -1;
  float sterk = 0;
  while (true) {
    const int wil = gekozen.load();
    if (nu < 0) {
      if (wil < 0) {
        ulTaskNotifyTake(pdTRUE, portMAX_DELAY);
        continue;
      }
      nu = wil;
      sterk = 0;
      maker.kies(nu);
      speaker->set_audio_stream_info(esphome::audio::AudioStreamInfo(16, 1, SNELHEID));
    }
    // Ander geluid of stoppen: eerst in een halve seconde weg
    const float doel = wil == nu ? sterkte.load() : 0.0f;
    maker.vul(blok, 480);
    for (int i = 0; i < 480; i++) {
      sterk += std::clamp(doel - sterk, -1.0f / 24000, 1.0f / 24000);
      klank[i] = sample(blok[i] * sterk);
    }
    if (wil != nu && sterk <= 0) {
      nu = -1;
      if (gekozen.load() < 0)
        speaker->finish();
      continue;
    }
    const uint8_t *p = reinterpret_cast<const uint8_t *>(klank);
    size_t over = sizeof(klank);
    // Lukt het niet (de speaker start nog, of is gestopt), dan niet blijven hangen
    for (int keer = 0; over > 0 && keer < 40; keer++) {
      const size_t n = speaker->play(p, over, pdMS_TO_TICKS(25));
      p += n;
      over -= n;
    }
  }
}

// nr 0-3, of -1 = stoppen
inline void speel(int nr) {
  gekozen = nr;
  if (taak == nullptr && nr >= 0)
    xTaskCreate(loop, "slaapgeluid", 4096, nullptr, 2, &taak);
  if (taak != nullptr)
    xTaskNotifyGive(taak);
}

}  // namespace slaapgeluid
#endif
