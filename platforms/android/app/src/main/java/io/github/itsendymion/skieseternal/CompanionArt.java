package io.github.itsendymion.skieseternal;

import android.graphics.Bitmap;
import android.graphics.BitmapShader;
import android.graphics.BlurMaskFilter;
import android.graphics.Canvas;
import android.graphics.Color;
import android.graphics.ColorMatrix;
import android.graphics.ColorMatrixColorFilter;
import android.graphics.LinearGradient;
import android.graphics.Paint;
import android.graphics.Path;
import android.graphics.RadialGradient;
import android.graphics.RectF;
import android.graphics.Shader;
import android.graphics.Typeface;

import java.util.Random;

/**
 * The second screen's look (fork feature): a captain's logbook on a desk, in two papers. Leather,
 * paper, brass, stones and icons are all drawn here from shapes, so no picture ships with it.
 * Sizes are in `u`, one pixel of the Thor's 1240 x 1080 bottom screen.
 */
final class CompanionArt {
    /** The colours of one paper. */
    static final class Palette {
        int desk, deskLow, onDesk, onDeskSoft;   // the leather, and the writing on it
        int paper, paperLow, card, cardEdge;     // the page, and the slips on it
        int ink, inkSoft, inkFaint, accent;      // the writing on the page
        int trough, fog, fogInk, regionAlpha;    // gauges; the chart where no one has been
        int low;                                 // health that is nearly gone
        boolean night;
    }

    static final int BRASS = 0xFFC99A45, BRASS_LIGHT = 0xFFF6DC9A, BRASS_DARK = 0xFF7A5220;
    static final int HP = 0xFF4FA35B, HP_MID = 0xFFD99A2B, HP_LOW = 0xFFCB3B2E, MP = 0xFF3E7FC1, SPIRIT = 0xFFE39A2D,
            FOE = 0xFFB8392F, EXP = 0xFF8D6BB8;
    /** The six stones, in the game's order: green, red, purple, blue, yellow, silver. */
    static final int[] STONES = {0xFF37A860, 0xFFD5402F, 0xFF9150C9, 0xFF3478D6, 0xFFE9BE2F, 0xFFC3CBD6};
    /** Washes for the chart's regions. */
    static final int[] WASHES = {0xFF6FA8B8, 0xFFB98A54, 0xFF7FA468, 0xFFB56A56, 0xFF8C82B4, 0xFFC7A548, 0xFF5E93A8,
            0xFFA6789C, 0xFF6BA08C, 0xFFC08468, 0xFF7C90BC, 0xFF95A05A, 0xFFAF7F8E, 0xFF5F9FA0, 0xFFBFA070, 0xFF8894A0};

    static final int LEFT = 0, CENTER = 1, RIGHT = 2;
    // Icons.
    static final int I_CHART = 0, I_BATTLE = 1, I_PARTY = 2, I_ITEMS = 3, I_JOURNAL = 4, I_GEAR = 5, I_FAST = 6,
            I_SAVE = 7, I_TIME = 8, I_COIN = 9, I_PIN = 10;

    final Paint fill = new Paint(Paint.ANTI_ALIAS_FLAG);
    final Paint line = new Paint(Paint.ANTI_ALIAS_FLAG);
    final Paint ink = new Paint(Paint.ANTI_ALIAS_FLAG | Paint.SUBPIXEL_TEXT_FLAG);
    final Paint image = new Paint(Paint.ANTI_ALIAS_FLAG | Paint.FILTER_BITMAP_FLAG);
    final Paint crisp = new Paint();
    final Typeface title, plain, bold;
    private final RectF box = new RectF();
    private final Path path = new Path();
    private final ColorMatrixColorFilter grey;
    Palette p = parchment();
    float u = 1;

    CompanionArt(Typeface title) {
        this.title = title != null ? title : Typeface.create(Typeface.SERIF, Typeface.NORMAL);
        plain = Typeface.create(Typeface.SERIF, Typeface.NORMAL);
        bold = Typeface.create(Typeface.SERIF, Typeface.BOLD);
        line.setStyle(Paint.Style.STROKE);
        line.setStrokeCap(Paint.Cap.ROUND);
        line.setStrokeJoin(Paint.Join.ROUND);
        crisp.setFilterBitmap(false); // on by default since Android 9
        ColorMatrix m = new ColorMatrix();
        m.setSaturation(0.05f);
        grey = new ColorMatrixColorFilter(m);
    }

