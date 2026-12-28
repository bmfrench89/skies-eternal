package io.github.itsendymion.skieseternal;

import android.app.Activity;
import android.app.Presentation;
import android.content.Context;
import android.graphics.Bitmap;
import android.graphics.Canvas;
import android.graphics.Color;
import android.graphics.LinearGradient;
import android.graphics.Paint;
import android.graphics.RectF;
import android.graphics.Shader;
import android.graphics.Typeface;
import android.hardware.display.DisplayManager;
import android.os.Build;
import android.os.Bundle;
import android.os.Handler;
import android.os.Looper;
import android.util.Log;
import android.view.Display;
import android.view.HapticFeedbackConstants;
import android.view.MotionEvent;
import android.view.View;
import android.view.WindowInsets;
import android.view.WindowInsetsController;
import android.view.WindowManager;

import java.nio.ByteBuffer;
import java.nio.ByteOrder;
import java.nio.IntBuffer;
import java.nio.charset.StandardCharsets;

/**
 * The second screen's companion (fork feature): on a dual-screen handheld such as the AYN Thor,
 * the bottom display shows the party's HP and MP, where the party is, its gold, and in a battle
 * the Spirit gauge and the enemies' HP.
 *
 * <p>The game thread fills a snapshot once a frame (src/features/companion/companion.c, with
 * {@code --companion}); this reads it through {@link SkiesActivity#nativeReadCompanion} about
 * ten times a second. The offsets below are that file's SkiesCompanionSnapshot. The window never
 * takes focus, so the controller stays with the game, and it follows the display: shown while a
 * presentation display is on, gone when it goes, hidden while the game is in the background.
 */
final class CompanionPresentation {
    private static final String TAG = "skies::companion";

    // SkiesCompanionSnapshot (companion.c).
    static final int SIZE = 832;
    private static final int MAGIC = 0x53434B53; // "SKCS"
    private static final int VERSION = 8;
    private static final int FRAME = 12, MAIN_MODE = 16, KIND = 20, ROUTE = 24, LETTER = 28, GOLD = 32;
    private static final int SPIRIT = 36, SPIRIT_MAX = 40, ENEMY_COUNT = 44, PLACE = 48, PICTURES = 76, PARTY = 80,
            ENEMIES = 192;
    private static final int MEMBER_SIZE = 28, ENEMY_SIZE = 40;
    // The touch buttons (companion.c DECK_* and COMMAND_*).
    private static final int DECK = 512, FAST_SPEED = 516;
    private static final int SHIP_HP = 520, SHIP_HP_MAX = 524, ENEMY_SHIP_HP = 528, ENEMY_SHIP_HP_MAX = 532;
    // The world map (companion.c nativeReadCompanionMap): three planes of 28 x 24 cells, then
    // 16 region names of 28 bytes, one per cell state; the snapshot says the plane and the ship.
    private static final int MAP = 536, MAP_X = 540, MAP_Y = 544, MAP_STORY = 548;
    private static final int MAP_W = 28, MAP_H = 24, MAP_CELLS = 3 * MAP_W * MAP_H, MAP_NAME = 28;
    // On foot, the field's own map (companion.c nativeReadCompanionFieldMap): four words (count,
    // width, height, 0), then the bottom layer and the map as ARGB words; the snapshot places the
    // player, the way they face and the destination dot as fractions of the map's square.
    private static final int FIELD_MAP = 576, FIELD_W = 580, FIELD_H = 584, FIELD_FLAGS = 588, FIELD_X = 592,
            FIELD_Y = 596, FIELD_DX = 600, FIELD_DY = 604, FIELD_TX = 608, FIELD_TY = 612;
    // On foot, what a mod says of its room: a heading, or a thing to do with its mark.
    private static final int NOTES = 640, NOTE_SIZE = 32, NOTE_COUNT = 6;
    private static final int NOTE_HEADING = 1, NOTE_DONE = 3;
    private static final int FIELD_PLAYER = 1, FIELD_FACING = 2, FIELD_TARGET = 4;
    private static final int FIELD_MAP_MAX = 256;
    private static final int DECK_FAST_ON = 1, DECK_SAVE_ENABLED = 2, DECK_SAVE_READY = 4, DECK_ENCOUNTERS_ON = 8,
            DECK_SCENE = 16;
    /** How long a scene holds the player before the screen dims (a short dialogue doesn't flicker it). */
    private static final long DIM_AFTER_MS = 500;
    private static final int COMMAND_FAST_TOGGLE = 1, COMMAND_SAVE = 2, COMMAND_ENCOUNTERS_TOGGLE = 3;
    // The enemies' name pictures (companion.c nativeReadCompanionPictures): 8 of 96x16 ARGB words.
    private static final int PICTURE_W = 96, PICTURE_H = 16, PICTURE_WORDS = PICTURE_W * PICTURE_H;
    // The six elements (Moon Stone colours), in the game's order.
    private static final int[] ELEMENT_COLORS = {
            Color.rgb(70, 200, 90), Color.rgb(235, 70, 60), Color.rgb(170, 90, 230),
            Color.rgb(60, 140, 245), Color.rgb(240, 210, 60), Color.rgb(205, 210, 220)};
    private static final int KIND_NONE = 0, KIND_TITLE = 1, KIND_FIELD = 2, KIND_SKY = 3, KIND_BATTLE = 4,
            KIND_SHIP_BATTLE = 5, KIND_ENDING = 6;

    private static CompanionPresentation instance;

    private final Activity activity;
    private final DisplayManager displays;
    private final Handler handler = new Handler(Looper.getMainLooper());
    private Shown shown;
    private boolean resumed = true;

    private final DisplayManager.DisplayListener listener = new DisplayManager.DisplayListener() {
        @Override public void onDisplayAdded(int id) { sync(); }
        @Override public void onDisplayRemoved(int id) { sync(); }
        @Override public void onDisplayChanged(int id) { sync(); }
    };

    private CompanionPresentation(Activity activity) {
        this.activity = activity;
        this.displays = (DisplayManager) activity.getSystemService(Context.DISPLAY_SERVICE);
    }

