package io.github.itsendymion.skieseternal;

import static io.github.itsendymion.skieseternal.CompanionState.*;

import android.content.Context;
import android.graphics.Bitmap;
import android.graphics.Canvas;
import android.graphics.Color;
import android.graphics.Paint;
import android.graphics.RadialGradient;
import android.graphics.Shader;
import android.graphics.Typeface;
import android.os.SystemClock;
import android.view.MotionEvent;
import android.view.View;

import org.junit.Test;
import org.junit.runner.RunWith;
import org.robolectric.RobolectricTestRunner;
import org.robolectric.RuntimeEnvironment;
import org.robolectric.annotation.Config;
import org.robolectric.annotation.GraphicsMode;
import org.robolectric.shadows.ShadowSystemClock;

import java.io.File;
import java.io.FileOutputStream;
import java.nio.ByteBuffer;
import java.nio.ByteOrder;
import java.nio.charset.StandardCharsets;
import java.time.Duration;
import java.util.Random;

/**
 * Draws the second screen's pages without a handheld: the app's own CompanionBoard, on Android's own
 * drawing code (Robolectric's native graphics), from a made-up game. Nothing here comes from the disc:
 * the names, the regions, the faces and the map are invented. preview.py runs it.
 */
@RunWith(RobolectricTestRunner.class)
@Config(sdk = 34, manifest = Config.NONE)
@GraphicsMode(GraphicsMode.Mode.NATIVE)
public class Preview {
    /** A made-up game. */
    static final class Fake implements CompanionState.Source {
        final ByteBuffer s = ByteBuffer.allocate(SIZE).order(ByteOrder.LITTLE_ENDIAN);
        final Random random = new Random(3);
        final byte[] cells = new byte[MAP_CELLS];
        int foes, last;

        Fake() {
            s.putInt(0, MAGIC).putInt(4, VERSION).putInt(PICTURES, 1).putInt(BOOK, 1);
            float[] px = new float[16], py = new float[16];
            for (int i = 0; i < 16; i++) {
                px[i] = random.nextFloat() * MAP_W;
                py[i] = random.nextFloat() * MAP_H;
            }
            for (int i = 0; i < MAP_CELLS; i++) {
                int x = i % MAP_W, y = i / MAP_W % MAP_H, best = 0;
                double near = 1e9;
                for (int k = 0; k < 13; k++) {
                    double d = Math.hypot(x - px[k], (y - py[k]) * 1.2);
                    if (d < near) {
                        near = d;
                        best = k;
                    }
                }
                cells[i] = (byte) best;
            }
        }

        static void text(ByteBuffer to, int at, String text, int length) {
            byte[] b = text.getBytes(StandardCharsets.ISO_8859_1);
            for (int i = 0; i < length; i++) {
                to.put(at + i, i < b.length && i < length - 1 ? b[i] : 0);
            }
        }

        Fake kind(int kind, String place) {
            s.putInt(KIND, kind);
            text(s, PLACE, place, PLACE_LENGTH);
            s.putInt(GOLD, 48250).putInt(PLAY_TIME, 27 * 3600 + 14 * 60 + 33);
            s.putInt(DECK, DECK_SAVE_ENABLED | DECK_SAVE_READY | DECK_ENCOUNTERS_ON).putInt(FAST_SPEED, 2);
            s.putInt(ENEMIES_DEFEATED, 1312);
            text(s, TITLE, "Vyse the Preview", PLACE_LENGTH);
            s.putShort(CHAMS, (short) 17).putShort(ABIRIK_CHAMS, (short) 1).putShort(DISCOVERIES, (short) 41);
            s.putShort(DISCOVERIES_ALL, (short) 88).putInt(CREW, 0b0101100110010110100101);
            return this;
        }

