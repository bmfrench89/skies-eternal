/*
 * How the battle bar is drawn (docs/controls.md, "The battle bar"), by the battle's wheel task in the
 * wheel's place (battle_bar_draw, party_hud.c; ship_bar_draw, command_wheel.c): first the theme's
 * pieces (battle_bar_theme.cpp), then the game's own portraits and gears, which the task draws itself,
 * then the words, the keys and the marks on the fighters a click would pick. battle_bar.c works out
 * where everything is.
 */

#include "battle_bar.h"
#include "battle_bar_theme.h"
#include "battle_buttons.h"

#include <algorithm>
#include <cmath>
#include <cstdio>
#include <cstring>
#include <string>
#include <vector>

extern "C" {
#include "../../game/include/battle_access.h"
#include "../../game/include/battle_bar_art.h"
#include "../../game/include/ship_access.h"
#include "platform.h"
}

namespace {

using bar::Inks;

constexpr uint32_t kWhite = 0xFFFFFFFF, kDim = 0xFF8C8C8C, kUnready = 0xFFA8A098, kUnreadyCard = 0xFFE0DCD4;

/* The Moon Stones' colours, in the game's order. */
constexpr uint32_t kColours[6] = {0xFF40DC40, 0xFFFF5438, 0xFFC848FF, 0xFF40A0FF, 0xFFFFCE28, 0xFFE2E6EC};

uint32_t faded(uint32_t colour, float part) {
  return (colour & 0xFFFFFF) | (uint32_t)((float)(colour >> 24) * part + 0.5f) << 24;
}

/* --- what every part is made with ------------------------------------------------------------------- */

/* A white shape on nothing: a disc, or a square with round corners. */
bar::Picture *shape(float round) {
  constexpr int size = 64;
  std::vector<unsigned char> pixels(size * size * 4, 255);
  for (int y = 0; y < size; ++y) {
    for (int x = 0; x < size; ++x) {
      const float half = size * 0.5f - 1.0f, in = half - round;
      const float dx = std::max(std::fabs((float)x + 0.5f - size * 0.5f) - in, 0.0f);
      const float dy = std::max(std::fabs((float)y + 0.5f - size * 0.5f) - in, 0.0f);
      const float cover = std::clamp(round - std::sqrt(dx * dx + dy * dy) + 0.5f, 0.0f, 1.0f);
      pixels[(size_t)(y * size + x) * 4 + 3] = (unsigned char)(cover * 255.0f + 0.5f);
    }
  }
  return bar::picture(pixels.data(), size, size);
}

void disc(float x, float y, float r, uint32_t colour) {
  static const bar::Picture *picture = shape(31.0f);
  bar::image(picture, x - r, y - r, r * 2.0f, r * 2.0f, 0.0f, 0.0f, 64.0f, 64.0f, colour);
}

void outline(const BarRect &r, uint32_t colour, float line) {
  bar::box(r.x, r.y, r.w, line, colour);
  bar::box(r.x, r.y + r.h - line, r.w, line, colour);
  bar::box(r.x, r.y + line, line, r.h - line * 2.0f, colour);
  bar::box(r.x + r.w - line, r.y + line, line, r.h - line * 2.0f, colour);
}

/* A square picture, all of it. */
void whole(const bar::Picture *picture, float x, float y, float size, uint32_t colour) {
  bar::image(picture, x, y, size, size, 0.0f, 0.0f, (float)bar::picture_width(picture), (float)bar::picture_height(picture),
             colour);
}

/* A line round a box: the theme's frame, `strong` of it, or one of the colour. */
void ring(const BarRect &box, uint32_t colour, float line, float strong) {
  if (const bar::Picture *picture = bar::piece(bar::FRAME)) {
    const bar::PieceArt &art = bar::theme().art[bar::FRAME];
    bar::nine(picture, box.x, box.y, box.w, box.h, art.cut, art.corner, faded(kWhite, strong));
  } else {
    outline(box, colour, line);
  }
}

/* Words whose capitals are centred on the height y, narrowed to fit `room`. `at` is what x is of them:
 * 0 their left, 0.5 their middle, 1 their right. */
void write(const Inks &inks, uint32_t colour, float x, float y, float size, const char *words, float room = 1000.0f,
           float at = 0.0f, const char *end = nullptr) {
  const float wide = bar::width(words, end != nullptr ? end : words + std::strlen(words), size);
  const float squeeze = wide > room && wide > 0.0f ? room / wide : 1.0f;
  x -= wide * squeeze * at;
  y -= size * 0.53f;
  if (inks.shadow) {
    bar::words(x + 0.35f, y + 0.35f, size, faded(0xB3000000, (float)(colour >> 24) / 255.0f), words, end, squeeze);
  }
  bar::words(x, y, size, colour, words, end, squeeze);
}

/* A key's cap over a box's corner. */
void key(float x, float y, int number) {
  static const bar::Picture *picture = shape(18.0f);
  const bar::Theme &theme = bar::theme();
  char word[4];
  std::snprintf(word, sizeof(word), "%d", number % 10);
  if (const bar::Picture *cap = bar::piece(bar::KEY)) {
    whole(cap, x - 5.7f, y - 5.7f, 11.4f, kWhite);
  } else {
    bar::image(picture, x - 6.2f, y - 6.2f, 12.4f, 12.4f, 0.0f, 0.0f, 64.0f, 64.0f, theme.key_edge);
    bar::image(picture, x - 5.5f, y - 5.5f, 11.0f, 11.0f, 0.0f, 0.0f, 64.0f, 64.0f, theme.key);
  }
  write(Inks{}, theme.key_ink, x, y, 11.5f, word, 100.0f, 0.5f);
}

/* A framed piece over the box, or without one flat colour with a line round it. */
void framed(bar::Piece which, const BarRect &box, uint32_t tint, uint32_t flat) {
  const bar::Theme &theme = bar::theme();
  const bar::Picture *picture = bar::piece(which);
  if (picture == nullptr) {
    bar::box(box.x, box.y, box.w, box.h, flat);
    outline(box, theme.card.line, 1.0f);
    return;
  }
  bar::nine(picture, box.x, box.y, box.w, box.h, theme.art[which].cut, theme.art[which].corner, tint);
}

/* Light over a box, from the left, and a line round it. */
void lit(const BarRect &box, uint32_t colour, float strong) {
  const uint32_t from = faded(colour, 0.24f * strong), to = faded(colour, 0.06f * strong);
  const uint32_t colours[4] = {from, from, to, to};
  bar::fade(box.x, box.y, box.w, box.h, colours);
}

/* --- the pieces, under the game's pictures ------------------------------------------------------------ */

/* Behind a column at the picture's side: the scene darkened toward the edge, to read the words on. */
void lay_side(float edge, float in) {
  const uint32_t none = 0, dark = 0xA0000000;
  const float x = std::min(edge, in), w = std::fabs(in - edge), y0 = 100.0f, y1 = 160.0f;
  const uint32_t foot[4] = {edge < in ? dark : none, edge < in ? dark : none, edge < in ? none : dark, edge < in ? none : dark};
  const uint32_t head[4] = {none, foot[1], none, foot[3]};
  bar::shade(x, y0, w, y1 - y0, head);
  bar::shade(x, y1, w, 482.0f - y1, foot);
}

/* Whether the commands are drawn: at the sides an open list has their place. */
bool tiles_shown(const BattleBar &bar) { return !bar.sides || bar.stage != BAR_LISTED; }

void lay_ground(const BattleBar &bar) {
  if (bar.sides) {
    lay_side(bar.left - 2.0f, bar.field_left + 30.0f);
    lay_side(bar.right + 2.0f, bar.field_right - 30.0f);
    return;
  }
  const bar::Theme &theme = bar::theme();
  const bar::Picture *picture = bar::piece(bar::BAR);
  const float left = bar.left - 2.0f, right = bar.right + 2.0f, top = bar.top - theme.bar_over, high = 482.0f - top;
  const uint32_t none = 0, dark = 0x78000000;
  const uint32_t shadow[4] = {none, dark, none, dark};
  bar::shade(left, top - 7.0f, right - left, 7.0f, shadow);
  if (picture == nullptr) {
    bar::box(left, top, right - left, high, 0xE6101828);
    bar::box(left, top, right - left, 1.4f, theme.tile.line);
    return;
  }
  const float w = (float)bar::picture_width(picture), h = (float)bar::picture_height(picture);
  /* as high as the bar on foot, whose foot a ship's higher one goes on from: the edge keeps its size */
  const float unit = (482.0f - 391.0f) / h, wide = w * unit;
  for (float x = left; x < right; x += wide) {
    const float part = std::min(wide, right - x);
    if (high <= h * unit + 0.5f) {
      bar::image(picture, x, top, part, high, 0.0f, 0.0f, part / unit, high / unit, kWhite);
    } else { /* the edge as it is, the rest drawn out */
      const float edge = 14.0f;
      bar::image(picture, x, top, part, edge, 0.0f, 0.0f, part / unit, edge / unit, kWhite);
      bar::image(picture, x, top + edge, part, high - edge, 0.0f, edge / unit, part / unit, h, kWhite);
    }
  }
}

void lay_card(const BarRect &box, bool chosen, bool hot, bool ready) {
  const bar::Theme &theme = bar::theme();
  const bar::Picture *on = bar::piece(bar::CARD_ON);
  framed(chosen && on != nullptr ? bar::CARD_ON : bar::CARD, box,
         ready ? kWhite : kUnreadyCard, 0xFF22344E);
  if (on != nullptr) {
    if (hot && !chosen) {
      framed(bar::CARD_ON, box, faded(kWhite, 0.5f), 0);
    }
  } else if (chosen || hot) {
    lit(box, theme.tile.lit, chosen ? 1.0f : 0.6f);
  }
}

void lay_tile(const BarRect &box, bool on, bool hot, bool ready) {
  const bar::Theme &theme = bar::theme();
  const bar::Picture *plain = bar::piece(bar::TILE), *chosen = bar::piece(bar::TILE_ON);
  const uint32_t tint = ready || on ? kWhite : kUnready;
  if (plain == nullptr || chosen == nullptr) {
    framed(bar::TILE, box, tint, on ? 0xFF5A5426 : hot ? 0xFF35507A : 0xFF22344E);
    return;
  }
  for (int i = 0; i < 2; ++i) { /* under the pointer: half chosen */
    const bar::Picture *picture = i == 0 ? plain : chosen;
    const uint32_t colour = i == 0 ? tint : on ? kWhite : 0x90FFFFFF;
    if (i == 0 ? on : !on && !hot) {
      continue;
    }
    if (theme.round) {
      const float r = 22.8f, x = box.x + box.w * 0.5f - r, y = box.y + 24.0f - r;
      bar::image(picture, x, y, r * 2.0f, r * 2.0f, 0.0f, 0.0f, (float)bar::picture_width(picture),
                 (float)bar::picture_height(picture), colour);
    } else {
      bar::nine(picture, box.x, box.y, box.w, box.h, theme.art[bar::TILE].cut, theme.art[bar::TILE].corner, colour);
    }
  }
}

void lay_icon(bar::Icon which, float x, float y, float size, uint32_t tint) {
  if (const bar::Picture *picture = bar::icon(which)) {
    whole(picture, x - size * 0.5f, y - size * 0.5f, size, tint);
  }
}

/* A tile's picture, by its place on the wheel on foot and between ships. */
constexpr bar::Icon kFoot[] = {bar::FOCUS, bar::MAGIC, bar::SMOVE, bar::ATTACK, bar::GUARD, bar::ITEM, bar::RUN};
constexpr bar::Icon kShip[] = {bar::RUN,   bar::ITEM,  bar::WHEEL,   bar::GUN_MAIN,
                               bar::MAGIC, bar::FOCUS, bar::SCANNON, bar::CREW};

bar::Icon gun_icon(const BattleBar &bar, int gun) {
  const int kind = bar.gun_kind[gun];
  return kind == SHIP_CANNON_SECONDARY ? bar::GUN_SECONDARY : kind == SHIP_CANNON_TORPEDO ? bar::GUN_TORPEDO : bar::GUN_MAIN;
}

bar::Icon tile_icon(const BattleBar &bar, int tile) {
  if (bar.ship) {
    return kShip[skies_ship_bar_tile_command[tile]];
  }
  const int command = skies_bar_tile_command[tile];
  return command == BATTLE_COMMAND_RUN && bar.special ? bar::SPECIAL : kFoot[command];
}

/* The command being dragged, see-through; `plain` has the game's own picture there (ship_bar.c). */
void lay_held(const BattleBar &bar) {
  if (bar.held.w > 0.0f && (bar.gun_on >= 0 || bar.tile_on >= 0)) {
    lay_icon(bar.ship && bar.gun_on >= 0 ? gun_icon(bar, bar.gun_on) : tile_icon(bar, bar.tile_on), bar.held.x + bar.held.w * 0.5f,
             bar.held.y + bar.held.h * 0.5f, bar.held.w, faded(kWhite, 0.8f));
  }
}

void lay_button(const BarRect &box, bool hot) {
  framed(bar::BUTTON, box, kWhite, hot ? 0xFF35507A : 0xE6101828);
  if (hot) {
    lit(box, bar::theme().tile.lit, 0.8f);
  }
}

/* What an order for a ship's round is, under the grid. */
BarRect order_box(const BattleBar &bar) { return BarRect{250.0f, 216.0f, 236.0f, bar.help[0] != '\0' ? 64.0f : 26.0f}; }

/* The row under the pointer, or without one there the row picked before going back. */
bool row_lit(const BattleBar &bar, int row) { return row == (bar.row_hot >= 0 ? bar.row_hot : bar.row_on); }

void lay_pieces(const BattleBar &bar) {
  lay_ground(bar);
  for (int i = 0; bar.ship && i < BAR_GUNS; ++i) {
    if (bar.gun_there[i]) {
      const bool on = i == bar.gun_on, ready = bar.gun_ready[i] != 0 || on;
      lay_card(bar.gun[i], on, ready && i == bar.gun_hot, ready);
      lay_icon(gun_icon(bar, i), bar.gun[i].x + 22.0f, bar.gun[i].y + bar.gun[i].h * 0.5f, 32.0f, ready ? kWhite : kDim);
    }
  }
  for (int i = 0; !bar.ship && i < BAR_PARTY; ++i) {
    if (bar.party_there[i]) {
      lay_card(bar.party[i], i == bar.member, i == bar.target_hot, true);
    }
  }
  for (int i = 0; i < BAR_TILES && tiles_shown(bar); ++i) {
    if (bar.tile_there[i]) {
      lay_tile(bar.tile[i], i == bar.tile_on, i == bar.tile_hot && bar.tile_ready[i], bar.tile_ready[i] != 0);
      lay_icon(tile_icon(bar, i), bar.tile[i].x + bar.tile[i].w * 0.5f, bar.tile[i].y + 24.0f, 35.0f, bar.tile_ready[i] != 0 ? kWhite : kDim);
    }
  }
  if (bar.back) {
    lay_button(bar.back_box, bar.back_hot != 0);
  }
  if (bar.weapon) {
    lay_button(bar.weapon_box, bar.weapon_hot != 0);
  }
  if (bar.ship && bar.order[0] != '\0') {
    framed(bar::PANEL, order_box(bar), kWhite, 0xE60E1422);
  }
  if (bar.list.w > 0.0f) {
    skies_frame_rate_still(1);
    framed(bar::PANEL, bar.list, kWhite, 0xF2101828);
    for (int i = 0; i < bar.shown && bar.first + i < bar.rows; ++i) {
      const int row = bar.first + i;
      if (row_lit(bar, row)) {
        lit(bar.row[i], bar::theme().tile.lit, row == bar.row_on ? 1.3f : 0.9f);
      }
    }
    skies_frame_rate_still(0);
  }
}

/* --- the words, over them ------------------------------------------------------------------------------ */

void write_party(const BattleBar &bar) {
  const Inks &inks = bar::theme().card;
  for (int i = 0; i < BAR_PARTY; ++i) {
    if (!bar.party_there[i]) {
      continue;
    }
    const BarRect &box = bar.party[i];
    const bool pick = bar.target[i] != 0, hot = bar.target_hot == i;
    int most = 0;
    const int hp = battle_slot_hp(i, &most);
    const float part = std::clamp(most > 0 ? (float)hp / (float)most : 0.0f, 0.0f, 1.0f);
    const uint32_t health = part > 0.5f ? 0xFF5CCD58 : part > 0.25f ? 0xFFECB43C : 0xFFE8503C;
    const float left = box.x + 7.0f, right = box.x + box.w - 7.0f;
    char words[32];

    outline(BarRect{box.x + 3.4f, box.y + 3.4f, 22.2f, 22.2f}, i == bar.member ? inks.lit : inks.line, 0.8f);
    if (const int colour = battle_weapon_colour(i); colour >= 0 && colour < 6) { /* on the portrait's corner */
      disc(box.x + 22.8f, box.y + 23.6f, 4.6f, 0xFF100E0E);
      disc(box.x + 22.8f, box.y + 23.6f, 3.8f, kColours[colour]);
    }
    write(inks, hp <= 0 ? inks.faint : i == bar.member || hot ? inks.lit : inks.ink, box.x + 29.0f, box.y + 11.0f, 14.0f,
          battle_slot_name(i), box.w - 35.0f);
    if (battle_slot_ailments(i) == 0) {
      std::snprintf(words, sizeof(words), "Lv %d", battle_slot_level(i));
      write(inks, inks.soft, box.x + 29.0f, box.y + 22.0f, 10.5f, words, box.w - 35.0f);
    }
    std::snprintf(words, sizeof(words), "%d/%d", hp, most);
    write(inks, inks.soft, left, box.y + 34.5f, 10.5f, "HP");
    write(inks, hp > 0 ? inks.ink : inks.red, right, box.y + 34.5f, 12.0f, words, box.w - 30.0f, 1.0f);
    bar::box(left - 0.6f, box.y + 41.4f, right - left + 1.2f, 4.2f, 0xFF100E0E);
    bar::box(left, box.y + 42.0f, (right - left) * part, 3.0f, health);
    std::snprintf(words, sizeof(words), "%d/%d", battle_slot_mp(i), battle_slot_mp_max(i));
    write(inks, inks.soft, left, box.y + 52.5f, 10.5f, "MP");
    write(inks, inks.ink, right, box.y + 52.5f, 12.0f, words, box.w - 30.0f, 1.0f);
    if (hot || (pick && bar.stage == BAR_AIMING)) {
      ring(box, hot ? inks.lit : inks.ink, 1.6f, hot ? 1.0f : 0.6f);
    }
  }
}

void write_tiles(const BattleBar &bar) {
  const Inks &inks = bar::theme().tile, &card = bar::theme().card;
  const float foot = bar::theme().round || bar::piece(bar::TILE) == nullptr ? 8.5f : 12.0f; /* clear of a frame */
  for (int i = 0; i < BAR_TILES && tiles_shown(bar); ++i) {
    if (!bar.tile_there[i]) {
      continue;
    }
    const BarRect &box = bar.tile[i];
    const bool ready = bar.tile_ready[i] != 0, chosen = ready && (i == bar.tile_on || i == bar.tile_hot);
    const int command = (bar.ship ? skies_ship_bar_tile_command : skies_bar_tile_command)[i];
    const int number = bar.ship ? BAR_GUNS + i + 1 : i + 1;
    write(inks, !ready ? inks.faint : chosen ? inks.lit : inks.ink, box.x + box.w * 0.5f, box.y + box.h - foot, 13.0f,
          bar.ship ? skies_ship_word(command)
                   : skies_battle_word(command == BATTLE_COMMAND_RUN && bar.special ? SKIES_WORD_SPECIAL : command),
          box.w - 4.0f, 0.5f);
    if (!bar.touch && bar.stage == BAR_TOP && ready && number <= 10) {
      key(bar::theme().round ? box.x + box.w * 0.5f - 18.0f : box.x + 5.0f, box.y + 6.0f, number);
    }
  }
  if (bar.back) {
    const BarRect &box = bar.back_box;
    const float x = box.x + 14.0f, y = box.y + box.h * 0.5f;
    const uint32_t ink = bar.back_hot ? card.lit : card.ink;
    const float arrow[3][2] = {{x - 5.0f, y}, {x + 2.5f, y + 5.5f}, {x + 2.5f, y - 5.5f}};
    bar::corners(arrow, 3, ink);
    write(card, ink, x + 8.0f, y, 15.0f, skies_battle_word(SKIES_WORD_BACK), box.w - 29.0f);
  }
  if (bar.weapon) {
    const BarRect &box = bar.weapon_box;
    const float y = box.y + box.h * 0.5f;
    disc(box.x + 17.0f, y, 7.5f, card.ink);
    disc(box.x + 17.0f, y, 6.5f, kColours[std::clamp(bar.colour, 0, 5)]);
    write(card, bar.weapon_hot ? card.lit : card.ink, box.x + 29.0f, y, 15.0f, skies_battle_word(SKIES_WORD_WEAPON),
          box.w - 36.0f);
  }
}

/* What a thing does, in three lines at most, the first about the height y. The game broke its lines for a wider box: when
 * one of them has no room here, the words run on past its breaks, or a line of one word is left and the end may not fit. */
void write_help(const char *help, float x, float y, float room) {
  const Inks &inks = bar::theme().card;
  constexpr float size = 12.0f;
  std::string text(help);
  bool fits = true;
  for (size_t from = 0; from < text.size();) {
    const size_t stop = std::min(text.find('\n', from), text.size());
    fits = fits && bar::width(text.data() + from, text.data() + stop, size) <= room;
    from = stop + 1;
  }
  if (!fits) {
    std::replace(text.begin(), text.end(), '\n', ' ');
  }
  const char *words = text.c_str();
  const char *const end = words + text.size();
  for (int line = 0; line < 3 && words < end; ++line) {
    const char *stop = words;
    for (const char *at = words; at < end && *at != '\n';) { /* as many words as there is room for */
      while (at < end && *at == ' ') {
        ++at;
      }
      while (at < end && *at != ' ' && *at != '\n') {
        ++at;
      }
      if (stop != words && bar::width(words, at, size) > room) {
        break;
      }
      stop = at;
    }
    write(inks, inks.soft, x, y + 12.0f * (float)line, size, words, room, 0.0f, stop);
    for (words = stop; *words == ' ' || *words == '\n'; ++words) {
    }
  }
}

void write_list(const BattleBar &bar) {
  const Inks &inks = bar::theme().card;
  if (bar.list.w <= 0.0f) {
    return;
  }
  const int last = std::min(bar.rows, bar.first + bar.shown);
  for (int i = bar.first; i < last; ++i) {
    const BarRow &row = bar.entry[i];
    const BarRect &box = bar.row[i - bar.first];
    const uint32_t ink = !row.active ? inks.faint : row_lit(bar, i) ? inks.lit : inks.ink;
    const float middle = box.y + box.h * 0.5f;
    float x = box.x + 8.0f;
    char word[12];
    if (!bar.touch) {
      std::snprintf(word, sizeof(word), "%d", i - bar.first + 1);
      write(inks, inks.soft, x, middle, 10.5f, word);
      x += 12.0f;
    }
    if (row.element >= 0) {
      disc(x + 5.0f, middle, 5.2f, inks.ink);
      disc(x + 5.0f, middle, 4.5f, kColours[std::min(row.element, 5)]);
      x += 15.0f;
    }
    write(inks, ink, x, middle, 16.0f, row.name, box.x + box.w - 38.0f - x);
    if (row.number >= 0) {
      std::snprintf(word, sizeof(word), "%d", row.number);
      write(inks, ink, box.x + box.w - 12.0f, middle, 16.0f, word, 30.0f, 1.0f);
    }
  }
  if (bar.rows > bar.shown) { /* where the rest are */
    const float high = bar.row[0].h * (float)bar.shown, x = bar.list.x + bar.list.w - 9.0f, y = bar.row[0].y;
    const float from = high * (float)bar.first / (float)bar.rows, size = high * (float)bar.shown / (float)bar.rows;
    bar::box(x, y, 3.0f, high, 0x50000000);
    if (const bar::Picture *thumb = bar::piece(bar::THUMB)) {
      const bar::PieceArt &art = bar::theme().art[bar::THUMB];
      bar::nine(thumb, x - 1.5f, y + from, 5.0f, size, art.cut, art.corner, kWhite);
    } else {
      bar::box(x, y + from, 3.0f, size, inks.soft);
    }
  }
  const float foot = bar.list.y + bar.list.h - 43.0f;
  bar::box(bar.list.x + 12.0f, foot, bar.list.w - 24.0f, 0.8f, inks.line);
  write_help(bar.help, bar.list.x + 14.0f, foot + 8.5f, bar.list.w - 28.0f);
}

/* The ship's guns, each with the Spirit a round of it costs. */
void write_guns(const BattleBar &bar) {
  const Inks &inks = bar::theme().card;
  for (int i = 0; i < BAR_GUNS; ++i) {
    if (!bar.gun_there[i]) {
      continue;
    }
    const BarRect &box = bar.gun[i];
    const bool on = i == bar.gun_on, ready = bar.gun_ready[i] != 0 || on, chosen = on || (ready && i == bar.gun_hot);
    const float middle = box.y + box.h * 0.5f, x = box.x + 41.0f, room = box.w - 66.0f;
    const uint32_t ink = !ready ? inks.faint : chosen ? inks.lit : inks.ink;
    const char *name = bar.gun_name[i], *space = std::strchr(name, ' ');
    char cost[8];
    std::snprintf(cost, sizeof(cost), "%d", bar.gun_cost[i]);
    if (space == nullptr || bar::width(name, 15.0f) <= room) {
      write(inks, ink, x, middle, 15.0f, name, room);
    } else { /* in two lines */
      write(inks, ink, x, middle - 7.5f, 15.0f, name, room, 0.0f, space);
      write(inks, ink, x, middle + 7.5f, 15.0f, space + 1, room);
    }
    write(inks, ready ? inks.cost : inks.faint, box.x + box.w - 11.0f, middle, 16.0f, cost, 30.0f, 1.0f);
    if (!bar.touch && bar.stage == BAR_TOP && ready) {
      key(box.x + 5.0f, box.y + 3.0f, i + 1);
    }
  }
}

/* The rounds the order can have, on the game's grid. */
void mark_rounds(const BattleBar &bar) {
  const Inks &field = bar::theme().tile;
  const int hot = bar.round_hot;
  for (int i = 0; i < BAR_ROUNDS; ++i) {
    if (!bar.round_open[i]) {
      continue;
    }
    const bool run = hot >= 0 && bar.round_from >= 0 && i >= bar.round_from && i <= hot;
    if (i == hot || run) {
      lit(bar.cell[i], field.lit, 0.8f);
    }
    ring(bar.cell[i], i == hot || run ? field.lit : 0xAAFFFFFF, i == hot || run ? 2.0f : 1.2f, i == hot || run ? 1.0f : 0.6f);
    if (!bar.touch) {
      key(bar.cell[i].x + 5.0f, bar.cell[i].y + 5.0f, i + 1);
    }
  }
  if (bar.touch && hot >= 0) {
    ring(bar.round[hot], field.lit, 2.0f, 1.0f); /* the whole column: a finger hides its square */
  }
}

/* What the order is, under the grid. */
void write_order(const BattleBar &bar) {
  const Inks &inks = bar::theme().card;
  if (bar.order[0] != '\0') {
    const BarRect box = order_box(bar);
    write(inks, inks.lit, box.x + 11.0f, box.y + 13.0f, 15.0f, bar.order, box.w - 22.0f);
    write_help(bar.help, box.x + 11.0f, box.y + 28.0f, box.w - 22.0f);
  }
}

/* A mark round each fighter a click would pick: faint, and bright under the pointer. */
void mark_targets(const BattleBar &bar) {
  const Inks &inks = bar::theme().tile;
  int number = 0;
  for (int i = 0; i < BAR_SLOTS; ++i) {
    if (!bar.target[i]) {
      continue;
    }
    ++number;
    const bool hot = i == bar.target_hot;
    if (!bar.target_there[i] || (!hot && bar.stage != BAR_AIMING)) {
      continue;
    }
    const float reach = bar.target_r[i] * 0.9f + 3.0f, x = bar.target_x[i];
    const float y0 = bar.target_top[i] - 4.0f, y1 = std::min(bar.target_foot[i] + 4.0f, bar.top - 2.0f);
    const float arm = std::min(reach, (y1 - y0) * 0.5f) * 0.5f, line = hot ? 2.0f : 1.2f;
    const uint32_t ink = hot ? inks.lit : 0x96FFFFFF;
    for (int corner = 0; corner < 4; ++corner) {
      const bool right = (corner & 1) != 0, low = (corner & 2) != 0;
      const float cx = right ? x + reach : x - reach, cy = low ? y1 : y0;
      if (const bar::Picture *picture = bar::piece(bar::CORNER)) {
        const float w = (float)bar::picture_width(picture), h = (float)bar::picture_height(picture);
        const float size = std::min(hot ? 15.0f : 12.0f, arm * 1.9f);
        bar::image(picture, right ? cx - size : cx, low ? cy - size : cy, size, size, right ? w : 0.0f, low ? h : 0.0f,
                   right ? 0.0f : w, low ? 0.0f : h, faded(kWhite, hot ? 1.0f : 0.45f));
        continue;
      }
      bar::box(right ? cx - arm : cx, low ? cy - line : cy, arm, line, ink);
      bar::box(right ? cx - line : cx, low ? cy - arm : cy + line, line, arm - line, ink);
    }
    if (!bar.touch && bar.stage == BAR_AIMING && number <= 9) {
      key(x, y0 - 8.0f, number);
    }
    if (hot && bar.stage == BAR_TOP) {
      const char *word = skies_battle_word(BATTLE_COMMAND_ATTACK);
      const float half = bar::width(word, 14.0f) * 0.5f + 7.0f, y = std::max(y0 - 12.0f, 88.0f);
      lay_button(BarRect{x - half, y - 9.0f, half * 2.0f, 18.0f}, false);
      write(bar::theme().card, bar::theme().card.lit, x, y, 14.0f, word, 200.0f, 0.5f);
    }
  }
}

} // namespace