    static Palette parchment() {
        Palette p = new Palette();
        p.desk = 0xFF4A2C1B; p.deskLow = 0xFF23130B; p.onDesk = 0xFFF6E6BE; p.onDeskSoft = 0xFFCDAE7C;
        p.paper = 0xFFEEDDB2; p.paperLow = 0xFFDCC189; p.card = 0xFFF8EED2; p.cardEdge = 0xFFB08B52;
        p.ink = 0xFF2C1A0D; p.inkSoft = 0xFF75552F; p.inkFaint = 0x5575552F; p.accent = 0xFFA0301F;
        p.trough = 0xFFCDB280; p.fog = 0xFFEDE4CC; p.fogInk = 0x7A8C98A0; p.regionAlpha = 128;
        p.low = HP_LOW;
        return p;
    }

    static Palette night() {
        Palette p = new Palette();
        p.desk = 0xFF0D1522; p.deskLow = 0xFF04070C; p.onDesk = 0xFFF1E2BC; p.onDeskSoft = 0xFF9FA9BA;
        p.paper = 0xFF17263C; p.paperLow = 0xFF0F1A2B; p.card = 0xFF20334E; p.cardEdge = 0xFF4A6183;
        p.ink = 0xFFF3E8CB; p.inkSoft = 0xFFAEBBCD; p.inkFaint = 0x40AEBBCD; p.accent = 0xFFF0BC57;
        p.trough = 0xFF0A1220; p.fog = 0xFF223249; p.fogInk = 0x558FA3BF; p.regionAlpha = 104;
        p.low = 0xFFFF7F6B;
        p.night = true;
        return p;
    }

    static int alpha(int color, int a) { return (color & 0xFFFFFF) | (a << 24); }

    static int mix(int a, int b, float t) {
        return Color.argb(Math.round(Color.alpha(a) + (Color.alpha(b) - Color.alpha(a)) * t),
                Math.round(Color.red(a) + (Color.red(b) - Color.red(a)) * t),
                Math.round(Color.green(a) + (Color.green(b) - Color.green(a)) * t),
                Math.round(Color.blue(a) + (Color.blue(b) - Color.blue(a)) * t));
    }

    // ---- writing ----

    float width(String s, float size, Typeface face) {
        ink.setTypeface(face);
        ink.setTextSize(size * u);
        return ink.measureText(s);
    }

    /** Writes `s` with its middle on `cy`, smaller when it would pass `most` wide; returns its width. */
    float write(Canvas c, String s, float x, float cy, float size, int color, Typeface face, int align, float most) {
        if (s == null || s.isEmpty()) {
            return 0;
        }
        float w = width(s, size, face);
        if (most > 0 && w > most) {
            ink.setTextSize(size * u * most / w);
            w = ink.measureText(s);
        }
        ink.setColor(color);
        Paint.FontMetrics m = ink.getFontMetrics();
        // The height of the capitals is what the eye centres.
        float baseline = cy + (-m.ascent) * (face == title ? 0.36f : 0.335f);
        c.drawText(s, align == LEFT ? x : align == RIGHT ? x - w : x - w / 2, baseline, ink);
        return w;
    }

    /** The same with a halo behind it, for writing over the chart. */
    void writeOver(Canvas c, String s, float x, float cy, float size, int color, int halo, Typeface face, int align,
                   float most) {
        ink.setStyle(Paint.Style.STROKE);
        ink.setStrokeWidth(7 * u);
        ink.setStrokeJoin(Paint.Join.ROUND);
        write(c, s, x, cy, size, halo, face, align, most);
        ink.setStyle(Paint.Style.FILL);
        write(c, s, x, cy, size, color, face, align, most);
    }

    /** Writes `s` over as many lines as it needs, at most `lines`. */
    void paragraph(Canvas c, String s, float x, float cy, float size, int color, float most, int lines) {
        width("", size, plain);
        String rest = s.trim();
        for (int i = 0; i < lines && !rest.isEmpty(); i++) {
            int n = ink.breakText(rest, true, most, null);
            if (n < rest.length() && i + 1 < lines) {
                int space = rest.lastIndexOf(' ', n);
                n = space > 0 ? space : n;
            } else if (n < rest.length()) {
                n = rest.length(); // the last line shrinks to fit
            }
            write(c, rest.substring(0, n).trim(), x, cy, size, color, plain, LEFT, most);
            rest = rest.substring(n).trim();
            cy += size * 1.3f * u;
            width("", size, plain);
        }
    }

    // ---- surfaces ----

    private Bitmap grain(int seed, int strength) {
        final int n = 192;
        int[] px = new int[n * n];
        Random r = new Random(seed);
        for (int i = 0; i < px.length; i++) {
            int v = r.nextInt(strength);
            px[i] = r.nextBoolean() ? v << 24 : (v << 24) | 0xFFFFFF;
        }
        return Bitmap.createBitmap(px, n, n, Bitmap.Config.ARGB_8888);
    }