    /** Starts the companion (UI thread); later calls do nothing. */
    static void start(Activity activity) {
        if (instance != null) {
            return;
        }
        instance = new CompanionPresentation(activity);
        instance.displays.registerDisplayListener(instance.listener, instance.handler);
        instance.sync();
    }

    /** The activity's onPause and onResume: the companion shows only while the game does. */
    static void setResumed(boolean resumed) {
        if (instance != null) {
            instance.resumed = resumed;
            instance.sync();
        }
    }

    /** A presentation display that is on: an internal one first (the Thor's "Screen-2"). */
    private Display pick() {
        Display found = null;
        for (Display d : displays.getDisplays(DisplayManager.DISPLAY_CATEGORY_PRESENTATION)) {
            if (d.getDisplayId() == Display.DEFAULT_DISPLAY || d.getState() != Display.STATE_ON) {
                continue;
            }
            if (found == null || "Screen-2".equals(d.getName())) {
                found = d;
            }
        }
        return found;
    }

    private void sync() {
        Display target = resumed && !activity.isFinishing() ? pick() : null;
        if (shown != null && (target == null || shown.getDisplay().getDisplayId() != target.getDisplayId())) {
            shown.dismiss();
            shown = null;
        }
        if (target != null && shown == null) {
            try {
                shown = new Shown(activity, target);
                shown.show();
                Log.i(TAG, "showing on display " + target.getDisplayId() + " (" + target.getName() + ")");
            } catch (WindowManager.InvalidDisplayException e) {
                Log.w(TAG, "display " + target.getDisplayId() + " went away: " + e);
                shown = null;
            }
        }
    }

    /** The presentation: one view, redrawn when the snapshot changes. */
    private static final class Shown extends Presentation {
        Shown(Context context, Display display) {
            super(context, display);
        }

        @Override
        protected void onCreate(Bundle savedInstanceState) {
            super.onCreate(savedInstanceState);
            getWindow().addFlags(WindowManager.LayoutParams.FLAG_NOT_FOCUSABLE
                    | WindowManager.LayoutParams.FLAG_NOT_TOUCH_MODAL
                    | WindowManager.LayoutParams.FLAG_KEEP_SCREEN_ON);
            setContentView(new Board(getContext()));
            if (Build.VERSION.SDK_INT >= Build.VERSION_CODES.R) {
                WindowInsetsController insets = getWindow().getInsetsController();
                if (insets != null) {
                    insets.hide(WindowInsets.Type.systemBars());
                    insets.setSystemBarsBehavior(WindowInsetsController.BEHAVIOR_SHOW_TRANSIENT_BARS_BY_SWIPE);
                }
            }
        }
    }

    /** Draws the snapshot. */
    private static final class Board extends View {
        private final ByteBuffer buffer = ByteBuffer.allocateDirect(SIZE).order(ByteOrder.LITTLE_ENDIAN);
        private final Handler handler = new Handler(Looper.getMainLooper());
        private final Paint fill = new Paint(Paint.ANTI_ALIAS_FLAG);
        private final Paint text = new Paint(Paint.ANTI_ALIAS_FLAG);
        private final RectF box = new RectF();
        private final ByteBuffer pictureBuffer =
                ByteBuffer.allocateDirect((8 * PICTURE_WORDS + 1) * 4).order(ByteOrder.nativeOrder());
        private final Bitmap[] pictures = new Bitmap[8];
        private final int[] pixels = new int[PICTURE_WORDS];
        private final Paint pixelated = new Paint(); // no filtering: the names stay crisp
        private final RectF pictureBox = new RectF();
        private boolean have;
        private final ByteBuffer mapBuffer =
                ByteBuffer.allocateDirect(MAP_CELLS + 16 * MAP_NAME).order(ByteOrder.nativeOrder());
        private final byte[] cells = new byte[MAP_CELLS];
        private final String[] regionNames = new String[16];
        private boolean mapRead;
        // The ship's heading on the map, from how it moves (the game's own angle is in its world's
        // axes, which the map mirrors): a smoothed direction, kept while the ship stands still.
        private final ByteBuffer fieldBuffer =
                ByteBuffer.allocateDirect((4 + 2 * FIELD_MAP_MAX * FIELD_MAP_MAX) * 4).order(ByteOrder.nativeOrder());
        private Bitmap fieldMap;          // the two layers, the map over the bottom one
        private int fieldMapCount;        // the snapshot's field_map it was made from, 0 none
        private int[] fieldPixels = new int[0];
        private final Paint smooth = new Paint(Paint.FILTER_BITMAP_FLAG);
        private final RectF fieldBox = new RectF();
        private float lastShipX = Float.NaN, lastShipY, headingX, headingY;
        private int stillPolls; // polls since the ship last moved at speed
        private int lastShipFrame;
        private final android.graphics.Path arrow = new android.graphics.Path();
        private long sceneSince; // uptime when DECK_SCENE was first seen, 0 while the player is free
        private int lastFrame = -1;
        private int lastPictures = -1;
        // The touch buttons, as last drawn: their boxes and commands.
        private final RectF[] buttons = {new RectF(), new RectF(), new RectF()};
        private final int[] buttonCommands = {COMMAND_FAST_TOGGLE, COMMAND_SAVE, COMMAND_ENCOUNTERS_TOGGLE};
        private final boolean[] buttonLive = new boolean[3];
        private int pressed = -1;

        private final Runnable poll = new Runnable() {
            @Override
            public void run() {
                if (SkiesActivity.nativeReadCompanion(buffer) && buffer.getInt(0) == MAGIC
                        && buffer.getInt(4) == VERSION) {
                    int frame = buffer.getInt(FRAME);
                    int count = buffer.getInt(PICTURES);
                    if (!mapRead && buffer.getInt(KIND) == KIND_SKY && buffer.getInt(MAP) >= 0) {
                        mapRead = readMap();
                    }
                    followShip();
                    if (count != lastPictures && readPictures(count)) {
                        lastPictures = count;
                        invalidate();
                    }
                    int field = buffer.getInt(KIND) == KIND_FIELD ? buffer.getInt(FIELD_MAP) : 0;
                    if (field != 0 && field != fieldMapCount && readFieldMap(field)) {
                        invalidate();
                    }
                    if (!have || frame != lastFrame) {
                        have = true;
                        lastFrame = frame;
                        invalidate();
                    }
                }
                // A map's marker moves with the player: follow it more often while one is shown.
                int kind = buffer.getInt(KIND);
                boolean moving = (kind == KIND_FIELD && buffer.getInt(FIELD_MAP) != 0)
                        || (kind == KIND_SKY && buffer.getInt(MAP) >= 0);
                handler.postDelayed(this, moving ? 50 : 100);
            }
        };

