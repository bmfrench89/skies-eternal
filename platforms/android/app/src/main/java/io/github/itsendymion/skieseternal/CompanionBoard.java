package io.github.itsendymion.skieseternal;

import static io.github.itsendymion.skieseternal.CompanionState.*;

import android.content.Context;
import android.content.SharedPreferences;
import android.graphics.Bitmap;
import android.graphics.Canvas;
import android.graphics.Color;
import android.graphics.DashPathEffect;
import android.graphics.Path;
import android.graphics.RectF;
import android.graphics.Typeface;
import android.os.SystemClock;
import android.view.HapticFeedbackConstants;
import android.view.MotionEvent;
import android.view.VelocityTracker;
import android.view.View;
import android.view.ViewConfiguration;

import java.util.Locale;
import java.util.Random;

/**
 * The second screen's pages (fork feature): a heading, the open page, and along the bottom the
 * tabs and the three quick buttons. The first tab follows the game: the room's map on foot, the
 * chart in the skies, the foes in a battle. It only reads {@link CompanionState}; what a touch asks
 * of the game goes back through its Source.
 *
 * <p>Laid out for the Thor's 1240 x 1080 bottom screen in `u`; a larger or wider screen gets the
 * same page scaled, with the room that is left over given to the page.
 */
final class CompanionBoard extends View {
    static final int TAB_LIVE = 0, TAB_PARTY = 1, TAB_ITEMS = 2, TAB_JOURNAL = 3, TAB_SETTINGS = 4, TABS = 5;
    // What a touch can land on, beside the tabs (0 to 4).
    static final int HIT_FAST = 10, HIT_SAVE = 11, HIT_BATTLES = 12, HIT_SWITCH = 20, HIT_COURSE = 21,
            HIT_CHART = 22, HIT_KIND = 30, HIT_SETTING = 40, HIT_ITEM = 1000;
    // The settings, in the order of their page.
    private static final int SET_NIGHT = 0, SET_FOE_HP = 1, SET_FOE_STONES = 2, SET_FOLLOW = 3, SET_DIM = 4,
            SET_BUZZ = 5, SETTINGS = 6;
    private static final String[] SETTING_KEYS = {"night", "foe_hp", "foe_stones", "follow", "dim", "buzz"};
    private static final boolean[] SETTING_FIRST = {false, true, true, true, true, true};
    private static final String[][] SETTING_TEXT = {
            {"Night pages", "Dark paper, for playing with the lights out."},
            {"Foes' health", "Shows how much each foe has left, which the game keeps to itself."},
            {"Foes' weaknesses", "Shows how each foe takes the six Moon Stones."},
            {"Turn to battles", "Opens the battle page when a fight starts, and goes back after it."},
            {"Dim during scenes", "Darkens the page while a scene, a talk or a menu holds the game."},
            {"Buzz on touch", "A light tap back from the buttons."}};
    private static final String[] KINDS = {"Items", "Weapons", "Armor", "Accessories", "Key items", "Ship cannons",
            "Ship parts", "Ship items"};
    /** The game's own kinds (skies_edit_kind_name), in the order of the list above. */
    private static final int[] KIND_IDS = {3, 0, 1, 2, 4, 5, 6, 7};
    private static final int[] TINTS = {0xFF3F6FA8, 0xFFC9713A, 0xFF9AA7B8, 0xFF7C6247, 0xFF5B8C74, 0xFF9A5A78};
    /** How long a scene holds the player before the page dims (a short line doesn't flicker it). */
    private static final long DIM_AFTER_MS = 500;
    private static final int FRAME_MS = 33;

    /** A gauge that glides to its value and leaves a trail where it fell from. */
    private static final class Meter {
        float shown = -1, trail = -1, hold;

        void set(float target, float dt) {
            if (shown < 0) {
                shown = trail = target;
                return;
            }
            if (target < shown - 0.001f) {
                hold = 0.45f;
            }
            shown = Math.abs(target - shown) < 0.002f ? target : shown + (target - shown) * Math.min(1, dt * 12);
            if (trail <= shown) {
                trail = shown;
            } else if ((hold -= dt) <= 0) {
                trail = Math.max(shown, trail - dt * 0.6f);
            }
        }

        boolean moving(float target) { return shown != target || trail > shown; }
    }

    private final CompanionState s;
    private final CompanionArt a;
    private final SharedPreferences saved;
    private final boolean[] on = new boolean[SETTINGS];
    private final RectF header = new RectF(), page = new RectF(), inner = new RectF(), dock = new RectF(),
            box = new RectF();
    private final Path path = new Path();
    private float u = 1;
    private Bitmap desk;             // the desk and the page's paper, drawn once
    private int tab = TAB_LIVE, tabBefore = -1, lastKind = KIND_NONE;
    private boolean chartOnFoot;     // on foot in a room with a map: the world chart instead of it
    private boolean moving;          // something on the page is still gliding
    private float dt;
    private long lastDraw, sceneSince;
    private float dim;

    // The meters: party HP and MP, the foes' HP, the Spirit, both ships.
    private final Meter[] meters = new Meter[4 + 4 + 8 + 1 + 2];
    private final int[] meterOwner = new int[meters.length];

    // The chart.
    private Bitmap chart;
    private int chartKey;
    private float chartX, chartY, chartCell;
    private float shipX = Float.NaN, shipY, headingX, headingY, speed;
    private int shipPlane = -1, shipFrame, still;
    private long shipTime;
    private final float[] trailX = new float[90], trailY = new float[90];
    private int trailCount;
    private int coursePlace = -1;    // a place's number, or -1 with a point of the chart's own
    private boolean course;
    private float courseX, courseY;

    // The inventory page.
    private int kind = 0, chosen = -1;
    private float scroll, scrollMost, fling;

    // Touch.
    final RectF[] hits = new RectF[160];
    final int[] hitIds = new int[hits.length];
    int hitCount;
    private int pressed = -1;
    private float downX, downY, dragFrom;
    private boolean dragging;
    private VelocityTracker velocity;
    private final int slop;

    CompanionBoard(Context context, CompanionState state, Typeface title) {
        super(context);
        s = state;
        a = new CompanionArt(title);
        saved = context.getSharedPreferences("companion", Context.MODE_PRIVATE);
        for (int i = 0; i < SETTINGS; i++) {
            on[i] = saved.getBoolean(SETTING_KEYS[i], SETTING_FIRST[i]);
        }
        for (int i = 0; i < meters.length; i++) {
            meters[i] = new Meter();
        }
        for (int i = 0; i < hits.length; i++) {
            hits[i] = new RectF();
        }
        slop = ViewConfiguration.get(context).getScaledTouchSlop();
        applyPaper();
    }

    private void applyPaper() {
        a.p = on[SET_NIGHT] ? CompanionArt.night() : CompanionArt.parchment();
        desk = chart = null;
    }

    /** Takes the game's latest and redraws when it shows; returns how soon to look again, in ms. */
    int poll() {
        boolean changed = s.poll();
        if (!s.have) {
            return 200;
        }
        int now = s.kind();
        if (now != lastKind) {
            turnTo(now);
            changed = true;
        }
        followShip();
        if (changed || (s.deck(DECK_SCENE) && dim < 1)) {
            invalidate();
        }
        return now == KIND_NONE || now == KIND_TITLE ? 200
                : tab == TAB_LIVE && (now == KIND_FIELD || now == KIND_SKY) ? 40 : 80;
    }

    /** The game went from one thing to another: open the battle's page, and go back after it. */
    private void turnTo(int now) {
        boolean fight = now == KIND_BATTLE || now == KIND_SHIP_BATTLE;
        boolean fought = lastKind == KIND_BATTLE || lastKind == KIND_SHIP_BATTLE;
        if (fight && !fought && on[SET_FOLLOW] && tab != TAB_LIVE) {
            tabBefore = tab;
            tab = TAB_LIVE;
        } else if (fought && !fight && tabBefore >= 0) {
            tab = tabBefore;
            tabBefore = -1;
        }
        if (now == KIND_NONE || now == KIND_TITLE) { // another game may follow: forget this one
            tab = TAB_LIVE;
            tabBefore = -1;
            course = false;
            trailCount = 0;
            chosen = -1;
            chartOnFoot = false;
        }
        lastKind = now;
    }

    // ---- the ship ----

    /** Follows the ship on the chart: its heading (from how it moves, smoothed), its speed and its wake. */
    private void followShip() {
        int plane = s.kind() == KIND_SKY ? s.getInt(MAP) : -1;
        if (plane < 0) {
            shipX = Float.NaN;
            headingX = headingY = speed = 0;
            return;
        }
        float x = s.getFloat(MAP_X), y = s.getFloat(MAP_Y);
        int frame = s.getInt(FRAME);
        long time = SystemClock.uptimeMillis();
        if (!Float.isNaN(shipX) && plane == shipPlane) {
            if (frame == shipFrame) {
                return; // the same picture as last time
            }
            float dx = x - shipX, dy = y - shipY, step = (float) Math.hypot(dx, dy);
            if (step > 0.5f) {
                headingX = headingY = speed = 0; // a jump (a warp, round the world): no heading until it moves
                trailCount = 0;
            } else if (step / Math.max(1, frame - shipFrame) > 0.004f) { // about 0.008 cells a frame under way
                headingX = headingX * 0.6f + dx / step * 0.4f;
                headingY = headingY * 0.6f + dy / step * 0.4f;
                float seconds = Math.max(0.01f, (time - shipTime) / 1000f);
                speed = speed == 0 ? step / seconds : speed * 0.9f + step / seconds * 0.1f;
                still = 0;
            } else if (++still >= 12) {
                headingX = headingY = speed = 0;
            }
        } else {
            trailCount = 0;
            if (plane != shipPlane) {
                course = false; // the chart was redrawn to another scale
            }
        }
        if (trailCount == 0 || Math.hypot(x - trailX[trailCount - 1], y - trailY[trailCount - 1]) > 0.22) {
            if (trailCount == trailX.length) {
                System.arraycopy(trailX, 1, trailX, 0, --trailCount);
                System.arraycopy(trailY, 1, trailY, 0, trailCount);
            }
            trailX[trailCount] = x;
            trailY[trailCount++] = y;
        }
        shipX = x;
        shipY = y;
        shipPlane = plane;
        shipFrame = frame;
        shipTime = time;
        if (course && Math.hypot(courseDx(), courseDy()) < 0.45) {
            course = false; // there
        }
    }

    /** The way to the course's end: on the whole world's chart the shorter way round. */
    private float courseDx() { return around(courseX - s.getFloat(MAP_X), MAP_W); }
    private float courseDy() { return around(courseY - s.getFloat(MAP_Y), MAP_H); }

    private float around(float d, int size) {
        return s.getInt(MAP) != 2 ? d : d > size / 2f ? d - size : d < -size / 2f ? d + size : d;
    }

    // ---- drawing ----

    private void layOut(int w, int h) {
        u = Math.min(w / 1240f, h / 1080f);
        a.u = u;
        header.set(26 * u, 10 * u, w - 26 * u, 104 * u);
        dock.set(24 * u, h - 150 * u, w - 24 * u, h - 22 * u);
        page.set(22 * u, 110 * u, w - 22 * u, dock.top - 16 * u);
        inner.set(page.left + 38 * u, page.top + 36 * u, page.right - 38 * u, page.bottom - 36 * u);
    }