        Fake member(int i, int who, String name, int hp, int most, int mp, int mpMost, int level) {
            int at = PARTY + i * MEMBER_SIZE, d = DETAILS + i * DETAIL_SIZE;
            text(s, at, name, NAME);
            s.putShort(at + HP, (short) hp).putShort(at + HP_MAX, (short) most).putShort(at + MP, (short) mp);
            s.putShort(at + MP_MAX, (short) mpMost).putShort(at + LEVEL, (short) level).putShort(at + CHARACTER,
                    (short) who);
            s.putInt(d + EXP, 84120 + 977 * i).putInt(d + EXP_NEXT, 5230 - 811 * i);
            for (int k = 0; k < 10; k++) {
                s.putShort(d + STATS + 2 * k, (short) (60 + random.nextInt(150)));
            }
            text(s, d + WEAPON, new String[] {"Brass Cutlass", "Swallow Boomerang", "Lantern Orb", "Long Pistol"}[i],
                    GEAR_LENGTH);
            text(s, d + ARMOR, new String[] {"Quilted Sky Coat", "Aviator's Jacket", "Silver Robe",
                    "Traveller's Cape"}[i], GEAR_LENGTH);
            text(s, d + ACCESSORY, i == 2 ? "" : new String[] {"Gull Feather", "Lucky Compass", "", "Old Ring"}[i],
                    GEAR_LENGTH);
            s.putShort(d + WEAPON_ELEMENT, (short) new int[] {1, 4, 5, 2}[i]);
            return this;
        }

        Fake party(int count) {
            for (int i = 0; i < 4; i++) {
                s.putShort(PARTY + i * MEMBER_SIZE + CHARACTER, (short) -1);
            }
            if (count > 0) member(0, 0, "Vyse", 1284, 1450, 11, 14, 27);
            if (count > 1) member(1, 1, "Aika", 402, 1120, 9, 17, 26);
            if (count > 2) member(2, 2, "Fina", 188, 980, 21, 24, 26);
            if (count > 3) member(3, 5, "Gilder", 1390, 1390, 6, 12, 28);
            return this;
        }

        Fake foe(int i, int hp, int most, int status, int... ratings) {
            int at = ENEMIES + i * ENEMY_SIZE;
            text(s, at, "enemy " + (4 + i), NAME);
            for (int k = 0; k < 6; k++) {
                s.put(at + ENEMY_ELEMENTS + k, (byte) ratings[k]);
            }
            s.putInt(at + ENEMY_PICTURE, 1).putInt(at + ENEMY_HP, hp).putInt(at + ENEMY_HP_MAX, most);
            s.putInt(at + ENEMY_STATUS, status).putInt(at + ENEMY_PRESENT, 1).putInt(ENEMY_COUNT, ++foes);
            return this;
        }

        /** The chart uncovered round a wandering ship, which stands at (x, y). */
        Fake chartAt(float x, float y, int squares) {
            s.putInt(MAP, 2).putFloat(MAP_X, x).putFloat(MAP_Y, y).putInt(MAP_STORY, 1).putFloat(ALTITUDE, 6.4f);
            Random r = new Random(9);
            double wx = x / 2, wy = y / 2;
            for (int i = 0; i < squares; i++) {
                int bit = Math.floorMod((int) wy, SQUARES_H) * SQUARES_W + Math.floorMod((int) wx, SQUARES_W);
                s.put(EXPLORED + (bit >> 3), (byte) (s.get(EXPLORED + (bit >> 3)) | 1 << (bit & 7)));
                wx = Math.max(0, Math.min(SQUARES_W - 1, wx + r.nextInt(3) - 1));
                wy = Math.max(0, Math.min(SQUARES_H - 1, wy + r.nextInt(3) - 1));
            }
            int found = 0;
            for (int i = 0; i < PLACE_COUNT; i++) {
                int bit = (int) (placeAt(i, 1) / 2) * SQUARES_W + (int) (placeAt(i, 0) / 2);
                found |= (s.get(EXPLORED + (bit >> 3)) >> (bit & 7) & 1) << i;
            }
            s.putInt(PLACES_FOUND, found);
            return this;
        }

        static float placeAt(int i, int axis) {
            Random r = new Random(7919L * i * i + 131 * i);
            r.nextInt();
            float x = 1.5f + r.nextFloat() * (MAP_W - 3), y = 1.5f + r.nextFloat() * (MAP_H - 3);
            return axis == 0 ? x : y;
        }

