package io.github.itsendymion.skieseternal;

import android.content.ClipData;
import android.content.ContentResolver;
import android.content.Context;
import android.content.Intent;
import android.content.UriPermission;
import android.Manifest;
import android.content.ActivityNotFoundException;
import android.content.pm.ApplicationInfo;
import android.content.pm.PackageManager;
import android.database.Cursor;
import android.graphics.Insets;
import android.net.Uri;
import android.os.Build;
import android.os.Bundle;
import android.os.Environment;
import android.provider.DocumentsContract;
import android.provider.MediaStore;
import android.provider.OpenableColumns;
import android.provider.Settings;
import android.system.ErrnoException;
import android.system.Os;
import android.util.Log;
import android.view.View;
import android.view.Window;
import android.view.WindowInsets;
import android.view.WindowInsetsController;
import android.view.inputmethod.InputMethodManager;

import dev.encounter.aurora.AuroraSurface;

import java.io.File;
import java.io.FileWriter;
import java.io.IOException;
import java.util.ArrayList;
import java.util.HashSet;
import java.util.List;
import java.util.Set;

import org.libsdl.app.SDL;
import org.libsdl.app.SDLActivity;
import org.libsdl.app.SDLSurface;

/**
 * SDL's activity, loading the game library and using aurora's surface.
 *
 * <p>A debuggable build also takes a command line from the intent that starts it, for
 * scripted runs (tools/android/bench.py): {@code --esa args <a>,<b>,...} is the port's
 * argv after the program name (a comma inside one argument written {@code \\,}; with --disc the launcher is skipped, as on a desktop), and
 * {@code --esa env KEY=VALUE,...} sets environment variables (SKIES_FPS and the like)
 * before the game starts. A release build ignores both, so no other app can start the
 * game with options.
 *
 * <p>The launcher's file picker is SDL's (ACTION_OPEN_DOCUMENT), which answers with
 * {@code content://} addresses the game reads through SDL (docs/android.md). Android lets an
 * app keep reading such a file only until it is closed, unless the app takes the grant as a
 * persisted one: {@link #onActivityResult} does, so the launcher.ini that names the disc still
 * opens it after a restart or a reboot.
 *
 * <p>Folders (a texture pack, lip sync, the Dreamcast music, a scripts folder) and the files
 * the launcher hands to code that wants a path (a Dolphin memory card, the Dreamcast discs
 * for dcaudio) are read by path, as on the desktop. That needs Android's All files access
 * ({@link #askAllFilesAccess}); the folder picker ({@link #pickFolder}) is
 * ACTION_OPEN_DOCUMENT_TREE, whose answer {@link #documentPath} turns back into the path
 * on the device or its microSD card (docs/android.md, "Folders, saves and Dreamcast discs").
 */
public class SkiesActivity extends SDLActivity {
    private static final String TAG = "skies::activity";

    @Override
    protected void onCreate(Bundle savedInstanceState) {
        if (debuggable()) {
            String[] env = unescapeCommas(getIntent().getStringArrayExtra("env"));
            if (env != null) {
                for (String entry : env) {
                    // "\\," is a comma inside a value, as in getArguments
                    String pair = entry.replace("\\,", ",");
                    int eq = pair.indexOf('=');
                    if (eq <= 0) {
                        Log.w(TAG, "env entry without KEY=: " + pair);
                        continue;
                    }
                    try {
                        Os.setenv(pair.substring(0, eq), pair.substring(eq + 1), true);
                        Log.i(TAG, "env " + pair);
                    } catch (ErrnoException e) {
                        Log.w(TAG, "env " + pair + ": " + e);
                    }
                }
            }
        }
        super.onCreate(savedInstanceState);
    }

    @Override
    protected void onPause() {
        super.onPause();
        CompanionPresentation.setResumed(false);
    }