    @Override
    protected void onSizeChanged(int w, int h, int oldW, int oldH) {
        desk = chart = null;
    }

    @Override
    protected void onDraw(Canvas canvas) {
        final int w = getWidth(), h = getHeight();
        if (w < 8 || h < 8) {
            return;
        }
        final long time = SystemClock.uptimeMillis();
        dt = lastDraw == 0 ? 0 : Math.min(0.1f, (time - lastDraw) / 1000f);
        lastDraw = time;
        moving = false;
        hitCount = 0;
        layOut(w, h);
        if (desk == null) {
            desk = Bitmap.createBitmap(w, h, Bitmap.Config.ARGB_8888);
            Canvas c = new Canvas(desk);
            a.desk(c, w, h);
            a.page(c, page);
        }
        if (!s.playing()) {
            splash(canvas, w, h);
            return;
        }
        canvas.drawBitmap(desk, 0, 0, null);
        // A pixel or two of drift every minute, so that nothing burns into an OLED panel.
        int minute = (int) (time / 60000);
        canvas.save();
        canvas.translate(new int[] {0, 1, 2, 1, 0, -1, -2, -1}[minute & 7] * u,
                new int[] {0, 1, 0, -1}[minute & 3] * u);
        heading(canvas);
        switch (tab) {
            case TAB_PARTY: partyPage(canvas); break;
            case TAB_ITEMS: itemsPage(canvas); break;
            case TAB_JOURNAL: journalPage(canvas); break;
            case TAB_SETTINGS: settingsPage(canvas); break;
            default: livePage(canvas); break;
        }
        canvas.restore();
        dimForScene(canvas, w, time);
        drawDock(canvas);
        if (moving) {
            postInvalidateDelayed(FRAME_MS);
        }
    }

    /** Before a game is under way: nothing of any save, only the logbook's cover. */
    private void splash(Canvas c, int w, int h) {
        a.desk(c, w, h);
        float cy = h * 0.42f;
        box.set(40 * u, 40 * u, w - 40 * u, h - 40 * u);
        a.brassFrame(c, new RectF(box), 26 * u, 6 * u);
        a.line.setColor(CompanionArt.alpha(CompanionArt.BRASS, 170));
        a.line.setStrokeWidth(3 * u);
        c.drawCircle(w / 2f, cy, 150 * u, a.line);
        a.line.setStrokeWidth(2 * u);
        c.drawCircle(w / 2f, cy, 168 * u, a.line);
        for (int i = 0; i < 64; i++) {
            float x = (float) Math.cos(i * Math.PI / 32), y = (float) Math.sin(i * Math.PI / 32);
            c.drawLine(w / 2f + x * 150 * u, cy + y * 150 * u, w / 2f + x * 168 * u, cy + y * 168 * u, a.line);
        }
        a.rose(c, w / 2f, cy, 210 * u, 0xFF6B4722, 0xFFE4C07A, false);
        a.write(c, "Skies Eternal", w / 2f, h * 0.73f, 104, a.p.onDesk, a.title, CompanionArt.CENTER, w * 0.8f);
        a.write(c, "The captain's logbook", w / 2f, h * 0.82f, 40, a.p.onDeskSoft, a.title, CompanionArt.CENTER,
                w * 0.8f);
    }

    private boolean fight() { return s.kind() == KIND_BATTLE || s.kind() == KIND_SHIP_BATTLE; }

    private String place() {
        String place = s.text(PLACE, PLACE_LENGTH);
        if (place.isEmpty()) { // before the disc's regions are read, or a name this screen can't write
            return s.kind() == KIND_SKY ? "Under sail" : s.kind() == KIND_FIELD ? "Ashore" : "";
        }
        return place;
    }

    /** Where the party is, its gold and its time at sea. */
    private void heading(Canvas c) {
        String what, sub;
        String place = place();
        switch (s.kind()) {
            case KIND_BATTLE:
                what = "Battle";
                sub = place;
                break;
            case KIND_SHIP_BATTLE:
                what = "Ship battle";
                sub = "";
                break;
            case KIND_ENDING:
                what = "The end";
                sub = "";
                break;
            default:
                what = place;
                sub = s.kind() == KIND_SKY ? "In the skies" : "On foot";
                break;
        }
        float right = header.right, cy = header.centerY();
        String gold = String.format(Locale.US, "%,d", s.getInt(GOLD));
        float w = a.write(c, gold, right, cy - 18 * u, 42, a.p.onDesk, a.bold, CompanionArt.RIGHT, 300 * u);
        a.icon(c, CompanionArt.I_COIN, right - w - 30 * u, cy - 18 * u, 40 * u, 0);
        int minutes = s.getInt(PLAY_TIME) / 60;
        String played = String.format(Locale.US, "%d:%02d", minutes / 60, minutes % 60);
        float w2 = a.write(c, played, right, cy + 26 * u, 30, a.p.onDeskSoft, a.plain, CompanionArt.RIGHT, 200 * u);
        a.icon(c, CompanionArt.I_TIME, right - w2 - 24 * u, cy + 26 * u, 24 * u, a.p.onDeskSoft);
        float most = right - Math.max(w + 60 * u, w2 + 50 * u) - header.left - 30 * u;
        if (sub.isEmpty()) {
            a.write(c, what, header.left + 6 * u, cy, 66, a.p.onDesk, a.title, CompanionArt.LEFT, most);
        } else {
            a.write(c, what, header.left + 6 * u, cy - 14 * u, 62, a.p.onDesk, a.title, CompanionArt.LEFT, most);
            a.write(c, sub, header.left + 8 * u, cy + 32 * u, 29, a.p.onDeskSoft, a.title, CompanionArt.LEFT, most);
        }
    }

    private void hit(RectF r, int id) {
        if (hitCount < hits.length) {
            hits[hitCount].set(r);
            hitIds[hitCount++] = id;
        }
    }

    /** The tabs, and the three quick buttons apart from them. */
    private void drawDock(Canvas c) {
        final float gap = 10 * u, quick = 134 * u, small = 104 * u, split = 26 * u;
        final float each = (dock.width() - 3 * quick - 2 * gap - split - small - 4 * gap) / 4;
        final int live = fight() ? CompanionArt.I_BATTLE : CompanionArt.I_CHART;
        final String first = fight() ? "Battle" : s.kind() == KIND_FIELD && localMap() && !chartOnFoot ? "Map"
                : "Chart";
        final String[] labels = {first, "Party", "Items", "Journal", null};
        final int[] icons = {live, CompanionArt.I_PARTY, CompanionArt.I_ITEMS, CompanionArt.I_JOURNAL,
                CompanionArt.I_GEAR};
        float x = dock.left;
        for (int i = 0; i < TABS; i++) {
            float w = i == TAB_SETTINGS ? small : each;
            RectF r = new RectF(x, dock.top, x + w, dock.bottom);
            boolean open = tab == i;
            a.brassButton(c, r, false, true, pressed == i);
            int color = open ? CompanionArt.BRASS_LIGHT : a.p.onDeskSoft;
            if (labels[i] != null) {
                a.icon(c, icons[i], r.centerX(), r.top + 46 * u, 54 * u, color);
                a.write(c, labels[i], r.centerX(), r.bottom - 28 * u, 33, open ? a.p.onDesk : a.p.onDeskSoft, a.title,
                        CompanionArt.CENTER, w - 12 * u);
            } else {
                a.icon(c, icons[i], r.centerX(), r.centerY(), 58 * u, color);
            }
            if (open) {
                a.brackets(c, r, CompanionArt.BRASS_LIGHT);
            }
            hit(r, i);
            x += w + gap;
        }
        x += split - gap;
        a.line.setColor(CompanionArt.alpha(CompanionArt.BRASS, 120));
        a.line.setStrokeWidth(2 * u);
        c.drawLine(x - split / 2, dock.top + 10 * u, x - split / 2, dock.bottom - 10 * u, a.line);
        boolean fast = s.deck(DECK_FAST_ON), ready = s.deck(DECK_SAVE_READY), battles = s.deck(DECK_ENCOUNTERS_ON);
        quick(c, x, quick, HIT_FAST, CompanionArt.I_FAST, fast ? s.getInt(FAST_SPEED) + "x speed" : "Fast", fast, true);
        x += quick + gap;
        quick(c, x, quick, HIT_SAVE, CompanionArt.I_SAVE, "Save", false, ready);
        x += quick + gap;
        quick(c, x, quick, HIT_BATTLES, CompanionArt.I_BATTLE, battles ? "Fights on" : "Fights off", !battles, true);
    }

    private void quick(Canvas c, float x, float w, int id, int icon, String label, boolean lit, boolean live) {
        RectF r = new RectF(x, dock.top, x + w, dock.bottom);
        a.brassButton(c, r, lit, live, pressed == id);
        int color = lit ? 0xFF3A2208 : live ? CompanionArt.BRASS_LIGHT : CompanionArt.alpha(a.p.onDeskSoft, 90);
        a.icon(c, icon, r.centerX(), r.top + 46 * u, 50 * u, color);
        if (id == HIT_BATTLES && lit) { // no fights: the swords struck out
            a.line.setColor(0xFFA0301F);
            a.line.setStrokeWidth(7 * u);
            c.drawLine(r.centerX() - 30 * u, r.top + 72 * u, r.centerX() + 30 * u, r.top + 20 * u, a.line);
        }
        a.write(c, label, r.centerX(), r.bottom - 28 * u, 29, lit ? 0xFF3A2208
                : live ? a.p.onDesk : CompanionArt.alpha(a.p.onDeskSoft, 110), a.title, CompanionArt.CENTER,
                        w - 14 * u);
        if (live) {
            hit(r, id);
        }
    }

    private void dimForScene(Canvas c, int w, long time) {
        boolean scene = s.deck(DECK_SCENE) && on[SET_DIM] && tab != TAB_SETTINGS;
        sceneSince = !scene ? 0 : sceneSince == 0 ? time : sceneSince;
        float goal = scene && time - sceneSince >= DIM_AFTER_MS ? 1 : 0;
        dim += Math.max(-dt * 4, Math.min(dt * 2.5f, goal - dim));
        moving |= dim != goal;
        if (dim > 0) {
            a.fill.setColor(Color.argb(Math.round(150 * dim), 0, 0, 0));
            c.drawRect(0, 0, w, dock.top - 8 * u, a.fill);
        }
    }

    // ---- meters ----

    /** The meter `i` of `owner` (a character, a foe): glides to value / most. */
    private Meter meter(int i, int owner, float value, float most) {
        Meter m = meters[i];
        if (meterOwner[i] != owner) {
            meterOwner[i] = owner;
            m.shown = m.trail = -1;
        }
        float target = most > 0 ? Math.max(0, Math.min(1, value / most)) : 0;
        m.set(target, dt);
        moving |= m.moving(target);
        return m;
    }