        Fake localMap() {
            s.putInt(FIELD_MAP, 1).putInt(FIELD_FLAGS, FIELD_PLAYER | FIELD_FACING | FIELD_TARGET);
            s.putFloat(FIELD_X, 0.56f).putFloat(FIELD_Y, 0.47f).putFloat(FIELD_DX, 0.6f).putFloat(FIELD_DY, -0.8f);
            s.putFloat(FIELD_TX, 0.31f).putFloat(FIELD_TY, 0.22f);
            return this;
        }

        @Override public boolean snapshot(ByteBuffer out) {
            s.putInt(FRAME, ++last);
            for (int i = 0; i < SIZE; i++) {
                out.put(i, s.get(i));
            }
            return true;
        }

        @Override public boolean chart(ByteBuffer out) {
            for (int i = 0; i < MAP_CELLS; i++) {
                out.put(i, cells[i]);
            }
            for (int i = 0; i < 3 * PLACE_COUNT; i++) {
                out.putFloat(MAP_CELLS + i * 8, placeAt(i % PLACE_COUNT, 0));
                out.putFloat(MAP_CELLS + i * 8 + 4, placeAt(i % PLACE_COUNT, 1));
            }
            return true;
        }

        @Override public boolean fieldMap(ByteBuffer out) {
            int n = 256;
            Bitmap b = Bitmap.createBitmap(n, n, Bitmap.Config.ARGB_8888);
            Canvas c = new Canvas(b);
            Paint p = new Paint();
            for (int pass = 0; pass < 2; pass++) {
                p.setColor(pass == 0 ? 0xFFB9E4F2 : 0xFF3F7C96);
                p.setStrokeCap(Paint.Cap.SQUARE);
                p.setStrokeWidth(pass == 0 ? 30 : 24);
                c.drawLine(50, 60, 140, 60, p);
                c.drawLine(140, 60, 140, 190, p);
                c.drawLine(60, 190, 210, 190, p);
                c.drawLine(140, 120, 215, 120, p);
                c.drawRect(pass == 0 ? 62 : 65, pass == 0 ? 30 : 33, pass == 0 ? 112 : 109, pass == 0 ? 92 : 89, p);
                c.drawRect(pass == 0 ? 190 : 193, pass == 0 ? 160 : 163, pass == 0 ? 238 : 235, pass == 0 ? 222 : 219,
                        p);
            }
            int[] px = new int[n * n];
            b.getPixels(px, 0, n, 0, 0, n, n);
            out.putInt(0, 1).putInt(4, n).putInt(8, n);
            for (int i = 0; i < n * n; i++) {
                out.putInt(16 + i * 4, 0);
                out.putInt(16 + (n * n + i) * 4, px[i]);
            }
            return true;
        }

        private static void copy(Bitmap b, ByteBuffer out, int word) {
            int[] px = new int[b.getWidth() * b.getHeight()];
            b.getPixels(px, 0, b.getWidth(), 0, 0, b.getWidth(), b.getHeight());
            for (int i = 0; i < px.length; i++) {
                out.putInt((word + i) * 4, px[i]);
            }
        }

