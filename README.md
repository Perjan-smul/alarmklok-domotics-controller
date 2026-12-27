# Alarmklok + domotica-controller

Een wekker voor op het nachtkastje die tegelijk je Home Assistant bedient.
Gebouwd met [ESPHome](https://esphome.io) en LVGL. Er zijn drie versies:

| | 7" | 4B | 4" (Bosun-bord) |
|---|---|---|---|
| Bord | Waveshare **ESP32-P4-WIFI6-Touch-LCD-7B** | Waveshare **ESP32-P4-WIFI6-Touch-LCD-4B** (werkt ook op de ESP32-P4-86-Panel-ETH-2RO) | Waveshare **ESP32-S3-Touch-LCD-4** (zoals in de Bosun-bootmonitor) |
| Scherm | 1024×600, liggend | 720×720, vierkant | 480×480, vierkant |
| Geluid | Speaker: melodieën, radio, TTS, langzaam luider | Speaker, zoals de 7" | Zoemer; radio via een speaker in HA |
| Spraakassistent | ✅ microfoons | ✅ aparte versie, of zonder | ❌ geen microfoon |
| Tijd zonder wifi | Pas weer met wifi of HA | Pas weer met wifi of HA | Klokchip (RTC) houdt de tijd vast |
| Extra | | Twee relais (alleen op de ETH-2RO) | |
| Configuratie | `esphome/alarmklok.yaml` | `esphome/alarmklok-4b.yaml`, met spraak: `esphome/alarmklok-4b-spraak.yaml` | `esphome/alarmklok-4inch.yaml` |

**De 4"-klok is het primaire scherm** (nu het Bosun-bord, later de 4B): nieuwe
functies worden eerst voor het vierkante scherm ontworpen en getest, de 7"
volgt. Zie [Ontwikkelen](#ontwikkelen).

Alle versies hebben dezelfde pagina's, wekkers en instellingen. Ze compileren,
maar zijn **nog niet op de echte borden getest**; zie [Bekende aandachtspunten](#bekende-aandachtspunten).

![Navigatie](docs/screenshots/00-navigatie-overzicht.png)

## Bediening: swipen zoals de iPhone-slaapmodus

| Gebaar | Wat gebeurt er |
|---|---|
| **Omhoog/omlaag swipen** | Bladeren tussen de klok en de pagina's die je in HA kiest (standaard Verlichting → Klimaat → Muziek → Scènes → Wekker; op de 7" en 4B ook Camera) |
| **Links/rechts swipen op de klok** | Ander klokontwerp: Digitaal, Zwevend, Maan of Vierkant (alleen de ontwerpen die in HA aan staan). De keuze wordt onthouden. |
| **Lang drukken op de klok** | 4" en 4B: basisinstellingen op het scherm zelf: helderheid overdag en 's nachts, hoe lang het scherm helder blijft na aanraken, tijden van de nachtstand (tik op de eerste tijd voor zonsondergang), nachtklok en klokkleur. Werkt ook zonder HA. 7": volgende klokkleur |
| **Tik op de airco** (pagina Klimaat, 4" en 4B) | Aircopagina met alle standen, temperatuur, ventilator, luchtrichting en extra's. Terug met de pijl. |
| **Tik op een lamp** | Aan/uit |
| **Links/rechts slepen over een lamp** (indeling *Rijen*) | Dimmen; loslaten stuurt het naar HA. Op de 4" en 4B kan ook een tik op de balk: meteen naar die helderheid |
| **Tik op de tijd** (pagina Wekker, 4" en 4B) | Wekker aan/uit; − en + verzetten 5 minuten, vasthouden gaat per kwartier door. De rondjes zijn de dagen; geen dag aan = eenmalig |
| **Lang drukken op een lamp** | Detailpagina: groot plaatje of icoon, status, schuif voor helderheid (of positie/snelheid) en knoppen Aan/Uit. Terug met de pijl. |
| **Tik op de maan** (pagina Muziek, 4" en 4B) | Slaaptimer: kies een geluid en hoe lang. Loopt hij, dan is het scherm donker; een tik op de knop is een kwartier erbij, vasthouden is stoppen |
| 30 s niets aanraken | Terug naar de klok |

Tijdens het bladeren verschijnen er even stippen: rechts zie je op welke pagina
je bent, onderaan (op de klok) welk klokontwerp actief is. Na anderhalve
seconde vervagen ze. Een tik op de klok laat ze ook even zien. Je kunt het ontwerp ook vanuit Home
Assistant kiezen met `select.alarmklok_klokontwerp`.

De 4" en 4B hebben de stijl van een donker HA-dashboard: glaskaarten op een
blauwgrijze achtergrond met zachte lichtvlekken (`tools/achtergrond.py`),
een getekend plaatje op elke tegel (`tools/plaatjes.py`) en een warme kaart met
oker voor wat aan staat. De pagina
**Klimaat** is de kamerpagina: twee lampen (tegel 1 en 2 van
*Verlichting*), het gordijn (open, stop, dicht en een schuif voor de stand) en
de airco met een plaatje van een Daikin Perfera. Een tik op de airco opent een
eigen pagina. Daar staat wat jouw airco aan HA doorgeeft: standen, ventilator,
luchtrichting en extra's zoals Eco en Turbo; wat hij niet kent, blijft weg. De
entiteiten heten in HA nog *Thermostaat* en *Rolluik*. De naam boven de pagina
is `kamer_naam` (standaard Slaapkamer), in te stellen in het bestand van je klok.

Een dimbare lamp heeft op de 4" en 4B een balk om te dimmen; een lamp die
alleen aan en uit kan een schakelaar. Dat leest de klok uit HA (het attribuut
`supported_color_modes`), je hoeft er niets voor in te stellen.

Op de pagina **Muziek** staan de cover, titel en artiest, een tijdlijn,
shuffle, herhalen, het volume en drie zenders. Tijdlijn, shuffle en herhalen
werken als de speler in HA ze kent, zoals bij Music Assistant.

## Wat kan hij?

**Echte schermafdrukken van de 4"-klok** (480×480), rechtstreeks uit de
LVGL-configuratie op de computer gemaakt (`tools/afdrukken.sh`, zie
[Ontwikkelen](#ontwikkelen)); GitHub Actions maakt ze bij elke push opnieuw:

![Alle schermen van de 4"-klok](docs/screenshots/4inch/overzicht.png)

En dezelfde schermen op de **4B** (720×720, met eigen beelden):

![Alle schermen van de 4B](docs/screenshots/4b/overzicht.png)

En op de **7"** (1024×600, liggend):

![Alle schermen van de 7"-klok](docs/screenshots/7b/overzicht.png)

De losse afdrukken staan in `docs/screenshots/4inch/`, `docs/screenshots/4b/` en
`docs/screenshots/7b/`. De tabel hieronder toont oudere ontwerpweergaven van de 7".

| | |
|---|---|
| ![Verlichting](docs/screenshots/05-verlichting.png) | ![Klimaat](docs/screenshots/06-klimaat.png) |
| **Verlichting:** 6 tegels met status ("Aan · 80%") en schakelaartje, plus een dimmerkaart | **Klimaat & rolluik:** thermostaatkaart met − / + en rolluikkaart (vulling = positie) |
| ![Muziek](docs/screenshots/07-muziek.png) | ![Scènes](docs/screenshots/08-scenes.png) |
| **Muziek:** wat er speelt, bediening, volume en 3 radiozenders | **Scènes:** 6 knoppen voor scènes en scripts |
| ![Wekker](docs/screenshots/09-wekker.png) | ![Wekker gaat af](docs/screenshots/10-wekker-gaat-af.png) |
| **Wekker:** drie wekkers (1/2/3) met elk een eigen tijd, aan/uit en dagen; geluid, volume, langzaam luider, wake-up light | **Wekker gaat af:** grote Snooze-knop; Stop moet je lang indrukken |
| ![Detailpagina](docs/screenshots/12-detail.png) | |
| **Detailpagina:** lang drukken op een tegel; helderheid, aan en uit | |

> De screenshots zijn **ontwerpweergaven**, nagebouwd met dezelfde maten,
> lettertypen, iconen en kleuren als de LVGL-configuratie, met voorbeelddata.
> Het echte scherm kan op kleine details afwijken. De wekkerpagina heeft
> inmiddels bovenaan de knoppen 1/2/3 en onderaan de schakelaar "Langzaam
> luider"; die staan nog niet op de screenshot.

Verder:

- **Nachtstand** ([screenshot](docs/screenshots/11-nachtstand.png)):
  vanaf zonsondergang (schakelaar *Nachtstand vanaf zonsondergang*, standaard
  aan; uit = vanaf *Nachtstand vanaf*) tot *Nachtstand tot*, en desgewenst ook als het donker is in de
  kamer (lichtsensor uit Home Assistant), wordt het scherm gedimd en kleurt
  een rood filter álles rood: cijfers, wijzers en
  iconen, zoals de nachtstand van StandBy. De eerste tik wekt alleen het
  scherm, zodat je in het donker niet per ongeluk een lamp aanzet. Na een
  aanraking blijft het scherm *Fel na aanraken* minuten fel en bedienbaar
  (standaard 30; 0 = nooit dimmen). Speelt er muziek op de 4" of 4B en staat de
  muziekpagina open, dan blijft die gedimd staan; is het 30 seconden stil,
  dan komt de nachtklok. Welke klok
  je 's nachts ziet kies je in HA met *Nachtklok*: *Vierkant zwart*
  (standaard), *Maan*, *Rood filter* over je eigen ontwerp of *Digitaal*, de
  lcd-wekker met rode cijfers
  ([screenshot](docs/screenshots/4b/22-nachtstand-digitaal.png)).
- **Vierkant** (standaard klokscherm) ([screenshot](docs/screenshots/4inch/08-wijzerplaten.png)):
  een realistische analoge klok over het hele vierkante scherm, in de stijl van
  een vierkant horloge: een geborstelde sunray-plaat met lichtval van
  linksboven en een vleugje glasglans, opgezette gepolijste uurindexen en
  facetwijzers met zachte schaduw, een bol asje, gedrukte cijfers 12, 2, 4,
  6, 8 en 10 en een minutenrand langs de rand. Onder het midden het weericoon met de
  buitentemperatuur en een huisje met de binnentemperatuur; datum en wekker
  klein bovenin. De wijzers verspringen per minuut. De kleur van de plaat kies
  je in HA met *Wijzerplaat* (blauw, zwart, zilver, zalm, groen, bordeaux); op
  een lichte plaat worden cijfers en wijzers donker (geblauwd staal). Het
  weericoon volgt `weer_entiteit` in `instellingen.yaml` (standaard
  `weather.forecast_home`). De beelden maakt `tools/wijzerplaat.py`. Op de 7"
  staat de plaat in het midden. Als nachtklok
  ([screenshot](docs/screenshots/4inch/20-nachtstand-vierkant.png)) is het
  dezelfde klok met de zwarte plaat en, als enige verschil, een kleine
  realistische maan in de fase van vandaag boven de datum.
- **Maanscherm** ([screenshot](docs/screenshots/15-maan-nacht.png)): in de
  nachtstand toont de klok een realistische maan in de fase van vandaag (gedimd
  grijs) op een sterrenhemel, met de tijd en de volgende wekker in rood en
  rechtsboven de temperatuur binnen (thermostaat) en buiten. Overdag te kiezen als klokontwerp *Maan*, 's nachts
  met *Nachtklok* op *Maan*. De maantextuur is gemaakt met `tools/maan_textuur.py` uit de
  maankaart van [NASA's Scientific Visualization Studio](https://svs.gsfc.nasa.gov/4720)
  (Lunar Reconnaissance Orbiter, publiek domein).
- **Digitaal** ([screenshot](docs/screenshots/4b/01-klok-digitaal.png)): een
  lcd-wekker met dikke 7-segmentcijfers, waarvan de gedoofde segmenten vaag
  zichtbaar blijven. Onderin de volgende wekker, de binnentemperatuur (van de
  thermostaat) en het weer: een icoon dat met het weer meeverandert
  (`weer_entiteit`) en de buitentemperatuur. Gaat de
  wekker pas over meer dan een dag, dan staat de dag onder de klok; daar staan
  ook de waarschuwingen. De
  kleur volgt *Klokkleur*. Het lettertype maakt `tools/lcd_letters.py`.
- **Zwevend** ([screenshot](docs/screenshots/4b/06-klok-zwevend.png)): dikke
  ronde cijfers in de klokkleur.
- **Zonsondergang:** zet je eigen plaats in `instellingen.yaml`
  (`breedtegraad`, `lengtegraad`) voor de nachtstand vanaf zonsondergang.
- **Drie wekkers:** elk met een eigen tijd, aan/uit en dagen: elke dag,
  werkdagen, weekend, één vaste dag (bijvoorbeeld alleen dinsdag),
  **eenmalig** (gaat één keer af en zet zichzelf daarna uit) of eigen dagen, die
  je op de 4" en 4B op het scherm aantikt. Kies op de
  wekkerpagina met 1/2/3 welke je instelt. De klokschermen tonen de
  eerstvolgende, bijvoorbeeld "Wekker morgen 07:00" of "Wekker ma 07:15".
- **Volgende wekker overslaan:** één tik op de wekkerpagina (of de schakelaar
  in HA) en de eerstvolgende wekker gaat niet af, inclusief zijn wake-up light.
  Daarna zet de schakelaar zichzelf weer uit. De klokschermen tonen dan al de
  wekker daarna.
- **Niet op feestdagen:** met de [Workday-integratie](https://www.home-assistant.io/integrations/workday/)
  van HA slaan werkdagen-wekkers feestdagen over. Is er geen verbinding met HA,
  dan gaan ze gewoon af. Zet de schakelaar *Niet op feestdagen* aan en controleer
  `werkdag_sensor` in `instellingen.yaml`.
- **Langzaam luider:** het wekgeluid (melodie of radio) begint op 10% en loopt
  in 60 seconden op tot het wekvolume. De duur stel je in met *Wekgeluid
  oplopen* in Home Assistant (0 = meteen vol).
- **Wake-up light:** een instelbaar aantal minuten voor de wektijd laat Home
  Assistant de bedlamp langzaam opkomen, als een zonsopgang.
- **Wekgeluid:** drie ingebouwde melodieën, of **Radio**: dan speelt Home
  Assistant een radiostream af via de speaker van de klok. Speelt er na 20 s
  nog niets, dan valt de klok terug op het gewone wekgeluid.
- **Gemiste wekker:** had de wekker af moeten gaan terwijl de klok uit stond
  (stroomstoring, of net aan het herstarten), dan gaat hij alsnog af zodra de
  tijd weer bekend is, tot 60 minuten te laat (`gemist_max_minuten` in
  `instellingen.yaml`, 0 = nooit). Overslaan, feestdagen en eenmalig tellen mee.
- **Slaaptimer** (4" en 4B, [screenshot](docs/screenshots/4b/23-slaaptimer.png)):
  in slaap vallen met regen, golven, bos, ruis, de radio of wat er al speelt.
  Na 15 tot 90 minuten zakt het geluid langzaam weg. Zolang hij loopt staat
  alleen de tijd er, donkerrood op zwart
  ([screenshot](docs/screenshots/4b/24-slaaptimer-loopt.png)). Gaat de wekker
  af, dan stopt de timer. Regen, golven, bos en ruis maakt de klok zelf, ook
  zonder wifi. De 4" heeft geen speaker: daar zijn het radio en muziek via de
  *Mediaspeler* in Home Assistant.
- **Ochtendscherm** (4" en 4B, [screenshot](docs/screenshots/4b/25-ochtendscherm.png)):
  na het uitzetten van de wekker een minuut lang het weer van vandaag, de regen
  per uur en de eerste twee afspraken. Een tik sluit het. Het weer komt van
  `weer_entiteit` (`instellingen.yaml`); vul voor de afspraken in HA bij *Agenda*
  je agenda in, bijvoorbeeld `calendar.thuis` (meer mag, met een komma ertussen).
  Wat er niet is, blijft weg.
- **Meldingen:** Home Assistant kan een melding op het scherm zetten met de
  actie `esphome.alarmklok_melding` (4": `esphome.alarmklok_4inch_melding`),
  met `titel`, `tekst` en `icoon`. Overdag verschijnt hij meteen, 's nachts en
  tijdens het afgaan van de wekker pas daarna. Tik om te sluiten. Iconen: de
  lijst hieronder, plus `bell`, `information`, `alert`, `door-open` en
  `washing-machine`; leeg = bel. Een voorbeeld staat onderaan het HA-pakket.
- **Speaker in Home Assistant:** de klok verschijnt als mediaspeler, dus je kunt
  er ook muziek, radio of TTS-meldingen naartoe sturen.
- **Werkt zonder Home Assistant:** de tijd komt via NTP en de wekker draait op
  de klok zelf. Als HA plat ligt, gaat de wekker gewoon af. Lukt NTP niet, dan
  haalt de klok de tijd bij Home Assistant.
- **Tijd onbekend?** Zonder geldige tijd kan geen wekker afgaan (bijvoorbeeld
  op de 7" na een stroomuitval zonder wifi). De klokschermen zeggen dan
  *"Tijd onbekend: wekker gaat niet af"* en `binary_sensor.alarmklok_tijd_bekend`
  staat uit. De 4" heeft een klokchip en houdt de tijd vast.

## Benodigdheden

| Onderdeel | Opmerking |
|---|---|
**7":**

| Onderdeel | Opmerking |
|---|---|
| Waveshare ESP32-P4-WIFI6-Touch-LCD-7B | Versie zonder camera is genoeg |
| Kleine speaker (4–8 Ω, 2–3 W) | Op de speakeraansluiting van het bord |
| USB-C-voeding (5 V, 2 A) | |
| Behuizing / standaard | Bijvoorbeeld 3D-geprint |

**4":**

| Onderdeel | Opmerking |
|---|---|
| Waveshare ESP32-S3-Touch-LCD-4, touchversie | Board V3 en V4 werken allebei |
| Oplaadbare RTC-cel ML2032 of ML2020 met JST-SH-stekker | Aangeraden: houdt de tijd vast zonder stroom. Nooit een gewone CR2032 |
| USB-C-voeding (5 V, 2 A) of 12 V op de schroefklem | |

**4B:**

| Onderdeel | Opmerking |
|---|---|
| Waveshare ESP32-P4-WIFI6-Touch-LCD-4B | De ESP32-P4-86-Panel-ETH-2RO is hetzelfde bord met een onderbord (relais, netwerk) |
| Speaker 8 Ω, 2 W met MX1.25-stekker | Op de speakeraansluiting |
| USB-C-voeding (5 V, 2 A) | De ETH-2RO kan ook op 6–30 V |

## Mappen

```
esphome/
  alarmklok.yaml                 De 7"-klok (dit flash je)
  alarmklok-4inch.yaml           De 4"-klok (dit flash je)
  instellingen.yaml              Standaardwaarden voor tegels en pagina's (hier pas je dingen aan)
  alarmklok.h                    Hulpfuncties in C++ (datum, wekdagen, volgende wekker, iconen, maanfase)
  radio_info.h                   Titel, artiest en cover van de radiozender (4" en 4B)
  slaapgeluid.h                  Maakt regen, golven, bos en ruis (4B)
  achtergrond.h                  Rekt de kleine achtergrond uit tot het hele scherm
  maan_textuur.h                 De maan in grijstinten (gemaakt met tools/maan_textuur.py)
  wijzerplaat_textuur.h          Plaat van de klok Vierkant (gemaakt met tools/wijzerplaat.py)
  wijzerplaat_textuur_600.h      Dezelfde plaat, getekend voor de 7"
  wijzerplaat_textuur_720.h      Dezelfde plaat, getekend voor de 4B
  afbeeldingen/                  Achtergrond, wijzers en asje (480x480); in 600/ de wijzers van de 7", in 720/ alles van de 4B
  afbeeldingen/plaatjes/         Plaatjes op de tegels van de 4" en 4B (gemaakt met tools/plaatjes.py)
  lettertypen/                   Lcd-cijfers van de klok Digitaal (gemaakt met tools/lcd_letters.py)
  secrets.yaml.example           Voorbeeld voor je wifi-gegevens en sleutels
  alarmklok-4b.yaml              De 4B-klok zonder spraak (dit flash je eerst)
  alarmklok-4b-spraak.yaml       De 4B-klok met spraakassistent
  voorbeeld-4inch.yaml           De 4"-schermen op de computer, voor schermafdrukken
  voorbeeld-4b.yaml              De 4B-schermen op de computer (720x720)
  voorbeeld-7b.yaml              De 7"-schermen op de computer (1024x600)
  onderdelen/
    kern.yaml                    Wekkers, instellingen en logica (gedeeld door alle klokken)
    esp.yaml                     Wifi, internettijd, updates en diagnose (alleen op de ESP32)
    voorbeeld-host.yaml          "Hardware" voor de computer-build: geheugenscherm, demotijd
    voorbeeld-demo.yaml          De demo daarbij: voorbeelddata, alle klokken en pagina's langs, afdrukken maken
    waveshare-p4-7b.yaml         Hardware 7": scherm, touch, backlight, wifi
    waveshare-p4-4b.yaml         Hardware 4B: scherm, touch, backlight, wifi
    paneel-4b-herkennen.yaml     4B: herkent zelf het paneeltype (ST7703 of JD9365DA)
    paneel-jd9365.yaml           Opstartreeks van het JD9365DA-paneel (van Waveshare)
    relais-86-paneel.yaml        De twee relais van de ETH-2RO (niet op de 4B)
    audio-p4.yaml                Speaker, mixer, mediaspeler en wekgeluid van de 7" en de 4B
    audio-p4-i2s.yaml            Audiotransport zonder echo-onderdrukking (7", 4B zonder spraak)
    audio-p4-aec.yaml            Audiotransport met echo-onderdrukking (4B met spraak, experimenteel)
    spraak.yaml                  Spraakassistent: wekwoord, Assist, balk op het scherm
    bluetooth-proxy.yaml         Bluetooth-proxy voor HA (o.a. SwitchBot Curtain 3)
    waveshare-s3-4.yaml/.h       Hardware 4": scherm, touch, hulpchip, zoemer, klokchip
    scherm.yaml                  De touch-interface voor 7" (swipe-pagina's, klokontwerpen)
    scherm-vierkant.yaml         De touch-interface voor vierkante schermen (schaalt met k)
    vak-kamer.yaml               Kamerpagina (pagina Klimaat) van de 4" en 4B: lampen, gordijn, airco
    kamer.yaml, kamer-lamp.yaml  Scripts van de kamer- en de aircopagina
    airco-pagina.yaml            Aircopagina: standen, ventilator, luchtrichting en extra's
    vak-wekker.yaml, wekker-extra-pagina.yaml  Pagina Wekker en Geluid en licht van de 4" en 4B
    wekker-vierkant.yaml         Scripts van die twee pagina's
    plaatjes.yaml                Koppelt de plaatjes aan de iconen
    vak-muziek.yaml, radio-pil.yaml  Muziekpagina van de 4" en 4B
    slaaptimer.yaml, slaap-pagina.yaml, slaap-tegel.yaml, slaap-laag.yaml  Slaaptimer van de 4" en 4B
    muziek-openen.yaml           Muziekpagina vanzelf openen als er iets speelt (4" en 4B)
    slaapgeluid.yaml             Regen, golven, bos en ruis op de eigen speaker (4B)
    ochtendscherm.yaml, ochtend-pagina.yaml  Ochtendscherm van de 4" en 4B
    muziek-extra.yaml            Tijdlijn, shuffle en herhalen
    instel-pagina.yaml, klok-instellen.yaml  Basisinstellingen op het scherm (lang drukken op de klok)
    ha-bediening.yaml            Haalt thermostaat, rolluik en muziek uit HA
    wekker.yaml                  Eén wekker: tijd, aan/uit en dagen
    tegel.yaml                   Eén bedieningstegel op het scherm
    tegel-instellingen.yaml      Naam, entiteit en icoon van een tegel (in te stellen vanuit HA)
    detail-pagina.yaml           Detailpagina bij lang drukken op een tegel (7")
    detail-vierkant.yaml         Dezelfde pagina voor de 4" en de 4B
    detail-regels.yaml           Wat de detailpagina doet (voor allebei)
    klok-lcd.yaml                Klokontwerp Digitaal: lcd-wekker met 7-segmentcijfers
    klok-vierkant.yaml           Klokontwerp Vierkant: analoge klok over het hele scherm
    media-eigen.yaml             Muziekpagina rechtstreeks op de eigen speaker (4B), met buffer
    opslaan-knop.yaml            Knop "Instellingen opslaan" (4" en 4B): één herstart na al je wijzigingen
    radio-knop.yaml              Eén radiozender-knop (7")
    hoes-ha.yaml                 Cover van de Mediaspeler uit Home Assistant (4")
    radio-ha.yaml                Wat er op de radio is als een speaker in huis hem speelt (4")
    radio-namen.yaml             De drie zenders instelbaar in HA (4" en 4B)
    radio-instelling.yaml        Naam en adres van een zender, instelbaar in HA (4" en 4B)
installeren/                     Eén bestand per klok voor de ESPHome-add-on (haalt de rest van GitHub)
docs/screenshots/                Ontwerpweergaven (7") en in 4inch/, 4b/ en 7b/ echte afdrukken
homeassistant/
  packages/alarmklok.yaml        Automations: wake-up light, radio, goedemorgen
  dashboard-kaart.yaml           Kaart voor je HA-dashboard
espcontrol-port/                 Patch om dit scherm aan EspControl toe te voegen
tools/                           Maantextuur, wijzerplaat, plaatjes en schermafdrukken (afdrukken.sh)
```

## Installatie

### 1. Firmware op de klok zetten

**Makkelijkst: via de ESPHome-add-on, zonder bestanden te kopiëren.** Je
maakt in de add-on één klein bestand aan; de rest haalt ESPHome zelf van
GitHub (*remote package*) en houdt het dagelijks bij.

1. Installeer de **ESPHome Device Builder**-add-on in Home Assistant.
2. Klik rechtsboven op **Secrets** en zet erin (bestaande regels laten staan):
   ```yaml
   wifi_ssid: "MijnWifi"
   wifi_password: "supergeheim"
   api_encryption_key: "..."     # maak je met de knop of het commando hieronder
   fallback_ap_password: "alarmklok123"
   github_token: "github_pat_..."
   ```
   Het GitHub-token is nodig zolang de repo privé is: maak op GitHub onder
   *Settings → Developer settings → Fine-grained tokens* een token met alleen
   deze repo en *Contents: Read-only*.
3. **+ New device** → *Continue* → naam `alarmklok-4inch` (4"), `alarmklok-4b`
   (4B) of `alarmklok` (7") → kies een ESP32-S3 of P4 → *Skip* bij installeren.
4. Klik bij het nieuwe apparaat op **Edit**, vervang alles door de inhoud van
   [`installeren/alarmklok-4inch.yaml`](installeren/alarmklok-4inch.yaml)
   (of [`-4b`](installeren/alarmklok-4b.yaml) /
   [`-4b-spraak`](installeren/alarmklok-4b-spraak.yaml) /
   [7"](installeren/alarmklok.yaml)). Pas alleen `name`/`friendly_name` aan
   (en eventueel de draaiing); de rest stel je na de installatie in HA in, zie
   [Substitutions of Home Assistant?](#substitutions-of-home-assistant).
5. **Save → Install → Plug into this computer** (Chrome of Edge, HA via
   https) voor de eerste keer via USB-C; of *Manual download → Factory format*
   en flash dat bestand met [web.esphome.io](https://web.esphome.io). Wordt het
   bord niet herkend: houd **BOOT** ingedrukt bij het insteken. Daarna gaat
   *Install* draadloos.

Nieuwe versie op GitHub? ESPHome haalt hem binnen een dag op (`refresh: 1d`);
klik dan *Install*. Wil je hem meteen: zet `refresh: 0s` (dan haalt hij bij
elke build de nieuwste versie op).

### Substitutions of Home Assistant?

| Wat | Waar | Flashen? |
|---|---|---|
| Tegels (naam, entiteit, icoon, soort), Thermostaat/airco, Rolluik/gordijn, Mediaspeler, Dimlamp, Lichtsensor | HA: *Apparaten → klok → Configuratie* of het dashboard | Nee |
| Pagina's, indeling, klokontwerpen, kleuren, nachtstand, wekkers | HA | Nee |
| `name`, `friendly_name`, `draaiing` | substitutions in je klokbestand | Ja |
| `temperatuur_sensor`, `weer_entiteit`, `werkdag_sensor`, `tijdzone`, `breedtegraad`/`lengtegraad` | substitutions | Ja |

Staat iets op beide plekken (zoals `thermostaat` of `licht_1_entity`), dan is
de substitution alleen de **beginwaarde** bij de allereerste start. Daarna
onthoudt de klok wat in HA staat, en doet een gewijzigde substitution niets
meer. Pas die dingen dus altijd in HA aan.

**Of: de bestanden zelf kopiëren** (of `pip install esphome` op je computer):

1. Installeer de **ESPHome Device Builder**-add-on in Home Assistant, of
   `pip install esphome` op je computer.
2. Kopieer de map `esphome/` naar je ESPHome-configuratiemap. In de add-on is
   dat `/config/esphome/`. Houd de map `onderdelen/` erbij.
3. Maak `secrets.yaml` aan op basis van `secrets.yaml.example` en vul je wifi
   in. Een API-sleutel maak je zo aan:
   ```
   python3 -c "import secrets,base64;print(base64.b64encode(secrets.token_bytes(32)).decode())"
   ```
4. Pas in `instellingen.yaml` het blok `substitutions:` aan (beginwaarden,
   zie [Substitutions of Home Assistant?](#substitutions-of-home-assistant)):
   lampen, thermostaat, rolluik, mediaspeler, radiozenders, scènes en de
   temperatuursensor. Dit geldt voor beide klokken; iets alleen voor één klok
   zet je in de `substitutions:` van `alarmklok.yaml` of `alarmklok-4inch.yaml`.
5. De eerste keer flash je via USB-C:
   `esphome run alarmklok.yaml` (7"), `esphome run alarmklok-4b.yaml` (4B) of
   `esphome run alarmklok-4inch.yaml` (4", Bosun-bord),
   of in de add-on via *Install → Plug into this computer*. Daarna gaat het
   draadloos (OTA).

> **Chiprevisie:** de configuratie gaat uit van een productiechip (rev3). Toont
> het bootlog `chip revision: v1.x`? Zet dan in
> `onderdelen/waveshare-p4-7b.yaml` de optie `engineering_sample: true`.

> **4": beeld op z'n kop?** In de Bosun-behuizing zit het scherm 180° gedraaid.
> Zet dan in `alarmklok-4inch.yaml` onder `substitutions:` de regel
> `draaiing: "180"`. De touch draait mee. ESPHome draait het beeld in software
> (een extra kopie per schermupdate); `"0"` (standaard) is het snelst.

> **4B: USB-C onderaan.** Het beeld van de 4B staat standaard een kwartslag
> gedraaid (`draaiing: "270"` in `alarmklok-4b.yaml`), zodat de USB-C-aansluiting
> die normaal rechts zit onderaan komt. Staat het beeld verkeerd, probeer dan
> `"90"`; `"0"` is de fabrieksstand. Het draaien kost geen beeldkwaliteit (de
> P4 doet het met een eigen hardwareblok).

### 2. Koppelen aan Home Assistant

1. HA vindt de klok vanzelf (*Instellingen → Apparaten & diensten*). Voer bij
   het koppelen de API-sleutel in.
2. Open bij de ESPHome-integratie de **opties van de klok** en zet
   **"Sta het apparaat toe Home Assistant-acties uit te voeren"** aan.
   Zonder deze optie doen de tegels en de dimschuif niets.

### 3. Home Assistant-pakket

1. Zet in `configuration.yaml`:
   ```yaml
   homeassistant:
     packages: !include_dir_named packages
   ```
2. Kopieer `homeassistant/packages/alarmklok.yaml` naar `/config/packages/`.
3. Pas de entiteiten in de `variables:`-blokken aan: bedlamp, rolluik en
   radiostream.
4. Herstart Home Assistant.

### 4. Dashboards (optioneel)

- **Bedienkaart:** dashboard bewerken → *Kaart toevoegen* → *Handmatig* → plak
  de inhoud van `homeassistant/dashboard-kaart.yaml`.
- **Instellingen van de klok, overzichtelijk:** in plaats van de lange lijst
  bij het apparaat staat alles op één dashboard.
  - View **Pagina's**: per pagina een blok. *Volgorde* (welke pagina's),
    *Verlichting* en *Scènes* (de indeling en alleen de tegels die daarbij
    horen: bij *Rijen + knoppen* heten ze Rij 1-4 en Knop 1-4), *Klimaat* en
    *Muziek*.
  - View **Klok**: wekkers, uiterlijk en nachtstand.
  - **Entiteitkiezer:** de knop *Tegel instellen…* opent een formulier: kies
    de klok, de pagina, het nummer van de tegel en de entiteit uit de lijst
    van HA (en eventueel naam, icoon en soort; zonder naam wordt het de naam
    van de entiteit). *Entiteit kiezen…* doet hetzelfde voor thermostaat,
    rolluik, mediaspeler, dimlamp en lichtsensor. Hiervoor zijn twee scripts
    nodig (HA 2024.3 of nieuwer). Die importeer je als blueprint met een klik,
    en bijwerken gaat later met *Opnieuw importeren*:

    | Script | Importeren |
    |---|---|
    | Alarmklok tegel instellen | [![Blueprint importeren](https://my.home-assistant.io/badges/blueprint_import.svg)](https://my.home-assistant.io/redirect/blueprint_import/?blueprint_url=https%3A%2F%2Fgithub.com%2FPerjan-smul%2Falarmklok-domotics-controller%2Fblob%2Fclaude%2Falarm-clock-home-assistant-ljscuo%2Fhomeassistant%2Fblueprints%2Fscript%2Falarmklok_tegel_instellen.yaml) |
    | Alarmklok entiteit kiezen | [![Blueprint importeren](https://my.home-assistant.io/badges/blueprint_import.svg)](https://my.home-assistant.io/redirect/blueprint_import/?blueprint_url=https%3A%2F%2Fgithub.com%2FPerjan-smul%2Falarmklok-domotics-controller%2Fblob%2Fclaude%2Falarm-clock-home-assistant-ljscuo%2Fhomeassistant%2Fblueprints%2Fscript%2Falarmklok_entiteit_kiezen.yaml) |

    Klik op de knop, kies *Blueprint importeren*, en daarna bij de blueprint
    *Script maken*. Geef het script precies de naam uit de tabel (dan vinden
    de knoppen op het dashboard het: `script.alarmklok_tegel_instellen` en
    `script.alarmklok_entiteit_kiezen`) en sla op. Bijwerken: *Instellingen →
    Automatiseringen en scènes → Blueprints*, drie puntjes bij de blueprint →
    *Opnieuw importeren*.

  **Zo maak je het, voor elke klok hetzelfde:**
  1. *Ontwikkelaarshulpmiddelen → Sjabloon*: wis het voorbeeld en plak de hele
     inhoud van `homeassistant/dashboard/dashboard-sjabloon.jinja`.
  2. Zet bovenaan bij `klok` de naam van je klok, zoals bij *Instellingen →
     Apparaten* (bijvoorbeeld `'Alarmklok 4 inch'`).
  3. Kopieer de uitkomst (rechts). *Instellingen → Dashboards → Dashboard
     toevoegen → Nieuw dashboard*, openen, potlood → drie puntjes → *Raw
     configuration editor*, alles vervangen en opslaan.

  Home Assistant zoekt zo zelf de entiteiten van die klok op, ook als HA de
  ruimte voor de ID's heeft gezet (`select.master_bedroom_alarmklok_4_inch_kleurthema`).
  Staat er bovenaan *KLOK NIET GEVONDEN*, controleer dan de naam. Voor een
  tweede klok: hetzelfde, met een andere naam en een nieuw dashboard.

  (Het sjabloon komt uit `python3 tools/dashboard.py --sjabloon`. De vaste
  bestanden `alarmklok_4_inch.yaml`, `alarmklok.yaml` en `alarmklok_4b.yaml`
  werken alleen als de ID's precies de standaardnamen hebben.)

## Spraakassistent (7" en 4B)

De 7" heeft hem altijd; voor de 4B is er een aparte versie,
`alarmklok-4b-spraak.yaml`. Zie [4B](#4b-waveshare-esp32-p4-wifi6-touch-lcd-4b).

Zeg **"Hey Jarvis"** en stel je vraag, bijvoorbeeld *"doe de bedlamp uit"*. Het
wekwoord wordt op de klok zelf herkend; pas daarna gaat het geluid naar Home
Assistant (Assist). Het antwoord klinkt uit de speaker en staat in een balk
onderaan het scherm. Speelt er muziek, dan gaat die tijdens het antwoord 20 dB
zachter (ook bij meldingen uit HA).

1. Stel in Home Assistant een spraakassistent in met Nederlandse
   spraakherkenning en -uitvoer: *Instellingen → Spraakassistenten*, met Home
   Assistant Cloud of lokaal met Whisper en Piper.
2. Kies bij het apparaat van de klok onder *Configuratie* welke
   spraakassistent hij gebruikt, en welk **wekwoord**: Hey Jarvis (standaard),
   Okay Nabu of Hey Mycroft. De klok volgt die keuze en onthoudt hem.

| Instelling | Wat |
|---|---|
| *Spraakassistent* | Aan/uit |
| *Microfoon dempen* | Even niet luisteren; op het scherm staat dan rechtsonder een doorgestreepte microfoon |
| *Wekwoord gevoeligheid* | Laag (minder vaak per ongeluk), Normaal of Hoog |
| *Spraak stil 's nachts* | In de nachtstand niet luisteren (staat standaard aan) |
| *Luisteren tijdens muziek* | 7": standaard uit, het wekwoord pauzeert terwijl de klok muziek of radio speelt. 4B: standaard aan, dankzij de echo-onderdrukking |
| *Luistergeluid* | Kort geluidje na het wekwoord: nu kun je praten (staat standaard aan). Het geluid is `esphome/geluiden/luisteren.wav` (16-bit mono 48 kHz); vervangen mag. Idee uit de voice-plugin van [Tessera](https://github.com/MaxGramser/tessera-plugins) |
| *Echo-onderdrukking* (alleen 4B) | Haalt het eigen geluid van de klok uit de microfoon, zodat "Hey Jarvis" ook tijdens muziek werkt (staat standaard aan) |

Het wekwoord luistert niet als de wekker afgaat, als er geen verbinding met HA
is, en nooit terwijl de klok zelf iets uitspreekt. De versterker staat alleen
aan als er geluid is, zodat de speaker 's nachts niet ruist. Werkt het wekwoord niet, kijk dan in het log of de microfoonchip (ES7210)
gevonden is; zo niet, probeer een ander adres met `es7210_adres` (0x40–0x43).

## Bluetooth-proxy (SwitchBot Curtain 3 en meer)

De 7" en de 4B zijn ook een **Bluetooth-proxy** voor Home Assistant
(`onderdelen/bluetooth-proxy.yaml`). Op de 4" (ESP32-S3) staat hij standaard
**uit**: naast het RGB-scherm en alle instellingen is er te weinig intern
geheugen (alleen al meecompileren kost ± 23 kB, en de klok startte daarmee
niet meer). Wil je hem toch, zet dan in je installatiebestand
`esphome/onderdelen/bluetooth-proxy-s3.yaml` bij `files:` (zie
`installeren/alarmklok-4inch.yaml`). Dat is een veilige variant: buffers in
PSRAM, één verbinding, Bluetooth pas 20 s na het opstarten en alleen met
genoeg vrij geheugen, en liep het de vorige keer vast, dan blijft het uit
(sensor *Bluetooth-proxy* in HA; knop *Bluetooth opnieuw proberen*). HA hoort via de klok Bluetooth-apparaten
in de slaapkamer en kan er verbinding mee maken, bijvoorbeeld een **SwitchBot
Curtain 3**, zonder SwitchBot-hub:

1. Flash de klok met deze firmware. In HA verschijnt de proxy vanzelf bij de
   Bluetooth-integratie.
2. Voeg de **SwitchBot Bluetooth**-integratie toe (of laat HA het gordijn
   ontdekken). Het gordijn wordt een `cover.` in HA.
3. Zet het gordijn op een tegel of gebruik het als `rolluik` in
   `instellingen.yaml`; de wekker-automations kunnen het ook openen.
4. Zet bij `rolluik_batterij` in `instellingen.yaml` de batterijsensor van het
   gordijn (`sensor.<naam>_battery`). De rolluikkaart toont dan rechtsboven
   een batterij-icoon met het percentage, rood onder de 20%
   ([screenshot](docs/screenshots/4inch/11-klimaat.png)).
5. De automation *Alarmklok: batterij bijna leeg* in het HA-pakket geeft een
   melding op de klok zodra een batterij onder de 20% komt, en daarna elke
   ochtend om 8:00 tot hij weer geladen is
   ([screenshot](docs/screenshots/4inch/16-melding-batterij.png)). Zet je
   batterijsensoren in de lijst `batterijen` (bij de trigger en bij de
   variabelen); dat mogen er meer zijn dan alleen het gordijn.

**Loopt het gordijn nu via een SwitchBot-hub (Hub 2, Hub 3, ...)?** Dan kan het
zo zonder hub:

1. Laat de hub nog even aan en voeg het gordijn toe bij **SwitchBot Bluetooth**
   in HA. Het staat dan twee keer in HA: via de hub en via de klok.
2. Test open, dicht en een tussenstand met het nieuwe gordijn, en kijk of het
   ook een dag lang bereikbaar blijft. Een gordijn in een andere kamer kan
   buiten bereik van de klok zijn; daar is dan een eigen Bluetooth-proxy nodig.
3. Haal de stekker uit de hub en test nog eens.
4. Verwijder het oude gordijn in HA en geef het nieuwe dezelfde entiteit-ID.
   Automations, tegels en de rolluikkaart werken dan door zonder aanpassing.

Zonder hub werkt de SwitchBot-app alleen nog dichtbij, via Bluetooth. Van
buitenshuis gaat het via HA, en tijdschema's en scènes die op de hub draaien
moet je in HA opnieuw maken.

In HA zelf krijg je van de SwitchBot-integratie ook de batterijstand, het
lichtniveau en de signaalsterkte van het gordijn.

HA kiest zelf de proxy die het gordijn het best hoort; met meerdere proxies in
huis werkt het dus ook als de klok iets verder weg staat. Op de P4-borden (7"
en 4B) loopt Bluetooth via de ESP32-C6, net als wifi: houd de **Wifi-chip
(C6)** bijgewerkt. De scan gebruikt korte vensters (30 ms per 320 ms) zodat er
genoeg tijd overblijft voor wifi. Niet nodig? Zet in `alarmklok*.yaml` een `#`
voor de regel `bluetooth: !include onderdelen/bluetooth-proxy.yaml`.

## Entiteiten in Home Assistant

| Entiteit | Wat |
|---|---|
| `time.alarmklok_wekker_1_tijd` (ook `_2_`, `_3_`) | Tijd van wekker 1, 2 en 3 |
| `switch.alarmklok_wekker_1_aan` (ook `_2_`, `_3_`) | Wekker aan/uit |
| `select.alarmklok_wekker_1_dagen` (ook `_2_`, `_3_`) | Elke dag / Werkdagen / Weekend / Eenmalig / Maandag … Zondag / Eigen dagen (de rondjes op het scherm van de 4" en 4B; nog niets gekozen = elke dag) |
| `select.alarmklok_wekgeluid` | Klassiek / Zacht / Mario / Radio (voor alle wekkers) |
| `number.alarmklok_wekvolume` | Volume van het wekgeluid |
| `number.alarmklok_wekgeluid_oplopen` | In zoveel seconden van zacht naar het wekvolume (0 = uit) |
| `switch.alarmklok_volgende_wekker_overslaan` | Eerstvolgende wekker één keer overslaan |
| `switch.alarmklok_niet_op_feestdagen` | Werkdagen-wekkers niet op feestdagen (via Workday) |
| `sensor.alarmklok_volgende_wekker` | Tijdstip van de eerstvolgende wekker, voor automations (feestdagen niet meegerekend) |
| `number.alarmklok_snooze_duur` | Snooze in minuten |
| `number.alarmklok_wake_up_light_vooraf` | Minuten voor de wektijd dat het licht begint (0 = uit) |
| `time.alarmklok_nachtstand_vanaf` / `_tot` | Venster voor de nachtstand |
| `text.alarmklok_lichtsensor`, `number.alarmklok_nachtstand_onder`, `switch.alarmklok_nachtstand_bij_weinig_licht` | Nachtstand ook bij weinig licht: lux-sensor uit HA en de drempel (standaard 5 lx) |
| `select.alarmklok_klokkleur` | Kleur van de klokcijfers en wijzers |
| `select.alarmklok_wijzerplaat` | Kleur van de plaat van de klok Vierkant |
| `number.alarmklok_helderheid_overdag` / `_s_nachts` | Schermhelderheid |
| `number.alarmklok_fel_na_aanraken` | Nachtstand: zoveel minuten na een aanraking fel (standaard 30, substitution `fel_na_aanraken`; 0 = nooit dimmen) |
| `light.alarmklok_schermhelderheid` | Backlight rechtstreeks |
| `select.alarmklok_klokontwerp` | Digitaal / Zwevend / Maan / Vierkant |
| `select.alarmklok_nachtklok` | Klok in de nachtstand: Vierkant zwart (vierkante klok, zwarte plaat, kleine maan) / Maan (maanscherm) / Rood filter (eigen ontwerp onder een rood filter) / Digitaal (lcd-klok met rode cijfers) |
| `sensor.alarmklok_wekker_status` | Wacht / Gaat af / Snooze |
| `button.alarmklok_snooze`, `button.alarmklok_wekker_stoppen`, `button.alarmklok_wekker_testen` | Bediening op afstand |
| `switch.alarmklok_slaaptimer`, `select.alarmklok_slaapgeluid`, `number.alarmklok_slaaptimer_duur` (4" en 4B) | Slaaptimer starten en stoppen, het geluid en de minuten |
| `text.alarmklok_agenda` (4" en 4B) | Agenda('s) op het ochtendscherm; werkt meteen, zonder herstart |
| `number.alarmklok_ochtendscherm`, `button.alarmklok_ochtendscherm_tonen` (4" en 4B) | Hoeveel seconden het ochtendscherm blijft staan (0 = uit), en het nu laten zien |
| `button.alarmklok_instellingen_opslaan`, `binary_sensor.…_opslaan_nodig` (4" en 4B) | Eén herstart nadat je entiteiten hebt gewijzigd |
| `update.alarmklok_wifi_chip_c6` | Firmware van de wifi-chip (7" en 4B), zie [Stabiliteit](#stabiliteit) |
| `sensor.alarmklok_vrij_geheugen`, `…_uptime`, `…_laatste_herstart_oorzaak` e.a. | Diagnose |
| `text.alarmklok_tegel_verlichting_1_naam`, `…_entiteit`, `select.…_icoon` (1–6, en `tegel_scene_1` t/m `6`) | Tegels instellen, zie hieronder |
| `media_player.alarmklok_speaker` | Speaker voor muziek, radio en TTS |

### Events voor eigen automations

| Event | Data |
|---|---|
| `esphome.alarmklok_wakeup` | `minuten`: duur van het wake-up light, `klok`: welke klok |
| `esphome.alarmklok_wekker` | `status`: `gaat_af`, `snooze` of `gestopt`, `klok`: welke klok, en bij `gaat_af` ook `geluid` |

`klok` is de `name` uit de configuratie: `alarmklok` (7") of `alarmklok-4inch`
(4"). De entiteiten van de 4"-klok heten `…alarmklok_4_inch_…`, bijvoorbeeld
`time.alarmklok_4_inch_wekker_1_tijd`.

**Radio op de 4"-klok:** die heeft geen speaker. Zet in
`homeassistant/packages/alarmklok.yaml` bij `speakers:` welke speaker de radio
voor `alarmklok-4inch` afspeelt (staat op `media_player.slaapkamer`). De klok
kan niet horen of de radio speelt: na 60 s piept hij als vangnet ook. Snooze of
stop zet de radio weer uit.

## Pagina's aanpassen

Alles hieronder stel je in Home Assistant in, zonder te flashen: bij het
apparaat (*Instellingen → Apparaten & diensten → ESPHome → Alarmklok*, kopje
**Configuratie**) of, overzichtelijker, op het instellingendashboard (zie
Installatie, stap 4).

### Welke pagina's, en hoe ze eruitzien

| Instelling | Wat |
|---|---|
| *Pagina 1* t/m *Pagina 6* | Welke pagina na de klok komt bij omhoog/omlaag swipen: Verlichting, Klimaat, Muziek, Scènes, Wekker, Camera (7" en 4B) of Uit. Dubbele worden overgeslagen. |
| *Indeling verlichting* | Rijen (5 brede, dimbare rijen; standaard), Rijen + knoppen (4 dimbare rijen en daaronder tegel 5-8 als knoppen naast elkaar, bijvoorbeeld voor scripts), 4 tegels (2×2), 6 tegels of 9 tegels (3×3) |
| *Indeling scènes* | 4, 6 of 9 tegels |
| *Kleurthema* | Donker, Zwart, Blauw of Warm: achtergrond van pagina's, kaarten en tegels |
| *Accentkleur* | Kleur van de accenten op de klok (datum, tweede tijd, ...) |
| *Klokontwerp Digitaal* … *Vierkant* | Welke ontwerpen meedoen bij links/rechts swipen op de klok (allemaal uit = allemaal mee) |
| *Swipe-animatie* | Aan: de pagina schuift mee. Uit: de nieuwe pagina staat er meteen, veel sneller op de 4" (daar standaard uit) |
| *Thermostaat*, *Rolluik*, *Rolluik batterij*, *Mediaspeler*, *Dimlamp*, *Dimlamp naam* | De entiteiten op Klimaat, Muziek en de dimmerkaart (leeg *Dimlamp* = geen dimmerkaart). 4B: is *Mediaspeler* leeg of de speaker van de klok zelf, dan werken de radioknoppen, pauze en het volume rechtstreeks, zonder Home Assistant; vorige/volgende kiest dan een andere zender |
| *Radio 1-3 naam* en *adres* (4" en 4B) | De drie radioknoppen. Het adres is een directe mp3-stream (`http://` of `https://`), geen afspeellijst (.m3u, .pls) en geen AAC. Leeg = de zender uit `instellingen.yaml`. Werkt meteen, zonder herstart |
| *Cover bij radio* (4" en 4B) | De klok toont bij de drie radiozenders titel en artiest uit de stream (elke 20 s, en de eerste minuut elke 5 s tot er een titel is; niet elke zender stuurt ze mee). Aan: hij zoekt met die titel ook de cover op bij iTunes en anders bij MusicBrainz (zonder account). Op de 4B ook bij Music Assistant, als daar geen cover bij zit of de klok het plaatje niet kan lezen (WebP). Uit: er gaat niets naar die twee. De 4B onthoudt de laatste 60 covers tot een herstart, bij Music Assistant per album |
| *Cover als achtergrond* (4" en 4B) | De cover ook vaag en donker achter de hele muziekpagina. Uit: de gewone achtergrond |
| *Muziekpagina vanzelf openen* (4" en 4B) | Begint de *Mediaspeler* te spelen, bijvoorbeeld een Sonos die je met zijn eigen app start, dan gaat het scherm van de klok naar de muziekpagina. Daar blijft het zolang het speelt; 30 seconden na het stoppen komt de klok terug. Niet als het scherm al donker is voor de nacht. Voor een scherm in de keuken of woonkamer: zet *Fel na aanraken* op 0, dan wordt het nooit donker |
| Cover op de 4" | Komt van de *Mediaspeler* in HA, bijvoorbeeld een Sonos of een speler van Music Assistant, via `ha_url` (in `instellingen.yaml`). Geeft die geen cover, dan staat er een muzieknoot. Speelt de speaker één van de drie radiozenders, dan zoekt de klok titel en cover zelf (*Cover bij radio*) |
| *Muziekinformatie* (4B) | Voor muziek uit Music Assistant: de speler die Music Assistant voor deze klok in HA zet (niet de speaker van ESPHome zelf; de namen lijken vaak op elkaar, kijk bij de integratie *Music Assistant*). Druk daarna op *Instellingen opslaan*. De muziekpagina toont dan titel, artiest en cover, en vorige/volgende en pauze gaan naar Music Assistant. De cover komt van HA via `ha_url` (in `instellingen.yaml`) |
| *Camera*, *Deurbel*, *Camera verversen* (7" en 4B) | Camera-entiteit, optioneel een deurbel (bij "on" springt de klok naar de camera en gaat het scherm aan, ook 's nachts) en om de hoeveel seconden een nieuw beeld. De klok haalt het beeld bij HA op via `ha_url` (in `instellingen.yaml`); er is geen token nodig. |

Een andere entiteit volgt de klok pas na een herstart; die wacht als er een
wekker afgaat of snoozet.

- **4" en 4B:** vul eerst alles in en druk dan op **Instellingen opslaan** (bij
  *Configuratie*). De klok herstart dan één keer. *Opslaan nodig* laat zien of
  er nog wijzigingen klaarstaan. Je waarden zijn al bewaard zodra je ze invult.
- **7":** de klok herstart vanzelf, ~5 s na de laatste wijziging.

### Tegels

Per tegel zijn er vier instellingen (tegels 1-9 op Verlichting en op Scènes):

| Instelling | Wat | Wanneer zichtbaar |
|---|---|---|
| *Tegel verlichting 1 naam* | Tekst onder het icoon | Meteen |
| *Tegel verlichting 1 icoon* | Kies uit de lijst hieronder | Meteen |
| *Tegel verlichting 1 entiteit* | Bijvoorbeeld `light.bedlamp`; leeg = tegel verbergen | Na een herstart: vanzelf, of op de 4B met *Instellingen opslaan* |
| *Tegel verlichting 1 soort* | *Automatisch*, *Aan/uit* of *Scène/script* (zie hieronder) | Meteen (de status na de herstart) |

Je instellingen blijven bewaard, ook na een nieuwe firmware. Tegels boven de
gekozen indeling (bijvoorbeeld 7-9 bij "6 tegels") zijn verborgen.

Bij **Rijen + knoppen** zijn tegel 1-4 de dimbare rijen en tegel 5-8 de
knoppen in de onderste rij: een icoon met de naam eronder, zonder statusregel.
Alleen knoppen met een entiteit doen mee en verdelen de breedte; geef een
knop bijvoorbeeld `script.slapen` en de soort *Scène/script* (of laat
*Automatisch* staan). Een knop met een lamp of schakelaar werkt als aan/uit.

![Rijen + knoppen](docs/screenshots/4inch/18-verlichting-rijen-knoppen.png)

Soort *Aan/uit* doet een `toggle` (werkt met `light`, `switch`, `fan`,
`cover`, `input_boolean` en dergelijke), met status en lang drukken voor de
detailpagina. *Scène/script* doet `turn_on` (`scene`, `script`, `automation`,
`button`). *Automatisch* kiest zelf: scènes, scripts, automatiseringen en
knoppen als scène, de rest aan/uit.

Elke verlichtingstegel toont de status uit Home Assistant: "Aan · 80%" voor
een gedimde lamp, "Open 50%" voor een rolluik, "Uit", of "Niet beschikbaar".
Lang drukken opent de detailpagina van die entiteit, met een schuif voor
helderheid (`light`), positie (`cover`) of snelheid (`fan`).

### Standaardwaarden

In `esphome/instellingen.yaml` (of in de substitutions van je eigen
klokbestand) staan de **standaardwaarden** van tegels en entiteiten. Die gelden
bij de eerste start, totdat je ze in Home Assistant verandert; daarna wint
wat in HA staat:

```yaml
  # Verlichting (standaard; daarna aanpassen in HA)
  licht_1_naam: Bedlamp
  licht_1_entity: light.slaapkamer
  licht_1_icoon: desk-lamp
  dim_lamp: light.slaapkamer     # voor de dimmerkaart
  dim_lamp_naam: Bedlamp         # naam op de dimmerkaart

  # Klimaat & rolluik
  thermostaat: climate.slaapkamer
  rolluik: cover.slaapkamer

  # Muziek
  mediaspeler: media_player.alarmklok_speaker
  radio_1_naam: NPO Radio 2
  radio_1_url: https://icecast.omroep.nl/radio2-bb-mp3
```

Na een wijziging in dit bestand moet je de klok opnieuw flashen (draadloos).
Een klok die al draait houdt de waarden uit HA; pas ze daar aan. Bij het
opstarten staat in het log welke entiteiten de klok gebruikt
(`Entiteiten: thermostaat ...`).

### Beschikbare iconen

`lightbulb`, `lightbulb-on`, `lightbulb-group`, `ceiling-light`, `floor-lamp`,
`desk-lamp`, `lamp`, `blinds`, `window-shutter`, `roller-shade`, `curtains`,
`music`, `radio`, `radio-tower`, `speaker`, `television`, `movie-open`, `fan`,
`radiator`, `thermostat`, `power-sleep`, `weather-night`, `weather-sunset-up`,
`home`, `sofa`, `bed`, `silverware-fork-knife`, `lightning-bolt`,
`book`, `power`, `light-recessed` (inbouwspot), `wall-sconce` (wandlamp).

Op de 4" en 4B zijn het getekende plaatjes:

![Plaatjes](docs/screenshots/plaatjes.png)

Op de 7" zien ze eruit zoals op [Material Design Icons](https://pictogrammers.com/library/mdi/).
Wil je een ander icoon? Dan moet het op drie plekken bij (en voor een plaatje ook in
`tools/plaatjes.py` en `onderdelen/plaatjes.yaml`): de lijst `glyphs:` van
het font `f_icoon` in `onderdelen/scherm.yaml`, de functie `icoon()` in
`alarmklok.h` en de `options:` in `onderdelen/tegel-instellingen.yaml`.

## Stabiliteit

Wat er in de configuratie staat om de klok betrouwbaar te houden, en waarom:

| Wat | Waarom | Bron |
|---|---|---|
| Geen herstart als Home Assistant weg is (`api: reboot_timeout: 0s`) | ESPHome herstart standaard na 15 min zonder HA. De wekker werkt zonder HA, en een herstart rond het wekken wil je niet. | [EspControl](https://github.com/jtenniswood/espcontrol) |
| Wifi zonder stroombesparing, herstart pas na 30 min zonder wifi | Stroombesparing maakt wifi op deze borden onbetrouwbaar | [ESPHome #13636](https://github.com/esphome/esphome/issues/13636), [HA-forum](https://community.home-assistant.io/t/guition-esp32-p4-jc1060p470/959144?page=3), EspControl |
| 7" en 4B: `fast_connect`, en geheugeninstellingen voor de wifi-chip | Wifi via de ESP32-C6 viel weg of liep vast | #13636, EspControl |
| 4B: het paneeltype (ST7703 of JD9365DA) bij het opstarten uitlezen | Er zijn twee panelen in omloop; met de verkeerde instellingen blijft het scherm zwart | [Waveshare](https://github.com/waveshareteam/ESP32-P4-WIFI6-Touch-LCD-4B), [EspControl](https://github.com/jtenniswood/espcontrol) |
| 7" en 4B: update **Wifi-chip (C6)** in HA | Een oude C6-firmware gaf wegvallende wifi of herstarts elke ~10 minuten. Installeren doe je zelf, met de knop in HA. | #13636, [ESPHome #14313](https://github.com/esphome/esphome/issues/14313) |
| 4B: downloads houden hooguit 64 kB onderweg (was 512 kB) | Tijdens de C6-update liep het interne geheugen vol: `payload copy alloc failed`, daarna `Failed to write OTA data` | Eigen log |
| 4" (Bosun-bord): beeldinstellingen voor het RGB-scherm, wifi eerst starten | Verschoven of flikkerend beeld en wifi-geheugentekort op hetzelfde type paneel | EspControl (4848S040) |
| Instellingenbuffer in PSRAM (`nvs_cache_in_psram`, ESPHome 2026.10) | Ca. 10 kB meer intern geheugen voor scherm, wifi en audio; vooral fijn op de S3 | [ESPHome 2026.10](https://esphome.io/blog/2026/10/21/esphome-2026-10/) |
| Wifi: na 3 minuten zwak signaal (< -75 dBm) zelf een sterker access point zoeken (`wifi.roam`), en de knop *Sterker access point zoeken* | Handig met mesh of meerdere access points; niet als de wekker afgaat | ESPHome 2026.10 |
| Diagnose-entiteiten: *Vrij geheugen*, *Grootste vrije blok*, *Minst vrije geheugen*, *Vrij PSRAM*, *Uptime*, *Laatste herstart oorzaak* | Herstart de klok onverwacht, of daalt het vrije geheugen over dagen? Dan zie je dat hier. | [ESPHome debug](https://esphome.io/components/debug/) |

**Als het toch misgaat:**

- **Wifi valt weg (7"/4B):** kijk of er een update is voor *Wifi-chip (C6)* en
  installeer die. Helpt dat niet, dan meldde één 4B-gebruiker dat
  `voltage: 2.7V` bij `esp_ldo` in `onderdelen/waveshare-p4-4b.yaml` hielp (#13636).
- **Flashen geweigerd, "Illegal instruction" of een herstartlus bij het
  opstarten (P4):** de firmware is voor de andere chiprevisie. Zet op de 4B
  `vroege_chip` op de andere waarde, op de 7" `engineering_sample`.
- **Flikkerend of verschoven beeld (4" Bosun-bord):** zet bij `display:` in
  `onderdelen/waveshare-s3-4.yaml` `pclk_frequency: 10MHz`.
- **Backlight van de 4" (V4) bij lage helderheid:** de LED-driver gaat onder
  een bepaalde stand helemaal uit (gemeten: PWM 239 van 247). 1 % helderheid is
  daarom de zwakste stand die nog brandt (`backlight_zwakst: "237"` in
  `onderdelen/waveshare-s3-4.yaml`), 100 % blijft vol en alleen *uit* is echt
  uit. Blijft het scherm bij 1 % toch uit, zet in je klokbestand bij
  `substitutions:` een lager getal (bijvoorbeeld `"234"`); is 1 % nog te fel,
  een hoger getal (max. 238).
- **Gebruik ESPHome 2026.10 of nieuwer** (de 4B met spraak: 2026.12 of nieuwer). De backlight gebruikt `restore_state`, dat pas sinds 2026.10 bestaat; met
  2026.5.3 werkte wifi op het P4-86-paneel niet meer (HA-forum), en
  `micro_wake_word` heeft minstens 2026.7 nodig.

## Inbranden

Alle borden hebben een **IPS-LCD**-scherm, geen OLED. Echt inbranden zoals bij
OLED gebeurt daar vrijwel niet, maar een beeld dat maandenlang dag en nacht
hetzelfde is kan een zwakke schaduw achterlaten (*beeldretentie*), en de
achtergrondverlichting slijt sneller naarmate hij feller staat. Wat de klok
daartegen doet:

| Wat | Hoe |
|---|---|
| Lcd-klok gaat op en neer | Bij Digitaal, ook als nachtklok, staat het hele blok elk uur hoger of lager (tot 60 px op 480×480). |
| Klok verschuift elk uur | Het hele klokvlak (alle ontwerpen, ook de stippen) staat elk uur een paar pixels anders: een vaste ronde langs 9 posities, max. 8 px op 480×480 (12 px op 720×720). Ook meteen na het opstarten. De donkere achtergrond van Digitaal, Maan en Vierkant loopt rondom een stukje door, zodat er na het verschuiven geen rand oplicht. |
| Maan zwerft | Op het maanscherm schuift de maan elk uur naar een andere plek in een klein gebied (max. 14 px op 480×480). |
| Dimmen | *Helderheid overdag* en *'s nachts*; een lagere stand overdag rekt de levensduur van de verlichting. |
| Nachtstand | Donkere achtergrond met weinig, gedimd rood licht. |

Tip: wissel af en toe van klokontwerp. Zie je toch een schaduw, laat dan een
paar uur wisselend beeld zien; bij LCD trekt dat meestal weg.

## Ontwikkelen

- **4" eerst:** nieuwe functies en indelingen eerst voor het vierkante scherm
  (`onderdelen/scherm-vierkant.yaml`, 480×480 en via `k` 720×720) ontwerpen en
  testen; daarna de 7" (`onderdelen/scherm.yaml`) bijwerken.
- **Schermafdrukken:** `tools/afdrukken.sh` bouwt `esphome/voorbeeld-4inch.yaml`
  voor de computer (ESPHome `host` met de snapshot-display), loopt met
  voorbeelddata alle klokontwerpen en pagina's langs en zet de afdrukken als PNG
  in `docs/screenshots/4inch/` (met `overzicht.png`). Nodig: ESPHome 2026.10 en
  Pillow. Voor de 4B: `tools/afdrukken.sh docs/screenshots/4b voorbeeld-4b`,
  voor de 7": `tools/afdrukken.sh docs/screenshots/7b voorbeeld-7b`.
  Controleer na een wijziging in de indeling altijd beide.
- **Beelden per schermmaat:** ESPHome's `resize` maakt een beeld alleen kleiner,
  nooit groter. `tools/wijzerplaat.py` maakt daarom een
  set voor 480×480 en een voor 720×720; `beeldmap` en `textuur_maat` in het
  hardwarebestand kiezen welke.
- **Vegen testen:** `esphome/veegtraag.yaml` speelt op de computer vegen af
  met een nep-touchscreen dat alleen begin en eind doorgeeft (zoals een trage
  S3 die een klokscherm tekent) en logt het resultaat; uitleg bovenin het
  bestand.
- Alles wat alleen op een ESP32 werkt (wifi, internettijd, updates, diagnose)
  staat in `onderdelen/esp.yaml`; zo kan de rest ook op de computer draaien.
- Let op in de vierkante indeling: schrijf negatieve maten als
  `'${(-44 * (k | float)) | int}'`. De vorm `'${-(44 * …)}'` wordt in ESPHome
  2026.10 positief.
- Voor elke commit: de test hieronder en `esphome compile` voor alle
  klokbestanden (de 4" eerst).

## Automatische controle

Bij elke push draait GitHub Actions (`.github/workflows/esphome.yml`):

- de test van de rekenlogica in `alarmklok.h` (`tests/test_alarmklok.cpp`:
  wekdagen, volgende wekker, nachtstand, iconen);
- `esphome config` en `esphome compile` voor de 7"-klok, de 4"-klok en de 4B
  met en zonder spraakassistent.

Zelf de test draaien:
`g++ -std=c++17 -Wall -o /tmp/test tests/test_alarmklok.cpp && /tmp/test`.
Een geslaagde controle betekent dat alles compileert, niet dat het op het
scherm goed werkt.

## Bekende aandachtspunten

- Deze configuratie compileert volledig met `esphome compile` (ESPHome 2026.10.0),
  **nog niet op echte hardware getest**. Bij de eerste keer flashen kan er nog
  iets bijgesteld moeten worden.
- **Touch omgekeerd of gespiegeld?** Voeg in `onderdelen/waveshare-p4-7b.yaml`
  onder `touchscreen:` een `transform:` toe (`mirror_x`, `mirror_y`,
  `swap_xy`).
- **Wifi:** loopt via de ESP32-C6 op het bord, met de standaard SDIO-pinnen van
  Espressif voor de ESP32-P4. Komt er geen wifi-verbinding? Controleer dan de
  pinnen onder `esp32_hosted:`, en of de firmware van de C6 actueel is.
- **Flash:** het bord heeft 32 MB, maar de configuratie gebruikt 16 MB, omdat
  OTA met 32 MB in ESPHome nog experimenteel is.

### 4"-klok (Waveshare ESP32-S3-Touch-LCD-4)

- Compileert met ESPHome 2026.10.0, maar is **nog niet op het bord getest**.
  Scherm, touch, hulpchip en klokchip volgen de pinnen en registers die in de
  Bosun-bootmonitor op hetzelfde bord werken.
- **Board V3 (TCA9554):** de backlight kan daar alleen aan of uit. Dimmen en
  de nachtstand-helderheid werken alleen op board V4 (CH32V003).
- **Board V4 (CH32V003), lessen van het eerste echte bord:**
  - de backlight-PWM is omgekeerd (0 = vol aan, 247 = uit); eerder ging het
    scherm bij 100% helderheid juist uit;
  - de hulpchip start precies zoals in Waveshare's eigen voorbeelden; bij koud
    opstarten wordt tot 3 s naar hem gezocht (anders: zoemer aan, zwart scherm);
  - hangt de touchchip nog van een eerdere start (GT911 op 0x14 zonder
    configuratie, geen aanrakingen), dan reset de klok scherm en touch zelf nog
    eens langer (log: `Touchchip ... opnieuw resetten`). Helpt dat niet: haal
    10 s alle stroom van het bord;
  - het scherm krijgt de init-sequentie uit Waveshare's BSP voor dit bord
    (zie het HA-forumtopic "Waveshare ESP32-S3-LCD-Touch-4");
  - Bluetooth (proxy): standaard uit, zie Bluetooth-proxy hierboven.
  - **Klok start na een update niet (`OTA rollback detected`)?** Dan is de
    nieuwe firmware binnen een minuut herstart en draait de vorige weer.
    Meestal is dat te weinig intern geheugen; haal de Bluetooth-proxy weg en
    stuur het log via USB (ESPHome Web → Logs).
  - **Acties naar HA komen niet aan** (`action ... dropped; client has not
    subscribed to actions`)? Zet in HA bij het ESPHome-apparaat (Configureren)
    *Allow the device to perform Home Assistant actions* aan.
- **RTC staat stil** (`RTC halted`, 2000-01-01) na de eerste keer flashen: normaal.
  De klokchip loopt weer zodra de tijd via internet binnen is.
- **Zwart scherm?** Dan heeft de hulpchip scherm of touch niet uit reset
  gehaald. Het log zegt bij het opstarten welke hulpchip gevonden is.
- **Wekgeluid:** de zoemer piept in een ritme per wekgeluid (Klassiek,
  Zacht, Mario). *Wekvolume* heeft geen effect; *langzaam luider* begint met
  lange pauzes tussen de piepjes.
- **Pagina Wekker:** past niet op één scherm. Veeg omhoog voor volume,
  wake-up light, *Test wekker* en *Langzaam luider*.

### 4B (Waveshare ESP32-P4-WIFI6-Touch-LCD-4B)

Er zijn twee versies met dezelfde naam (`alarmklok-4b`). Flash eerst
`alarmklok-4b.yaml`; werken scherm, touch, wifi en geluid, zet dan
`alarmklok-4b-spraak.yaml` er draadloos overheen. Je instellingen blijven staan.
Beide compileren met ESPHome 2026.12.2, maar zijn **niet op het bord getest**.

**Vóór het flashen: chiprevisie.** De ESP32-P4 op dit bord is v1.x of v3.x, en de
firmware daarvan is niet uitwisselbaar. De flasher toont hem bij het verbinden,
bijvoorbeeld `Chip type: ESP32-P4 (revision v3.1)`, of vraag hem op met
`esptool chip-id`. Zet daarna in je klokbestand:

| Revisie | `vroege_chip` |
|---|---|
| v3.x (nieuwe borden) | `"false"` (standaard) |
| v1.x (oudere borden) | `"true"` |

- **Paneeltype:** het bord wordt geleverd met een ST7703- of een JD9365DA-paneel.
  De klok leest bij het opstarten uit welk het is (log: `Detected P4-86 LCD: ...`),
  met de schermdriver uit [EspControl](https://github.com/jtenniswood/espcontrol).
  Geeft die problemen op een ST7703, haal dan de regel `paneel:` weg; de klok
  gebruikt dan de driver van ESPHome zelf.
- **Relais:** zitten alleen op het onderbord van de ESP32-P4-86-Panel-ETH-2RO.
  Heb je die, haal dan in het klokbestand het `#` weg voor `relais:`; ze
  verschijnen als *Relais 1* en *Relais 2* in HA.
- **Touch en backlight:** volgens het schema van Waveshare is de touch-reset
  GPIO23 en ligt de backlight-inschakeling (BL_EN) vast aan 5 V; GPIO33 blijft
  ongebruikt, zoals Waveshare voorschrijft. De touch wordt elke 20 ms uitgelezen,
  omdat de interrupt-lijn niet is aangesloten.
- **Batterijaansluiting:** voedt alleen de interne klok van de ESP32-P4. ESPHome
  gebruikt die niet: na een stroomuitval komt de tijd van internet of HA.
- **Geluid en microfoon** volgen
  [esphome-p4-86-panel-eth-2ro-lvgl](https://github.com/chrisdunnname/esphome-p4-86-panel-eth-2ro-lvgl).
  Het pauzeren van het wekwoord tijdens eigen geluid, het zachter zetten van de
  muziek en de versterker die alleen bij geluid aangaat komen uit
  [nishad2m8/WaveShare-ESP32-P4-Smart-86-Box](https://github.com/nishad2m8/WaveShare-ESP32-P4-Smart-86-Box)
  (uit zijn [video](https://www.youtube.com/watch?v=s3PCJ3zLQ0k)), dat weer
  voortbouwt op [alaltitov/Waveshare-ESP32-P4-86-Panel-ETH-2RO](https://github.com/alaltitov/Waveshare-ESP32-P4-86-Panel-ETH-2RO).
- **Echo-onderdrukking (alleen met spraak, experimenteel):** gebruikt het externe
  component [esphome-audio-stack](https://github.com/n-IA-hane/esphome-audio-stack)
  (MIT, versie 2026.12.1; vraagt ESPHome 2026.12). Speaker en microfoon lopen dan
  tegelijk, en het wekwoord werkt ook tijdens muziek. Problemen met geluid of
  wekwoord? Neem dan in `alarmklok-4b-spraak.yaml` bij `audio_transport` het
  bestand `onderdelen/audio-p4-i2s.yaml`: dan werkt de 4B net als de 7".

### Spraakassistent

- Speaker (48 kHz) en microfoons (16 kHz) delen de klokpinnen van de audiochips.
  ESPHome en de P4-86-configuratie hierboven doen dat ook zo, maar op de 7" is
  het nog niet geprobeerd. Klinkt de speaker vreemd of reageert het wekwoord
  niet, meld het dan: de speaker kan dan ook op 16 kHz.
- Valse meldingen van het wekwoord? Zet *Wekwoord gevoeligheid* op *Laag*.
- De wekwoordmodellen worden bij het compileren rechtstreeks van
  `raw.githubusercontent.com` gehaald.