        Board(Context context) {
            super(context);
            text.setTypeface(Typeface.create(Typeface.SANS_SERIF, Typeface.BOLD));
            pixelated.setFilterBitmap(false); // on by default since Android 9
        }

        @Override
        protected void onAttachedToWindow() {
            super.onAttachedToWindow();
            handler.post(poll);
        }

        @Override
        protected void onDetachedFromWindow() {
            handler.removeCallbacks(poll);
            super.onDetachedFromWindow();
        }

        /** Takes the world map's cells and region names (they never change); false if not read yet. */
        private boolean readMap() {
            if (!SkiesActivity.nativeReadCompanionMap(mapBuffer)) {
                return false;
            }
            mapBuffer.position(0);
            mapBuffer.get(cells, 0, MAP_CELLS);
            byte[] name = new byte[MAP_NAME];
            for (int i = 0; i < 16; i++) {
                mapBuffer.position(MAP_CELLS + i * MAP_NAME);
                mapBuffer.get(name);
                int end = 0;
                while (end < MAP_NAME && name[end] != 0) {
                    end++;
                }
                regionNames[i] = new String(name, 0, end, StandardCharsets.US_ASCII);
            }
            mapBuffer.position(0);
            return true;
        }

        /** Updates the ship's heading from its last move on the map; forgets it off the map. */
        private void followShip() {
            if (buffer.getInt(KIND) != KIND_SKY || buffer.getInt(MAP) < 0) {
                lastShipX = Float.NaN;
                headingX = headingY = 0;
                return;
            }
            float x = buffer.getFloat(MAP_X), y = buffer.getFloat(MAP_Y);
            int frame = buffer.getInt(FRAME);
            if (!Float.isNaN(lastShipX) && frame == lastShipFrame) {
                return; // the same picture as last time
            }
            if (!Float.isNaN(lastShipX)) {
                float dx = x - lastShipX, dy = y - lastShipY;
                float step = (float) Math.hypot(dx, dy);
                int frames = Math.max(1, frame - lastShipFrame);
                if (step > 0.5f) {
                    headingX = headingY = 0; // a jump (a warp, a new plane): no heading until it moves
                } else if (step / frames > 0.004f) { // under way: about 0.008 cells a frame; a slide along rocks is slower
                    headingX = headingX * 0.6f + dx / step * 0.4f; // each move counts as a direction
                    headingY = headingY * 0.6f + dy / step * 0.4f;
                    stillPolls = 0;
                } else if (++stillPolls >= 10) {
                    headingX = headingY = 0; // stopped for a second: the arrow goes
                }
            }
            lastShipX = x;
            lastShipY = y;
            lastShipFrame = frame;
        }

        /** A cell's state as the game reads it at this point of the story (worldmap_cell_state_at). */
        private int cellState(int plane, int x, int y, boolean story) {
            int v = cells[plane * MAP_W * MAP_H + y * MAP_W + x] & 0xFF;
            if (!story && v == 7) {
                return 0;
            }
            if (story && v == 11) {
                return 7;
            }
            return v & 15;
        }

        /** A region's colour: hues a golden angle apart, so that states next in number differ. */
        private int regionColor(int state, boolean here) {
            float hue = (state * 137.508f + 10f) % 360f;
            float value = (state & 1) == 0 ? 0.42f : 0.34f;
            return Color.HSVToColor(here ? 255 : 210, new float[] {hue, here ? 0.6f : 0.5f, here ? 0.78f : value});
        }

        /** The world map's regions in the box, the ship's own lit, and the ship as a dot. */
        private void drawMap(Canvas canvas, float left, float top, float right, float bottom, float u) {
            final int plane = buffer.getInt(MAP);
            final boolean story = buffer.getInt(MAP_STORY) != 0;
            final float cell = Math.min((right - left) / MAP_W, (bottom - top) / MAP_H);
            final float x0 = left + ((right - left) - cell * MAP_W) / 2;
            final float y0 = top;
            final float shipX = buffer.getFloat(MAP_X), shipY = buffer.getFloat(MAP_Y);
            final int hereX = Math.max(0, Math.min(MAP_W - 1, (int) shipX));
            final int hereY = Math.max(0, Math.min(MAP_H - 1, (int) shipY));
            final int here = cellState(plane, hereX, hereY, story);
            final float[] sumX = new float[16], sumY = new float[16];
            final int[] count = new int[16];
            for (int y = 0; y < MAP_H; y++) {
                for (int x = 0; x < MAP_W; x++) {
                    int state = cellState(plane, x, y, story);
                    fill.setColor(regionColor(state, state == here));
                    canvas.drawRect(x0 + x * cell, y0 + y * cell, x0 + (x + 1) * cell + 0.5f, y0 + (y + 1) * cell + 0.5f,
                            fill);
                    sumX[state] += x + 0.5f;
                    sumY[state] += y + 0.5f;
                    count[state]++;
                }
            }
            // Each region's name at the middle of its cells.
            text.setTextAlign(Paint.Align.CENTER);
            text.setTextSize(24 * u);
            for (int state = 0; state < 16; state++) {
                if (count[state] < 4 || regionNames[state] == null || regionNames[state].isEmpty()) {
                    continue;
                }
                float cx = x0 + sumX[state] / count[state] * cell;
                float cy = y0 + sumY[state] / count[state] * cell + 8 * u;
                text.setColor(Color.argb(200, 0, 0, 0));
                canvas.drawText(regionNames[state], cx + 2 * u, cy + 2 * u, text);
                text.setColor(state == here ? Color.WHITE : Color.argb(210, 230, 235, 245));
                canvas.drawText(regionNames[state], cx, cy, text);
            }
            text.setTextAlign(Paint.Align.LEFT);
            // The ship: a dot, and an arrow the way it's going once it has moved.
            float sx = x0 + shipX * cell, sy = y0 + shipY * cell;
            float length = (float) Math.hypot(headingX, headingY);
            if (length > 0.01f) {
                float dx = headingX / length, dy = headingY / length;
                arrow.reset();
                arrow.moveTo(sx + dx * 26 * u, sy + dy * 26 * u);
                arrow.lineTo(sx - dy * 10 * u, sy + dx * 10 * u);
                arrow.lineTo(sx + dy * 10 * u, sy - dx * 10 * u);
                arrow.close();
                fill.setColor(Color.rgb(10, 16, 30));
                canvas.drawCircle(sx + dx * 8 * u, sy + dy * 8 * u, 19 * u, fill);
                fill.setColor(Color.rgb(255, 220, 90));
                canvas.drawPath(arrow, fill);
            }
            fill.setColor(Color.rgb(10, 16, 30));
            canvas.drawCircle(sx, sy, 13 * u, fill);
            fill.setColor(Color.rgb(255, 220, 90));
            canvas.drawCircle(sx, sy, 9 * u, fill);
        }