    private void tile(Canvas c, RectF r, float radius, int seed, int strength) {
        fill.setColor(Color.BLACK);
        fill.setShader(new BitmapShader(grain(seed, strength), Shader.TileMode.REPEAT, Shader.TileMode.REPEAT));
        c.drawRoundRect(r, radius, radius, fill);
        fill.setShader(null);
    }

    /** The desk under everything. */
    void desk(Canvas c, float w, float h) {
        fill.setColor(Color.BLACK);
        fill.setShader(new RadialGradient(w / 2, h * 0.42f, Math.max(w, h) * 0.75f, p.desk, p.deskLow,
                Shader.TileMode.CLAMP));
        c.drawRect(0, 0, w, h, fill);
        fill.setShader(null);
        box.set(0, 0, w, h);
        tile(c, box, 0, 7, p.night ? 7 : 15);
    }

    /** The page: paper with a worn edge in a brass frame. */
    void page(Canvas c, RectF r) {
        fill.setMaskFilter(new BlurMaskFilter(18 * u, BlurMaskFilter.Blur.NORMAL));
        fill.setColor(0xA0000000);
        box.set(r.left, r.top + 6 * u, r.right, r.bottom + 6 * u);
        c.drawRoundRect(box, 14 * u, 14 * u, fill);
        fill.setMaskFilter(null);
        brassFrame(c, r, 14 * u, 9 * u);
        box.set(r.left + 7 * u, r.top + 7 * u, r.right - 7 * u, r.bottom - 7 * u);
        paper(c, new RectF(box), 8 * u);
        // A ruled border with a corner knot, as the game's own menus have.
        line.setShader(null);
        line.setColor(alpha(p.inkSoft, p.night ? 90 : 120));
        line.setStrokeWidth(2 * u);
        float in = 19 * u, k = 15 * u;
        float l = r.left + in, t = r.top + in, rr = r.right - in, b = r.bottom - in;
        path.reset();
        path.moveTo(l + k, t); path.lineTo(rr - k, t); path.quadTo(rr - k, t + k, rr, t + k);
        path.lineTo(rr, b - k); path.quadTo(rr - k, b - k, rr - k, b);
        path.lineTo(l + k, b); path.quadTo(l + k, b - k, l, b - k);
        path.lineTo(l, t + k); path.quadTo(l + k, t + k, l + k, t);
        c.drawPath(path, line);
        for (int i = 0; i < 4; i++) {
            float x = i % 2 == 0 ? l + 3 * u : rr - 3 * u, y = i < 2 ? t + 3 * u : b - 3 * u;
            diamond(c, x, y, 7 * u, alpha(p.accent, 190));
        }
    }

    void paper(Canvas c, RectF r, float radius) {
        fill.setColor(Color.BLACK);
        fill.setShader(new LinearGradient(r.left, r.top, r.right, r.bottom, p.paper, mix(p.paper, p.paperLow, 0.6f),
                Shader.TileMode.CLAMP));
        c.drawRoundRect(r, radius, radius, fill);
        // Stains, then the darker rim an old page has.
        Random random = new Random(11);
        c.save();
        c.clipRect(r);
        for (int i = 0; i < 14; i++) {
            float x = r.left + random.nextFloat() * r.width(), y = r.top + random.nextFloat() * r.height();
            float size = (60 + random.nextFloat() * 200) * u;
            fill.setShader(new RadialGradient(x, y, size, alpha(p.paperLow, p.night ? 60 : 70), alpha(p.paperLow, 0),
                    Shader.TileMode.CLAMP));
            c.drawCircle(x, y, size, fill);
        }
        fill.setShader(new RadialGradient(r.centerX(), r.centerY(), Math.max(r.width(), r.height()) * 0.72f,
                new int[] {0, 0, alpha(p.night ? 0xFF000000 : 0xFF6B4420, p.night ? 90 : 105)},
                new float[] {0, 0.62f, 1}, Shader.TileMode.CLAMP));
        c.drawRect(r, fill);
        fill.setShader(null);
        c.restore();
        tile(c, r, radius, 3, p.night ? 6 : 12);
    }