    private void health(Canvas c, int i, float x0, float y0, float x1, float y1) {
        int at = s.member(i), hp = s.getShort(at + HP), most = s.getShort(at + HP_MAX);
        Meter m = meter(i, 1 + s.getShort(at + CHARACTER), hp, most);
        a.gauge(c, x0, y0, x1, y1, m.shown, m.trail, CompanionArt.healthColor(most > 0 ? hp / (float) most : 0));
    }

    private void magic(Canvas c, int i, float x0, float y0, float x1, float y1) {
        int at = s.member(i);
        Meter m = meter(4 + i, 1 + s.getShort(at + CHARACTER), s.getShort(at + MP), s.getShort(at + MP_MAX));
        a.gauge(c, x0, y0, x1, y1, m.shown, m.shown, CompanionArt.MP);
    }

    private void face(Canvas c, int i, float cx, float cy, float r) {
        int at = s.member(i), who = s.getShort(at + CHARACTER);
        a.medallion(c, cx, cy, r, who < CHARACTERS ? s.faces[who] : null, s.text(at, NAME), TINTS[who % TINTS.length],
                s.getShort(at + HP) <= 0);
    }

    /** "812 / 940", the first number larger. */
    private void numbers(Canvas c, int value, int most, float right, float cy, float size, int color) {
        float w = a.write(c, " / " + most, right, cy + size * 0.06f * u, size * 0.8f, a.p.inkSoft, a.plain,
                CompanionArt.RIGHT, 0);
        a.write(c, String.valueOf(value), right - w, cy, size, color, a.bold, CompanionArt.RIGHT, 0);
    }

    private int healthInk(int hp, int most) { return most > 0 && hp * 4 <= most ? a.p.low : a.p.ink; }

    // ---- the first page: what the game is at ----

    private boolean localMap() { return s.getInt(FIELD_MAP) != 0 && s.fieldMap != null; }

    private void livePage(Canvas c) {
        switch (s.kind()) {
            case KIND_BATTLE:
                battlePage(c);
                break;
            case KIND_SHIP_BATTLE:
                shipBattlePage(c);
                break;
            case KIND_SKY:
                skyPage(c);
                break;
            default:
                fieldPage(c);
                break;
        }
    }

    /** On foot: the party beside the room's map, a mod's notes on it, or the chart of the world. */
    private void fieldPage(Canvas c) {
        final boolean local = localMap(), notes = s.getInt(NOTES) != 0, world = s.chartRead && s.getInt(MAP) >= 0;
        final boolean both = world && (local || notes);
        final float size = Math.min(inner.height(), inner.width() - 380 * u);
        final float side = Math.min(560 * u, inner.width() - size - 24 * u);
        RectF column = new RectF(inner.left, inner.top, inner.left + side, inner.bottom);
        RectF rest = new RectF(column.right + 24 * u, inner.top, inner.right, inner.bottom);
        if (both) {
            RectF b = new RectF(column.left, column.bottom - 92 * u, column.right, column.bottom);
            a.card(c, b, pressed == HIT_SWITCH);
            a.icon(c, chartOnFoot ? CompanionArt.I_PIN : CompanionArt.I_CHART, b.left + 52 * u, b.centerY(), 48 * u,
                    a.p.accent);
            a.write(c, chartOnFoot ? "This place" : "World chart", b.left + 96 * u, b.centerY(), 38, a.p.ink, a.title,
                    CompanionArt.LEFT, b.width() - 110 * u);
            hit(b, HIT_SWITCH);
            column.bottom = b.top - 16 * u;
        }
        partyColumn(c, column);
        if (local && !(chartOnFoot && both)) {
            drawFieldMap(c, rest);
        } else if (notes && !(chartOnFoot && both)) {
            drawNotes(c, rest);
        } else if (world) {
            drawChart(c, rest, false);
        } else {
            a.rose(c, rest.centerX(), rest.centerY(), Math.min(rest.width(), rest.height()) * 0.3f,
                    CompanionArt.alpha(a.p.inkSoft, 170), CompanionArt.alpha(a.p.paperLow, 200), true);
        }
    }

    private void partyColumn(Canvas c, RectF r) {
        final int n = Math.max(1, s.members());
        final float gap = 16 * u, h = Math.min(172 * u, (r.height() - gap * (n - 1)) / n);
        float y = r.top;
        for (int i = 0; i < 4; i++) {
            if (s.memberIs(i)) {
                memberCard(c, i, new RectF(r.left, y, r.right, y + h));
                y += h + gap;
            }
        }
        if (s.members() == 0) {
            a.write(c, "No party yet", r.centerX(), r.centerY(), 38, a.p.inkSoft, a.title, CompanionArt.CENTER,
                    r.width());
        }
    }

    /** A member on a slip: face, name, level, health and magic. */
    private void memberCard(Canvas c, int i, RectF r) {
        final int at = s.member(i), hp = s.getShort(at + HP), most = s.getShort(at + HP_MAX);
        a.card(c, r, false);
        final float k = r.height() / (172 * u), radius = 50 * u * k;
        face(c, i, r.left + radius + 16 * u, r.centerY(), radius);
        final float x0 = r.left + 2 * radius + 34 * u, x1 = r.right - 18 * u;
        float w = a.write(c, "Lv " + s.getShort(at + LEVEL), x1, r.top + 34 * u * k, 30 * k, a.p.inkSoft, a.plain,
                CompanionArt.RIGHT, 0);
        a.write(c, s.text(at, NAME), x0, r.top + 34 * u * k, 42 * k, a.p.ink, a.title, CompanionArt.LEFT,
                x1 - x0 - w - 10 * u);
        a.write(c, "HP", x0, r.top + 76 * u * k, 28 * k, a.p.inkSoft, a.bold, CompanionArt.LEFT, 0);
        numbers(c, hp, most, x1, r.top + 75 * u * k, 34 * k, healthInk(hp, most));
        health(c, i, x0, r.top + 97 * u * k, x1, r.top + 119 * u * k);
        a.write(c, "MP", x0, r.top + 145 * u * k, 28 * k, a.p.inkSoft, a.bold, CompanionArt.LEFT, 0);
        magic(c, i, x0 + 54 * u, r.top + 138 * u * k, x1 - 96 * u, r.top + 152 * u * k);
        numbers(c, s.getShort(at + MP), s.getShort(at + MP_MAX), x1, r.top + 144 * u * k, 30 * k, a.p.ink);
    }

    /** The field's own map, square, with the player and the destination the game marks. */
    private void drawFieldMap(Canvas c, RectF r) {
        final float size = Math.min(r.width(), r.height());
        final RectF f = new RectF(r.centerX() - size / 2, r.centerY() - size / 2, r.centerX() + size / 2,
                r.centerY() + size / 2);
        a.fill.setColor(0xFF141B26); // the game's map is drawn to lie over a dark picture
        box.set(f.left + 5 * u, f.top + 5 * u, f.right - 5 * u, f.bottom - 5 * u);
        c.drawRoundRect(box, 10 * u, 10 * u, a.fill);
        box.set(f.left + 14 * u, f.top + 14 * u, f.right - 14 * u, f.bottom - 14 * u);
        final RectF m = new RectF(box);
        c.drawBitmap(s.fieldMap, null, m, a.image);
        a.brassFrame(c, f, 12 * u, 8 * u);
        final int flags = s.getInt(FIELD_FLAGS);
        if ((flags & FIELD_TARGET) != 0) {
            float x = m.left + clamp(s.getFloat(FIELD_TX)) * m.width(),
                    y = m.top + clamp(s.getFloat(FIELD_TY)) * m.height();
            cross(c, x, y, 16 * u, 0xFFFF5A4A);
        }
        if ((flags & FIELD_PLAYER) != 0) {
            float x = m.left + clamp(s.getFloat(FIELD_X)) * m.width(),
                    y = m.top + clamp(s.getFloat(FIELD_Y)) * m.height();
            boolean facing = (flags & FIELD_FACING) != 0;
            marker(c, x, y, facing ? s.getFloat(FIELD_DX) : 0, facing ? s.getFloat(FIELD_DY) : 0);
        }
    }

    private static float clamp(float v) { return v < 0 ? 0 : v > 1 ? 1 : v; }

    /** X marks the spot. */
    private void cross(Canvas c, float x, float y, float r, int color) {
        for (int pass = 0; pass < 2; pass++) {
            a.line.setColor(pass == 0 ? 0xFF1C1008 : color);
            a.line.setStrokeWidth((pass == 0 ? 15 : 8) * u);
            c.drawLine(x - r, y - r, x + r, y + r, a.line);
            c.drawLine(x + r, y - r, x - r, y + r, a.line);
        }
    }

    /** Where the player stands: a gold arrowhead the way they face, a dot when that isn't known. */
    private void marker(Canvas c, float x, float y, float dx, float dy) {
        a.fill.setColor(0x38FFD766);
        c.drawCircle(x, y, 44 * u, a.fill);
        if (dx == 0 && dy == 0) {
            a.fill.setColor(0xFF1C1008);
            c.drawCircle(x, y, 17 * u, a.fill);
            a.fill.setColor(0xFFFFD766);
            c.drawCircle(x, y, 11 * u, a.fill);
            return;
        }
        path.reset();
        path.moveTo(x + dx * 27 * u, y + dy * 27 * u);
        path.lineTo(x - dx * 18 * u - dy * 18 * u, y - dy * 18 * u + dx * 18 * u);
        path.lineTo(x - dx * 8 * u, y - dy * 8 * u);
        path.lineTo(x - dx * 18 * u + dy * 18 * u, y - dy * 18 * u - dx * 18 * u);
        path.close();
        a.line.setColor(0xFF1C1008);
        a.line.setStrokeWidth(9 * u);
        c.drawPath(path, a.line);
        a.fill.setColor(0xFFFFD766);
        c.drawPath(path, a.fill);
    }

    /** What a mod says of its room: headings, and things to do that are ticked off once done. */
    private void drawNotes(Canvas c, RectF r) {
        a.card(c, r, false);
        float y = r.top + 70 * u;
        for (int i = 0; i < NOTE_COUNT; i++) {
            final int at = NOTES + i * NOTE_SIZE, mark = s.getInt(at);
            if (mark == 0) {
                break;
            }
            final String text = s.text(at + 4, 28);
            if (mark == NOTE_HEADING) {
                a.heading(c, text, r.left + 30 * u, r.right - 30 * u, y, 50);
                y += 96 * u;
                continue;
            }
            float cx = r.left + 70 * u;
            a.line.setColor(mark == NOTE_DONE ? a.p.accent : a.p.inkSoft);
            a.line.setStrokeWidth(4 * u);
            c.drawCircle(cx, y, 22 * u, a.line);
            if (mark == NOTE_DONE) {
                a.line.setStrokeWidth(8 * u);
                path.reset();
                path.moveTo(cx - 13 * u, y); path.lineTo(cx - 2 * u, y + 13 * u); path.lineTo(cx + 24 * u, y - 24 * u);
                c.drawPath(path, a.line);
            }
            a.write(c, text, cx + 50 * u, y, 40, mark == NOTE_DONE ? a.p.ink : a.p.inkSoft, a.plain, CompanionArt.LEFT,
                    r.right - cx - 80 * u);
            y += 88 * u;
        }
    }

    // ---- the chart ----