        /** Takes the field map's layers for snapshot count `count`, the map drawn over the bottom layer;
         *  false to try again later. */
        private boolean readFieldMap(int count) {
            if (!SkiesActivity.nativeReadCompanionFieldMap(fieldBuffer)) {
                return false;
            }
            IntBuffer words = fieldBuffer.asIntBuffer();
            int w = words.get(1), h = words.get(2);
            if (words.get(0) != count || w <= 0 || h <= 0 || w > FIELD_MAP_MAX || h > FIELD_MAP_MAX) {
                return false; // changed again since the snapshot: the next poll takes both
            }
            if (fieldPixels.length != w * h) {
                fieldPixels = new int[w * h];
            }
            if (fieldMap == null || fieldMap.getWidth() != w || fieldMap.getHeight() != h) {
                fieldMap = Bitmap.createBitmap(w, h, Bitmap.Config.ARGB_8888);
            }
            words.position(4);
            words.get(fieldPixels, 0, w * h);
            fieldMap.setPixels(fieldPixels, 0, w, 0, 0, w, h);
            words.get(fieldPixels, 0, w * h);
            Bitmap top = Bitmap.createBitmap(fieldPixels, w, h, Bitmap.Config.ARGB_8888);
            new Canvas(fieldMap).drawBitmap(top, 0, 0, null); // src-over, as the game draws its layers
            top.recycle();
            fieldMapCount = count;
            return true;
        }

        /** The field's own map in the box, square, with the player's marker and the destination dot. */
        private void drawFieldMap(Canvas canvas, float left, float top, float right, float bottom, float u) {
            final float size = Math.min(right - left, bottom - top);
            if (size < 120 * u) {
                return;
            }
            final float x0 = left + ((right - left) - size) / 2, y0 = top;
            fieldBox.set(x0 - 8 * u, y0 - 8 * u, x0 + size + 8 * u, y0 + size + 8 * u);
            fill.setColor(Color.argb(200, 4, 8, 18));
            canvas.drawRoundRect(fieldBox, 18 * u, 18 * u, fill);
            fieldBox.set(x0, y0, x0 + size, y0 + size);
            canvas.drawBitmap(fieldMap, null, fieldBox, smooth);
            final int flags = buffer.getInt(FIELD_FLAGS);
            if ((flags & FIELD_TARGET) != 0) {
                float tx = x0 + clamp01(buffer.getFloat(FIELD_TX)) * size;
                float ty = y0 + clamp01(buffer.getFloat(FIELD_TY)) * size;
                fill.setColor(Color.rgb(10, 16, 30));
                canvas.drawCircle(tx, ty, 14 * u, fill);
                fill.setColor(Color.rgb(255, 90, 110));
                canvas.drawCircle(tx, ty, 10 * u, fill);
            }
            if ((flags & FIELD_PLAYER) == 0) {
                return;
            }
            float px = x0 + clamp01(buffer.getFloat(FIELD_X)) * size;
            float py = y0 + clamp01(buffer.getFloat(FIELD_Y)) * size;
            if ((flags & FIELD_FACING) != 0) {
                float dx = buffer.getFloat(FIELD_DX), dy = buffer.getFloat(FIELD_DY);
                arrow.reset();
                arrow.moveTo(px + dx * 26 * u, py + dy * 26 * u);
                arrow.lineTo(px - dy * 10 * u, py + dx * 10 * u);
                arrow.lineTo(px + dy * 10 * u, py - dx * 10 * u);
                arrow.close();
                fill.setColor(Color.rgb(10, 16, 30));
                canvas.drawCircle(px + dx * 8 * u, py + dy * 8 * u, 19 * u, fill);
                fill.setColor(Color.rgb(255, 220, 90));
                canvas.drawPath(arrow, fill);
            }
            fill.setColor(Color.rgb(10, 16, 30));
            canvas.drawCircle(px, py, 13 * u, fill);
            fill.setColor(Color.rgb(255, 220, 90));
            canvas.drawCircle(px, py, 9 * u, fill);
        }

        private static float clamp01(float v) {
            return v < 0 ? 0 : v > 1 ? 1 : v;
        }

        /** Takes the name pictures for snapshot count `count`; false to try again later. */
        private boolean readPictures(int count) {
            if (!SkiesActivity.nativeReadCompanionPictures(pictureBuffer)) {
                return false;
            }
            IntBuffer words = pictureBuffer.asIntBuffer();
            if (words.get(8 * PICTURE_WORDS) != count) {
                return false; // changed again since the snapshot: the next poll takes both
            }
            for (int i = 0; i < 8; i++) {
                words.position(i * PICTURE_WORDS);
                words.get(pixels, 0, PICTURE_WORDS);
                if (pictures[i] == null) {
                    pictures[i] = Bitmap.createBitmap(PICTURE_W, PICTURE_H, Bitmap.Config.ARGB_8888);
                }
                pictures[i].setPixels(pixels, 0, PICTURE_W, 0, 0, PICTURE_W, PICTURE_H);
            }
            return true;
        }

