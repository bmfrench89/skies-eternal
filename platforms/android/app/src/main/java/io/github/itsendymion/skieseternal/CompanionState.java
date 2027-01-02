package io.github.itsendymion.skieseternal;

import android.graphics.Bitmap;

import java.nio.ByteBuffer;
import java.nio.ByteOrder;
import java.nio.IntBuffer;
import java.nio.charset.Charset;

/**
 * What the second screen knows of the game (fork feature): companion.c's snapshot, and the blocks
 * that change less often beside it. Everything is copied out of the game through {@link Source};
 * nothing here touches the game itself. The offsets are those of SkiesCompanionSnapshot and
 * CompanionBook in src/features/companion/companion.c: a change to one is a change to both and to
 * the version (tools/android/test_companion_layout.py compares them).
 */
final class CompanionState {
    /** Where the copies come from: the game (CompanionPresentation), or a preview's made-up ones. */
    interface Source {
        boolean snapshot(ByteBuffer out);
        boolean chart(ByteBuffer out);
        boolean fieldMap(ByteBuffer out);
        boolean pictures(ByteBuffer out);
        boolean book(ByteBuffer out);
        void command(int command);
    }

    // SkiesCompanionSnapshot.
    static final int SIZE = 1360, MAGIC = 0x53434B53, VERSION = 9; // "SKCS"
    static final int SEQ = 8, FRAME = 12, KIND = 20, ROUTE = 24, LETTER = 28, GOLD = 32, SPIRIT = 36, SPIRIT_MAX = 40,
            ENEMY_COUNT = 44, PLACE = 48, PICTURES = 76, PARTY = 80, ENEMIES = 192, DECK = 512, FAST_SPEED = 516,
            SHIP_HP = 520, SHIP_HP_MAX = 524, ENEMY_SHIP_HP = 528, ENEMY_SHIP_HP_MAX = 532, MAP = 536, MAP_X = 540,
            MAP_Y = 544, MAP_STORY = 548, PLAY_TIME = 552, ROUND = 556, ALTITUDE = 560, BOOK = 564, PLACES_FOUND = 568,
            FIELD_MAP = 576, FIELD_FLAGS = 588, FIELD_X = 592, FIELD_Y = 596, FIELD_DX = 600, FIELD_DY = 604,
            FIELD_TX = 608, FIELD_TY = 612, EXPLORED = 616, NOTES = 640, DETAILS = 832, ENEMIES_DEFEATED = 1312,
            TITLE = 1316, CHAMS = 1344, ABIRIK_CHAMS = 1346, DISCOVERIES = 1348, DISCOVERIES_ALL = 1350, CREW = 1352;
    static final int NAME = 12, PLACE_LENGTH = 28;
    // CompanionMember, CompanionEnemy, CompanionNote, CompanionDetail.
    static final int MEMBER_SIZE = 28, HP = 12, HP_MAX = 14, MP = 16, MP_MAX = 18, LEVEL = 20, CHARACTER = 22,
            STATUS = 24;
    static final int ENEMY_SIZE = 40, ENEMY_ELEMENTS = 12, ENEMY_PICTURE = 20, ENEMY_HP = 24, ENEMY_HP_MAX = 28,
            ENEMY_STATUS = 32, ENEMY_PRESENT = 36;
    static final int NOTE_SIZE = 32, NOTE_COUNT = 6, NOTE_HEADING = 1, NOTE_DONE = 3;
    static final int DETAIL_SIZE = 120, EXP = 0, EXP_NEXT = 4, STATS = 12, WEAPON = 32, ARMOR = 56, ACCESSORY = 80,
            GEAR_LENGTH = 24, WEAPON_ELEMENT = 104;
    // STATS, in this order.
    static final int POWER = 0, WILL = 1, VIGOR = 2, AGILE = 3, QUICK = 4, ATTACK = 5, DEFENSE = 6, MAGIC_DEFENSE = 7,
            HIT = 8, DODGE = 9;

    static final int KIND_NONE = 0, KIND_TITLE = 1, KIND_FIELD = 2, KIND_SKY = 3, KIND_BATTLE = 4, KIND_SHIP_BATTLE = 5,
            KIND_ENDING = 6;
    static final int DECK_FAST_ON = 1, DECK_SAVE_ENABLED = 2, DECK_SAVE_READY = 4, DECK_ENCOUNTERS_ON = 8,
            DECK_SCENE = 16, DECK_JAPANESE = 32;
    static final int COMMAND_FAST_TOGGLE = 1, COMMAND_SAVE = 2, COMMAND_ENCOUNTERS_TOGGLE = 3;
    static final int FIELD_PLAYER = 1, FIELD_FACING = 2, FIELD_TARGET = 4;