    /**
     * The second screen's companion (fork feature, src/features/companion/companion.c): called
     * from the game thread once the game runs with {@code --companion}. Shows it on the
     * device's own second screen, if it has one.
     */
    public static void companionStart() {
        final SDLActivity activity = (SDLActivity) SDL.getContext();
        if (activity == null) {
            return;
        }
        activity.runOnUiThread(() -> CompanionPresentation.start(activity));
    }

    /** Copies the companion's snapshot into a direct buffer of CompanionState.SIZE; false if none. */
    static native boolean nativeReadCompanion(java.nio.ByteBuffer buffer);
    /** The world map's region cells and places (companion.c), once read from the disc. */
    static native boolean nativeReadCompanionMap(java.nio.ByteBuffer buffer);
    /** On foot, the field map's two layers (companion.c); see CompanionState. */
    static native boolean nativeReadCompanionFieldMap(java.nio.ByteBuffer buffer);
    /** The enemies' name pictures and everyone's portraits (companion.c); see CompanionState. */
    static native boolean nativeReadCompanionPictures(java.nio.ByteBuffer buffer);
    /** The names and the inventory (companion_book.h); see CompanionState. */
    static native boolean nativeReadCompanionBook(java.nio.ByteBuffer buffer);
    /** The launcher's display typeface, as the library holds it, for the companion's headings. */
    static native java.nio.ByteBuffer nativeCompanionFont();
    /** Tells the game whether a second screen shows the companion; while none does, it does nothing for it. */
    static native void nativeCompanionShown(boolean shown);
    /** Queues a touch button's command for the game thread (companion.c COMMAND_*). */
    static native boolean nativeCompanionCommand(int command);

    @Override
    protected String[] getArguments() {
        Intent intent = getIntent();
        String[] args = debuggable() && intent != null ? unescapeCommas(intent.getStringArrayExtra("args")) : null;
        if (args == null) {
            return new String[0];
        }
        // am splits --esa at each comma not after a backslash and keeps the backslash
        // (Android 15 on the Odin 3): "\\," is a comma inside one argument, as in --press.
        for (int i = 0; i < args.length; i++) {
            args[i] = args[i].replace("\\,", ",");
        }
        Log.i(TAG, "command line from the intent: " + String.join(" ", args));
        return args;
    }

    /**
     * {@code am start --esa} splits its value at commas that have no backslash before them,
     * but leaves the backslash of a {@code \,} in the string: {@code --capture 1800\,2400}
     * would reach the game with the backslash. Takes it out again.
     */
    private static String[] unescapeCommas(String[] values) {
        if (values == null) {
            return null;
        }
        String[] out = new String[values.length];
        for (int i = 0; i < values.length; i++) {
            out[i] = values[i].replace("\\,", ",");
        }
        return out;
    }

    @Override
    protected void onActivityResult(int requestCode, int resultCode, Intent data) {
        if (requestCode == PICK_FOLDER) {
            folderPicked(resultCode == RESULT_OK && data != null ? data.getData() : null);
            return;
        }
        // Before SDL passes the answer to the launcher, which opens the file at once.
        if (resultCode == RESULT_OK && data != null) {
            List<Uri> picked = new ArrayList<>();
            if (data.getData() != null) {
                picked.add(data.getData());
            }
            ClipData clip = data.getClipData();
            for (int i = 0; clip != null && i < clip.getItemCount(); i++) {
                if (clip.getItemAt(i).getUri() != null && !picked.contains(clip.getItemAt(i).getUri())) {
                    picked.add(clip.getItemAt(i).getUri());
                }
            }
            for (Uri uri : picked) {
                keepReading(uri, data.getFlags());
            }
        }
        super.onActivityResult(requestCode, resultCode, data);
    }

    /** Most persisted grants kept: Android allows 128 (512 from Android 11). */
    private static final int KEPT_GRANTS = 100;

