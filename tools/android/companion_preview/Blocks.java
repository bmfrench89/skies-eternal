package io.github.itsendymion.skieseternal;

import static io.github.itsendymion.skieseternal.CompanionState.*;

import static org.junit.Assert.assertEquals;
import static org.junit.Assert.assertFalse;
import static org.junit.Assert.assertNotNull;
import static org.junit.Assert.assertNull;
import static org.junit.Assert.assertTrue;

import android.graphics.Bitmap;

import org.junit.Test;
import org.junit.runner.RunWith;
import org.robolectric.RobolectricTestRunner;
import org.robolectric.annotation.Config;
import org.robolectric.annotation.GraphicsMode;

import java.io.File;
import java.io.IOException;
import java.nio.ByteBuffer;
import java.nio.file.Files;

/**
 * Reads what companion.c wrote of blocks.c's made-up game (preview.py --game) with the app's own CompanionState:
 * every value has to come out as the game's structures were filled. Then draws it.
 */
@RunWith(RobolectricTestRunner.class)
@Config(sdk = 34, manifest = Config.NONE)
@GraphicsMode(GraphicsMode.Mode.NATIVE)
public class Blocks {
    /** The files of one scene. */
    private static final class Taken implements CompanionState.Source {
        private final String scene;

        Taken(String scene) { this.scene = scene; }

        private static boolean read(ByteBuffer out, String name, int size) {
            try {
                byte[] bytes = Files.readAllBytes(new File(System.getProperty("preview.blocks"), name).toPath());
                assertEquals(name + "'s size", size, bytes.length);
                assertTrue(name + " fits the app's buffer", out.capacity() >= bytes.length);
                for (int i = 0; i < bytes.length; i++) {
                    out.put(i, bytes[i]);
                }
                return true;
            } catch (IOException e) {
                throw new AssertionError(e);
            }
        }

        @Override public boolean snapshot(ByteBuffer out) { return read(out, scene + ".snapshot", SIZE); }
        @Override public boolean chart(ByteBuffer out) { return read(out, "all.chart", CHART_SIZE); }
        @Override public boolean fieldMap(ByteBuffer out) { return false; }
        @Override public boolean pictures(ByteBuffer out) { return read(out, scene + ".pictures", PICTURES_WORDS * 4); }
        @Override public boolean book(ByteBuffer out) { return read(out, scene + ".book", BOOK_SIZE); }
        @Override public void command(int command) { }
    }

    private static CompanionState state(String scene) {
        CompanionState s = new CompanionState(new Taken(scene));
        assertTrue("the snapshot's mark and version", s.poll());
        assertTrue(s.have);
        return s;
    }

    /** blocks.c's name tag `n`: its portrait's quarters, in four inks. */
    private static void portrait(Bitmap b, int n) {
        assertNotNull(b);
        int[] inks = {0xFFFF0000, 0xFF00FF00, 0xFF0000FF, 0xFFFFFFFF};
        for (int i = 0; i < 4; i++) {
            assertEquals("tag " + n, inks[(i + n) & 3], b.getPixel(8 + 16 * (i & 1), 8 + 16 * (i >> 1)));
        }
    }

    private static void item(CompanionState s, int i, String name, int kind, int held, int inUse, String text) {
        Item item = s.items[i];
        assertEquals(name, item.name);
        assertEquals(name, kind, item.kind);
        assertEquals(name, held, item.held);
        assertEquals(name, inUse, item.inUse);
        assertEquals(name, text, item.text);
    }