    // nativeReadCompanionMap: three planes of 28 x 24 region cells, then on each the 29 places' x and y in cells
    // (negative: not on that plane).
    static final int MAP_W = 28, MAP_H = 24, MAP_CELLS = 3 * MAP_W * MAP_H, PLACE_COUNT = 29;
    static final int CHART_SIZE = MAP_CELLS + 3 * PLACE_COUNT * 8;
    /** The chart is uncovered in squares of 2 x 2 cells. */
    static final int SQUARES_W = MAP_W / 2, SQUARES_H = MAP_H / 2;

    // nativeReadCompanionPictures: the enemies' names, the enemies' portraits, the six characters' portraits, then
    // a word of which portraits there are (enemies from bit 0, characters from bit 8) and the count they belong to.
    static final int PICTURE_W = 96, PICTURE_H = 16, PICTURE_WORDS = PICTURE_W * PICTURE_H, PORTRAIT = 32,
            PORTRAIT_WORDS = PORTRAIT * PORTRAIT, CHARACTERS = 6;
    static final int PICTURES_WORDS = 8 * PICTURE_WORDS + (8 + CHARACTERS) * PORTRAIT_WORDS + 2;

    // CompanionBook: names and the inventory, in the game's language.
    static final int BOOK_COUNT = 0, BOOK_ITEM_COUNT = 4, BOOK_REGIONS = 8, BOOK_PLACES = 456, BOOK_CREW = 1268,
            BOOK_ITEMS = 1708, REGIONS = 16, CREW_COUNT = 22, CREW_LENGTH = 20, ITEM_SIZE = 128, ITEM_MAX = 510;
    static final int ITEM_KIND = 4, ITEM_IN_USE = 5, ITEM_NAME = 8, ITEM_TEXT = 32, ITEM_TEXT_LENGTH = 96;
    static final int BOOK_SIZE = BOOK_ITEMS + ITEM_MAX * ITEM_SIZE;

    static final int FIELD_MAP_MAX = 256;

    /** One line of the inventory. */
    static final class Item {
        int id, held, kind, inUse;
        String name, text;
    }

    final Source source;
    final ByteBuffer now = ByteBuffer.allocateDirect(SIZE).order(ByteOrder.LITTLE_ENDIAN);
    private final byte[] before = new byte[SIZE], taken = new byte[SIZE];
    boolean have;

    private final ByteBuffer chartBuffer = ByteBuffer.allocateDirect(CHART_SIZE).order(ByteOrder.nativeOrder());
    final byte[] cells = new byte[MAP_CELLS];
    final float[] placeX = new float[3 * PLACE_COUNT], placeY = new float[3 * PLACE_COUNT];
    boolean chartRead;

    private final ByteBuffer fieldBuffer =
            ByteBuffer.allocateDirect((4 + 2 * FIELD_MAP_MAX * FIELD_MAP_MAX) * 4).order(ByteOrder.nativeOrder());
    private int[] fieldPixels = new int[0];
    Bitmap fieldMap;    // the two layers, the map over the bottom one
    int fieldMapCount;  // the snapshot's field_map it was made from, 0 none

    private final ByteBuffer pictureBuffer =
            ByteBuffer.allocateDirect(PICTURES_WORDS * 4).order(ByteOrder.nativeOrder());
    private int picturesCount;
    final Bitmap[] names = new Bitmap[8], foes = new Bitmap[8], faces = new Bitmap[CHARACTERS];

    private final ByteBuffer bookBuffer = ByteBuffer.allocateDirect(BOOK_SIZE).order(ByteOrder.nativeOrder());
    private int bookCount;
    final String[] regionNames = new String[REGIONS], placeNames = new String[PLACE_COUNT],
            crewNames = new String[CREW_COUNT];
    Item[] items = new Item[0];

    CompanionState(Source source) {
        this.source = source;
    }

