#!/usr/bin/env python3
"""Tekent de plaatjes op de tegels van de 4" en de 4B (esphome/afbeeldingen/plaatjes).

Eén stijl: gebroken wit met een zachte schaduw rechts, messing en oker, 100x100.
    python3 tools/plaatjes.py
"""
import pathlib
import re

UIT = pathlib.Path(__file__).resolve().parent.parent / "esphome/afbeeldingen/plaatjes"


def verloop(naam, *stops, op=False):
    richting = 'x1="0" x2="0" y1="0" y2="1"' if op else 'x1="0" x2="1" y1="0" y2="0"'
    s = "".join(f'<stop offset="{o}" stop-color="{k}"/>' for o, k in stops)
    return f'<linearGradient id="{naam}" {richting}>{s}</linearGradient>'


DEFS = {
    "w": verloop("w", (0, "#ffffff"), (0.55, "#e4e0da"), (1, "#a49d94")),
    "m": verloop("m", (0, "#e6c08a"), (1, "#9a713c")),
    "b": verloop("b", (0, "#7fc0ea"), (1, "#2f6fa8"), op=True),
    "n": verloop("n", (0, "#7fb77e"), (1, "#356b45")),
    "d": verloop("d", (0, "#646c7d"), (1, "#343a47")),
    "o": verloop("o", (0, "#ffd879"), (1, "#f08c3a"), op=True),
    "s": verloop("s", (0, "#cdbfa8"), (0.5, "#f6efe2"), (1, "#cdbfa8")),
    "a": '<radialGradient id="a" cx="0.5" cy="0.55" r="0.6"><stop offset="0" stop-color="#ffdf8f"/>'
         '<stop offset="1" stop-color="#c07f2c"/></radialGradient>',
    "p": verloop("p", (0, "#24272e"), (1, "#424956")),
    "l": '<radialGradient id="l"><stop offset="0" stop-color="#fffdf5"/><stop offset="0.55" stop-color="#ffe3a0"/>'
         '<stop offset="1" stop-color="#eeb45a"/></radialGradient>',
    "g": '<radialGradient id="g" cx="0.4" cy="0.35" r="0.7"><stop offset="0" stop-color="#ffffff"/>'
         '<stop offset="0.7" stop-color="#ffeec2"/><stop offset="1" stop-color="#e2c98c"/></radialGradient>',
}

BOL = ('<path d="M50 6C32 6 22 19 22 34c0 16 13 22 15 37h26c2-15 15-21 15-37C78 19 68 6 50 6z" fill="url(#g)"/>'
       '<rect x="38" y="73" width="24" height="6" rx="2" fill="#b9bec5"/>'
       '<rect x="38" y="81" width="24" height="6" rx="2" fill="#9ea4ac"/><path d="M42 89h16l-5 6h-6z" fill="#6f757d"/>')
LAMEL = "".join(f'<rect x="12" y="{y}" width="76" height="8" rx="2" fill="url(#w)"/>' for y in range(18, 84, 11))
PLOOI = "".join(f'<rect x="{x}" y="13" width="9" height="78" fill="url(#s)"/>' for x in (6, 15, 24, 67, 76, 85))
BLAD = '<path d="M50 50C40 34 42 12 56 10c14 0 16 20-6 40z" fill="url(#w)"/>'
WOLK = '<path d="M26 62a18 18 0 0 1 2-36 25 25 0 0 1 47 5 16 16 0 0 1 1 31z" fill="url(#w)"/>'
VLOK = "".join(f'<circle cx="{x}" cy="{y}" r="4" fill="#cfe8f8"/>' for x, y in ((30, 74), (50, 72), (70, 74), (40, 87), (60, 87)))