/*
 * skies_battle_bar_paint (port; --battle-bar, called by the battle's wheel task on both sides of the
 *   game's own pictures: battle_bar_draw, ship_bar_draw).
 * Game: none.
 * In: pass, the pieces under those pictures, the words over them, or the marks on the ships' turn grid
 *   (BAR_PAINT_UNDER, _OVER, _GRID: battle_bar_art.h); depth, where among the
 *   game's 2D drawing to begin; the bar as its last pad read left it (skies_battle_bar_shown).
 * Out: none.
 * Side effects: draws them, unless the game has a message up in the bar's place.
 */
extern "C" void skies_battle_bar_paint(int pass, float depth) {
  const BattleBar *shown = skies_battle_bar_shown();
  if (shown == nullptr || shown->message || !bar::open(depth)) {
    return;
  }
  const BattleBar &bar = *shown;
  if (pass == BAR_PAINT_UNDER) {
    lay_pieces(bar);
  } else if (pass == BAR_PAINT_GRID) {
    mark_rounds(bar);
    lay_held(bar);
  } else {
    if (bar.ship) {
      write_order(bar);
      write_guns(bar);
    } else {
      mark_targets(bar);
      write_party(bar);
    }
    write_tiles(bar);
    skies_frame_rate_still(1); /* a row further is a jump: its words half way would be on no row */
    write_list(bar);
    skies_frame_rate_still(0);
    if (!bar.ship) {
      lay_held(bar);
    }
  }
  bar::close();
}
