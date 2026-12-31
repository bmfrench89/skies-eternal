/*
 * The battle bar's themes (battle_bar_theme.h). The pieces are PNGs under assets/battle-bar, compiled
 * in (cmake/SkiesLink.cmake) and cut by tools/art/battle_bar_pieces.py.
 */

#include "battle_bar_theme.h"

#include <cstring>

extern "C" {
#include "platform.h"

#define PIECE_BYTES(name) extern const unsigned char name[]; extern const unsigned long name##_size
#define THEME_BYTES(theme)                                                                                                   \
  PIECE_BYTES(skies_bar_##theme##_bar);                                                                                      \
  PIECE_BYTES(skies_bar_##theme##_panel);                                                                                    \
  PIECE_BYTES(skies_bar_##theme##_tile);                                                                                     \
  PIECE_BYTES(skies_bar_##theme##_tile_on);                                                                                  \
  PIECE_BYTES(skies_bar_##theme##_card);                                                                                     \
  PIECE_BYTES(skies_bar_##theme##_card_on);                                                                                  \
  PIECE_BYTES(skies_bar_##theme##_corner);                                                                                   \
  PIECE_BYTES(skies_bar_##theme##_frame);                                                                                    \
  PIECE_BYTES(skies_bar_##theme##_key);                                                                                      \
  PIECE_BYTES(skies_bar_##theme##_thumb)
THEME_BYTES(brass);
THEME_BYTES(chart);
THEME_BYTES(moonlit);
PIECE_BYTES(skies_bar_icons_attack);
PIECE_BYTES(skies_bar_icons_magic);
PIECE_BYTES(skies_bar_icons_smove);
PIECE_BYTES(skies_bar_icons_item);
PIECE_BYTES(skies_bar_icons_guard);
PIECE_BYTES(skies_bar_icons_focus);
PIECE_BYTES(skies_bar_icons_run);
PIECE_BYTES(skies_bar_icons_special);
PIECE_BYTES(skies_bar_icons_wheel);
PIECE_BYTES(skies_bar_icons_crew);
PIECE_BYTES(skies_bar_icons_scannon);
PIECE_BYTES(skies_bar_icons_gun_main);
PIECE_BYTES(skies_bar_icons_gun_secondary);
PIECE_BYTES(skies_bar_icons_gun_torpedo);

extern int skies_bar_own_icons; /* battle_bar.c */
}

namespace bar {

namespace {

#define ART(name, cut, corner) {name, &name##_size, cut, corner}

const Theme themes[] = {
    {"brass",
     {0xFFEEE8D8, 0xFFB2B4B4, 0xFF808282, 0xFFFFD070, 0xFFFF7060, 0xFF96E296, 0xFF8A7448, true},
     {0xFFEEE8D8, 0xFFB2B4B4, 0xFF808282, 0xFFFFD070, 0xFFFF7060, 0xFF96E296, 0xFF8A7448, true},
     0xFFECE2C8, 0xFF241C10, 0xFF6A5024, true, 3.0f,
     {ART(skies_bar_brass_bar, 0, 0), ART(skies_bar_brass_card, 50, 7.3f), ART(skies_bar_brass_card_on, 50, 7.3f),
      ART(skies_bar_brass_panel, 87, 14), ART(skies_bar_brass_panel, 87, 9.5f), ART(skies_bar_brass_tile, 0, 0),
      ART(skies_bar_brass_tile_on, 0, 0), ART(skies_bar_brass_corner, 0, 0), ART(skies_bar_brass_frame, 16, 2),
      ART(skies_bar_brass_key, 0, 0), ART(skies_bar_brass_thumb, 31, 2.4f)}},
    {"chart",
     {0xFFF6E6C4, 0xFFCEB892, 0xFF948469, 0xFFFFD678, 0xFFFF7060, 0xFFC4E28C, 0xFF8A6A3C, true},
     {0xFF3A2212, 0xFF704E2E, 0xFF7A5C3E, 0xFF962C14, 0xFFB02818, 0xFF34601E, 0xFF704E2E, false},
     0xFFF4E6C0, 0xFF3A2212, 0xFF704E2E, false, 3.0f,
     {ART(skies_bar_chart_bar, 0, 0), ART(skies_bar_chart_card, 50, 7.3f), ART(skies_bar_chart_card_on, 50, 7.3f),
      ART(skies_bar_chart_panel, 87, 14), ART(skies_bar_chart_panel, 87, 9.5f), ART(skies_bar_chart_tile, 72, 7.5f),
      ART(skies_bar_chart_tile_on, 72, 7.5f), ART(skies_bar_chart_corner, 0, 0), ART(skies_bar_chart_frame, 16, 2),
      ART(skies_bar_chart_key, 0, 0), ART(skies_bar_chart_thumb, 31, 2.4f)}},
    {"moonlit",
     {0xFFE8EEF8, 0xFF96ACC8, 0xFF6C7C90, 0xFFF4DEA0, 0xFFFF7A78, 0xFF96E6D2, 0xFF7488A4, true},
     {0xFFE8EEF8, 0xFF96ACC8, 0xFF6C7C90, 0xFFF4DEA0, 0xFFFF7A78, 0xFF96E6D2, 0xFF7488A4, true},
     0xFFE2E8F2, 0xFF14203A, 0xFF7488A4, true, 3.0f,
     {ART(skies_bar_moonlit_bar, 0, 0), ART(skies_bar_moonlit_card, 50, 7.3f), ART(skies_bar_moonlit_card_on, 50, 7.3f),
      ART(skies_bar_moonlit_panel, 87, 18), ART(skies_bar_moonlit_panel, 87, 9.5f), ART(skies_bar_moonlit_tile, 0, 0),
      ART(skies_bar_moonlit_tile_on, 0, 0), ART(skies_bar_moonlit_corner, 0, 0), ART(skies_bar_moonlit_frame, 16, 2),
      ART(skies_bar_moonlit_key, 0, 0), ART(skies_bar_moonlit_thumb, 31, 2.4f)}},
    {"plain",
     {0xFFF0F3F8, 0xFFB0BED4, 0xFF828C9E, 0xFFFFD446, 0xFFFF7060, 0xFF88E28C, 0xFF546C94, true},
     {0xFFF0F3F8, 0xFFB0BED4, 0xFF828C9E, 0xFFFFD446, 0xFFFF7060, 0xFF88E28C, 0xFF546C94, true},
     0xFFECE2C8, 0xFF181C28, 0xFF546C94, false, 0.0f, {}},
};
constexpr int kThemes = (int)(sizeof(themes) / sizeof(themes[0]));

const PieceArt icons[ICONS] = {
    ART(skies_bar_icons_attack, 0, 0),
    ART(skies_bar_icons_magic, 0, 0),
    ART(skies_bar_icons_smove, 0, 0),
    ART(skies_bar_icons_item, 0, 0),
    ART(skies_bar_icons_guard, 0, 0),
    ART(skies_bar_icons_focus, 0, 0),
    ART(skies_bar_icons_run, 0, 0),
    ART(skies_bar_icons_special, 0, 0),
    ART(skies_bar_icons_wheel, 0, 0),
    ART(skies_bar_icons_crew, 0, 0),
    ART(skies_bar_icons_scannon, 0, 0),
    ART(skies_bar_icons_gun_main, 0, 0),
    ART(skies_bar_icons_gun_secondary, 0, 0),
    ART(skies_bar_icons_gun_torpedo, 0, 0),
};

int current;
const Picture *pictures[kThemes][PIECES];
bool asked[kThemes][PIECES];

} // namespace

const Theme &theme() { return themes[current]; }

const Picture *piece(Piece which) {
  const PieceArt &art = themes[current].art[which];
  if (!asked[current][which]) {
    asked[current][which] = true;
    for (int i = 0; i < which; ++i) { /* one picture can be several pieces */
      if (art.png != nullptr && themes[current].art[i].png == art.png) {
        return pictures[current][which] = pictures[current][i] != nullptr ? pictures[current][i] : piece((Piece)i);
      }
    }
    pictures[current][which] = art.png != nullptr ? picture_png(art.png, (unsigned)*art.size) : nullptr;
  }
  return pictures[current][which];
}

const Picture *icon(Icon which) {
  static const Picture *read[ICONS];
  static bool tried[ICONS];
  if (!skies_bar_own_icons) {
    return nullptr;
  }
  if (!tried[which]) {
    tried[which] = true;
    read[which] = picture_png(icons[which].png, (unsigned)*icons[which].size);
  }
  return read[which];
}

} // namespace bar

/*
 * skies_battle_bar_theme_set (port; --battle-bar-theme).
 * Game: none.
 * In: brass, chart, moonlit or plain.
 * Out: 0, with nothing changed, for any other name.
 * Side effects: the battle bar's next picture has that look.
 */
extern "C" int skies_battle_bar_theme_set(const char *name) {
  for (int i = 0; i < bar::kThemes; ++i) {
    if (std::strcmp(name, bar::themes[i].name) == 0) {
      bar::current = i;
      skies_bar_own_icons = bar::themes[i].art[bar::TILE].png != nullptr;
      return 1;
    }
  }
  return 0;
}