        private String string(int at, int length) {
            byte[] bytes = new byte[length];
            for (int i = 0; i < length; i++) {
                bytes[i] = buffer.get(at + i);
            }
            int end = 0;
            while (end < length && bytes[end] != 0) {
                end++;
            }
            return new String(bytes, 0, end, StandardCharsets.US_ASCII);
        }

        @Override
        protected void onDraw(Canvas canvas) {
            final float w = getWidth();
            final float h = getHeight();
            final float u = Math.min(w, h) / 1080f; // 1 at the Thor's 1080-wide bottom screen
            fill.setShader(new LinearGradient(0, 0, 0, h, Color.rgb(14, 32, 64), Color.rgb(6, 12, 26),
                    Shader.TileMode.CLAMP));
            canvas.drawRect(0, 0, w, h, fill);
            fill.setShader(null);
            if (!have) {
                return;
            }
            final int kind = buffer.getInt(KIND);
            final float pad = 36 * u;
            float y = pad;
            final float deckTop = deck(canvas, kind, pad, w, h, u);

            // The header: what the game is doing, where, and the gold.
            String mode;
            switch (kind) {
                case KIND_TITLE: mode = "Title"; break;
                case KIND_FIELD: mode = "On foot"; break;
                case KIND_SKY: mode = "In the skies"; break;
                case KIND_BATTLE: mode = "Battle"; break;
                case KIND_SHIP_BATTLE: mode = "Ship battle"; break;
                case KIND_ENDING: mode = "Ending"; break;
                default: mode = ""; break;
            }
            text.setColor(Color.rgb(242, 196, 90));
            text.setTextSize(40 * u);
            canvas.drawText(mode.toUpperCase(), pad, y + 40 * u, text);
            if (kind != KIND_NONE && kind != KIND_TITLE) {
                String gold = String.format("%,d G", buffer.getInt(GOLD));
                text.setTextAlign(Paint.Align.RIGHT);
                canvas.drawText(gold, w - pad, y + 40 * u, text);
                text.setTextAlign(Paint.Align.LEFT);
            }
            y += 60 * u;
            String place = string(PLACE, 28);
            int route = buffer.getInt(ROUTE);
            int letter = buffer.getInt(LETTER);
            if (place.isEmpty() && (kind == KIND_FIELD || kind == KIND_SKY)) {
                place = "Area " + route + (letter > 32 && letter < 127 ? String.valueOf((char) letter) : "");
            }
            text.setColor(Color.WHITE);
            text.setTextSize(64 * u);
            if (!place.isEmpty()) {
                canvas.drawText(place, pad, y + 64 * u, text);
            } else if (kind == KIND_NONE || kind == KIND_TITLE) {
                text.setColor(Color.argb(120, 255, 255, 255));
                canvas.drawText("Skies Eternal", pad, y + 64 * u, text);
            }
            y += 100 * u;

            // The party: cards, or one line each in a battle or when four don't fit above the buttons.
            int members = 0;
            for (int i = 0; i < 4; i++) {
                members += buffer.getShort(PARTY + i * MEMBER_SIZE + 22) >= 0 ? 1 : 0;
            }
            final boolean map = kind == KIND_SKY && mapRead && buffer.getInt(MAP) >= 0;
            final boolean field = kind == KIND_FIELD && buffer.getInt(FIELD_MAP) != 0 && fieldMap != null
                    && fieldMapCount != 0;
            final boolean notes = kind == KIND_FIELD && !field && buffer.getInt(NOTES) != 0;
            final boolean rows = kind == KIND_BATTLE || kind == KIND_SHIP_BATTLE || map || field || notes
                    || y + members * 208 * u > deckTop;
            if (field && w >= h) {
                // On foot with a map, on a screen wider than tall: the party in a column on the left,
                // the map as large as fits on the right.
                final float top = y + 16 * u;
                final float size = Math.min(deckTop - 32 * u - top, w - 2 * pad - 440 * u);
                final float mapLeft = w - pad - size;
                float column = top;
                for (int i = 0; i < 4; i++) {
                    int at = PARTY + i * MEMBER_SIZE;
                    if (buffer.getShort(at + 22) >= 0 && column + 124 * u <= deckTop - 24 * u) {
                        column = memberSide(canvas, at, pad, column, mapLeft - 32 * u, u) + 14 * u;
                    }
                }
                drawFieldMap(canvas, mapLeft, top + 8 * u, w - pad, top + 8 * u + size, u);
                dimForScene(canvas, w, deckTop, u);
                return;
            }
            boolean any = false;
            for (int i = 0; i < 4; i++) {
                int at = PARTY + i * MEMBER_SIZE;
                if (buffer.getShort(at + 22) < 0) {
                    continue;
                }
                any = true;
                y = rows ? memberRow(canvas, at, pad, y, w - pad, u) + 10 * u
                        : member(canvas, at, pad, y, w - pad, u) + 18 * u;
            }

            // A battle: the Spirit gauge and the enemies.
            if (kind == KIND_BATTLE) {
                int spirit = buffer.getInt(SPIRIT);
                int spiritMax = buffer.getInt(SPIRIT_MAX);
                y += 12 * u;
                y = bar(canvas, "Spirit", spirit, spiritMax, Color.rgb(255, 170, 40), pad, y, w - pad, u, 40) + 24 * u;
                int count = buffer.getInt(ENEMY_COUNT);
                if (count > 0) {
                    text.setColor(Color.rgb(242, 196, 90));
                    text.setTextSize(36 * u);
                    canvas.drawText("ENEMIES", pad, y + 36 * u, text);
                    y += 52 * u;
                    for (int i = 0; i < 8 && y < deckTop - 60 * u; i++) {
                        int at = ENEMIES + i * ENEMY_SIZE;
                        if (buffer.getInt(at + 36) == 0) {
                            continue;
                        }
                        y = enemyRow(canvas, at, i, pad, y, w - pad, u) + 12 * u;
                    }
                }
            } else if (kind == KIND_SHIP_BATTLE) {
                // A ship battle: the crew's spirit and both ships' HP, as the game's screen shows them.
                y += 12 * u;
                y = bar(canvas, "Spirit", buffer.getInt(SPIRIT), buffer.getInt(SPIRIT_MAX), Color.rgb(255, 170, 40),
                        pad, y, w - pad, u, 40) + 30 * u;
                y = bar(canvas, "Ship", buffer.getInt(SHIP_HP), buffer.getInt(SHIP_HP_MAX), Color.rgb(90, 210, 200),
                        pad, y, w - pad, u, 40) + 24 * u;
                bar(canvas, "Enemy", buffer.getInt(ENEMY_SHIP_HP), buffer.getInt(ENEMY_SHIP_HP_MAX),
                        Color.rgb(220, 70, 70), pad, y, w - pad, u, 40);
            } else if (map) {
                // In the skies: the world map's regions and where the ship is.
                drawMap(canvas, pad, y + 16 * u, w - pad, deckTop - 24 * u, u);
            } else if (field) {
                // On foot: the field's own map, as far as the player has explored it.
                drawFieldMap(canvas, pad, y + 24 * u, w - pad, deckTop - 32 * u, u);
            } else if (notes) {
                // On foot in a mod's room without a map: what the mod says of it.
                drawNotes(canvas, pad, y + 30 * u, deckTop - 24 * u, u);
            } else if (!any && kind != KIND_NONE && kind != KIND_TITLE) {
                text.setColor(Color.argb(140, 255, 255, 255));
                text.setTextSize(40 * u);
                canvas.drawText("No party yet", pad, y + 40 * u, text);
            }

            dimForScene(canvas, w, deckTop, u);
        }