    /** Takes a picked file's read grant as a persisted one, dropping the oldest past KEPT_GRANTS. */
    private void keepReading(Uri uri, int flags) {
        if ((flags & Intent.FLAG_GRANT_PERSISTABLE_URI_PERMISSION) == 0) {
            Log.w(TAG, "the picker's grant for " + uri + " can't be kept: it lasts until the game closes");
            return;
        }
        ContentResolver resolver = getContentResolver();
        try {
            resolver.takePersistableUriPermission(uri, Intent.FLAG_GRANT_READ_URI_PERMISSION);
            Log.i(TAG, "kept the read grant for " + uri);
        } catch (SecurityException e) {
            Log.w(TAG, "could not keep the read grant for " + uri + ": " + e);
            return;
        }
        List<UriPermission> kept = new ArrayList<>(resolver.getPersistedUriPermissions());
        if (kept.size() <= KEPT_GRANTS) {
            return;
        }
        kept.sort((a, b) -> Long.compare(a.getPersistedTime(), b.getPersistedTime()));
        for (int i = 0; i < kept.size() - KEPT_GRANTS; i++) {
            if (!kept.get(i).getUri().equals(uri)) {
                resolver.releasePersistableUriPermission(kept.get(i).getUri(), Intent.FLAG_GRANT_READ_URI_PERMISSION);
            }
        }
    }

    /**
     * The name a picked file shows in the system's picker ("Skies of Arcadia Legends
     * (USA).rvz"), or null when its provider won't say. Called by the launcher (host_layer.cpp's
     * document_name) to show the file rather than its content:// address.
     */
    public static String documentName(String address) {
        Context context = SDL.getContext();
        if (context == null || address == null) {
            return null;
        }
        try (Cursor cursor = context.getContentResolver().query(
                Uri.parse(address), new String[] {OpenableColumns.DISPLAY_NAME}, null, null, null)) {
            if (cursor != null && cursor.moveToFirst() && !cursor.isNull(0)) {
                return cursor.getString(0);
            }
        } catch (Exception e) {
            Log.w(TAG, "no name for " + address + ": " + e);
        }
        return null;
    }

    /** The folder picker's request code, apart from SDL's (which count up from 1). */
    private static final int PICK_FOLDER = 0x5E7E;
    /** Android 9 and 10's storage permission request, apart from SDL's. */
    private static final int ASK_STORAGE = 0x5E7F;

    /** The folder picker's answer: null while none has come, "" when it was cancelled. */
    private static String sPickedFolder;

    /** Whether the game may read any file by path (All files access, or storage on Android 9 and 10). */
    public static boolean allFilesAccess() {
        if (Build.VERSION.SDK_INT >= Build.VERSION_CODES.R) {
            return Environment.isExternalStorageManager();
        }
        Context context = SDL.getContext();
        return context != null
            && context.checkSelfPermission(Manifest.permission.READ_EXTERNAL_STORAGE) == PackageManager.PERMISSION_GRANTED;
    }

    /**
     * Asks for All files access: the system's page for this app, where the player turns it on
     * and comes back (Android 11 and later), or the storage permission's prompt (9 and 10).
     */
    public static void askAllFilesAccess() {
        final SDLActivity activity = (SDLActivity) SDL.getContext();
        if (activity == null) {
            return;
        }
        activity.runOnUiThread(() -> {
            if (Build.VERSION.SDK_INT < Build.VERSION_CODES.R) {
                activity.requestPermissions(new String[] {Manifest.permission.READ_EXTERNAL_STORAGE,
                        Manifest.permission.WRITE_EXTERNAL_STORAGE}, ASK_STORAGE);
                return;
            }
            try {
                activity.startActivity(new Intent(Settings.ACTION_MANAGE_APP_ALL_FILES_ACCESS_PERMISSION,
                        Uri.parse("package:" + activity.getPackageName())));
            } catch (ActivityNotFoundException e) {
                activity.startActivity(new Intent(Settings.ACTION_MANAGE_ALL_FILES_ACCESS_PERMISSION));
            }
        });
    }