    /** Takes the game's latest; returns whether anything the screen could show has changed. */
    boolean poll() {
        if (!source.snapshot(now) || now.getInt(0) != MAGIC || now.getInt(4) != VERSION) {
            return false;
        }
        now.position(0);
        now.get(taken);
        now.position(0);
        boolean changed = !have;
        have = true;
        for (int i = 0; i < SIZE && !changed; i++) {
            changed = taken[i] != before[i] && (i < SEQ || i >= FRAME + 4); // the counters alone show nothing
        }
        System.arraycopy(taken, 0, before, 0, SIZE);
        if (!chartRead && getInt(MAP) >= 0) {
            changed |= chartRead = readChart();
        }
        if (getInt(PICTURES) != picturesCount) {
            changed |= readPictures(getInt(PICTURES));
        }
        if (getInt(FIELD_MAP) != 0 && getInt(FIELD_MAP) != fieldMapCount) {
            changed |= readFieldMap(getInt(FIELD_MAP));
        }
        if (getInt(BOOK) != bookCount) {
            changed |= readBook(getInt(BOOK));
        }
        return changed;
    }

    int getInt(int at) { return now.getInt(at); }
    int getShort(int at) { return now.getShort(at); }
    float getFloat(int at) { return now.getFloat(at); }
    int kind() { return now.getInt(KIND); }
    boolean deck(int flag) { return (now.getInt(DECK) & flag) != 0; }
    /** Whether a game is under way, so that there is a party to show. */
    boolean playing() { return have && kind() != KIND_NONE && kind() != KIND_TITLE; }

    int member(int i) { return PARTY + i * MEMBER_SIZE; }
    int detail(int i) { return DETAILS + i * DETAIL_SIZE; }
    int enemy(int i) { return ENEMIES + i * ENEMY_SIZE; }
    boolean memberIs(int i) { return now.getShort(member(i) + CHARACTER) >= 0; }
    boolean enemyIs(int i) { return now.getInt(enemy(i) + ENEMY_PRESENT) != 0; }
    int stat(int i, int stat) { return now.getShort(detail(i) + STATS + 2 * stat); }

    int members() {
        int count = 0;
        for (int i = 0; i < 4; i++) {
            count += memberIs(i) ? 1 : 0;
        }
        return count;
    }

    /** Whether the player has uncovered the chart's square (x 0 to 13, y 0 to 11). */
    boolean explored(int x, int y) {
        int bit = y * SQUARES_W + x;
        return (now.get(EXPLORED + (bit >> 3)) >> (bit & 7) & 1) != 0;
    }

    /** Whether the chart shows the place: found, and on this plane. */
    boolean placeShown(int i) {
        int plane = now.getInt(MAP);
        return chartRead && plane >= 0 && (now.getInt(PLACES_FOUND) >> i & 1) != 0
                && placeX[plane * PLACE_COUNT + i] >= 0;
    }

    /** A cell's state as the game reads it at this point of the story (worldmap_cell_state_at). */
    int region(int plane, int x, int y) {
        boolean story = now.getInt(MAP_STORY) != 0;
        int v = cells[(plane * MAP_H + y) * MAP_W + x] & 0xFF;
        return !story && v == 7 ? 0 : story && v == 11 ? 7 : v & 15;
    }

    String text(int at, int length) { return text(now, at, length); }

    /** A text of the game's: Windows-1252, or Shift JIS from the Japanese disc. */
    private String text(ByteBuffer from, int at, int length) {
        byte[] bytes = new byte[length];
        int end = 0;
        while (end < length && (bytes[end] = from.get(at + end)) != 0) {
            end++;
        }
        String s = new String(bytes, 0, end, Charset.forName(deck(DECK_JAPANESE) ? "Shift_JIS" : "windows-1252"));
        return s.endsWith("\uFFFD") ? s.substring(0, s.length() - 1) : s; // a letter cut in half
    }

    private boolean readChart() {
        if (!source.chart(chartBuffer)) {
            return false;
        }
        chartBuffer.position(0);
        chartBuffer.get(cells, 0, MAP_CELLS);
        for (int i = 0; i < 3 * PLACE_COUNT; i++) {
            placeX[i] = chartBuffer.getFloat(MAP_CELLS + i * 8);
            placeY[i] = chartBuffer.getFloat(MAP_CELLS + i * 8 + 4);
        }
        return true;
    }

    private static Bitmap picture(IntBuffer words, int at, int w, int h, Bitmap into) {
        int[] pixels = new int[w * h];
        words.position(at);
        words.get(pixels);
        Bitmap b = into != null ? into : Bitmap.createBitmap(w, h, Bitmap.Config.ARGB_8888);
        b.setPixels(pixels, 0, w, 0, 0, w, h);
        return b;
    }

