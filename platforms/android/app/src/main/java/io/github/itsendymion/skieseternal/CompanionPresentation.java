package io.github.itsendymion.skieseternal;

import android.app.Activity;
import android.app.Presentation;
import android.content.Context;
import android.graphics.Typeface;
import android.graphics.fonts.Font;
import android.graphics.fonts.FontFamily;
import android.hardware.display.DisplayManager;
import android.os.Build;
import android.os.Bundle;
import android.os.Handler;
import android.os.Looper;
import android.util.Log;
import android.view.Display;
import android.view.ViewGroup;
import android.view.WindowInsets;
import android.view.WindowInsetsController;
import android.view.WindowManager;

import java.nio.ByteBuffer;

/**
 * The second screen's companion (fork feature): on a dual-screen handheld such as the AYN Thor,
 * the bottom display is the captain's logbook: the map, the party, the inventory, the journey so
 * far and, in a battle, both sides of it.
 *
 * <p>The game thread fills a snapshot once a frame (src/features/companion/companion.c, with
 * {@code --companion}); {@link CompanionState} reads it through {@link SkiesActivity}'s native
 * methods and {@link CompanionBoard} draws it. This is the window: it never takes focus, so the
 * controller stays with the game, and it follows the display: shown while the device's own second
 * screen is on, gone when it goes, hidden while the game is in the background. A television or a
 * monitor that is plugged in is left to the system, which shows the game on it.
 */
final class CompanionPresentation {
    private static final String TAG = "skies::companion";
    private static final int TYPE_INTERNAL = 1; // Display.TYPE_INTERNAL, which the SDK leaves out

    private static CompanionPresentation instance;

    private final Activity activity;
    private final DisplayManager displays;
    private final Handler handler = new Handler(Looper.getMainLooper());
    private Shown shown;
    private CompanionBoard board; // kept while the window goes and comes back: its open page, its course
    private int boardDisplay = Display.INVALID_DISPLAY;
    private int passedOver = Display.INVALID_DISPLAY; // the last display the log said isn't built in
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

    /** The device's own second screen (the Thor's "Screen-2") while it is on and the game isn't there, or null. */
    private Display pick() {
        final int game = activity.getWindowManager().getDefaultDisplay().getDisplayId(); // the activity's own
        for (Display d : displays.getDisplays(DisplayManager.DISPLAY_CATEGORY_PRESENTATION)) {
            if (d.getDisplayId() == Display.DEFAULT_DISPLAY || d.getDisplayId() == game
                    || d.getState() != Display.STATE_ON) {
                continue;
            }
            if (builtIn(d)) {
                return d;
            }
            if (passedOver != d.getDisplayId()) {
                passedOver = d.getDisplayId();
                Log.i(TAG, "display " + passedOver + " (" + d.getName() + ") is not built in: not used");
            }
        }
        return null;
    }

    /**
     * Whether Android calls the display internal: not one that is plugged in, cast to or made by an app.
     * Display.getType is not in the SDK, but apps may call it; where it is missing, the Thor's is known by name.
     */
    private static boolean builtIn(Display d) {
        try {
            return Integer.valueOf(TYPE_INTERNAL).equals(Display.class.getMethod("getType").invoke(d));
        } catch (ReflectiveOperationException e) {
            return "Screen-2".equals(d.getName());
        }
    }