    /** Opens the system's folder picker; the answer comes back through {@link #takePickedFolder}. */
    public static boolean pickFolder() {
        final SDLActivity activity = (SDLActivity) SDL.getContext();
        if (activity == null) {
            return false;
        }
        synchronized (SkiesActivity.class) {
            sPickedFolder = null;
        }
        activity.runOnUiThread(() -> {
            try {
                activity.startActivityForResult(new Intent(Intent.ACTION_OPEN_DOCUMENT_TREE), PICK_FOLDER);
            } catch (ActivityNotFoundException e) {
                Log.e(TAG, "no folder picker on this device", e);
                synchronized (SkiesActivity.class) {
                    sPickedFolder = "";
                }
            }
        });
        return true;
    }

    /**
     * The folder picker's answer, once: null while there is none, "" for a cancel, the folder's
     * path, or "?" and its address for a folder with no path (a cloud app's).
     */
    public static synchronized String takePickedFolder() {
        String picked = sPickedFolder;
        sPickedFolder = null;
        return picked;
    }

    private static void folderPicked(Uri tree) {
        String answer = "";
        if (tree != null) {
            String path = documentPath(tree.toString());
            answer = path != null ? path : "?" + tree;
            Log.i(TAG, "folder picked: " + tree + " -> " + answer);
        }
        synchronized (SkiesActivity.class) {
            sPickedFolder = answer;
        }
    }

    /**
     * The path on the device of a picked file or folder, or null when it has none: the
     * storage provider's ids are a volume and a path ("primary:Download/x", "1234-ABCD:x" for
     * a microSD card); the Downloads root's are "raw:" and a path, or "msf:" and a media id.
     * The path is only readable with All files access.
     */
    public static String documentPath(String address) {
        try {
            Uri uri = Uri.parse(address);
            String authority = uri.getAuthority();
            String id = DocumentsContract.isTreeUri(uri) && !isDocumentUri(uri)
                ? DocumentsContract.getTreeDocumentId(uri) : DocumentsContract.getDocumentId(uri);
            if (id == null || authority == null) {
                return null;
            }
            if (authority.equals("com.android.externalstorage.documents")) {
                int colon = id.indexOf(':');
                if (colon < 0) {
                    return null;
                }
                String volume = id.substring(0, colon);
                String rest = id.substring(colon + 1);
                String root = volume.equals("primary")
                    ? Environment.getExternalStorageDirectory().getPath() : "/storage/" + volume;
                return rest.isEmpty() ? root : root + "/" + rest;
            }
            if (authority.equals("com.android.providers.downloads.documents")) {
                if (id.startsWith("raw:")) {
                    return id.substring(4);
                }
                if (id.startsWith("msf:")) {
                    return mediaPath(Long.parseLong(id.substring(4)));
                }
                // An older Downloads id: the file is directly in the Download folder.
                String name = documentName(address);
                if (name != null) {
                    File file = new File(Environment.getExternalStoragePublicDirectory(
                        Environment.DIRECTORY_DOWNLOADS), name);
                    return file.exists() ? file.getPath() : null;
                }
            }
        } catch (Exception e) {
            Log.w(TAG, "no path for " + address + ": " + e);
        }
        return null;
    }

    private static boolean isDocumentUri(Uri uri) {
        Context context = SDL.getContext();
        return context != null && DocumentsContract.isDocumentUri(context, uri);
    }

    /** A media store file's path (the _data column, which All files access may read). */
    private static String mediaPath(long id) {
        Context context = SDL.getContext();
        if (context == null) {
            return null;
        }
        try (Cursor cursor = context.getContentResolver().query(MediaStore.Files.getContentUri("external"),
                new String[] {MediaStore.MediaColumns.DATA}, MediaStore.MediaColumns._ID + "=?",
                new String[] {Long.toString(id)}, null)) {
            if (cursor != null && cursor.moveToFirst() && !cursor.isNull(0)) {
                return cursor.getString(0);
            }
        }
        return null;
    }