    @Test public void town() throws Exception {
        CompanionState s = state("town");
        assertEquals(KIND_FIELD, s.kind());
        assertEquals("Valuan Battle Ship", s.text(PLACE, PLACE_LENGTH));
        assertEquals(48250, s.getInt(GOLD));
        assertEquals(3 * 3600 + 25 * 60 + 7, s.getInt(PLAY_TIME));
        String[] names = {"Vyse", "Aika", "Fina", "Gilder"};
        int[] who = {0, 1, 2, 5};
        assertEquals(4, s.members());
        for (int i = 0; i < 4; i++) {
            int at = s.member(i), d = s.detail(i);
            assertEquals(names[i], s.text(at, NAME));
            assertEquals(who[i], s.getShort(at + CHARACTER));
            assertEquals(20 + i, s.getShort(at + LEVEL));
            assertEquals(1000 - 200 * i, s.getShort(at + HP));
            assertEquals(1200, s.getShort(at + HP_MAX));
            assertEquals(5 + i, s.getShort(at + MP));
            assertEquals(20, s.getShort(at + MP_MAX));
            assertEquals(70000 + i, s.getInt(d + EXP));
            assertEquals(3000 + i, s.getInt(d + EXP_NEXT));
            for (int stat = POWER; stat <= DODGE; stat++) {
                assertEquals(100 * i + stat, s.stat(i, stat));
            }
            assertEquals("Blade " + i, s.text(d + WEAPON, GEAR_LENGTH));
            assertEquals("Coat " + i, s.text(d + ARMOR, GEAR_LENGTH));
            assertEquals(i == 2 ? "" : "Charm " + i, s.text(d + ACCESSORY, GEAR_LENGTH));
            assertEquals(i, s.getShort(d + WEAPON_ELEMENT));
        }
        assertEquals("Vyse the Tested", s.text(TITLE, PLACE_LENGTH));
        assertEquals(777, s.getInt(ENEMIES_DEFEATED));
        assertEquals(17, s.getShort(CHAMS));
        assertEquals(2, s.getShort(ABIRIK_CHAMS));
        assertEquals(44, s.getShort(DISCOVERIES));
        assertEquals(88, s.getShort(DISCOVERIES_ALL));
        for (int i = 0; i < CREW_COUNT; i++) {
            assertEquals("sailor " + i, i % 3 == 0, (s.getInt(CREW) >> i & 1) != 0);
            assertEquals("Sailor " + i, s.crewNames[i]);
        }
        assertFalse(s.deck(DECK_JAPANESE));
        assertEquals("the chart is there on foot", 1, s.getInt(MAP));
        for (int y = 0; y < SQUARES_H; y++) {
            for (int x = 0; x < SQUARES_W; x++) {
                assertEquals("square " + x + ", " + y, x < 10 && y < 8, s.explored(x, y));
            }
        }
        for (int i = 0; i < PLACE_COUNT; i++) { // the story hides three; the others show where the plane has them
            assertEquals("place " + i, i < 3 || i > 5, (s.getInt(PLACES_FOUND) >> i & 1) != 0);
        }
        assertEquals(106 / 16f, s.placeX[0], 0.001f);
        assertEquals(362 / 16f, s.placeY[0], 0.001f);
        assertTrue("not on the first plane", s.placeX[5] < 0);
        assertEquals("Pirate Isle", s.placeNames[0]);
        assertEquals("Hamachou Island", s.placeNames[PLACE_COUNT - 1]);
        assertEquals("Amber Reach", s.regionNames[5]);
        assertEquals(10, s.region(1, 16, 12));

        assertEquals(15, s.items.length);
        item(s, 0, "Blade 0", 0, 1, 1, "");
        item(s, 5, "Coat 1", 1, 2, 1, "");
        item(s, 10, "Charm 2", 2, 1, 0, "");
        item(s, 12, "Caf\u00E9 cr\u00E8me", 3, 12, 0, "Warm and sweet. For one ally.");
        item(s, 13, "Rope", 3, 99, 0, "");
        item(s, 14, "Long Gun", 5, 2, 1, "");
        for (int i = 0; i < CHARACTERS; i++) { // the disc's, before any battle
            if (i == 3) {
                assertNull("a model that is not on the disc", s.faces[i]);
            } else {
                portrait(s.faces[i], i);
            }
        }
        assertNull(s.foes[0]);
        Preview.save(Preview.board(new Taken("town"), false), "game-town");
    }