    void brassFrame(Canvas c, RectF r, float radius, float thick) {
        line.setColor(Color.BLACK);
        line.setShader(new LinearGradient(r.left, r.top, r.right, r.bottom,
                new int[] {BRASS_LIGHT, BRASS, BRASS_DARK, BRASS, BRASS_LIGHT, BRASS_DARK},
                new float[] {0, 0.18f, 0.42f, 0.6f, 0.78f, 1}, Shader.TileMode.CLAMP));
        line.setStrokeWidth(thick);
        box.set(r.left + thick / 2, r.top + thick / 2, r.right - thick / 2, r.bottom - thick / 2);
        c.drawRoundRect(box, radius, radius, line);
        line.setShader(null);
        line.setStrokeWidth(1.5f * u);
        line.setColor(0x90000000);
        box.set(r.left + thick, r.top + thick, r.right - thick, r.bottom - thick);
        c.drawRoundRect(box, Math.max(0, radius - thick), Math.max(0, radius - thick), line);
    }

    /** A slip of lighter paper lying on the page. */
    void card(Canvas c, RectF r, boolean lit) {
        fill.setColor(p.night ? 0x50000000 : 0x38503010);
        box.set(r.left + 2 * u, r.top + 5 * u, r.right + 2 * u, r.bottom + 5 * u);
        c.drawRoundRect(box, 12 * u, 12 * u, fill);
        fill.setColor(Color.BLACK);
        fill.setShader(new LinearGradient(0, r.top, 0, r.bottom, lit ? mix(p.card, BRASS_LIGHT, 0.35f) : p.card,
                mix(p.card, p.paperLow, lit ? 0.15f : 0.4f), Shader.TileMode.CLAMP));
        c.drawRoundRect(r, 12 * u, 12 * u, fill);
        fill.setShader(null);
        line.setStrokeWidth((lit ? 4 : 2.5f) * u);
        line.setColor(lit ? BRASS : p.cardEdge);
        c.drawRoundRect(r, 12 * u, 12 * u, line);
    }

    /** A ruled heading across [left, right]. */
    void heading(Canvas c, String s, float left, float right, float cy, float size) {
        float w = write(c, s, (left + right) / 2, cy, size, p.accent, title, CENTER, (right - left) * 0.8f);
        line.setColor(alpha(p.inkSoft, 130));
        line.setStrokeWidth(2 * u);
        float mid = (left + right) / 2, gap = w / 2 + 22 * u;
        if (mid - gap > left) {
            c.drawLine(left, cy, mid - gap, cy, line);
            c.drawLine(mid + gap, cy, right, cy, line);
            diamond(c, mid - gap, cy, 6 * u, alpha(p.accent, 200));
            diamond(c, mid + gap, cy, 6 * u, alpha(p.accent, 200));
        }
    }

    void rule(Canvas c, float left, float right, float y) {
        line.setColor(p.inkFaint);
        line.setStrokeWidth(2 * u);
        c.drawLine(left, y, right, y, line);
    }

    void diamond(Canvas c, float x, float y, float r, int color) {
        path.reset();
        path.moveTo(x, y - r); path.lineTo(x + r, y); path.lineTo(x, y + r); path.lineTo(x - r, y); path.close();
        fill.setColor(color);
        c.drawPath(path, fill);
    }

    // ---- instruments ----

    /** A gauge in a brass rim: `share` full, and the part just lost, down from `trail`, still glowing. */
    void gauge(Canvas c, float x0, float y0, float x1, float y1, float share, float trail, int color) {
        float r = (y1 - y0) / 2;
        box.set(x0, y0, x1, y1);
        fill.setColor(p.trough);
        c.drawRoundRect(box, r, r, fill);
        share = Math.max(0, Math.min(1, share));
        trail = Math.max(share, Math.min(1, trail));
        c.save();
        path.reset();
        path.addRoundRect(box, r, r, Path.Direction.CW);
        c.clipPath(path);
        if (trail > share + 0.002f) {
            fill.setColor(mix(0xFFFFF2C8, color, 0.25f));
            c.drawRect(x0, y0, x0 + (x1 - x0) * trail, y1, fill);
        }
        if (share > 0) {
            fill.setColor(Color.BLACK);
            fill.setShader(new LinearGradient(0, y0, 0, y1,
                    new int[] {mix(color, Color.WHITE, 0.42f), color, mix(color, Color.BLACK, 0.3f)},
                    new float[] {0, 0.45f, 1}, Shader.TileMode.CLAMP));
            c.drawRect(x0, y0, x0 + Math.max((x1 - x0) * share, 3 * u), y1, fill);
            fill.setShader(null);
        }
        c.restore();
        line.setStrokeWidth(2.5f * u);
        line.setColor(p.night ? 0xFF8A6A34 : 0xFF6E4A20);
        box.set(x0, y0, x1, y1);
        c.drawRoundRect(box, r, r, line);
    }

    static int healthColor(float share) { return share > 0.5f ? HP : share > 0.25f ? HP_MID : HP_LOW; }

