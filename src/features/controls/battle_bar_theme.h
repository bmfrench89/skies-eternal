/*
 * How the battle bar looks (--battle-bar-theme, docs/controls.md "The battle bar's look"): the
 * colours of its words and the pieces of art it is made of, for battle_bar_draw.cpp.
 */
#pragma once

#include "bar_canvas.h"

namespace bar {

/* A theme's words on one of its grounds. */
struct Inks {
  uint32_t ink, soft, faint, lit; /* as it is; labels and help; can't be chosen; chosen or under the pointer */
  uint32_t red, cost, line;       /* nobody standing; a gun's Spirit; frames and rules */
  bool shadow;                    /* a dark one under the letters */
};

enum Piece {
  BAR,     /* the ground of the whole bar: laid side by side, its top edge the bar's */
  CARD,    /* a member's or a gun's; corners */
  CARD_ON, /* the one choosing, or chosen */
  PANEL,   /* the list and the help; corners */
  BUTTON,  /* Back and the weapon's colour; corners */
  TILE,    /* a command: round and as wide as it is high (`round`), or corners */
  TILE_ON, /* the same, chosen */
  CORNER,  /* the top left corner of the mark round a fighter, turned for the others */
  FRAME,   /* hollow: round a round of the turn grid, or a card that can be picked; corners */
  KEY,     /* a key's cap */
  THUMB,   /* where the list stands; corners */
  PIECES
};

/* A command's picture, the same in every theme with art, or a gun's by its kind. */
enum Icon { ATTACK, MAGIC, SMOVE, ITEM, GUARD, FOCUS, RUN, SPECIAL, WHEEL, CREW, SCANNON, GUN_MAIN, GUN_SECONDARY, GUN_TORPEDO, ICONS };

struct PieceArt {
  const unsigned char *png;
  const unsigned long *size;
  float cut, corner; /* a corner's size in the picture and on the screen; both 0 for one drawn whole */
};

struct Theme {
  const char *name;
  Inks tile, card;                  /* the words on the bar and its tiles; on cards, lists and buttons */
  uint32_t key, key_ink, key_edge;  /* a key's cap */
  bool round;                       /* the tiles are sockets with the word under them */
  float bar_over;                   /* how far the bar's top edge stands over the bar's place */
  PieceArt art[PIECES];             /* no png: drawn without */
};

const Theme &theme();
/* A piece's picture, read when first asked for; NULL when the theme has none. */
const Picture *piece(Piece which);
/* NULL in a theme that keeps the game's own gears (skies_bar_own_icons, battle_bar_parts.h). */
const Picture *icon(Icon which);

} // namespace bar