        /**
         * Stand-ins: white lettering for the names, and a head and shoulders for each portrait, the foes' in
         * 24 x 24 of its 32 x 32 as most of the game's are.
         */
        @Override public boolean pictures(ByteBuffer out) {
            String[] names = {"Reef Lurker", "Cinder Imp", "Gale Moth", "Tin Sentry", "Reef Lurker", "Cinder Imp",
                    "Gale Moth",
                    "Tin Sentry"};
            int at = 0;
            Paint p = new Paint(Paint.ANTI_ALIAS_FLAG);
            for (int i = 0; i < 8; i++, at += PICTURE_WORDS) {
                Bitmap b = Bitmap.createBitmap(PICTURE_W, PICTURE_H, Bitmap.Config.ARGB_8888);
                p.setColor(Color.WHITE);
                p.setTextSize(13);
                p.setTypeface(Typeface.DEFAULT_BOLD);
                new Canvas(b).drawText(names[i], 2, 12, p);
                copy(b, out, at);
            }
            int[] hair = {0xFF7A4A26, 0xFF6F8F3A, 0xFF8C4FB0, 0xFF8A8F98, 0xFF7A4A26, 0xFF6F8F3A, 0xFF8C4FB0,
                    0xFF8A8F98,
                    0xFF7B4B2A, 0xFFD9772F, 0xFFE9D27A, 0xFF9A9A9A, 0xFFC9A65A, 0xFF5A3A2A};
            for (int i = 0; i < 14; i++, at += PORTRAIT_WORDS) {
                Bitmap b = Bitmap.createBitmap(PORTRAIT, PORTRAIT, Bitmap.Config.ARGB_8888);
                Canvas c = new Canvas(b);
                if (i < 8) {
                    c.scale(0.75f, 0.75f);
                }
                p.setShader(new RadialGradient(16, 14, 22, i < 8 ? 0xFF59423A : 0xFF9CC6DA,
                        i < 8 ? 0xFF1E1414 : 0xFF3B6E8C,
                        Shader.TileMode.CLAMP));
                c.drawRect(0, 0, 32, 32, p);
                p.setShader(null);
                p.setColor(hair[i]);
                c.drawCircle(16, 13, 10, p);
                p.setColor(i < 8 ? hair[i] : 0xFFF0C9A2);
                c.drawOval(9, 8, 23, 25, p);
                p.setColor(i < 8 ? 0xFFFFE27A : 0xFF2A1A10);
                c.drawCircle(13, 16, 1.6f, p);
                c.drawCircle(19, 16, 1.6f, p);
                p.setColor(i < 8 ? 0xFF2A1A18 : 0xFF2F5E8E);
                c.drawOval(4, 25, 28, 44, p);
                copy(b, out, at);
            }
            out.putInt(at * 4, 0x3FFF).putInt(at * 4 + 4, 1);
            return true;
        }

        @Override public boolean book(ByteBuffer out) {
            String[] regions = {"Amber Reach", "North Shelf", "The Shallows", "Gull Straits", "Pale Ocean",
                    "Cinder Coast",
                    "Long Quiet", "Far Lanterns", "South Drift", "Iron Sky", "Green Belt", "Whale Road", "The Narrows"};
            String[] places = {"Gull Rock", "Port Amber", "Lantern Isle", "Fort Cinder", "Old Harbor", "The Teeth",
                    "Mirror Bay",
                    "Salt Temple", "Kite Island", "Long Pier", "Hollow Hill", "Tern Nest", "Coral Gate", "Moss Tower",
                            "Grey Quay"};
            String[] crew = {"Alder", "Bram", "Corvo", "Delia", "Edda", "Finch", "Greta", "Hale", "Iris", "Jory",
                    "Kestrel"};
            String[] goods = {"Sweet Ration", "Crystal Phial", "Old Sea Map", "Bitter Root", "Moon Biscuit",
                    "Glass Float",
                    "Smoke Pot", "Pepper Shot", "Silver Thread", "Kite Cord", "Warm Tonic", "Cold Tonic", "Pine Resin",
                            "Star Oil",
                    "Rope Ladder", "Signal Flare", "Dried Fish", "Lamp Oil", "Brass Polish", "Parrot Seed"};
            out.putInt(BOOK_COUNT, 1);
            for (int i = 0; i < REGIONS; i++) {
                text(out, BOOK_REGIONS + i * PLACE_LENGTH, i < regions.length ? regions[i] : "", PLACE_LENGTH);
            }
            for (int i = 0; i < PLACE_COUNT; i++) {
                text(out, BOOK_PLACES + i * PLACE_LENGTH, places[i % places.length], PLACE_LENGTH);
            }
            for (int i = 0; i < CREW_COUNT; i++) {
                text(out, BOOK_CREW + i * CREW_LENGTH, crew[i % crew.length], CREW_LENGTH);
            }
            int n = 0;
            for (int kind = 0; kind < 8; kind++) {
                for (int i = 0; i < (kind == 3 ? 19 : kind == 7 ? 0 : 4 + kind); i++, n++) {
                    int at = BOOK_ITEMS + n * ITEM_SIZE;
                    out.putShort(at, (short) n).putShort(at + 2, (short) (1 + n * 7 % 23));
                    out.put(at + ITEM_KIND, (byte) kind).put(at + ITEM_IN_USE, (byte) (kind != 3 && i == 1 ? 1 : 0));
                    text(out, at + ITEM_NAME, goods[(n * 3 + kind) % goods.length], ITEM_TEXT - ITEM_NAME);
                    text(out, at + ITEM_TEXT, "Restores 500 HP to one ally. The Navy issues it by the crate, and "
                            + "no one asks why.", ITEM_TEXT_LENGTH);
                }
            }
            out.putInt(BOOK_ITEM_COUNT, n);
            return true;
        }