    /** In the skies: the chart, and beside it the compass, the altitude and the course. */
    private void skyPage(Canvas c) {
        if (!s.chartRead || s.getInt(MAP) < 0) {
            partyColumn(c, new RectF(inner.left, inner.top, inner.left + 420 * u, inner.bottom));
            a.rose(c, inner.right - 340 * u, inner.centerY(), 210 * u, CompanionArt.alpha(a.p.inkSoft, 170),
                    CompanionArt.alpha(a.p.paperLow, 200), true);
            return;
        }
        final float chartW = Math.min(inner.width() - 250 * u, inner.height() * MAP_W / MAP_H);
        drawChart(c, new RectF(inner.left, inner.top, inner.left + chartW, inner.bottom), true);
        final RectF side = new RectF(inner.left + chartW + 24 * u, inner.top, inner.right, inner.bottom);
        if (side.width() > 760 * u) { // a wide screen has room for the party as well
            side.left += 444 * u;
            partyColumn(c, new RectF(side.left - 444 * u, inner.top, side.left - 24 * u, inner.bottom));
        }
        final float r = Math.min(side.width() / 2 - 22 * u, 92 * u), cx = side.centerX();
        compass(c, cx, side.top + r + 22 * u, r);
        float y = side.top + 2 * r + 62 * u;
        altitude(c, side.left, side.right, y);
        y += 116 * u;
        courseCard(c, new RectF(side.left, y, side.right, side.bottom));
    }

    /** The ship's heading on a dial, with the way to the course's end on its rim. */
    private void compass(Canvas c, float cx, float cy, float r) {
        a.fill.setColor(0x40000000);
        c.drawCircle(cx, cy + 5 * u, r + 12 * u, a.fill);
        a.fill.setColor(a.p.card);
        c.drawCircle(cx, cy, r + 8 * u, a.fill);
        box.set(cx - r - 12 * u, cy - r - 12 * u, cx + r + 12 * u, cy + r + 12 * u);
        a.brassFrame(c, new RectF(box), r + 12 * u, 8 * u);
        a.line.setColor(a.p.inkSoft);
        for (int i = 0; i < 32; i++) {
            double t = i * Math.PI / 16;
            float in = r - (i % 8 == 0 ? 0 : i % 4 == 0 ? 12 : 6) * u, sx = (float) Math.sin(t),
                    sy = (float) -Math.cos(t);
            a.line.setStrokeWidth((i % 4 == 0 ? 3 : 1.5f) * u);
            if (i % 8 != 0) {
                c.drawLine(cx + sx * in, cy + sy * in, cx + sx * r, cy + sy * r, a.line);
            }
        }
        String[] points = {"N", "E", "S", "W"};
        for (int i = 0; i < 4; i++) {
            float d = r - 14 * u;
            a.write(c, points[i], cx + (i == 1 ? d : i == 3 ? -d : 0), cy + (i == 0 ? -d : i == 2 ? d : 0), 30,
                    i == 0 ? a.p.accent : a.p.ink, a.title, CompanionArt.CENTER, 0);
        }
        if (course) {
            float dx = courseDx(), dy = courseDy(), d = (float) Math.hypot(dx, dy);
            if (d > 0.01f) {
                a.diamond(c, cx + dx / d * (r + 8 * u), cy + dy / d * (r + 8 * u), 15 * u, 0xFF1C1008);
                a.diamond(c, cx + dx / d * (r + 8 * u), cy + dy / d * (r + 8 * u), 11 * u, 0xFFE5402E);
            }
        }
        drawShip(c, cx, cy, 46 * u);
    }

    /** The ship, turned the way the game says it heads; without that, the way it has moved. */
    private void drawShip(Canvas c, float x, float y, float size) {
        boolean told = (s.getInt(FIELD_FLAGS) & FIELD_FACING) != 0;
        float dx = told ? s.getFloat(FIELD_DX) : headingX, dy = told ? s.getFloat(FIELD_DY) : headingY;
        float d = (float) Math.hypot(dx, dy);
        a.ship(c, x, y, d > 0.01f ? dx / d : 0, d > 0.01f ? dy / d : -1, size);
    }

    /** How high the ship flies, as the save screen's ten steps. */
    private void altitude(Canvas c, float left, float right, float y) {
        final float height = s.getFloat(ALTITUDE);
        a.write(c, "Altitude", left, y + 12 * u, 32, a.p.inkSoft, a.title, CompanionArt.LEFT, 0);
        a.write(c, String.valueOf(Math.max(1, Math.min(10, (int) height))), right, y + 12 * u, 38, a.p.ink, a.bold,
                CompanionArt.RIGHT, 0);
        final float gap = 4 * u, w = (right - left - 9 * gap) / 10;
        for (int i = 0; i < 10; i++) {
            float x = left + i * (w + gap), h = (14 + i * 3.4f) * u;
            box.set(x, y + 84 * u - h, x + w, y + 84 * u);
            a.fill.setColor(i < (int) height ? CompanionArt.mix(0xFF5FA6C9, 0xFFE9B64A, i / 9f) : a.p.trough);
            c.drawRoundRect(box, 3 * u, 3 * u, a.fill);
        }
    }

    private void courseCard(Canvas c, RectF r) {
        a.card(c, r, false);
        final float l = r.left + 18 * u, w = r.width() - 36 * u;
        a.write(c, "Course", r.centerX(), r.top + 36 * u, 40, a.p.accent, a.title, CompanionArt.CENTER, w);
        a.rule(c, l, r.right - 18 * u, r.top + 66 * u);
        if (!course) {
            a.paragraph(c, "Tap a place, or any part of the chart, to set one.", l, r.top + 102 * u, 30, a.p.inkSoft,
                    w, 5);
            return;
        }
        final float dx = courseDx(), dy = courseDy(), d = (float) Math.hypot(dx, dy);
        a.write(c, coursePlace >= 0 ? s.placeNames[coursePlace] : "Your mark", l, r.top + 100 * u, 38, a.p.ink, a.title,
                CompanionArt.LEFT, w);
        final String[] winds = {"North", "North-east", "East", "South-east", "South", "South-west", "West",
                "North-west"};
        a.write(c, winds[(int) Math.round(Math.atan2(dx, -dy) / (Math.PI / 4) + 8) & 7], l, r.top + 142 * u, 32,
                a.p.inkSoft, a.plain, CompanionArt.LEFT, w);
        if (speed > 0.05f) {
            int seconds = Math.round(d / speed);
            a.write(c, seconds >= 60 ? "About " + (seconds + 30) / 60 + " min" : "Under a minute", l, r.top + 182 * u,
                    32,
                    a.p.inkSoft, a.plain, CompanionArt.LEFT, w);
        }
        RectF b = new RectF(l, r.bottom - 92 * u, r.right - 18 * u, r.bottom - 18 * u);
        if (b.top > r.top + 200 * u) {
            a.card(c, b, pressed == HIT_COURSE);
            a.write(c, "Clear", b.centerX(), b.centerY(), 36, a.p.accent, a.title, CompanionArt.CENTER,
                    b.width() - 20 * u);
            hit(b, HIT_COURSE);
        }
    }

    /** The world's chart in `r`: uncovered as the player explores it, with the places found. */
    private void drawChart(Canvas c, RectF r, boolean sailing) {
        final int plane = s.getInt(MAP);
        final float rim = 16 * u;
        chartCell = Math.min((r.width() - 2 * rim) / MAP_W, (r.height() - 2 * rim) / MAP_H);
        final float w = chartCell * MAP_W, h = chartCell * MAP_H;
        chartX = r.centerX() - w / 2;
        chartY = r.centerY() - h / 2;
        int key = plane * 31 + s.getInt(PLACES_FOUND) * 127 + s.getInt(MAP_STORY) * 7 + Math.round(chartCell * 64)
                * 4001 + s.getInt(BOOK) * 65537;
        for (int i = 0; i < 24; i += 4) {
            key = key * 1000003 + s.getInt(EXPLORED + i);
        }
        if (chart == null || key != chartKey) {
            chart = makeChart(plane, Math.max(1, Math.round(w)), Math.max(1, Math.round(h)));
            chartKey = key;
        }
        // The neat line: a scale of alternate marks, as on an engraved chart.
        a.fill.setColor(a.p.night ? 0xFF0B1422 : 0xFFF6EBCB);
        c.drawRect(chartX - rim, chartY - rim, chartX + w + rim, chartY + h + rim, a.fill);
        a.fill.setColor(a.p.night ? 0xFF6E819F : 0xFF4B3218);
        for (int i = 0; i < SQUARES_W; i += 2) {
            c.drawRect(chartX + i * 2 * chartCell, chartY - rim + 5 * u, chartX + (i + 1) * 2 * chartCell,
                    chartY - 5 * u, a.fill);
            c.drawRect(chartX + i * 2 * chartCell, chartY + h + 5 * u, chartX + (i + 1) * 2 * chartCell,
                    chartY + h + rim - 5 * u, a.fill);
        }
        for (int i = 0; i < SQUARES_H; i += 2) {
            c.drawRect(chartX - rim + 5 * u, chartY + i * 2 * chartCell, chartX - 5 * u,
                    chartY + (i + 1) * 2 * chartCell, a.fill);
            c.drawRect(chartX + w + 5 * u, chartY + i * 2 * chartCell, chartX + w + rim - 5 * u,
                    chartY + (i + 1) * 2 * chartCell, a.fill);
        }
        a.line.setColor(a.p.night ? 0xFF8FA0BA : 0xFF4B3218);
        a.line.setStrokeWidth(2 * u);
        c.drawRect(chartX - rim, chartY - rim, chartX + w + rim, chartY + h + rim, a.line);
        c.drawRect(chartX, chartY, chartX + w, chartY + h, a.line);
        c.drawBitmap(chart, chartX, chartY, a.crisp);
        c.save();
        c.clipRect(chartX, chartY, chartX + w, chartY + h);
        final float sx = chartX + s.getFloat(MAP_X) * chartCell, sy = chartY + s.getFloat(MAP_Y) * chartCell;
        if (sailing) {
            wake(c);
            if (course) {
                drawCourse(c, sx, sy, w, h);
            }
        }
        places(c, plane, sailing ? sx : Float.NaN, sy);
        if (sailing) {
            a.fill.setColor(0x40FFD766);
            c.drawCircle(sx, sy, 40 * u, a.fill);
            drawShip(c, sx, sy, 34 * u);
            box.set(chartX, chartY, chartX + w, chartY + h);
            hit(box, HIT_CHART);
        }
        c.restore();
    }

    private void wake(Canvas c) {
        for (int i = 0; i < trailCount; i++) {
            a.fill.setColor(CompanionArt.alpha(a.p.night ? 0xFFFFE2A0 : 0xFF6B2A14, 40 + 170 * i / trailCount));
            c.drawCircle(chartX + trailX[i] * chartCell, chartY + trailY[i] * chartCell, 3.6f * u, a.fill);
        }
    }