    /**
     * A portrait without the empty texels at its right and bottom: an enemy's fills only 24 x 24 of its corner of
     * the tag, and the party's and most bosses' all 32 x 32.
     */
    private static Bitmap portrait(IntBuffer words, int at, Bitmap into) {
        int[] pixels = new int[PORTRAIT_WORDS];
        words.position(at);
        words.get(pixels);
        int size = PORTRAIT;
        while (size > 1 && emptyEdge(pixels, size - 1)) {
            size--;
        }
        Bitmap b = into != null && into.getWidth() == size ? into
                : Bitmap.createBitmap(size, size, Bitmap.Config.ARGB_8888);
        b.setPixels(pixels, 0, PORTRAIT, 0, 0, size, size);
        return b;
    }

    /** Whether column and row `edge` of a portrait are clear, as far as where they meet. */
    private static boolean emptyEdge(int[] pixels, int edge) {
        for (int i = 0; i <= edge; i++) {
            if (pixels[i * PORTRAIT + edge] >>> 24 != 0 || pixels[edge * PORTRAIT + i] >>> 24 != 0) {
                return false;
            }
        }
        return true;
    }

    /** Takes the pictures of snapshot count `count`; false to try again with the next snapshot. */
    private boolean readPictures(int count) {
        if (!source.pictures(pictureBuffer)) {
            return false;
        }
        IntBuffer words = pictureBuffer.asIntBuffer();
        if (words.get(PICTURES_WORDS - 1) != count) {
            return false;
        }
        int there = words.get(PICTURES_WORDS - 2), at = 0;
        for (int i = 0; i < 8; i++, at += PICTURE_WORDS) {
            names[i] = picture(words, at, PICTURE_W, PICTURE_H, names[i]);
        }
        for (int i = 0; i < 8 + CHARACTERS; i++, at += PORTRAIT_WORDS) {
            Bitmap[] set = i < 8 ? foes : faces;
            int slot = i < 8 ? i : i - 8;
            set[slot] = (there >> i & 1) != 0 ? portrait(words, at, set[slot]) : null;
        }
        picturesCount = count;
        return true;
    }

    /** Takes the field map's layers, the map drawn over the bottom one as the game draws them. */
    private boolean readFieldMap(int count) {
        if (!source.fieldMap(fieldBuffer)) {
            return false;
        }
        IntBuffer words = fieldBuffer.asIntBuffer();
        int w = words.get(1), h = words.get(2);
        if (words.get(0) != count || w <= 0 || h <= 0 || w > FIELD_MAP_MAX || h > FIELD_MAP_MAX) {
            return false;
        }
        if (fieldPixels.length != w * h) {
            fieldPixels = new int[w * h];
        }
        Bitmap made = Bitmap.createBitmap(w, h, Bitmap.Config.ARGB_8888);
        words.position(4);
        words.get(fieldPixels, 0, w * h);
        made.setPixels(fieldPixels, 0, w, 0, 0, w, h);
        words.get(fieldPixels, 0, w * h);
        Bitmap top = Bitmap.createBitmap(fieldPixels, w, h, Bitmap.Config.ARGB_8888);
        new android.graphics.Canvas(made).drawBitmap(top, 0, 0, null);
        top.recycle();
        fieldMap = made;
        fieldMapCount = count;
        return true;
    }

    private void names(String[] into, int at, int length) {
        for (int i = 0; i < into.length; i++) {
            into[i] = text(bookBuffer, at + i * length, length);
        }
    }

    private boolean readBook(int count) {
        if (!source.book(bookBuffer) || bookBuffer.getInt(BOOK_COUNT) != count) {
            return false;
        }
        names(regionNames, BOOK_REGIONS, PLACE_LENGTH);
        names(placeNames, BOOK_PLACES, PLACE_LENGTH);
        names(crewNames, BOOK_CREW, CREW_LENGTH);
        Item[] read = new Item[Math.max(0, Math.min(ITEM_MAX, bookBuffer.getInt(BOOK_ITEM_COUNT)))];
        for (int i = 0; i < read.length; i++) {
            int at = BOOK_ITEMS + i * ITEM_SIZE;
            Item item = read[i] = new Item();
            item.id = bookBuffer.getShort(at);
            item.held = bookBuffer.getShort(at + 2);
            item.kind = bookBuffer.get(at + ITEM_KIND);
            item.inUse = bookBuffer.get(at + ITEM_IN_USE);
            item.name = text(bookBuffer, at + ITEM_NAME, ITEM_TEXT - ITEM_NAME);
            item.text = text(bookBuffer, at + ITEM_TEXT, ITEM_TEXT_LENGTH);
        }
        items = read;
        bookCount = count;
        return true;
    }
}