    /** A face in a brass ring, or the first letter of a name while there is no picture of it. */
    void medallion(Canvas c, float cx, float cy, float r, Bitmap face, String name, int tint, boolean down) {
        fill.setColor(0x50000000);
        c.drawCircle(cx + 1 * u, cy + 4 * u, r, fill);
        fill.setColor(Color.BLACK);
        fill.setShader(new RadialGradient(cx - r * 0.3f, cy - r * 0.4f, r * 1.7f, mix(tint, Color.WHITE, 0.35f),
                mix(tint, Color.BLACK, 0.45f), Shader.TileMode.CLAMP));
        c.drawCircle(cx, cy, r, fill);
        fill.setShader(null);
        if (face != null) {
            c.save();
            path.reset();
            path.addCircle(cx, cy, r - 2 * u, Path.Direction.CW);
            c.clipPath(path);
            box.set(cx - r, cy - r, cx + r, cy + r);
            image.setColorFilter(down ? grey : null);
            c.drawBitmap(face, null, box, image);
            image.setColorFilter(null);
            c.restore();
        } else if (name != null && !name.isEmpty()) {
            write(c, name.substring(0, 1), cx, cy, r / u * 1.15f, 0xFFFFF6DC, title, CENTER, 0);
        }
        line.setColor(Color.BLACK);
        line.setShader(new LinearGradient(cx - r, cy - r, cx + r, cy + r,
                new int[] {BRASS_LIGHT, BRASS, BRASS_DARK}, null, Shader.TileMode.CLAMP));
        line.setStrokeWidth(6 * u);
        c.drawCircle(cx, cy, r, line);
        line.setShader(null);
    }

    /** A Moon Stone: cut, or dull when `quiet`. */
    void stone(Canvas c, float cx, float cy, float r, int element, boolean quiet) {
        int color = STONES[element];
        path.reset();
        for (int i = 0; i < 6; i++) {
            double a = Math.PI / 6 + i * Math.PI / 3;
            float x = cx + (float) Math.cos(a) * r, y = cy + (float) Math.sin(a) * r;
            if (i == 0) path.moveTo(x, y); else path.lineTo(x, y);
        }
        path.close();
        if (quiet) {
            fill.setColor(alpha(color, p.night ? 60 : 70));
            c.drawPath(path, fill);
            line.setColor(alpha(mix(color, Color.BLACK, 0.4f), 110));
            line.setStrokeWidth(1.5f * u);
            c.drawPath(path, line);
            return;
        }
        fill.setColor(Color.BLACK);
        fill.setShader(new LinearGradient(cx - r, cy - r, cx + r, cy + r, mix(color, Color.WHITE, 0.45f),
                mix(color, Color.BLACK, 0.4f), Shader.TileMode.CLAMP));
        c.drawPath(path, fill);
        fill.setShader(null);
        line.setColor(mix(color, Color.BLACK, 0.6f));
        line.setStrokeWidth(2.5f * u);
        c.drawPath(path, line);
        path.reset();
        path.moveTo(cx - r * 0.45f, cy - r * 0.15f); path.lineTo(cx, cy - r * 0.62f);
        path.lineTo(cx + r * 0.2f, cy - r * 0.4f); path.lineTo(cx - r * 0.25f, cy + r * 0.05f); path.close();
        fill.setColor(0x90FFFFFF);
        c.drawPath(path, fill);
    }

    /** A small tag with a word on it; returns its right edge. */
    float tag(Canvas c, String s, float left, float cy, float size, int color) {
        float w = width(s, size, bold) + 20 * u, h = size * 1.45f * u;
        box.set(left, cy - h / 2, left + w, cy + h / 2);
        fill.setColor(color);
        c.drawRoundRect(box, h / 2, h / 2, fill);
        int light = Color.red(color) * 3 + Color.green(color) * 6 + Color.blue(color);
        write(c, s, left + w / 2, cy, size, light > 1500 ? 0xFF24160A : 0xFFFFF8E6, bold, CENTER, 0);
        return left + w;
    }

    /** A button of brass set in the desk. */
    void brassButton(Canvas c, RectF r, boolean lit, boolean live, boolean pressed) {
        float radius = 18 * u, down = pressed ? 3 * u : 0;
        if (!pressed) {
            fill.setColor(0x80000000);
            box.set(r.left, r.top + 5 * u, r.right, r.bottom + 5 * u);
            c.drawRoundRect(box, radius, radius, fill);
        }
        box.set(r.left, r.top + down, r.right, r.bottom + down);
        int top = lit ? 0xFFF8E0A2 : mix(p.desk, 0xFFFFFFFF, p.night ? 0.13f : 0.16f);
        int bottom = lit ? 0xFFB57F2E : mix(p.desk, 0xFF000000, 0.25f);
        fill.setColor(Color.BLACK);
        fill.setShader(new LinearGradient(0, box.top, 0, box.bottom, pressed ? bottom : top, pressed ? top : bottom,
                Shader.TileMode.CLAMP));
        fill.setAlpha(live ? 255 : 90);
        c.drawRoundRect(box, radius, radius, fill);
        fill.setShader(null);
        fill.setAlpha(255);
        line.setColor(live ? (lit ? BRASS_DARK : BRASS) : alpha(BRASS, 70));
        line.setStrokeWidth(3 * u);
        c.drawRoundRect(box, radius, radius, line);
    }