        /**
         * A mod's notes on its room: headings in gold, things to do with a ring that fills once they are done.
         * They are drawn smaller when they would not all fit.
         */
        private void drawNotes(Canvas canvas, float left, float top, float bottom, float u) {
            float needed = 0;
            for (int i = 0; i < NOTE_COUNT && buffer.getInt(NOTES + i * NOTE_SIZE) != 0; i++) {
                needed += buffer.getInt(NOTES + i * NOTE_SIZE) == NOTE_HEADING ? 72 : 68;
            }
            final float v = Math.min(u, (bottom - top) / Math.max(needed, 1));
            float y = top;
            for (int i = 0; i < NOTE_COUNT; i++) {
                final int at = NOTES + i * NOTE_SIZE;
                final int mark = buffer.getInt(at);
                if (mark == 0) {
                    break;
                }
                final String line = string(at + 4, 28);
                if (mark == NOTE_HEADING) {
                    text.setColor(Color.rgb(242, 196, 90));
                    text.setTextSize(44 * v);
                    canvas.drawText(line, left, y + 44 * v, text);
                    y += 72 * v;
                    continue;
                }
                final float cx = left + 24 * v, cy = y + 29 * v;
                fill.setColor(mark == NOTE_DONE ? Color.rgb(242, 196, 90) : Color.argb(120, 190, 210, 240));
                canvas.drawCircle(cx, cy, 17 * v, fill);
                if (mark != NOTE_DONE) {
                    fill.setColor(Color.rgb(11, 24, 48));
                    canvas.drawCircle(cx, cy, 12 * v, fill);
                }
                text.setColor(mark == NOTE_DONE ? Color.WHITE : Color.rgb(170, 190, 220));
                text.setTextSize(42 * v);
                canvas.drawText(line, left + 64 * v, y + 44 * v, text);
                y += 68 * v;
            }
        }

        /** A cutscene, a dialogue or a menu holds the player: everything above the buttons dims. */
        private void dimForScene(Canvas canvas, float w, float deckTop, float u) {
            final boolean scene = (buffer.getInt(DECK) & DECK_SCENE) != 0;
            final long now = android.os.SystemClock.uptimeMillis();
            if (!scene) {
                sceneSince = 0;
            } else if (sceneSince == 0) {
                sceneSince = now;
            }
            if (scene && now - sceneSince >= DIM_AFTER_MS) {
                fill.setColor(Color.argb(150, 6, 12, 26));
                canvas.drawRect(0, 0, w, deckTop - 10 * u, fill);
            }
        }

        /** A party member for a narrow column: name and HP on one line, the HP bar, then MP. Returns its bottom. */
        private float memberSide(Canvas canvas, int at, float left, float top, float right, float u) {
            final float height = 124 * u;
            final float inner = 18 * u;
            box.set(left, top, right, top + height);
            fill.setColor(Color.argb(70, 120, 170, 255));
            canvas.drawRoundRect(box, 16 * u, 16 * u, fill);
            int hp = buffer.getShort(at + 12), hpMax = buffer.getShort(at + 14);
            int mp = buffer.getShort(at + 16), mpMax = buffer.getShort(at + 18);
            text.setColor(Color.WHITE);
            text.setTextSize(36 * u);
            canvas.drawText(string(at, 12), left + inner, top + 44 * u, text);
            text.setTextAlign(Paint.Align.RIGHT);
            text.setTextSize(30 * u);
            canvas.drawText(hp + " / " + hpMax, right - inner, top + 42 * u, text);
            gauge(left + inner, top + 58 * u, right - inner, top + 80 * u, hp, hpMax, Color.rgb(90, 210, 120), canvas,
                    u);
            gauge(left + inner, top + 94 * u, right - inner - 110 * u, top + 104 * u, mp, mpMax,
                    Color.rgb(90, 150, 255), canvas, u);
            text.setColor(Color.rgb(150, 190, 255));
            text.setTextSize(26 * u);
            canvas.drawText("MP " + mp, right - inner, top + 108 * u, text);
            text.setTextAlign(Paint.Align.LEFT);
            return top + height;
        }