    /** A dashed line to the course's end, round the edge of the world when that is shorter. */
    private void drawCourse(Canvas c, float sx, float sy, float w, float h) {
        float dx = courseDx() * chartCell, dy = courseDy() * chartCell;
        a.line.setPathEffect(new DashPathEffect(new float[] {18 * u, 13 * u}, 0));
        a.line.setColor(0xFFC23423);
        a.line.setStrokeWidth(5 * u);
        for (int i = -1; i <= 1; i++) {
            for (int j = -1; j <= 1; j++) {
                if (s.getInt(MAP) == 2 || (i == 0 && j == 0)) {
                    c.drawLine(sx + i * w, sy + j * h, sx + dx + i * w, sy + dy + j * h, a.line);
                }
            }
        }
        a.line.setPathEffect(null);
        if (coursePlace < 0) {
            cross(c, chartX + courseX * chartCell, chartY + courseY * chartCell, 12 * u, 0xFFE5402E);
        }
    }

    /** The places found, each named where its name covers no other. */
    private void places(Canvas c, int plane, float shipX, float shipY) {
        final RectF[] taken = new RectF[2 * PLACE_COUNT + 1];
        int count = 0;
        final String here = s.kind() == KIND_FIELD ? place() : "";
        if (!Float.isNaN(shipX)) {
            taken[count++] = new RectF(shipX - 30 * u, shipY - 30 * u, shipX + 30 * u, shipY + 30 * u);
        }
        for (int i = 0; i < PLACE_COUNT; i++) {
            if (s.placeShown(i)) {
                float x = placeAtX(plane, i), y = placeAtY(plane, i);
                taken[count++] = new RectF(x - 9 * u, y - 9 * u, x + 9 * u, y + 9 * u);
            }
        }
        for (int i = 0; i < PLACE_COUNT; i++) {
            if (!s.placeShown(i)) {
                continue;
            }
            final float x = placeAtX(plane, i), y = placeAtY(plane, i);
            final boolean goal = course && coursePlace == i;
            final boolean at = !here.isEmpty() && s.placeNames[i] != null && !s.placeNames[i].isEmpty()
                    && here.startsWith(s.placeNames[i]);
            if (goal || at) {
                a.fill.setColor(goal ? 0x60E5402E : 0x70FFD766);
                c.drawCircle(x, y, 25 * u, a.fill);
            }
            a.fill.setColor(0xFF1C1008);
            c.drawCircle(x, y, 10.5f * u, a.fill);
            a.fill.setColor(goal ? 0xFFE5402E : at ? 0xFFFFD766 : a.p.night ? 0xFFF3E8CB : 0xFFF8EED2);
            c.drawCircle(x, y, 6.5f * u, a.fill);
            final String name = s.placeNames[i];
            if (name == null || name.isEmpty()) {
                continue;
            }
            final float size = goal || at ? 29 : 25, w = a.width(name, size, a.title), hh = size * 0.5f * u,
                    off = 16 * u;
            // Right, left, below, above; the first that is free.
            final float[][] tries = {{x + off, y}, {x - off - w, y}, {x - w / 2, y + off + hh},
                    {x - w / 2, y - off - hh}};
            for (float[] t : tries) {
                RectF label = new RectF(t[0], t[1] - hh, t[0] + w, t[1] + hh);
                boolean free = label.left >= chartX + 4 * u && label.right <= chartX + MAP_W * chartCell - 4 * u
                        && label.top >= chartY && label.bottom <= chartY + MAP_H * chartCell;
                for (int k = 0; k < count && free; k++) {
                    free = !RectF.intersects(taken[k], label);
                }
                if (free || goal || at) {
                    a.writeOver(c, name, label.left, label.centerY(), size, a.p.night ? 0xFFFFF3D2 : 0xFF2C1A0D,
                            a.p.night ? 0xE00B1422 : 0xD8F4E7C4, a.title, CompanionArt.LEFT, 0);
                    taken[count++] = label;
                    break;
                }
            }
        }
    }

    private float placeAtX(int plane, int i) { return chartX + s.placeX[plane * PLACE_COUNT + i] * chartCell; }
    private float placeAtY(int plane, int i) { return chartY + s.placeY[plane * PLACE_COUNT + i] * chartCell; }

    /** The chart without what moves on it: washes for the regions, their borders and names, clouds elsewhere. */
    private Bitmap makeChart(int plane, int w, int h) {
        final Bitmap b = Bitmap.createBitmap(w, h, Bitmap.Config.ARGB_8888);
        final Canvas c = new Canvas(b);
        final float cell = w / (float) MAP_W;
        box.set(0, 0, w, h);
        a.fill.setColor(a.p.night ? 0xFF1B2D47 : 0xFFF0E1B8);
        c.drawRect(box, a.fill);
        for (int y = 0; y < MAP_H; y++) {
            for (int x = 0; x < MAP_W; x++) {
                if (s.explored(x / 2, y / 2)) {
                    a.fill.setColor(CompanionArt.alpha(CompanionArt.WASHES[s.region(plane, x, y)], a.p.regionAlpha));
                    c.drawRect(x * cell, y * cell, (x + 1) * cell, (y + 1) * cell, a.fill);
                }
            }
        }
        // Rhumb lines, as an old chart has, from two roses' middles.
        a.line.setStrokeWidth(1.2f * u);
        a.line.setColor(CompanionArt.alpha(a.p.night ? 0xFFAEBBCD : 0xFF6B4420, 38));
        for (int from = 0; from < 2; from++) {
            float cx = w * (from == 0 ? 0.22f : 0.74f), cy = h * (from == 0 ? 0.7f : 0.3f);
            for (int i = 0; i < 16; i++) {
                double t = i * Math.PI / 8;
                c.drawLine(cx, cy, cx + (float) Math.cos(t) * 2 * w, cy + (float) Math.sin(t) * 2 * w, a.line);
            }
        }
        // Borders between regions, where either side is known.
        a.line.setColor(CompanionArt.alpha(a.p.night ? 0xFFD8C79A : 0xFF5A3818, 150));
        a.line.setStrokeWidth(2.4f * u);
        a.line.setPathEffect(new DashPathEffect(new float[] {9 * u, 6 * u}, 0));
        for (int y = 0; y < MAP_H; y++) {
            for (int x = 0; x < MAP_W; x++) {
                int here = s.region(plane, x, y);
                if (x + 1 < MAP_W && here != s.region(plane, x + 1, y)) {
                    c.drawLine((x + 1) * cell, y * cell, (x + 1) * cell, (y + 1) * cell, a.line);
                }
                if (y + 1 < MAP_H && here != s.region(plane, x, y + 1)) {
                    c.drawLine(x * cell, (y + 1) * cell, (x + 1) * cell, (y + 1) * cell, a.line);
                }
            }
        }
        a.line.setPathEffect(null);
        clouds(c, cell);
        regionNames(c, plane, cell);
        return b;
    }

    /** Cloud over every square the player hasn't been to, its edge billowing. */
    private void clouds(Canvas c, float cell) {
        final float q = 2 * cell;
        for (int pass = 0; pass < 3; pass++) {
            Random random = new Random(5);
            for (int y = 0; y < SQUARES_H; y++) {
                for (int x = 0; x < SQUARES_W; x++) {
                    final float cx = (x + 0.5f) * q, cy = (y + 0.5f) * q;
                    float[] jitter = new float[9];
                    for (int i = 0; i < jitter.length; i++) {
                        jitter[i] = random.nextFloat();
                    }
                    if (s.explored(x, y)) {
                        continue;
                    }
                    if (pass < 2) { // an inked outline first, then the cloud itself over it
                        a.fill.setColor(pass == 0 ? CompanionArt.mix(a.p.fog, a.p.night ? 0xFF8FA0BA : 0xFF6B4420,
                                0.42f) : a.p.fog);
                        float more = pass == 0 ? 2.6f * u : 0;
                        box.set(cx - q / 2 - more, cy - q / 2 - more, cx + q / 2 + more, cy + q / 2 + more);
                        c.drawRect(box, a.fill);
                        for (int i = 0; i < 4; i++) {
                            float px = cx + (i % 2 == 0 ? -0.27f : 0.27f) * q, py = cy + (i < 2 ? -0.27f : 0.27f) * q;
                            c.drawCircle(px, py, q * (0.3f + 0.1f * jitter[i]) + more, a.fill);
                        }
                    } else if (jitter[4] < 0.55f) { // a cloud drawn in it here and there
                        cloud(c, cx + (jitter[5] - 0.5f) * q * 0.5f, cy + (jitter[6] - 0.5f) * q * 0.5f,
                                q * (0.3f + 0.2f * jitter[8]));
                    }
                }
            }
        }
    }

    /** A cloud as an engraver draws one: a flat foot and three billows. */
    private void cloud(Canvas c, float x, float y, float r) {
        path.reset();
        path.moveTo(x - r, y + r * 0.3f);
        path.cubicTo(x - r * 1.35f, y - r * 0.1f, x - r * 0.85f, y - r * 0.45f, x - r * 0.55f, y - r * 0.2f);
        path.cubicTo(x - r * 0.5f, y - r * 0.8f, x + r * 0.3f, y - r * 0.8f, x + r * 0.35f, y - r * 0.3f);
        path.cubicTo(x + r * 0.75f, y - r * 0.55f, x + r * 1.25f, y - r * 0.1f, x + r * 0.95f, y + r * 0.3f);
        path.close();
        a.line.setColor(a.p.fogInk);
        a.line.setStrokeWidth(2.4f * u);
        c.drawPath(path, a.line);
    }

    /** Each region's name on the part of it the player knows. */
    private void regionNames(Canvas c, int plane, float cell) {
        final float[] writtenX = new float[REGIONS], writtenY = new float[REGIONS], writtenHalf = new float[REGIONS];
        int written = 0;
        for (int region = 0; region < REGIONS; region++) {
            final String name = s.regionNames[region];
            float sumX = 0, sumY = 0;
            int count = 0;
            for (int y = 0; y < MAP_H; y++) {
                for (int x = 0; x < MAP_W; x++) {
                    if (s.region(plane, x, y) == region && s.explored(x / 2, y / 2)) {
                        sumX += x + 0.5f;
                        sumY += y + 0.5f;
                        count++;
                    }
                }
            }
            if (count < 8 || name == null || name.isEmpty()) {
                continue;
            }
            // Near the middle of what is known of it, but clear of the places and their names, and never over
            // another region's name: with no room left the name waits until more is known.
            final float size = 34, half = Math.min(a.width(name, size, a.title), 9 * cell) / 2, tall = 0.6f * size * u;
            float best = Float.MAX_VALUE, bestX = 0, bestY = 0;
            for (int y = 0; y < MAP_H; y++) {
                for (int x = 0; x < MAP_W; x++) {
                    if (s.region(plane, x, y) != region || !s.explored(x / 2, y / 2)) {
                        continue;
                    }
                    float px = Math.max(half + 8 * u, Math.min(MAP_W * cell - half - 8 * u, (x + 0.5f) * cell));
                    float py = (y + 0.5f) * cell, cost = (float) Math.hypot(x + 0.5f - sumX / count,
                            y + 0.5f - sumY / count);
                    for (int i = 0; i < PLACE_COUNT; i++) {
                        if (s.placeShown(i)) {
                            float qx = s.placeX[plane * PLACE_COUNT + i] * cell,
                                    qy = s.placeY[plane * PLACE_COUNT + i] * cell;
                            boolean over = qx < px + half && qx + 5 * cell > px - half && Math.abs(qy - py) < tall + 12
                                    * u;
                            cost += over ? 5 : 0;
                        }
                    }
                    boolean free = true;
                    for (int i = 0; i < written && free; i++) {
                        free = Math.abs(writtenX[i] - px) > writtenHalf[i] + half + 12 * u
                                || Math.abs(writtenY[i] - py) > size * u;
                    }
                    if (free && cost < best) {
                        best = cost;
                        bestX = px;
                        bestY = py;
                    }
                }
            }
            if (best == Float.MAX_VALUE) {
                continue;
            }
            writtenX[written] = bestX;
            writtenY[written] = bestY;
            writtenHalf[written++] = half;
            a.write(c, name, bestX, bestY, size, CompanionArt.alpha(a.p.night ? 0xFFF3E8CB : 0xFF4B2A10, 150), a.title,
                    CompanionArt.CENTER, 9 * cell);
        }
    }