    @Test public void sky() throws Exception {
        CompanionState s = state("sky");
        assertEquals(KIND_SKY, s.kind());
        assertEquals(1, s.getInt(MAP));
        assertEquals(16.5f, s.getFloat(MAP_X), 0.001f);
        assertEquals(12.1875f, s.getFloat(MAP_Y), 0.001f);
        assertEquals(7, s.getFloat(ALTITUDE), 0.001f);
        assertEquals("Region", s.text(PLACE, PLACE_LENGTH));
        Preview.save(Preview.board(new Taken("sky"), false), "game-sky");
    }

    @Test public void battle() throws Exception {
        CompanionState s = state("battle");
        assertEquals(KIND_BATTLE, s.kind());
        assertEquals(4, s.getInt(ROUND));
        assertEquals(7, s.getInt(SPIRIT));
        assertEquals(21, s.getInt(SPIRIT_MAX));
        assertEquals(2, s.getInt(ENEMY_COUNT));
        assertTrue(s.enemyIs(0));
        assertFalse(s.enemyIs(1));
        assertTrue(s.enemyIs(2));
        assertEquals(504, s.getInt(s.enemy(0) + ENEMY_HP));
        assertEquals(800, s.getInt(s.enemy(0) + ENEMY_HP_MAX));
        assertEquals(16, s.now.get(s.enemy(2) + ENEMY_ELEMENTS + 2));
        assertEquals(0x80, s.getInt(s.member(1) + STATUS));
        assertEquals(503, s.getShort(s.member(3) + HP));
        assertEquals("who has fallen has no HP left", 0, s.getShort(s.member(2) + HP));
        assertEquals(800, s.getShort(s.member(2) + HP_MAX));
        assertEquals(0x100, s.getInt(s.member(2) + STATUS));
        for (int i = 0; i < 4; i++) {
            assertEquals(1 + i, s.getShort(s.member(i) + MP));
            assertEquals(20, s.getShort(s.member(i) + MP_MAX));
            assertEquals(5 - i, s.getShort(s.detail(i) + WEAPON_ELEMENT));
            assertEquals(600 + i, s.stat(i, QUICK));
            assertEquals(700 + i, s.stat(i, ATTACK));
            assertEquals(i == 0 ? "Blade 1" : "", s.text(s.detail(i) + WEAPON, GEAR_LENGTH));
        }
        item(s, 12, "Rope", 3, 98, 0, "");
        item(s, 13, "Long Gun", 5, 2, 1, "");
        assertEquals(14, s.items.length);
        portrait(s.foes[0], 4);
        assertNull(s.foes[1]);
        portrait(s.foes[2], 6);
        assertEquals("the name's bar", 0xFFFFFFFF, s.names[0].getPixel(39, 8));
        assertEquals(0, s.names[0].getPixel(41, 8));
        portrait(s.faces[1], 1);
        portrait(s.faces[5], 3); // the battle's own for Gilder, in slot 3, over the disc's
        portrait(s.faces[4], 4); // the disc's stays for one who does not fight
        Preview.save(Preview.board(new Taken("battle"), false), "game-battle");
    }

    @Test public void lostBattle() throws Exception {
        CompanionState s = state("lost");
        assertEquals(KIND_BATTLE, s.kind());
        assertEquals(4, s.getInt(ROUND));
        assertEquals(7, s.getInt(SPIRIT));
        assertEquals(2, s.getInt(ENEMY_COUNT));
        assertEquals(504, s.getInt(s.enemy(0) + ENEMY_HP));
        assertEquals(0, s.getShort(s.member(2) + HP));
        assertEquals(0x100, s.getInt(s.member(2) + STATUS));
        portrait(s.foes[2], 6);
    }
}