        @Override public void command(int command) { }
    }

    private static final File OUT = new File(System.getProperty("preview.out", "."));
    private static final int W = Integer.getInteger("preview.w", 1240), H = Integer.getInteger("preview.h", 1080);

    static CompanionBoard board(CompanionState.Source f, boolean night) {
        Context context = RuntimeEnvironment.getApplication();
        context.getSharedPreferences("companion", 0).edit().clear().putBoolean("night", night).commit();
        CompanionBoard b = new CompanionBoard(context, new CompanionState(f),
                Typeface.createFromFile(System.getProperty("preview.font")));
        b.measure(View.MeasureSpec.makeMeasureSpec(W, View.MeasureSpec.EXACTLY),
                View.MeasureSpec.makeMeasureSpec(H, View.MeasureSpec.EXACTLY));
        b.layout(0, 0, W, H);
        b.poll();
        return b;
    }

    private static Bitmap draw(CompanionBoard b) {
        Bitmap picture = Bitmap.createBitmap(W, H, Bitmap.Config.ARGB_8888);
        b.draw(new Canvas(picture));
        return picture;
    }

    static void save(CompanionBoard b, String name) throws Exception {
        try (FileOutputStream out = new FileOutputStream(new File(OUT, name + ".png"))) {
            draw(b).compress(Bitmap.CompressFormat.PNG, 100, out);
        }
    }

    /** Touches what the board last drew under this number (a tab's, or one of its HIT_ ones), wherever it stands. */
    private static void tap(CompanionBoard b, int id) {
        draw(b);
        for (int i = 0; i < b.hitCount; i++) {
            if (b.hitIds[i] == id) {
                long t = SystemClock.uptimeMillis();
                float x = b.hits[i].centerX(), y = b.hits[i].centerY();
                b.onTouchEvent(MotionEvent.obtain(t, t, MotionEvent.ACTION_DOWN, x, y, 0));
                b.onTouchEvent(MotionEvent.obtain(t, t + 40, MotionEvent.ACTION_UP, x, y, 0));
                return;
            }
        }
        throw new AssertionError("nothing to touch under " + id);
    }

    private static void later(int ms) { ShadowSystemClock.advanceBy(Duration.ofMillis(ms)); }

    /** The ship under way, so that it has a heading and a wake. */
    private static void sail(Fake f, CompanionBoard b, float x, float y, float dx, float dy, int steps) {
        for (int i = 0; i < steps; i++) {
            f.s.putFloat(MAP_X, x + dx * (i - steps)).putFloat(MAP_Y, y + dy * (i - steps));
            later(33);
            b.poll();
        }
    }