    /** The brackets round the tab that is open. */
    void brackets(Canvas c, RectF r, int color) {
        float k = 22 * u, o = 1 * u;
        line.setColor(color);
        line.setStrokeWidth(5 * u);
        for (int i = 0; i < 4; i++) {
            float x = i % 2 == 0 ? r.left - o : r.right + o, y = i < 2 ? r.top - o : r.bottom + o;
            float dx = i % 2 == 0 ? k : -k, dy = i < 2 ? k : -k;
            path.reset();
            path.moveTo(x + dx, y); path.lineTo(x, y); path.lineTo(x, y + dy);
            c.drawPath(path, line);
        }
    }

    /** A compass rose. */
    void rose(Canvas c, float cx, float cy, float r, int dark, int light, boolean letters) {
        for (int ring = 0; ring < 2; ring++) {
            float reach = ring == 0 ? r * 0.62f : r;
            for (int i = 0; i < 4; i++) {
                double a = i * Math.PI / 2 + (ring == 0 ? Math.PI / 4 : 0);
                float sx = (float) Math.sin(a), sy = (float) -Math.cos(a), b = r * (ring == 0 ? 0.13f : 0.17f);
                for (int side = -1; side <= 1; side += 2) {
                    path.reset();
                    path.moveTo(cx, cy);
                    path.lineTo(cx + sx * b + side * -sy * b, cy + sy * b + side * sx * b);
                    path.lineTo(cx + sx * reach, cy + sy * reach);
                    path.close();
                    fill.setColor(side < 0 ? dark : light);
                    c.drawPath(path, fill);
                }
                line.setColor(dark);
                line.setStrokeWidth(1.2f * u);
                path.reset();
                path.moveTo(cx + sx * b - -sy * b, cy + sy * b - sx * b);
                path.lineTo(cx + sx * reach, cy + sy * reach);
                path.lineTo(cx + sx * b + -sy * b, cy + sy * b + sx * b);
                c.drawPath(path, line);
            }
        }
        if (letters) {
            float d = r * 1.24f, size = r / u * 0.36f;
            write(c, "N", cx, cy - d, size, dark, title, CENTER, 0);
            write(c, "S", cx, cy + d, size, dark, title, CENTER, 0);
            write(c, "E", cx + d, cy, size, dark, title, CENTER, 0);
            write(c, "W", cx - d, cy, size, dark, title, CENTER, 0);
        }
    }

    /** The ship from above under sail, its bow toward (dx, dy); `size` is half its length. */
    void ship(Canvas c, float x, float y, float dx, float dy, float size) {
        c.save();
        c.translate(x, y);
        c.rotate((float) Math.toDegrees(Math.atan2(dx, -dy)));
        c.scale(size / 32f, size / 32f);
        Path hull = new Path();
        hull.moveTo(0, -32);
        hull.cubicTo(11, -20, 12, -2, 9, 24);
        hull.quadTo(0, 30, -9, 24);
        hull.cubicTo(-12, -2, -11, -20, 0, -32);
        hull.close();
        Path sails = new Path(); // three yards, their sails full of wind
        float[][] yards = {{-15, 15}, {1, 21}, {16, 14}};
        for (float[] yard : yards) {
            sails.moveTo(-yard[1], yard[0] + 5);
            sails.quadTo(0, yard[0] - 11, yard[1], yard[0] + 5);
            sails.quadTo(0, yard[0], -yard[1], yard[0] + 5);
            sails.close();
        }
        line.setShader(null);
        line.setColor(0xFF1C1008);
        line.setStrokeWidth(7);
        c.drawPath(hull, line);
        c.drawPath(sails, line);
        fill.setColor(0xFFB8742E);
        c.drawPath(hull, fill);
        line.setColor(0xFFFFD766);
        line.setStrokeWidth(2.4f);
        c.drawPath(hull, line);
        fill.setColor(0xFFFFF4D6);
        c.drawPath(sails, fill);
        c.restore();
    }