    private void tapChart(float x, float y) {
        final int plane = s.getInt(MAP);
        int best = -1;
        float near = 52 * u;
        for (int i = 0; i < PLACE_COUNT; i++) {
            if (s.placeShown(i)) {
                float d = (float) Math.hypot(x - placeAtX(plane, i), y - placeAtY(plane, i));
                if (d < near) {
                    near = d;
                    best = i;
                }
            }
        }
        if (course && best >= 0 && best == coursePlace) {
            course = false; // the same place again takes it off
            return;
        }
        course = true;
        coursePlace = best;
        courseX = best >= 0 ? s.placeX[plane * PLACE_COUNT + best] : (x - chartX) / chartCell;
        courseY = best >= 0 ? s.placeY[plane * PLACE_COUNT + best] : (y - chartY) / chartCell;
    }

    // ---- battles ----

    /** What holds a slot (the battle member's status word, +0x1C), as tags; returns the last one's right edge. */
    private float statuses(Canvas c, int status, float left, float cy, float right, float size) {
        final int[] bits = {0x100, 0x4000, 0x80, 0x400, 0x800, 0x200, 0x1000, 0x40000, 0x80000, 0x100000,
                0x200000};
        final String[] words = {"Down", "Stone", "Poison", "Asleep", "Confused", "Silent", "Weary", "Mending",
                "Weakened", "Strong", "Quick"};
        final int[] colors = {0xFF6B2A22, 0xFF7B756C, 0xFF7E4BA6, 0xFF4B62A8, 0xFFB8607A, 0xFF5A6A78, 0xFF8A6A3A,
                0xFF3F9A62, 0xFF8C4A54, 0xFFD0702A, 0xFF3A9DB8};
        float x = left;
        for (int i = 0; i < bits.length; i++) {
            if ((status & bits[i]) != 0) {
                if (x + a.width(words[i], size, a.bold) + 20 * u > right) {
                    break;
                }
                x = a.tag(c, words[i], x, cy, size, colors[i]) + 6 * u;
            }
        }
        return x;
    }

    private void battlePage(Canvas c) {
        // The Spirit, with the round before it.
        final float top = inner.top;
        float x = inner.left;
        int round = s.getInt(ROUND);
        if (round > 0) {
            x += a.write(c, "Round " + round, x, top + 26 * u, 38, a.p.inkSoft, a.title, CompanionArt.LEFT, 0) + 34 * u;
        }
        spirit(c, x, inner.right, top + 26 * u, 40);
        // The party along the bottom.
        final int n = Math.max(1, s.members());
        final float gap = 16 * u, partyH = 250 * u;
        final float w = Math.min((inner.width() - gap * (n - 1)) / n, 380 * u);
        x = inner.centerX() - (n * w + (n - 1) * gap) / 2;
        for (int i = 0; i < 4; i++) {
            if (s.memberIs(i)) {
                fighterCard(c, i, new RectF(x, inner.bottom - partyH, x + w, inner.bottom));
                x += w + gap;
            }
        }
        foes(c, new RectF(inner.left, top + 68 * u, inner.right, inner.bottom - partyH - 20 * u));
    }

    private void spirit(Canvas c, float left, float right, float cy, float size) {
        int spirit = s.getInt(SPIRIT), most = s.getInt(SPIRIT_MAX);
        left += a.write(c, "Spirit", left, cy, size, a.p.accent, a.title, CompanionArt.LEFT, 0) + 20 * u;
        Meter m = meter(16, 1, spirit, most);
        a.gauge(c, left, cy - 17 * u, right - 170 * u, cy + 17 * u, m.shown, m.shown, CompanionArt.SPIRIT);
        if (most > 0) { // a battle opens before the crew's Spirit is set
            numbers(c, spirit, most, right, cy, size, a.p.ink);
        }
    }

    private void fighterCard(Canvas c, int i, RectF r) {
        final int at = s.member(i), hp = s.getShort(at + HP), most = s.getShort(at + HP_MAX);
        final int stone = s.getShort(s.detail(i) + WEAPON_ELEMENT);
        a.card(c, r, false);
        final float cx = r.left + 64 * u, cy = r.top + 62 * u;
        face(c, i, cx, cy, 47 * u);
        final float x0 = r.left + 18 * u, x1 = r.right - 18 * u, name = cx + 62 * u;
        a.write(c, s.text(at, NAME), name, r.top + 46 * u, 40, a.p.ink, a.title, CompanionArt.LEFT, x1 - name);
        final int status = s.getInt(at + STATUS);
        final boolean tags = (status & 0x3C5F80) != 0;
        // What holds a member takes the row of the magic points, which then stand where the level was.
        a.write(c, tags ? "MP " + s.getShort(at + MP) : "Lv " + s.getShort(at + LEVEL), name, r.top + 88 * u, 30,
                tags ? a.p.ink : a.p.inkSoft, tags ? a.bold : a.plain, CompanionArt.LEFT, x1 - 44 * u - name);
        if (stone >= 0 && stone < 6) { // the colour the weapon is set to
            a.stone(c, x1 - 18 * u, r.top + 88 * u, 19 * u, stone, false);
        }
        a.write(c, "HP", x0, r.top + 136 * u, 28, a.p.inkSoft, a.bold, CompanionArt.LEFT, 0);
        numbers(c, hp, most, x1, r.top + 135 * u, 36, healthInk(hp, most));
        health(c, i, x0, r.top + 157 * u, x1, r.top + 179 * u);
        if (tags) {
            statuses(c, status, x0, r.top + 217 * u, x1, 26);
        } else {
            a.write(c, "MP", x0, r.top + 217 * u, 28, a.p.inkSoft, a.bold, CompanionArt.LEFT, 0);
            magic(c, i, x0 + 54 * u, r.top + 210 * u, x1 - 98 * u, r.top + 224 * u);
            numbers(c, s.getShort(at + MP), s.getShort(at + MP_MAX), x1, r.top + 216 * u, 30, a.p.ink);
        }
    }

    /** The foes: one large, or two abreast and as many deep as it takes. */
    private void foes(Canvas c, RectF r) {
        int n = 0;
        for (int i = 0; i < 8; i++) {
            n += s.enemyIs(i) ? 1 : 0;
        }
        if (n == 0) {
            return;
        }
        final int across = n == 1 ? 1 : 2, deep = (n + across - 1) / across;
        final float gap = 14 * u, h = Math.min(300 * u, (r.height() - gap * (deep - 1)) / deep);
        final float w = n == 1 ? Math.min(760 * u, r.width()) : (r.width() - gap) / 2;
        final float top = r.centerY() - (deep * h + (deep - 1) * gap) / 2;
        for (int i = 0, k = 0; i < 8; i++) {
            if (!s.enemyIs(i)) {
                continue;
            }
            boolean alone = k == n - 1 && k % across == 0; // the odd one out stands in the middle
            float x = alone ? r.centerX() - w / 2 : r.left + (k % across) * (w + gap);
            float y = top + (k / across) * (h + gap);
            foeCard(c, i, new RectF(x, y, x + w, y + h));
            k++;
        }
    }

    /**
     * A foe: its face, its name in the game's own lettering, what holds it, its health, and how it takes the
     * six stones. Three heights: large for one or two foes, middling to four, a strip for more.
     */
    private void foeCard(Canvas c, int i, RectF r) {
        final int at = s.enemy(i), hp = s.getInt(at + ENEMY_HP), most = s.getInt(at + ENEMY_HP_MAX);
        final int status = s.getInt(at + ENEMY_STATUS);
        final boolean strip = r.height() < 182 * u, large = r.height() > 240 * u; // the stones need their own row
        a.card(c, r, false);
        final float radius = Math.min(r.height() / 2 - 12 * u, (large ? 84 : 62) * u);
        final float x0 = r.left + 2 * radius + 36 * u, x1 = r.right - 20 * u;
        a.medallion(c, r.left + radius + 18 * u, large ? r.top + radius + 24 * u : r.centerY(), radius, s.foes[i], "?",
                0xFF6E3630, false);
        // The lettering was made for a dark box, so a dark ribbon lies behind it.
        final float scale = large ? 3 : strip ? 2.1f : 2.5f, nameH = PICTURE_H * scale * u,
                nameW = PICTURE_W * scale * u;
        final float nameY = r.top + (large ? 50 : strip ? 27 : 34) * u;
        path.reset();
        path.moveTo(x0 - 8 * u, nameY - nameH / 2 - 4 * u);
        path.lineTo(x0 + nameW + 20 * u, nameY - nameH / 2 - 4 * u);
        path.lineTo(x0 + nameW + 8 * u, nameY);
        path.lineTo(x0 + nameW + 20 * u, nameY + nameH / 2 + 4 * u);
        path.lineTo(x0 - 8 * u, nameY + nameH / 2 + 4 * u);
        path.close();
        a.fill.setColor(a.p.night ? 0xFF0A1220 : 0xFF3A2314);
        c.drawPath(path, a.fill);
        if (s.getInt(at + ENEMY_PICTURE) != 0 && s.names[i] != null) {
            box.set(x0, nameY - nameH / 2, x0 + nameW, nameY + nameH / 2);
            c.drawBitmap(s.names[i], null, box, a.crisp);
        } else {
            a.write(c, s.text(at, NAME), x0 + 4 * u, nameY, large ? 40 : 30, 0xFFF6E6BE, a.title, CompanionArt.LEFT,
                    nameW);
        }
        final float after = x0 + nameW + 32 * u;
        if (large) {
            statuses(c, status, x0, r.top + 108 * u, x1, 27);
        } else if (!strip) {
            statuses(c, status, after, nameY, x1, 25);
        }
        if (on[SET_FOE_HP]) {
            final float y = large ? r.top + 158 * u : strip ? r.bottom - 27 * u : r.top + 84 * u,
                    size = strip ? 31 : 36;
            Meter m = meter(8 + i, 1 + most, hp, most);
            float w = a.width(most + " / " + most, size, a.bold);
            a.gauge(c, x0, y - 12 * u, x1 - w, y + 12 * u, m.shown, m.trail, CompanionArt.FOE);
            numbers(c, hp, most, x1, y, size, a.p.ink);
        }
        if (!on[SET_FOE_STONES]) {
            return;
        }
        // A bright stone hurts it more, a pale one is as any other, a struck-out one hurts it less.
        final float left = large ? r.left + 20 * u : x0;
        final float each = strip ? Math.min(40 * u, (x1 - after) / 6) : (x1 - left) / 6;
        for (int k = 0; k < 6; k++) {
            final int rating = s.now.get(at + ENEMY_ELEMENTS + k);
            final float x = strip ? x1 - each * (5 - k) - 14 * u : left + each * (k + 0.5f);
            final float y = strip ? nameY : r.bottom - (large ? 72 : 62) * u, size = large ? 26 : strip ? 17 : 20;
            a.stone(c, x, y, (rating > 10 ? size : size * 0.75f) * u, k, rating <= 10);
            if (rating < 10) {
                a.line.setColor(a.p.inkSoft);
                a.line.setStrokeWidth(3 * u);
                c.drawLine(x - size * 0.8f * u, y + size * 0.8f * u, x + size * 0.8f * u, y - size * 0.8f * u, a.line);
            }
            if (!strip && rating != 10) {
                a.write(c, factor(rating), x, r.bottom - (large ? 26 : 23) * u, large ? 32 : 28,
                        rating > 10 ? a.p.accent : a.p.inkSoft, a.bold, CompanionArt.CENTER, each - 6 * u);
            }
        }
    }