    /*
     * Full screen on a handheld (docs/android.md, "Full screen"). SDL hides the status and
     * navigation bars once, when the game makes its window full screen, and again only after
     * the system reports that they came back. On an AYN Thor Pro started from the Cocoon
     * frontend (itsendymion/skies-eternal issue 1) both bars stayed drawn over the game's
     * full-size window, so the game asks again whenever its window gains focus or the activity
     * resumes, and one and five seconds after that checks whether the bars obeyed. Bars that
     * show against the request are hidden once more and noted in system-bars.txt in the port's
     * folder, each distinct note once a run.
     *
     * On the Thor a swipe toggles the status bar but the navigation bar stays. Android 13
     * (InsetsPolicy.getNavControlTarget) forces the navigation bar alone on, ignoring the app,
     * while the display's keyboard window is visible (and the bar isn't set to hide for it), while
     * the hidden "force show navigation bar" setting (nav_bar_force_visible) is on, or while a
     * remote insets controller holds the bars. So the note records what bears on those: which
     * bars show and their sizes, the keyboard's inset and whether an input method is active or
     * taking text, the default input method, nav_bar_force_visible and navigation_mode, the
     * window flags, multi-window mode, the display and what started the game.
     */
    private static final String BARS_FILE = "system-bars.txt";
    private boolean mBarsFileStarted;
    private final Set<String> mBarsNoted = new HashSet<>();

    @Override
    protected void onResume() {
        super.onResume();
        hideSystemBars();
        CompanionPresentation.setResumed(true); /* fork: the second screen draws again */
    }

    @Override
    public void onWindowFocusChanged(boolean hasFocus) {
        super.onWindowFocusChanged(hasFocus);
        if (!hasFocus) {
            return;
        }
        hideSystemBars();
        View decor = getWindow() != null ? getWindow().getDecorView() : null;
        if (decor != null) {
            decor.removeCallbacks(checkBarsSoon);
            decor.removeCallbacks(checkBarsLate);
            decor.postDelayed(checkBarsSoon, 1000);
            decor.postDelayed(checkBarsLate, 5000);
        }
    }

    /** Hides the status and navigation bars while the game is full screen (a swipe shows them briefly). */
    private void hideSystemBars() {
        Window window = getWindow();
        if (!mFullscreenModeActive || window == null) {
            return;
        }
        if (Build.VERSION.SDK_INT >= Build.VERSION_CODES.R) {
            WindowInsetsController controller = window.getInsetsController();
            if (controller != null) {
                controller.setSystemBarsBehavior(WindowInsetsController.BEHAVIOR_SHOW_TRANSIENT_BARS_BY_SWIPE);
                controller.hide(WindowInsets.Type.systemBars());
            }
        } else {
            // SDL's own flags for full screen (SDLActivity's COMMAND_CHANGE_WINDOW_STYLE).
            window.getDecorView().setSystemUiVisibility(View.SYSTEM_UI_FLAG_FULLSCREEN
                    | View.SYSTEM_UI_FLAG_HIDE_NAVIGATION | View.SYSTEM_UI_FLAG_IMMERSIVE_STICKY
                    | View.SYSTEM_UI_FLAG_LAYOUT_FULLSCREEN | View.SYSTEM_UI_FLAG_LAYOUT_HIDE_NAVIGATION
                    | View.SYSTEM_UI_FLAG_LAYOUT_STABLE);
        }
    }

    /** One and five seconds after the window gained focus (a bar may come back late). */
    private final Runnable checkBarsSoon = new Runnable() {
        @Override
        public void run() {
            checkSystemBars();
        }
    };
    private final Runnable checkBarsLate = new Runnable() {
        @Override
        public void run() {
            checkSystemBars();
        }
    };