    /** The ship from the side, its bow to the right, `size` wide. */
    void galleon(Canvas c, float cx, float cy, float size, int hull, int sail) {
        c.save();
        c.translate(cx, cy);
        c.scale(size / 110f, size / 110f);
        line.setShader(null);
        line.setColor(mix(hull, Color.BLACK, 0.45f));
        line.setStrokeWidth(3);
        float[] masts = {-34, -4, 24};
        for (float x : masts) {
            c.drawLine(x, 6, x, x == -4 ? -56 : -44, line);
        }
        c.drawLine(38, 0, 58, -14, line);
        path.reset(); // the sails, each a billow
        float[][] cloths = {{-43, -38, 16, 25}, {-19, -50, 28, 20}, {-19, -28, 32, 26}, {14, -38, 19, 16},
                {13, -20, 23, 18}};
        for (float[] s : cloths) {
            path.moveTo(s[0], s[1]);
            path.lineTo(s[0] + s[2], s[1]);
            path.quadTo(s[0] + s[2] + 9, s[1] + s[3] / 2, s[0] + s[2], s[1] + s[3]);
            path.lineTo(s[0], s[1] + s[3]);
            path.quadTo(s[0] + 7, s[1] + s[3] / 2, s[0], s[1]);
            path.close();
        }
        fill.setColor(sail);
        c.drawPath(path, fill);
        line.setStrokeWidth(1.6f);
        c.drawPath(path, line);
        path.reset(); // the pennant
        path.moveTo(-4, -64); path.lineTo(16, -60); path.lineTo(-4, -55); path.close();
        fill.setColor(hull);
        c.drawPath(path, fill);
        path.reset(); // the keel's fins, which an airship has
        path.moveTo(-26, 26); path.lineTo(-42, 42); path.lineTo(-10, 40); path.lineTo(4, 26); path.close();
        path.moveTo(12, 26); path.lineTo(8, 36); path.lineTo(24, 35); path.lineTo(28, 24); path.close();
        fill.setColor(mix(hull, Color.BLACK, 0.35f));
        c.drawPath(path, fill);
        path.reset(); // the hull, high at the stern
        path.moveTo(-50, -10); path.lineTo(-30, -8); path.lineTo(-27, 4); path.lineTo(20, 4); path.lineTo(26, -3);
        path.lineTo(46, -5); path.cubicTo(42, 14, 34, 28, 18, 30); path.lineTo(-30, 30);
        path.cubicTo(-42, 28, -48, 8, -50, -10); path.close();
        fill.setColor(Color.BLACK);
        fill.setShader(new LinearGradient(0, -10, 0, 30, mix(hull, Color.WHITE, 0.25f), mix(hull, Color.BLACK, 0.3f),
                Shader.TileMode.CLAMP));
        c.drawPath(path, fill);
        fill.setShader(null);
        line.setStrokeWidth(2.2f);
        c.drawPath(path, line);
        line.setColor(BRASS_LIGHT);
        c.drawLine(-46, 12, 35, 12, line);
        fill.setColor(mix(hull, Color.BLACK, 0.6f));
        for (int i = 0; i < 6; i++) { // the gun ports
            c.drawCircle(-32 + i * 11, 19, 2.8f, fill);
        }
        c.restore();
    }