    /** A rating as a damage factor: 15 is "x1.5", 5 "x.5", 0 "0". */
    static String factor(int rating) {
        if (rating == 0) {
            return "0";
        }
        String t = rating % 10 == 0 ? String.valueOf(rating / 10) : String.valueOf(rating / 10f);
        return "x" + (t.startsWith("0.") ? t.substring(1) : t.startsWith("-0.") ? "-" + t.substring(2) : t);
    }

    /** Two ships, broadside to broadside. */
    private void shipBattlePage(Canvas c) {
        spirit(c, inner.left, inner.right, inner.top + 34 * u, 46);
        final float gap = 24 * u, top = inner.top + 96 * u, h = (inner.bottom - top - gap) / 2;
        for (int i = 0; i < 2; i++) {
            final int hp = s.getInt(i == 0 ? ENEMY_SHIP_HP : SHIP_HP),
                    most = s.getInt(i == 0 ? ENEMY_SHIP_HP_MAX : SHIP_HP_MAX);
            RectF r = new RectF(inner.left, top + i * (h + gap), inner.right, top + i * (h + gap) + h);
            a.card(c, r, false);
            final float cx = i == 0 ? r.right - 150 * u : r.left + 150 * u;
            c.save();
            c.scale(i == 0 ? -1 : 1, 1, cx, r.centerY());
            a.galleon(c, cx, r.centerY() + 14 * u, 240 * u, i == 0 ? 0xFF9C3329 : 0xFF2F6FA0, 0xFFF6EBD0);
            c.restore();
            final float x0 = i == 0 ? r.left + 36 * u : r.left + 290 * u,
                    x1 = i == 0 ? r.right - 290 * u : r.right - 36 * u;
            a.write(c, i == 0 ? "The enemy's ship" : "Your ship", x0, r.top + h * 0.34f, 52, a.p.ink, a.title,
                    CompanionArt.LEFT,
                    (x1 - x0) * 0.6f);
            if (i == 0 && !on[SET_FOE_HP]) {
                continue;
            }
            if (most > 0) {
                numbers(c, hp, most, x1, r.top + h * 0.34f + 2 * u, 50, i == 0 ? a.p.ink : healthInk(hp, most));
            }
            Meter m = meter(17 + i, 1 + most, hp, most);
            a.gauge(c, x0, r.top + h * 0.55f, x1, r.top + h * 0.55f + 46 * u, m.shown, m.trail,
                    i == 0 ? CompanionArt.FOE : CompanionArt.healthColor(most > 0 ? hp / (float) most : 0));
        }
    }

    // ---- the party ----

    private void partyPage(Canvas c) {
        final int n = s.members();
        if (n == 0) {
            a.write(c, "No party yet", inner.centerX(), inner.centerY(), 46, a.p.inkSoft, a.title, CompanionArt.CENTER,
                    0);
            return;
        }
        final float gap = 16 * u, w = Math.min((inner.width() - gap * (n - 1)) / n, 400 * u);
        float x = inner.centerX() - (n * w + (n - 1) * gap) / 2;
        for (int i = 0; i < 4; i++) {
            if (s.memberIs(i)) {
                sheet(c, i, new RectF(x, inner.top, x + w, inner.bottom));
                x += w + gap;
            }
        }
    }

    /** All there is to know of one member. */
    private void sheet(Canvas c, int i, RectF r) {
        final int at = s.member(i), detail = s.detail(i), hp = s.getShort(at + HP), most = s.getShort(at + HP_MAX);
        a.card(c, r, false);
        final float x0 = r.left + 16 * u, x1 = r.right - 16 * u, k = r.height() / (728 * u);
        float y = r.top;
        face(c, i, r.left + 66 * u, y + 66 * u, 50 * u);
        a.write(c, s.text(at, NAME), r.left + 128 * u, y + 48 * u, 42, a.p.ink, a.title, CompanionArt.LEFT,
                x1 - r.left - 128 * u);
        final int stone = s.getShort(detail + WEAPON_ELEMENT);
        a.write(c, (r.width() > 330 * u ? "Level " : "Lv ") + s.getShort(at + LEVEL), r.left + 130 * u, y + 92 * u, 29,
                a.p.inkSoft, a.plain, CompanionArt.LEFT, x1 - 44 * u - r.left - 130 * u);
        if (stone >= 0 && stone < 6) { // the colour the weapon is set to
            a.stone(c, x1 - 18 * u, y + 92 * u, 19 * u, stone, false);
        }
        y += 146 * u * k;
        a.write(c, "HP", x0, y + 6 * u, 28, a.p.inkSoft, a.bold, CompanionArt.LEFT, 0);
        numbers(c, hp, most, x1, y + 5 * u, 34, healthInk(hp, most));
        health(c, i, x0, y + 26 * u, x1, y + 46 * u);
        y += 74 * u * k;
        a.write(c, "MP", x0, y + 6 * u, 28, a.p.inkSoft, a.bold, CompanionArt.LEFT, 0);
        numbers(c, s.getShort(at + MP), s.getShort(at + MP_MAX), x1, y + 5 * u, 31, a.p.ink);
        magic(c, i, x0, y + 26 * u, x1, y + 40 * u);
        y += 68 * u * k;
        final float label = a.write(c, "Next level", x0, y + 6 * u, 28, a.p.inkSoft, a.plain, CompanionArt.LEFT, 0);
        a.write(c, String.format(Locale.US, "%,d", Math.max(0, s.getInt(detail + EXP_NEXT))), x1, y + 6 * u, 32,
                a.p.ink, a.bold, CompanionArt.RIGHT, x1 - x0 - label - 12 * u);
        y += 32 * u * k;
        a.rule(c, x0, x1, y);
        y += 30 * u * k;
        final int[] gear = {WEAPON, ARMOR, ACCESSORY};
        final String[] bare = {"No weapon", "No armor", "No accessory"};
        for (int g = 0; g < 3; g++) {
            String name = s.text(detail + gear[g], GEAR_LENGTH);
            a.write(c, name.isEmpty() ? bare[g] : name, x0, y, 31, name.isEmpty() ? a.p.inkSoft : a.p.ink, a.plain,
                    CompanionArt.LEFT, x1 - x0);
            y += 48 * u * k;
        }
        y -= 14 * u * k;
        a.rule(c, x0, x1, y);
        y += 30 * u * k;
        final String[] labels = {"Attack", "Defense", "Magic def.", "Hit", "Dodge", "Quick", "Power", "Will", "Vigor",
                "Agile"};
        final int[] stats = {ATTACK, DEFENSE, MAGIC_DEFENSE, HIT, DODGE, QUICK, POWER, WILL, VIGOR, AGILE};
        // Two columns of them where there is the width, else the six that fighting asks about.
        final boolean wide = r.width() > 330 * u;
        final int count = wide ? 10 : 6, rows = wide ? 5 : 6;
        final float step = Math.min(44 * u, (r.bottom - 12 * u - y) / (rows - 0.45f)), mid = (x0 + x1) / 2;
        for (int j = 0; j < count; j++) {
            float left = j < rows ? x0 : mid + 12 * u, right = wide && j < rows ? mid - 12 * u : x1,
                    cy = y + (j % rows) * step;
            float w = a.write(c, String.valueOf(s.stat(i, stats[j])), right, cy, 31, a.p.ink, a.bold,
                    CompanionArt.RIGHT, 0);
            a.write(c, labels[j], left, cy, wide ? 26 : 29, a.p.inkSoft, a.plain, CompanionArt.LEFT,
                    right - left - w - 8 * u);
        }
    }

    // ---- the items ----