        /** A party member's card: name and level, then HP and MP bars. Returns its bottom. */
        private float member(Canvas canvas, int at, float left, float top, float right, float u) {
            final float height = 190 * u;
            box.set(left, top, right, top + height);
            fill.setColor(Color.argb(70, 120, 170, 255));
            canvas.drawRoundRect(box, 22 * u, 22 * u, fill);
            final float inner = 26 * u;
            text.setColor(Color.WHITE);
            text.setTextSize(48 * u);
            String name = string(at, 12);
            canvas.drawText(name, left + inner, top + 62 * u, text);
            text.setTextSize(34 * u);
            text.setColor(Color.rgb(190, 210, 240));
            text.setTextAlign(Paint.Align.RIGHT);
            String level = "Lv " + buffer.getShort(at + 20);
            long status = buffer.getInt(at + 24) & 0xFFFFFFFFL;
            canvas.drawText(level, right - inner, top + 58 * u, text);
            text.setTextAlign(Paint.Align.LEFT);
            float y = top + 82 * u;
            y = bar(canvas, "HP", buffer.getShort(at + 12), buffer.getShort(at + 14), Color.rgb(90, 210, 120),
                    left + inner, y, right - inner, u, 28) + 8 * u;
            bar(canvas, "MP", buffer.getShort(at + 16), buffer.getShort(at + 18), Color.rgb(90, 150, 255),
                    left + inner, y, right - inner, u, 28);
            if (status != 0 && (status & ~1L) != 0) {
                fill.setColor(Color.rgb(200, 120, 255));
                canvas.drawCircle(right - inner - 140 * u, top + 46 * u, 10 * u, fill);
            }
            return top + height;
        }

        /** The touch buttons along the bottom; returns their top. */
        private float deck(Canvas canvas, int kind, float pad, float w, float h, float u) {
            final float height = 120 * u, gap = 20 * u;
            final float top = h - pad - height;
            final float width = (w - 2 * pad - 2 * gap) / 3;
            final int deck = buffer.getInt(DECK);
            final boolean playing = kind != KIND_NONE && kind != KIND_TITLE;
            String[] labels = {
                    "Fast " + buffer.getInt(FAST_SPEED) + "x",
                    "Save",
                    "Battles"};
            String[] states = {
                    (deck & DECK_FAST_ON) != 0 ? "ON" : "off",
                    (deck & DECK_SAVE_ENABLED) == 0 ? "turned off" : (deck & DECK_SAVE_READY) != 0 ? "now" : "not here",
                    (deck & DECK_ENCOUNTERS_ON) != 0 ? "on" : "OFF"};
            boolean[] lit = {
                    (deck & DECK_FAST_ON) != 0,
                    (deck & DECK_SAVE_READY) != 0,
                    (deck & DECK_ENCOUNTERS_ON) == 0};
            buttonLive[0] = playing;
            buttonLive[1] = playing && (deck & DECK_SAVE_READY) != 0;
            buttonLive[2] = playing;
            for (int i = 0; i < 3; i++) {
                float left = pad + i * (width + gap);
                buttons[i].set(left, top, left + width, top + height);
                int base = lit[i] ? Color.rgb(242, 196, 90) : Color.rgb(60, 90, 140);
                fill.setColor(buttonLive[i] ? (pressed == i ? Color.WHITE : base) : Color.argb(60, 120, 140, 170));
                canvas.drawRoundRect(buttons[i], 24 * u, 24 * u, fill);
                text.setTextAlign(Paint.Align.CENTER);
                text.setColor(buttonLive[i] && (lit[i] || pressed == i) ? Color.rgb(20, 24, 40)
                        : Color.argb(buttonLive[i] ? 255 : 120, 255, 255, 255));
                text.setTextSize(40 * u);
                canvas.drawText(labels[i], left + width / 2, top + 56 * u, text);
                text.setTextSize(28 * u);
                canvas.drawText(states[i], left + width / 2, top + 96 * u, text);
                text.setTextAlign(Paint.Align.LEFT);
            }
            return top;
        }

        @Override
        public boolean onTouchEvent(MotionEvent event) {
            int hit = -1;
            for (int i = 0; i < 3; i++) {
                if (buttonLive[i] && buttons[i].contains(event.getX(), event.getY())) {
                    hit = i;
                }
            }
            switch (event.getActionMasked()) {
                case MotionEvent.ACTION_DOWN:
                case MotionEvent.ACTION_MOVE:
                    if (hit != pressed) {
                        pressed = hit;
                        invalidate();
                    }
                    return true;
                case MotionEvent.ACTION_UP:
                    if (hit >= 0 && hit == pressed) {
                        SkiesActivity.nativeCompanionCommand(buttonCommands[hit]);
                        performHapticFeedback(HapticFeedbackConstants.VIRTUAL_KEY);
                        Log.i(TAG, "button " + buttonCommands[hit]);
                    }
                    pressed = -1;
                    invalidate();
                    return true;
                case MotionEvent.ACTION_CANCEL:
                    pressed = -1;
                    invalidate();
                    return true;
                default:
                    return true;
            }
        }

        /** A party member in a battle, on one line: name, HP bar and numbers, a thin MP bar. */
        private float memberRow(Canvas canvas, int at, float left, float top, float right, float u) {
            final float height = 74 * u;
            box.set(left, top, right, top + height);
            fill.setColor(Color.argb(70, 120, 170, 255));
            canvas.drawRoundRect(box, 16 * u, 16 * u, fill);
            final float inner = 20 * u;
            text.setColor(Color.WHITE);
            text.setTextSize(36 * u);
            canvas.drawText(string(at, 12), left + inner, top + 48 * u, text);
            int hp = buffer.getShort(at + 12), hpMax = buffer.getShort(at + 14);
            int mp = buffer.getShort(at + 16), mpMax = buffer.getShort(at + 18);
            final float x0 = left + 230 * u, x1 = right - 330 * u;
            gauge(x0, top + 18 * u, x1, top + 42 * u, hp, hpMax, Color.rgb(90, 210, 120), canvas, u);
            gauge(x0, top + 50 * u, x1, top + 58 * u, mp, mpMax, Color.rgb(90, 150, 255), canvas, u);
            text.setTextAlign(Paint.Align.RIGHT);
            text.setTextSize(30 * u);
            canvas.drawText(hp + " / " + hpMax, right - inner - 110 * u, top + 42 * u, text);
            text.setColor(Color.rgb(150, 190, 255));
            text.setTextSize(26 * u);
            canvas.drawText("MP " + mp, right - inner, top + 42 * u, text);
            text.setTextAlign(Paint.Align.LEFT);
            long status = buffer.getInt(at + 24) & 0xFFFFFFFFL;
            if ((status & ~1L) != 0) {
                fill.setColor(Color.rgb(200, 120, 255));
                canvas.drawCircle(x0 - 24 * u, top + 37 * u, 9 * u, fill);
            }
            return top + height;
        }