    /** An icon in a square of `size` round (cx, cy). */
    void icon(Canvas c, int which, float cx, float cy, float size, int color) {
        c.save();
        c.translate(cx, cy);
        c.scale(size / 48f, size / 48f); // drawn on a 48 grid about its middle
        line.setShader(null);
        line.setColor(color);
        line.setStrokeWidth(3.6f);
        fill.setColor(color);
        path.reset();
        switch (which) {
            case I_CHART:
                path.moveTo(-20, -13); path.lineTo(-7, -18); path.lineTo(7, -13); path.lineTo(20, -18);
                path.lineTo(20, 13); path.lineTo(7, 18); path.lineTo(-7, 13); path.lineTo(-20, 18); path.close();
                path.moveTo(-7, -18); path.lineTo(-7, 13);
                path.moveTo(7, -13); path.lineTo(7, 18);
                c.drawPath(path, line);
                break;
            case I_BATTLE:
                for (int s = -1; s <= 1; s += 2) {
                    c.save();
                    c.scale(s, 1);
                    path.reset();
                    path.moveTo(-18, -20); path.lineTo(-11, -18); path.lineTo(11, 7); path.lineTo(7, 11);
                    path.lineTo(-16, -13); path.close();
                    c.drawPath(path, fill);
                    line.setStrokeWidth(4.4f);
                    c.drawLine(3, 15, 15, 3, line);
                    c.drawLine(11, 11, 19, 19, line);
                    c.restore();
                }
                break;
            case I_PARTY:
                c.drawCircle(-6, -9, 8, fill);
                path.moveTo(-21, 18); path.cubicTo(-21, -1, 9, -1, 9, 18); path.close();
                c.drawPath(path, fill);
                c.drawCircle(12, -5, 6, fill);
                path.reset();
                path.moveTo(13, 18); path.cubicTo(13, 10, 11, 6, 9, 4); path.cubicTo(17, 2, 22, 8, 22,
                        18); path.close();
                c.drawPath(path, fill);
                break;
            case I_ITEMS:
                path.moveTo(-8, -9); path.cubicTo(-24, 2, -22, 20, -8, 20); path.lineTo(8, 20);
                path.cubicTo(22, 20, 24, 2, 8, -9); path.close();
                c.drawPath(path, fill);
                path.reset();
                path.moveTo(-9, -13); path.lineTo(-12, -21); path.lineTo(-4, -18); path.lineTo(0, -22);
                path.lineTo(4, -18); path.lineTo(12, -21); path.lineTo(9, -13); path.close();
                c.drawPath(path, fill);
                break;
            case I_JOURNAL:
                path.moveTo(0, -14); path.cubicTo(-6, -19, -14, -19, -21, -17); path.lineTo(-21, 14);
                path.cubicTo(-14, 12, -6, 12, 0, 17); path.cubicTo(6, 12, 14, 12, 21, 14); path.lineTo(21, -17);
                path.cubicTo(14, -19, 6, -19, 0, -14); path.lineTo(0, 17);
                c.drawPath(path, line);
                line.setStrokeWidth(2.4f);
                for (int i = 0; i < 3; i++) {
                    c.drawLine(-15, -9 + i * 7, -6, -8 + i * 7, line);
                    c.drawLine(15, -9 + i * 7, 6, -8 + i * 7, line);
                }
                break;
            case I_GEAR:
                line.setStrokeWidth(7);
                c.drawCircle(0, 0, 11, line);
                line.setStrokeCap(Paint.Cap.BUTT);
                for (int i = 0; i < 8; i++) {
                    double a = i * Math.PI / 4;
                    float x = (float) Math.cos(a), y = (float) Math.sin(a);
                    c.drawLine(x * 13, y * 13, x * 21, y * 21, line);
                }
                line.setStrokeCap(Paint.Cap.ROUND);
                break;
            case I_FAST:
                for (int i = 0; i < 2; i++) {
                    path.moveTo(-19 + i * 19, -15); path.lineTo(1 + i * 19, 0); path.lineTo(-19 + i * 19, 15);
                    path.close();
                }
                c.drawPath(path, fill);
                break;
            case I_SAVE: // a quill
                path.moveTo(20, -21); path.cubicTo(2, -20, -12, -6, -13, 11); path.cubicTo(2, 9, 17, -2, 20, -21);
                path.close();
                c.drawPath(path, fill);
                c.drawLine(-13, 11, -18, 20, line);
                line.setStrokeWidth(3);
                c.drawLine(-8, 20, 18, 20, line);
                break;
            case I_TIME:
                path.moveTo(-12, -19); path.lineTo(12, -19); path.cubicTo(12, -7, 3, -4, 3, 0);
                path.cubicTo(3, 4, 12, 7, 12, 19); path.lineTo(-12, 19); path.cubicTo(-12, 7, -3, 4, -3, 0);
                path.cubicTo(-3, -4, -12, -7, -12, -19); path.close();
                c.drawPath(path, line);
                path.reset();
                path.moveTo(-9, 17); path.cubicTo(-6, 9, 6, 9, 9, 17); path.close();
                c.drawPath(path, fill);
                break;
            case I_COIN:
                fill.setColor(Color.BLACK);
                fill.setShader(new LinearGradient(-18, -18, 18, 18, BRASS_LIGHT, 0xFFB9822F, Shader.TileMode.CLAMP));
                c.drawCircle(0, 0, 18, fill);
                fill.setShader(null);
                line.setColor(BRASS_DARK);
                line.setStrokeWidth(3);
                c.drawCircle(0, 0, 18, line);
                c.drawCircle(0, 0, 11, line);
                break;
            case I_PIN:
                path.moveTo(0, 21); path.cubicTo(-6, 9, -14, 4, -14, -7); path.cubicTo(-14, -27, 14, -27, 14, -7);
                path.cubicTo(14, 4, 6, 9, 0, 21); path.close();
                path.addCircle(0, -7, 5, Path.Direction.CCW);
                path.setFillType(Path.FillType.EVEN_ODD);
                c.drawPath(path, fill);
                path.setFillType(Path.FillType.WINDING);
                break;
            default:
                break;
        }
        c.restore();
    }
}