    private void itemsPage(Canvas c) {
        final float side = 268 * u, gap = 24 * u;
        final float step = inner.height() / KINDS.length;
        int[] held = new int[KINDS.length];
        for (Item item : s.items) {
            for (int i = 0; i < KIND_IDS.length; i++) {
                held[i] += KIND_IDS[i] == item.kind ? 1 : 0;
            }
        }
        for (int i = 0; i < KINDS.length; i++) {
            RectF r = new RectF(inner.left, inner.top + i * step, inner.left + side,
                    inner.top + (i + 1) * step - 10 * u);
            if (i == kind || pressed == HIT_KIND + i) {
                a.card(c, r, true);
            }
            a.write(c, KINDS[i], r.left + 18 * u, r.centerY(), 35, i == kind ? a.p.accent : held[i] > 0 ? a.p.ink
                    : a.p.inkSoft,
                    a.title, CompanionArt.LEFT, side - 84 * u);
            a.write(c, held[i] > 0 ? String.valueOf(held[i]) : "", r.right - 18 * u, r.centerY(), 27, a.p.inkSoft,
                    a.plain,
                    CompanionArt.RIGHT, 0);
            hit(r, HIT_KIND + i);
        }
        a.line.setColor(a.p.inkFaint);
        a.line.setStrokeWidth(2 * u);
        c.drawLine(inner.left + side + gap / 2, inner.top + 6 * u, inner.left + side + gap / 2, inner.bottom - 6 * u,
                a.line);
        final RectF list = new RectF(inner.left + side + gap, inner.top, inner.right, inner.bottom - 126 * u);
        if (held[kind] == 0) {
            a.write(c, "Nothing here yet", list.centerX(), inner.centerY(), 42, a.p.inkSoft, a.title,
                    CompanionArt.CENTER, 0);
            scrollMost = scroll = 0;
            return;
        }
        final float row = list.height() / Math.max(1, Math.round(list.height() / (84 * u))),
                w = (list.width() - 14 * u) / 2;
        final int rows = (held[kind] + 1) / 2;
        scrollMost = Math.max(0, rows * row - list.height());
        if (!dragging && Math.abs(fling) > 20 * u) {
            scroll += fling * dt;
            fling *= Math.max(0, 1 - 4 * dt);
            moving = true;
        }
        scroll = Math.max(0, Math.min(scrollMost, scroll));
        c.save();
        c.clipRect(list.left - 6 * u, list.top - 2 * u, list.right + 6 * u, list.bottom);
        int k = 0;
        Item open = null;
        for (int i = 0; i < s.items.length; i++) {
            Item item = s.items[i];
            if (item.kind != KIND_IDS[kind]) {
                continue;
            }
            float x = list.left + (k % 2) * (w + 14 * u), y = list.top + (k / 2) * row - scroll;
            k++;
            if (item.id == chosen) {
                open = item;
            }
            if (y + row < list.top || y > list.bottom) {
                continue;
            }
            RectF r = new RectF(x, y + 2 * u, x + w, y + row - 8 * u);
            if (item.id == chosen || pressed == HIT_ITEM + i) {
                a.card(c, r, item.id == chosen);
            } else {
                a.rule(c, r.left + 6 * u, r.right - 6 * u, r.bottom + 2 * u);
            }
            float cw = a.write(c, "x" + item.held, r.right - 14 * u, r.centerY(), 32, a.p.ink, a.bold,
                    CompanionArt.RIGHT, 0);
            if (item.inUse > 0) { // worn by someone, or fitted to the ship
                a.diamond(c, r.right - cw - 34 * u, r.centerY(), 9 * u, a.p.accent);
                cw += 40 * u;
            }
            a.write(c, item.name, r.left + 14 * u, r.centerY(), 33, a.p.ink, a.plain, CompanionArt.LEFT,
                    w - cw - 40 * u);
            RectF seen = new RectF(r);
            if (seen.intersect(list)) {
                hit(seen, HIT_ITEM + i);
            }
        }
        c.restore();
        if (scrollMost > 0) {
            float track = list.height(), thumb = Math.max(50 * u, track * list.height() / (rows * row));
            float y = list.top + (track - thumb) * scroll / scrollMost;
            box.set(inner.right + 6 * u, y, inner.right + 12 * u, y + thumb);
            a.fill.setColor(CompanionArt.alpha(a.p.inkSoft, 150));
            c.drawRoundRect(box, 3 * u, 3 * u, a.fill);
        }
        RectF about = new RectF(list.left, inner.bottom - 112 * u, inner.right, inner.bottom);
        a.card(c, about, false);
        if (open != null && !open.text.isEmpty()) {
            a.paragraph(c, open.text, about.left + 22 * u, about.top + 36 * u, 30, a.p.ink, about.width() - 44 * u, 2);
        } else {
            a.write(c, "Tap one to read about it. A red mark is worn or fitted.", about.left + 22 * u, about.centerY(),
                    29,
                    a.p.inkSoft, a.plain, CompanionArt.LEFT, about.width() - 44 * u);
        }
    }

    // ---- the journal ----

    private void journalPage(Canvas c) {
        final float mid = inner.left + inner.width() * 0.5f, l = inner.left, r = mid - 26 * u;
        String title = s.text(TITLE, PLACE_LENGTH);
        float y = inner.top + 34 * u;
        a.heading(c, title.isEmpty() ? "The voyage" : title, l, r, y, 46);
        int seconds = s.getInt(PLAY_TIME);
        y += 84 * u;
        fact(c, "Time played", String.format(Locale.US, "%d:%02d:%02d", seconds / 3600, seconds / 60 % 60,
                seconds % 60), l, r, y);
        y += 72 * u;
        fact(c, "Gold", String.format(Locale.US, "%,d", s.getInt(GOLD)), l, r, y);
        y += 72 * u;
        fact(c, "Foes beaten", String.format(Locale.US, "%,d", s.getInt(ENEMIES_DEFEATED)), l, r, y);
        y += 88 * u;
        y = tally(c, "Discoveries", s.getShort(DISCOVERIES), s.getShort(DISCOVERIES_ALL), CompanionArt.EXP, l, r, y);
        if (s.getShort(CHAMS) > 0) { // unheard of until the first is found
            y = tally(c, "Chams", s.getShort(CHAMS), 30, CompanionArt.HP, l, r, y);
        }
        if (s.getShort(ABIRIK_CHAMS) > 0) {
            tally(c, "Abirik Chams", s.getShort(ABIRIK_CHAMS), 3, CompanionArt.MP, l, r, y);
        }
        // The crew.
        final float cl = mid + 26 * u, cr = inner.right;
        final int crew = s.getInt(CREW), aboard = Integer.bitCount(crew);
        a.line.setColor(a.p.inkFaint);
        a.line.setStrokeWidth(2 * u);
        c.drawLine(mid, inner.top + 6 * u, mid, inner.bottom - 6 * u, a.line);
        a.heading(c, "The crew", cl, cr, inner.top + 34 * u, 46);
        if (aboard == 0) {
            a.galleon(c, (cl + cr) / 2, inner.centerY() - 50 * u, 270 * u, 0xFF8A5A2C, a.p.card);
            a.write(c, "No one has signed on yet", (cl + cr) / 2, inner.centerY() + 90 * u, 36, a.p.inkSoft, a.title,
                    CompanionArt.CENTER, cr - cl);
            return;
        }
        final float top = inner.top + 104 * u, step = (inner.bottom - top) / 11, w = (cr - cl - 24 * u) / 2;
        for (int i = 0, k = 0; i < CREW_COUNT; i++) {
            if ((crew >> i & 1) == 0) {
                continue;
            }
            float x = cl + (k % 2) * (w + 24 * u), cy = top + (k / 2) * step + step / 2 - 6 * u;
            a.diamond(c, x + 10 * u, cy, 7 * u, a.p.accent);
            a.write(c, s.crewNames[i], x + 30 * u, cy, 34, a.p.ink, a.plain, CompanionArt.LEFT, w - 34 * u);
            a.rule(c, x, x + w, cy + step / 2 - 2 * u);
            k++;
        }
    }

    private void fact(Canvas c, String what, String value, float l, float r, float cy) {
        float w = a.write(c, value, r, cy, 38, a.p.ink, a.bold, CompanionArt.RIGHT, (r - l) * 0.55f);
        a.write(c, what, l, cy, 36, a.p.inkSoft, a.title, CompanionArt.LEFT, r - l - w - 20 * u);
        a.rule(c, l, r, cy + 34 * u);
    }

    private float tally(Canvas c, String what, int count, int all, int color, float l, float r, float y) {
        a.write(c, what, l, y, 36, a.p.inkSoft, a.title, CompanionArt.LEFT, 0);
        numbers(c, count, all, r, y, 36, a.p.ink);
        a.gauge(c, l, y + 28 * u, r, y + 50 * u, all > 0 ? count / (float) all : 0, 0, color);
        return y + 110 * u;
    }

    // ---- the settings ----

    private void settingsPage(Canvas c) {
        final float step = inner.height() / SETTINGS;
        for (int i = 0; i < SETTINGS; i++) {
            RectF r = new RectF(inner.left, inner.top + i * step, inner.right, inner.top + (i + 1) * step - 14 * u);
            a.card(c, r, pressed == HIT_SETTING + i);
            a.write(c, SETTING_TEXT[i][0], r.left + 28 * u, r.centerY() - 20 * u, 42, a.p.ink, a.title,
                    CompanionArt.LEFT,
                    r.width() - 220 * u);
            a.write(c, SETTING_TEXT[i][1], r.left + 28 * u, r.centerY() + 25 * u, 28, a.p.inkSoft, a.plain,
                    CompanionArt.LEFT,
                    r.width() - 220 * u);
            float w = 124 * u, h = 60 * u, x = r.right - w - 30 * u, cy = r.centerY();
            box.set(x, cy - h / 2, x + w, cy + h / 2);
            a.fill.setColor(on[i] ? CompanionArt.HP : a.p.trough);
            c.drawRoundRect(box, h / 2, h / 2, a.fill);
            a.line.setColor(a.p.cardEdge);
            a.line.setStrokeWidth(3 * u);
            c.drawRoundRect(box, h / 2, h / 2, a.line);
            a.medallion(c, on[i] ? x + w - h / 2 : x + h / 2, cy, h / 2 - 4 * u, null, null, CompanionArt.BRASS, false);
            hit(r, HIT_SETTING + i);
        }
    }

    // ---- touch ----

    private int under(float x, float y) {
        for (int i = hitCount - 1; i >= 0; i--) {
            if (hits[i].contains(x, y)) {
                return hitIds[i];
            }
        }
        return -1;
    }

    private void press(int id, float x, float y) {
        if (id < 0) {
            return;
        }
        if (id < TABS) {
            tab = id;
            tabBefore = -1;
            chosen = -1;
        } else if (id == HIT_FAST || id == HIT_SAVE || id == HIT_BATTLES) {
            s.source.command(id == HIT_FAST ? COMMAND_FAST_TOGGLE : id == HIT_SAVE ? COMMAND_SAVE
                    : COMMAND_ENCOUNTERS_TOGGLE);
        } else if (id == HIT_SWITCH) {
            chartOnFoot = !chartOnFoot;
        } else if (id == HIT_COURSE) {
            course = false;
        } else if (id == HIT_CHART) {
            tapChart(x, y);
        } else if (id >= HIT_ITEM) {
            int i = id - HIT_ITEM;
            chosen = i < s.items.length && s.items[i].id != chosen ? s.items[i].id : -1;
        } else if (id >= HIT_SETTING) {
            int i = id - HIT_SETTING;
            on[i] = !on[i];
            saved.edit().putBoolean(SETTING_KEYS[i], on[i]).apply();
            if (i == SET_NIGHT) {
                applyPaper();
            }
        } else if (id >= HIT_KIND) {
            kind = id - HIT_KIND;
            chosen = -1;
            scroll = fling = 0;
        }
        if (on[SET_BUZZ]) {
            performHapticFeedback(HapticFeedbackConstants.VIRTUAL_KEY);
        }
    }

    @Override
    public boolean onTouchEvent(MotionEvent event) {
        final float x = event.getX(), y = event.getY();
        switch (event.getActionMasked()) {
            case MotionEvent.ACTION_DOWN:
                pressed = under(x, y);
                downX = x;
                downY = y;
                dragFrom = scroll;
                dragging = false;
                fling = 0;
                velocity = VelocityTracker.obtain();
                velocity.addMovement(event);
                break;
            case MotionEvent.ACTION_MOVE:
                if (velocity != null) {
                    velocity.addMovement(event);
                }
                if (!dragging && tab == TAB_ITEMS && scrollMost > 0 && Math.abs(y - downY) > slop
                        && downY < page.bottom) {
                    dragging = true;
                    pressed = -1;
                }
                if (dragging) {
                    scroll = Math.max(0, Math.min(scrollMost, dragFrom + downY - y));
                } else if (pressed >= 0 && under(x, y) != pressed) {
                    pressed = -1; // slid off it
                }
                break;
            case MotionEvent.ACTION_UP:
                if (dragging && velocity != null) {
                    velocity.computeCurrentVelocity(1000);
                    fling = -velocity.getYVelocity();
                } else if (pressed >= 0 && under(x, y) == pressed) {
                    press(pressed, x, y);
                }
                endTouch();
                break;
            case MotionEvent.ACTION_CANCEL:
                endTouch();
                break;
            default:
                break;
        }
        invalidate();
        return true;
    }

    private void endTouch() {
        pressed = -1;
        dragging = false;
        if (velocity != null) {
            velocity.recycle();
            velocity = null;
        }
    }
}