        /** An enemy on one line: its name (the game's picture), six element chips, an HP bar. */
        private float enemyRow(Canvas canvas, int at, int index, float left, float top, float right, float u) {
            final float height = 48 * u;
            if (buffer.getInt(at + 20) != 0 && pictures[index] != null) {
                // The game's own name picture, 2.5x, unsmoothed.
                pictureBox.set(left, top + 4 * u, left + PICTURE_W * 2.5f * u, top + (4 + PICTURE_H * 2.5f) * u);
                canvas.drawBitmap(pictures[index], null, pictureBox, pixelated);
            } else {
                text.setColor(Color.rgb(200, 215, 235));
                text.setTextSize(30 * u);
                canvas.drawText(string(at, 12), left, top + 36 * u, text);
            }
            // The element ratings: damage of that element times rating / 10. Normal ones are dim;
            // a weakness is bright with its factor, a resistance dark with its factor.
            final float chip = 44 * u, gap = 6 * u;
            float x = left + 250 * u;
            text.setTextAlign(Paint.Align.CENTER);
            text.setTextSize(22 * u);
            for (int k = 0; k < 6; k++) {
                int rating = buffer.get(at + 12 + k);
                box.set(x, top + 4 * u, x + chip, top + 4 * u + chip);
                int color = ELEMENT_COLORS[k];
                if (rating == 10) {
                    fill.setColor(Color.argb(55, Color.red(color), Color.green(color), Color.blue(color)));
                    canvas.drawRoundRect(box, 10 * u, 10 * u, fill);
                } else {
                    boolean weak = rating > 10;
                    // A resistance: the colour darkened (silver stays readable as dark, unlike a tint).
                    fill.setColor(weak ? color
                            : Color.rgb(Color.red(color) * 2 / 5, Color.green(color) * 2 / 5, Color.blue(color) * 2 / 5));
                    canvas.drawRoundRect(box, 10 * u, 10 * u, fill);
                    text.setColor(weak ? Color.rgb(20, 20, 30) : Color.WHITE);
                    String label = factor(rating);
                    float fit = (chip - 6 * u) / Math.max(1f, text.measureText(label));
                    if (fit < 1f) {
                        text.setTextSize(22 * u * fit); // "x1.1" and the like
                    }
                    canvas.drawText(label, x + chip / 2, top + 4 * u + chip / 2 + 8 * u, text);
                    text.setTextSize(22 * u);
                }
                x += chip + gap;
            }
            text.setTextAlign(Paint.Align.LEFT);
            int hp = buffer.getInt(at + 24), hpMax = buffer.getInt(at + 28);
            final float x0 = x + 14 * u, x1 = right - 200 * u;
            gauge(x0, top + 14 * u, x1, top + 38 * u, hp, hpMax, Color.rgb(220, 70, 70), canvas, u);
            text.setColor(Color.WHITE);
            text.setTextSize(30 * u);
            text.setTextAlign(Paint.Align.RIGHT);
            canvas.drawText(hp + " / " + hpMax, right, top + 38 * u, text);
            text.setTextAlign(Paint.Align.LEFT);
            return top + height;
        }

        /** A rating as a damage factor: 15 is "x1.5", 5 "x.5", 0 "0". */
        private static String factor(int rating) {
            if (rating == 0) {
                return "0";
            }
            String s = rating % 10 == 0 ? String.valueOf(rating / 10) : String.valueOf(rating / 10f);
            if (s.startsWith("0.")) {
                s = s.substring(1);
            } else if (s.startsWith("-0.")) {
                s = "-" + s.substring(2);
            }
            return "x" + s;
        }

        /** A bare bar from (x0, y0) to (x1, y1), filled by value / maximum. */
        private void gauge(float x0, float y0, float x1, float y1, int value, int maximum, int color, Canvas canvas,
                           float u) {
            final float r = Math.min(10 * u, (y1 - y0) / 2);
            box.set(x0, y0, x1, y1);
            fill.setColor(Color.argb(90, 0, 0, 0));
            canvas.drawRoundRect(box, r, r, fill);
            if (maximum > 0 && value > 0) {
                box.set(x0, y0, x0 + (x1 - x0) * Math.min(1f, value / (float) maximum), y1);
                fill.setColor(color);
                canvas.drawRoundRect(box, r, r, fill);
            }
        }

        /** A labelled bar with "value / maximum". Returns its bottom. */
        private float bar(Canvas canvas, String label, int value, int maximum, int color, float left, float top,
                          float right, float u, int size) {
            final float labelWidth = 150 * u;
            text.setTextSize(size * u);
            final String numbers = value + " / " + maximum;
            final float numbersWidth = Math.max(260 * u, text.measureText(numbers) + 24 * u);
            text.setColor(Color.rgb(200, 215, 235));
            canvas.drawText(label, left, top + size * u, text);
            final float x0 = left + labelWidth;
            final float x1 = right - numbersWidth;
            final float barTop = top + 4 * u;
            final float barBottom = top + (size + 6) * u;
            box.set(x0, barTop, x1, barBottom);
            fill.setColor(Color.argb(90, 0, 0, 0));
            canvas.drawRoundRect(box, 10 * u, 10 * u, fill);
            if (maximum > 0 && value > 0) {
                float share = Math.min(1f, value / (float) maximum);
                box.set(x0, barTop, x0 + (x1 - x0) * share, barBottom);
                fill.setColor(color);
                canvas.drawRoundRect(box, 10 * u, 10 * u, fill);
            }
            text.setTextAlign(Paint.Align.RIGHT);
            text.setColor(Color.WHITE);
            canvas.drawText(numbers, right, top + size * u, text);
            text.setTextAlign(Paint.Align.LEFT);
            return barBottom;
        }
    }
}