    private void pages(boolean night) throws Exception {
        String t = night ? "night-" : "paper-";
        save(board(new Fake().kind(KIND_TITLE, ""), night), t + "title");
        save(board(new Fake().kind(KIND_FIELD, "Lantern Isle").party(3).chartAt(12, 11, 420).localMap(), night),
                t + "map");
        save(board(new Fake().kind(KIND_FIELD, "Lantern Isle").party(4).chartAt(12, 11, 420), night), t + "town");
        Fake sky = new Fake().kind(KIND_SKY, "Pale Ocean").party(4).chartAt(12, 11, 420);
        CompanionBoard b = board(sky, night);
        sail(sky, b, 12, 11, 0.03f, -0.018f, 160);
        save(b, t + "sky");
        tap(b, CompanionBoard.HIT_CHART);
        save(b, t + "sky-course");
        Fake f = new Fake().kind(KIND_BATTLE, "Lantern Isle").party(4).foe(0, 1820, 2600, 0x80, 10, 5, 10, 15, 10, 10)
                .foe(1, 940, 940, 0, 20, 10, 10, 0, 10, 12);
        f.s.putInt(SPIRIT, 14).putInt(SPIRIT_MAX, 22).putInt(ROUND, 3);
        f.s.putInt(PARTY + MEMBER_SIZE + STATUS, 0x80 | 0x200).putInt(PARTY + 2 * MEMBER_SIZE + STATUS, 0x100000);
        b = board(f, night);
        draw(b);
        later(100);
        f.s.putInt(ENEMIES + ENEMY_HP, 1130); // a blow just landed
        b.poll();
        draw(b);
        later(90);
        save(b, t + "battle");
        f.foes = 0;
        for (int i = 0; i < 7; i++) {
            f.foe(i, 300 + 90 * i, 900, i == 2 ? 0x400 : 0, 10, i % 2 == 0 ? 15 : 5, 10, i == 3 ? 20 : 10, 10, 8);
        }
        save(board(f, night), t + "battle-many");
        Fake ship = new Fake().kind(KIND_SHIP_BATTLE, "").party(4);
        ship.s.putInt(SPIRIT, 18).putInt(SPIRIT_MAX, 30).putInt(SHIP_HP, 21400).putInt(SHIP_HP_MAX, 34000);
        ship.s.putInt(ENEMY_SHIP_HP, 8800).putInt(ENEMY_SHIP_HP_MAX, 42000);
        save(board(ship, night), t + "ships");
        Fake rest = new Fake().kind(KIND_FIELD, "Lantern Isle").party(4).chartAt(12, 11, 420).localMap();
        b = board(rest, night);
        tap(b, CompanionBoard.TAB_PARTY);
        save(b, t + "party");
        tap(b, CompanionBoard.TAB_ITEMS);
        tap(b, CompanionBoard.HIT_ITEM + 4 + 5 + 6 + 2); // the third item, after the weapons, armor, accessories
        save(b, t + "items");
        tap(b, CompanionBoard.TAB_JOURNAL);
        save(b, t + "journal");
        tap(b, CompanionBoard.TAB_SETTINGS);
        save(b, t + "settings");
    }

    @Test public void paper() throws Exception { pages(false); }

    @Test public void night() throws Exception { pages(true); }

    /** A room of a mod's with notes, a scene that dims, and a game with only one member and nothing found. */
    @Test public void corners() throws Exception {
        Fake f = new Fake().kind(KIND_FIELD, "The Lantern Tower").party(2);
        String[] lines = {"First floor", "The red lamp", "The blue lamp", "The sealed door"};
        for (int i = 0; i < lines.length; i++) {
            f.s.putInt(NOTES + i * NOTE_SIZE, i == 0 ? NOTE_HEADING : i == 1 ? NOTE_DONE : 2);
            Fake.text(f.s, NOTES + i * NOTE_SIZE + 4, lines[i], 28);
        }
        save(board(f, false), "corner-notes");
        Fake early = new Fake().kind(KIND_SKY, "Pale Ocean").party(1).chartAt(12, 11, 9);
        early.s.putInt(CREW, 0).putShort(CHAMS, (short) 0).putShort(ABIRIK_CHAMS, (short) 0).putShort(DISCOVERIES,
                (short) 0);
        CompanionBoard b = board(early, false);
        save(b, "corner-early-sky");
        tap(b, CompanionBoard.TAB_PARTY);
        save(b, "corner-early-party");
        tap(b, CompanionBoard.TAB_JOURNAL);
        save(b, "corner-early-journal");
        Fake scene = new Fake().kind(KIND_FIELD, "Lantern Isle").party(3).chartAt(12, 11, 420).localMap();
        b = board(scene, false);
        draw(b);
        scene.s.putInt(DECK, scene.s.getInt(DECK) & ~DECK_SAVE_READY | DECK_SCENE | DECK_FAST_ON);
        for (int i = 0; i < 20; i++) {
            later(80);
            b.poll();
            draw(b);
        }
        save(b, "corner-scene");
    }
}