P = {
    # Slaaptimer (slaap-pagina.yaml) en ochtendscherm (ochtend-pagina.yaml)
    "regen": WOLK + '<path d="M32 72l-5 14M51 72l-5 14M70 72l-5 14" stroke="#6db4e6" stroke-width="5.5" stroke-linecap="round"/>',
    "golven": '<path d="M6 60c12-26 34-34 52-20 9 7 9 18 0 20 10 6 24 4 36-4v30H6z" fill="url(#b)"/>'
              '<path d="M8 58c12-24 32-31 50-18 9 7 9 18 0 20-6-1-9-6-7-11" fill="none" stroke="#ffffff" stroke-width="4.5" stroke-linecap="round"/>'
              '<path d="M12 76c10-6 18-6 28 0s18 6 28 0 16-5 22-2" fill="none" stroke="#cfe8f8" stroke-width="3.5" stroke-linecap="round"/>',
    "bos": '<rect x="29" y="66" width="7" height="22" rx="2" fill="url(#m)"/><rect x="66" y="66" width="7" height="22" rx="2" fill="url(#m)"/>'
           '<path d="M70 26l18 26h-9l13 20H48l13-20h-9z" fill="url(#n)"/><path d="M32 12l22 32H42l16 26H8l15-26H11z" fill="url(#n)"/>',
    "ruis": '<circle cx="50" cy="50" r="40" fill="url(#d)" stroke="#767e90" stroke-width="2"/>'
            '<path d="M24 45v10M33 36v28M42 42v16M51 28v44M60 40v20M69 34v32M78 45v10" stroke="#f1ece4" stroke-width="5" stroke-linecap="round"/>',
    "agenda": '<rect x="12" y="18" width="76" height="70" rx="10" fill="url(#w)"/><path d="M12 38V28a10 10 0 0 1 10-10h56a10 10 0 0 1 10 10v10z" fill="#e8823a"/>'
              '<path d="M32 10v16M68 10v16" stroke="#a49d94" stroke-width="6" stroke-linecap="round"/><path d="M26 50h12v10H26zM44 50h12v10H44zM26 66h12v10H26zM44 66h12v10H44z" fill="#3a404e"/>'
              '<rect x="62" y="50" width="12" height="10" fill="#f0a23a"/>',
    "weer-zon": '<path d="M50 6v10M50 84v10M6 50h10M84 50h10M19 19l7 7M74 74l7 7M81 19l-7 7M26 74l-7 7" stroke="#f5b945" stroke-width="6" stroke-linecap="round"/>'
                '<circle cx="50" cy="50" r="24" fill="url(#o)"/>',
    "weer-zon-wolk": '<path d="M66 4v8M94 32h-8M86 12l-6 6M46 12l6 6" stroke="#f5b945" stroke-width="5" stroke-linecap="round"/>'
                     f'<circle cx="66" cy="34" r="18" fill="url(#o)"/><g transform="translate(-6 24)">{WOLK}</g>',
    "weer-wolk": f'<g transform="translate(0 8)">{WOLK}</g>',
    "weer-sneeuw": WOLK + VLOK,
    "weer-onweer": WOLK + '<path d="M54 56L38 78h12l-5 17 20-25H52z" fill="url(#o)"/>',
    "bureaulamp": '<path d="M38 88L30 52L60 24" fill="none" stroke="#c0935a" stroke-width="5" stroke-linecap="round" stroke-linejoin="round"/>'
                  '<circle cx="30" cy="52" r="5" fill="#d8ad74"/><ellipse cx="38" cy="90" rx="24" ry="5" fill="url(#w)"/>'
                  '<g transform="rotate(35 64 26)"><path d="M46 46C46 26 54 14 66 14s20 12 20 32z" fill="url(#w)"/>'
                  '<ellipse cx="66" cy="46" rx="20" ry="4.5" fill="#fff3cf"/></g>',
    "hanglamp": '<path d="M50 4V34" stroke="#c9b79c" stroke-width="3"/><rect x="44" y="28" width="12" height="12" rx="3" fill="#c89f68"/>'
                '<path d="M8 76C10 52 28 39 50 39s40 13 42 37z" fill="url(#w)"/><ellipse cx="50" cy="76" rx="42" ry="6" fill="#fff3cf"/>',
    "staande-lamp": '<path d="M50 34V90" stroke="#c0935a" stroke-width="4"/><ellipse cx="50" cy="92" rx="20" ry="4.5" fill="#b48a52"/>'
                    '<path d="M35 6h30l12 32H23z" fill="url(#w)"/><ellipse cx="50" cy="38" rx="27" ry="4.5" fill="#fff3cf"/>',
    "tafellamp": '<path d="M46 52h8c0 8 16 12 16 24 0 9-8 14-20 14s-20-5-20-14c0-12 16-16 16-24z" fill="url(#m)"/>'
                 '<path d="M34 10h32l14 38H20z" fill="url(#w)"/><ellipse cx="50" cy="48" rx="30" ry="5" fill="#fff3cf"/>',
    # Zwarte plaat met twee ronde spots in het plafond, schuin van onderaf
    "inbouwspot": '<path d="M61 9L98 34 35 90 2 67z" fill="url(#p)" stroke="#8b93a3" stroke-width="1.6" stroke-linejoin="round"/>'
                  + "".join(f'<g transform="translate({x} {y}) rotate(-8)"><ellipse rx="19" ry="14.5" fill="#1b1e24" stroke="#6a7282" stroke-width="1.2"/>'
                            '<ellipse cy="-1" rx="13.5" ry="10" fill="#c9a25c"/><ellipse cy="-1" rx="11.5" ry="8.3" fill="url(#l)"/>'
                            '<ellipse cy="-1" rx="4.5" ry="3.4" fill="#ffffff"/></g>' for x, y in ((64, 35), (34, 63))),
    # Wandlamp: zwarte plaat, houten arm met omgewikkeld snoer en een druppellamp
    "wandlamp": '<rect x="14" y="4" width="20" height="46" rx="2" fill="url(#d)" stroke="#767e90"/><rect x="28" y="8" width="44" height="16" rx="1.5" fill="url(#m)"/>'
                '<path d="M44 6c-5 5-5 16 0 21M50 6c-5 5-5 16 0 21" stroke="#15171c" stroke-width="3" fill="none"/><path d="M61 24v8" stroke="#767e90" stroke-width="3"/>'
                '<rect x="54" y="30" width="14" height="17" rx="3" fill="#343a47" stroke="#767e90"/>'
                '<path d="M56 47h10c0 12 18 18 18 32 0 11-10 18-23 18s-23-7-23-18c0-14 18-20 18-32z" fill="url(#a)"/>'
                '<path d="M61 50v24c-6 2-5 8 0 8s6-7 0-8" stroke="#fff7dd" stroke-width="2.5" fill="none" stroke-linecap="round"/><path d="M76 70c3 5 3 11-1 15" stroke="#fff3cf" stroke-width="3" fill="none" stroke-linecap="round"/>',
    "lichtbol": BOL,
    "lampen": f'<g transform="translate(-6 24) scale(.62)">{BOL}</g><g transform="translate(44 24) scale(.62)">{BOL}</g>'
              f'<g transform="translate(14 2) scale(.72)">{BOL}</g>',
    "jaloezie": f'<rect x="8" y="8" width="84" height="8" rx="4" fill="#d9d4cb"/>{LAMEL}<path d="M82 16V92" stroke="#c0935a" stroke-width="2.5"/>'
                '<circle cx="82" cy="92" r="4" fill="#c89f68"/>',
    "gordijn": f'{PLOOI}<rect x="3" y="7" width="94" height="7" rx="3.5" fill="#d9d4cb"/>',
    "muziek": '<path d="M38 74V22l42-10v52" fill="none" stroke="url(#w)" stroke-width="7" stroke-linejoin="round"/><path d="M38 34l42-10" stroke="#d9d4cb" stroke-width="9"/>'
              '<ellipse cx="27" cy="76" rx="15" ry="12" fill="url(#o)"/><ellipse cx="69" cy="66" rx="15" ry="12" fill="url(#o)"/>',
    "radio": '<path d="M24 32L74 10" stroke="#a49d94" stroke-width="4" stroke-linecap="round"/><rect x="8" y="30" width="84" height="56" rx="10" fill="url(#m)"/>'
             '<circle cx="34" cy="58" r="18" fill="#343a47"/><circle cx="34" cy="58" r="11" fill="#59606f"/>'
             '<rect x="60" y="42" width="24" height="12" rx="3" fill="#ffeec2"/><circle cx="66" cy="70" r="6" fill="url(#w)"/><circle cx="80" cy="70" r="6" fill="url(#w)"/>',
    "speaker": '<rect x="24" y="8" width="52" height="84" rx="12" fill="url(#d)" stroke="#767e90"/><circle cx="50" cy="60" r="19" fill="url(#w)"/>'
               '<circle cx="50" cy="60" r="9" fill="#3a404e"/><circle cx="50" cy="27" r="8" fill="#f5b945"/>',
    "televisie": '<rect x="6" y="18" width="88" height="56" rx="6" fill="url(#d)" stroke="#767e90" stroke-width="2"/><rect x="11" y="23" width="78" height="46" rx="3" fill="#27408a"/>'
                 '<path d="M11 69V54l18-15 16 15 14-9 30 24z" fill="#f08c3a"/><circle cx="68" cy="37" r="6" fill="#ffd879"/><path d="M34 84h32" stroke="#a49d94" stroke-width="6" stroke-linecap="round"/>',
    "film": '<rect x="10" y="40" width="80" height="48" rx="6" fill="url(#d)" stroke="#767e90"/><g transform="rotate(-10 12 38)">'
            '<rect x="10" y="22" width="80" height="15" rx="3" fill="#f3efe8"/><path d="M20 22h12l-8 15H12zM44 22h12l-8 15H36zM68 22h12l-8 15H60z" fill="#2c313d"/></g>'
            '<path d="M43 53l20 11-20 11z" fill="#f5b945"/>',
    "ventilator": f'{BLAD}<g transform="rotate(120 50 50)">{BLAD}</g><g transform="rotate(240 50 50)">{BLAD}</g><circle cx="50" cy="50" r="8" fill="#c89f68"/>',
    "radiator": "".join(f'<rect x="{x}" y="20" width="12" height="60" rx="6" fill="url(#w)"/>' for x in (12, 28, 44, 60, 76))
                + '<path d="M18 88v-8M82 88v-8" stroke="#a49d94" stroke-width="5" stroke-linecap="round"/><path d="M10 34h80M10 66h80" stroke="#b7ab98" stroke-width="3"/>',
    "thermostaat": '<circle cx="50" cy="50" r="42" fill="url(#w)"/><circle cx="50" cy="50" r="32" fill="#262b36"/>'
                   '<path d="M30 66a26 26 0 1 1 40 0" fill="none" stroke="#f5b945" stroke-width="5" stroke-linecap="round"/><circle cx="50" cy="52" r="9" fill="#f08c3a"/>',
    "maan": '<path d="M62 10A41 41 0 1 0 90 66 36 36 0 0 1 62 10z" fill="url(#g)"/><circle cx="80" cy="24" r="3.5" fill="#ffeec2"/><circle cx="92" cy="42" r="2.5" fill="#ffeec2"/>',
    "zon": '<path d="M50 12v10M20 26l7 7M80 26l-7 7M6 58h9M94 58h-9" stroke="#f5b945" stroke-width="5" stroke-linecap="round"/>'
           '<path d="M22 70a28 28 0 0 1 56 0z" fill="url(#o)"/><rect x="6" y="74" width="88" height="6" rx="3" fill="url(#w)"/><rect x="22" y="85" width="56" height="5" rx="2.5" fill="#a49d94"/>',
    "huis": '<path d="M18 46v42h64V46L50 18z" fill="url(#w)"/><path d="M8 50L50 13l42 37" fill="none" stroke="#c0935a" stroke-width="8" stroke-linecap="round" stroke-linejoin="round"/>'
            '<rect x="43" y="60" width="18" height="28" rx="2" fill="#9a713c"/><rect x="26" y="54" width="12" height="12" rx="2" fill="#ffd879"/>',
    "bank": '<rect x="16" y="26" width="68" height="36" rx="12" fill="url(#w)"/><rect x="4" y="44" width="20" height="36" rx="10" fill="#d3ccc1"/>'
            '<rect x="76" y="44" width="20" height="36" rx="10" fill="#b3aca2"/><rect x="20" y="56" width="60" height="22" rx="6" fill="#f3efe8"/><path d="M50 57v20" stroke="#c9c2b7" stroke-width="2"/>'
            '<path d="M18 82v8M82 82v8" stroke="#9a713c" stroke-width="5" stroke-linecap="round"/>',
    "bed": '<rect x="6" y="20" width="10" height="66" rx="4" fill="url(#m)"/><rect x="86" y="46" width="8" height="40" rx="4" fill="#9a713c"/>'
           '<rect x="14" y="56" width="74" height="20" rx="5" fill="url(#w)"/><rect x="18" y="40" width="26" height="16" rx="7" fill="#ffffff"/><path d="M46 56c0-10 6-14 14-14h26v16H46z" fill="url(#o)"/>',
    "eten": '<circle cx="50" cy="52" r="30" fill="url(#w)"/><circle cx="50" cy="52" r="19" fill="#f7f4ee" stroke="#d3ccc1"/>'
            '<path d="M7 20v18c0 5 9 5 9 0V20M11.5 20v66" stroke="#c4c8d0" stroke-width="3.5" fill="none" stroke-linecap="round"/><path d="M91 86V18c-7 5-8 22-7 34h7" fill="#c4c8d0" stroke="#c4c8d0" stroke-width="3" stroke-linejoin="round"/>',
    "bliksem": '<path d="M58 6L20 56h24l-8 38 44-54H54z" fill="url(#o)"/>',
    "boek": '<path d="M50 26C38 16 22 16 8 20v58c14-4 30-4 42 6 12-10 28-10 42-6V20c-14-4-30-4-42 6z" fill="url(#w)"/><path d="M50 26v58" stroke="#a49d94" stroke-width="2"/>'
            '<path d="M18 34c8-1 16 0 23 4M18 46c8-1 16 0 23 4M18 58c8-1 16 0 23 4M82 46c-8-1-16 0-23 4M82 58c-8-1-16 0-23 4" stroke="#b7ab98" stroke-width="3" stroke-linecap="round" fill="none"/>'
            '<path d="M68 17v24l6-5 6 5V17z" fill="#e8823a"/>',
    "uit": '<circle cx="50" cy="50" r="42" fill="url(#d)" stroke="#767e90" stroke-width="2"/><path d="M36 36a21 21 0 1 0 28 0" fill="none" stroke="#f5b945" stroke-width="6" stroke-linecap="round"/>'
           '<path d="M50 24v24" stroke="#f5b945" stroke-width="6" stroke-linecap="round"/>',
    "wekker": '<path d="M26 80l-8 12M74 80l8 12" stroke="#a49d94" stroke-width="6" stroke-linecap="round"/><path d="M10 34a17 17 0 0 1 24-20zM90 34a17 17 0 0 0-24-20z" fill="url(#m)"/>'
              '<circle cx="50" cy="54" r="36" fill="url(#w)"/><circle cx="50" cy="54" r="28" fill="#262b36"/><path d="M50 36v18l13 8" stroke="#ffffff" stroke-width="4.5" fill="none" stroke-linecap="round" stroke-linejoin="round"/>'
              '<circle cx="50" cy="54" r="3.5" fill="#f5b945"/>',
    "overslaan": '<rect x="12" y="18" width="76" height="70" rx="10" fill="url(#w)"/><path d="M12 38V28a10 10 0 0 1 10-10h56a10 10 0 0 1 10 10v10z" fill="#e8823a"/>'
                 '<path d="M32 10v16M68 10v16" stroke="#a49d94" stroke-width="6" stroke-linecap="round"/><path d="M34 50l14 11-14 11zM52 50l14 11-14 11z" fill="#3a404e"/>',
}

if __name__ == "__main__":
    UIT.mkdir(parents=True, exist_ok=True)
    for naam, tekening in P.items():
        defs = "".join(DEFS[d] for d in sorted(set(re.findall(r"url\(#(\w)\)", tekening))))
        (UIT / f"{naam}.svg").write_text(
            f'<svg xmlns="http://www.w3.org/2000/svg" viewBox="0 0 100 100" width="100" height="100"><defs>{defs}</defs>{tekening}</svg>\n')
    print(len(P), "plaatjes in", UIT)