    private void sync() {
        Display target = resumed && !activity.isFinishing() ? pick() : null;
        if (shown != null && (target == null || !shown.isShowing()
                || shown.getDisplay().getDisplayId() != target.getDisplayId())) {
            shown.dismiss();
            shown = null;
        }
        if (target != null && shown == null) {
            try {
                if (board == null || boardDisplay != target.getDisplayId()) {
                    board = new CompanionBoard(activity.createDisplayContext(target), new CompanionState(new Game()),
                            headings());
                    boardDisplay = target.getDisplayId();
                }
                Shown made = new Shown(activity, target, board);
                made.show();
                shown = made;
                // Android takes the window away when its display changes: look for the display again.
                made.setOnDismissListener(gone -> handler.postDelayed(this::sync, 300));
                Log.i(TAG, "showing on display " + target.getDisplayId() + " (" + target.getName() + ")");
            } catch (WindowManager.InvalidDisplayException | WindowManager.BadTokenException e) {
                // The display went away meanwhile, or the activity did.
                Log.w(TAG, "display " + target.getDisplayId() + ": " + e);
            }
        }
        SkiesActivity.nativeCompanionShown(shown != null);
    }

    /** What the board reads and sends: the game's own native methods. */
    private static final class Game implements CompanionState.Source {
        @Override public boolean snapshot(ByteBuffer out) { return SkiesActivity.nativeReadCompanion(out); }
        @Override public boolean chart(ByteBuffer out) { return SkiesActivity.nativeReadCompanionMap(out); }
        @Override public boolean fieldMap(ByteBuffer out) { return SkiesActivity.nativeReadCompanionFieldMap(out); }
        @Override public boolean pictures(ByteBuffer out) { return SkiesActivity.nativeReadCompanionPictures(out); }
        @Override public boolean book(ByteBuffer out) { return SkiesActivity.nativeReadCompanionBook(out); }
        @Override public void command(int command) { SkiesActivity.nativeCompanionCommand(command); }
    }

    /**
     * The headings' typeface: the launcher's, which the game's library holds, with the system's serif
     * behind it for the letters it lacks. Android before 10 can't take a typeface from memory: its serif.
     */
    private static Typeface headings() {
        if (Build.VERSION.SDK_INT >= Build.VERSION_CODES.Q) {
            try {
                ByteBuffer bytes = SkiesActivity.nativeCompanionFont();
                if (bytes != null) {
                    FontFamily family = new FontFamily.Builder(new Font.Builder(bytes).build()).build();
                    return new Typeface.CustomFallbackBuilder(family).setSystemFallback("serif").build();
                }
            } catch (java.io.IOException | IllegalArgumentException e) {
                Log.w(TAG, "the headings' typeface: " + e);
            }
        }
        return Typeface.SERIF;
    }

    /** The window: one view, which says how soon to look at the game again. */
    private static final class Shown extends Presentation {
        private final Handler handler = new Handler(Looper.getMainLooper());
        private final CompanionBoard board;
        private final Runnable poll = new Runnable() {
            @Override
            public void run() {
                handler.postDelayed(this, board.poll());
            }
        };

        Shown(Context context, Display display, CompanionBoard board) {
            super(context, display);
            this.board = board;
            setCancelable(false); // a swipe back on this screen is not a way to lose it
        }

        @Override
        protected void onCreate(Bundle savedInstanceState) {
            super.onCreate(savedInstanceState);
            getWindow().addFlags(WindowManager.LayoutParams.FLAG_NOT_FOCUSABLE
                    | WindowManager.LayoutParams.FLAG_NOT_TOUCH_MODAL
                    | WindowManager.LayoutParams.FLAG_KEEP_SCREEN_ON);
            if (board.getParent() instanceof ViewGroup) {
                ((ViewGroup) board.getParent()).removeView(board); // out of the window that went
            }
            setContentView(board);
            if (Build.VERSION.SDK_INT >= Build.VERSION_CODES.R) {
                WindowInsetsController insets = getWindow().getInsetsController();
                if (insets != null) {
                    insets.hide(WindowInsets.Type.systemBars());
                    insets.setSystemBarsBehavior(WindowInsetsController.BEHAVIOR_SHOW_TRANSIENT_BARS_BY_SWIPE);
                }
            }
        }

        @Override
        protected void onStart() {
            super.onStart();
            handler.post(poll);
        }

        @Override
        protected void onStop() {
            handler.removeCallbacks(poll);
            super.onStop();
        }
    }
}