    /** Notes and hides bars that show against the request, each distinct note once a run. */
    private void checkSystemBars() {
        Window window = getWindow();
        if (!mFullscreenModeActive || window == null || !hasWindowFocus()
                || Build.VERSION.SDK_INT < Build.VERSION_CODES.R) {
            return;
        }
        WindowInsets insets = window.getDecorView().getRootWindowInsets();
        if (insets == null) {
            return;
        }
        boolean status = insets.isVisible(WindowInsets.Type.statusBars());
        boolean navigation = insets.isVisible(WindowInsets.Type.navigationBars());
        if (!status && !navigation) {
            return;
        }
        InputMethodManager imm = (InputMethodManager) getSystemService(Context.INPUT_METHOD_SERVICE);
        Intent intent = getIntent();
        String note = "bars showing in full screen:" + (status ? " status" : "") + (navigation ? " navigation" : "")
                + "; navigation bar " + insetText(insets.getInsets(WindowInsets.Type.navigationBars()))
                + ", status bar " + insetText(insets.getInsets(WindowInsets.Type.statusBars()))
                + "; keyboard " + (insets.isVisible(WindowInsets.Type.ime()) ? "up" : "down")
                + " (inset " + insets.getInsets(WindowInsets.Type.ime()).bottom + ")"
                + ", input method " + secureSetting(Settings.Secure.DEFAULT_INPUT_METHOD)
                + " active " + (imm != null && imm.isActive())
                + " taking text " + (imm != null && imm.isAcceptingText())
                + "; nav_bar_force_visible " + secureSetting("nav_bar_force_visible")
                + ", navigation_mode " + secureSetting("navigation_mode")
                + "; window flags 0x" + Integer.toHexString(window.getAttributes().flags)
                + "; multi-window " + isInMultiWindowMode()
                + "; display " + (getDisplay() != null ? getDisplay().getDisplayId() : -1)
                + "; started by " + getReferrer()
                + " (flags 0x" + Integer.toHexString(intent != null ? intent.getFlags() : 0) + ")";
        Log.w(TAG, note);
        if (mBarsNoted.add(note)) {
            noteBars(note);
        }
        hideSystemBars();
    }

    /** An inset as left/top/right/bottom pixels. */
    private static String insetText(Insets inset) {
        return inset.left + "/" + inset.top + "/" + inset.right + "/" + inset.bottom + " px";
    }

    /** A Settings.Secure value as text: "unset" when absent, "unreadable" when the app may not read it. */
    private String secureSetting(String name) {
        try {
            String value = Settings.Secure.getString(getContentResolver(), name);
            return value != null ? value : "unset";
        } catch (SecurityException e) {
            return "unreadable";
        }
    }

    /** Adds a line to system-bars.txt in the port's folder, starting it afresh each run. */
    private void noteBars(String note) {
        File folder = getExternalFilesDir(null);
        if (folder == null) {
            return;
        }
        try (FileWriter writer = new FileWriter(new File(folder, BARS_FILE), mBarsFileStarted)) {
            writer.write(new java.util.Date() + " " + Build.MANUFACTURER + " " + Build.MODEL + " Android "
                    + Build.VERSION.RELEASE + ": " + note + "\n");
            mBarsFileStarted = true;
        } catch (IOException e) {
            Log.w(TAG, "could not write " + BARS_FILE + ": " + e);
        }
    }

    @Override
    protected String[] getLibraries() {
        // SDL is linked statically into libmain.so on Android. The loader comes first: it puts
        // libmain.so at the same address in every run, which save states need
        // (src/app/android_loader.c). SDL starts the last one.
        return new String[] {"skiesloader", "main"};
    }

    @Override
    protected SDLSurface createSDLSurface(Context context) {
        return new AuroraSurface(context);
    }

    private boolean debuggable() {
        return (getApplicationInfo().flags & ApplicationInfo.FLAG_DEBUGGABLE) != 0;
    }
}
