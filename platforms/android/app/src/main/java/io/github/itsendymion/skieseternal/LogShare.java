package io.github.itsendymion.skieseternal;

import android.app.Activity;
import android.app.ActivityManager;
import android.app.ApplicationExitInfo;
import android.content.ClipData;
import android.content.ContentProvider;
import android.content.ContentValues;
import android.content.Context;
import android.content.Intent;
import android.content.pm.PackageInfo;
import android.content.pm.PackageManager;
import android.database.Cursor;
import android.database.MatrixCursor;
import android.net.Uri;
import android.os.Build;
import android.os.ParcelFileDescriptor;
import android.provider.OpenableColumns;
import android.util.Log;
import android.widget.Toast;

import java.io.File;
import java.io.FileNotFoundException;
import java.io.FileOutputStream;
import java.io.IOException;
import java.io.OutputStream;
import java.io.RandomAccessFile;
import java.nio.charset.StandardCharsets;
import java.text.SimpleDateFormat;
import java.util.Date;
import java.util.List;
import java.util.Locale;
import java.util.TimeZone;

/**
 * The launcher's "Share the log" (docs/android.md, "The log and crash reports"): one text file
 * of the last crash, the last run's log, this run's, and why Android says the game last closed,
 * handed to Android's share sheet. Nothing goes anywhere until the player picks an app there
 * and sends it.
 *
 * <p>It is also the content provider the chosen app reads that file through: not exported, it
 * serves that one file, read-only, to an app the share sheet granted it to.
 */
public class LogShare extends ContentProvider {
    private static final String TAG = "skies::share";
    private static final String NAME = "skies-eternal-log.txt";

    /** The most of one log in the file: its start, which says what it runs on, and its end. */
    private static final int START = 64 * 1024;
    private static final int END = 1024 * 1024;

    /** How many of Android's records of the game closing. */
    private static final int EXITS = 8;

    /** Makes the file and opens the share sheet. Any thread. */
    static void share(Activity activity) {
        try {
            write(activity);
        } catch (IOException | RuntimeException e) {
            Log.e(TAG, "could not make the log to share", e);
            activity.runOnUiThread(() ->
                Toast.makeText(activity, "The log could not be made. Is the device full?", Toast.LENGTH_LONG).show());
            return;
        }
        Uri uri = Uri.parse("content://" + activity.getPackageName() + ".log/" + NAME);
        Intent send = new Intent(Intent.ACTION_SEND)
            .setType("text/plain")
            .putExtra(Intent.EXTRA_STREAM, uri)
            .addFlags(Intent.FLAG_GRANT_READ_URI_PERMISSION);
        send.setClipData(ClipData.newRawUri(NAME, uri)); // what the grant goes by
        activity.runOnUiThread(() -> activity.startActivity(Intent.createChooser(send, NAME)));
    }

    private static File file(Context context) {
        return new File(new File(context.getCacheDir(), "shared"), NAME);
    }

    private static void write(Context context) throws IOException {
        File file = file(context);
        File folder = file.getParentFile();
        if (!folder.isDirectory() && !folder.mkdirs()) {
            throw new IOException("no folder " + folder);
        }
        File logs = context.getExternalFilesDir(null);
        try (OutputStream out = new FileOutputStream(file)) {
            put(out, about(context));
            put(out, exits(context));
            section(out, "The last crash", new File(logs, "skies-eternal-crash.txt"));
            section(out, "The run before this one", new File(logs, "skies-eternal.previous.log"));
            section(out, "This run", new File(logs, "skies-eternal.log"));
        }
    }

    private static void put(OutputStream out, String text) throws IOException {
        out.write(text.getBytes(StandardCharsets.UTF_8));
    }

    private static String time(long when) {
        SimpleDateFormat format = new SimpleDateFormat("yyyy-MM-dd HH:mm:ss 'UTC'", Locale.ROOT);
        format.setTimeZone(TimeZone.getTimeZone("UTC"));
        return format.format(new Date(when));
    }

    /** The version and the device's model, not its name or anything of its owner. */
    private static String about(Context context) {
        String version = "unknown";
        try {
            PackageInfo info = context.getPackageManager().getPackageInfo(context.getPackageName(), 0);
            version = info.versionName;
        } catch (PackageManager.NameNotFoundException e) {
            Log.w(TAG, "no version: " + e);
        }
        ActivityManager.MemoryInfo memory = new ActivityManager.MemoryInfo();
        context.getSystemService(ActivityManager.class).getMemoryInfo(memory);
        String chip = Build.VERSION.SDK_INT >= Build.VERSION_CODES.S ? ", " + Build.SOC_MODEL : "";
        return "Skies Eternal's log, shared from the launcher\n"
            + "Made " + time(System.currentTimeMillis()) + "\n"
            + "App version " + version + "\n"
            + Build.MANUFACTURER + " " + Build.MODEL + chip + ", Android " + Build.VERSION.RELEASE + ", "
            + memory.totalMem / (1024 * 1024) + " MB of memory, " + memory.availMem / (1024 * 1024) + " MB free\n";
    }

    /** Android's own record of how the game's last runs ended: the only word of one it killed. */
    private static String exits(Context context) {
        if (Build.VERSION.SDK_INT < Build.VERSION_CODES.R) {
            return "";
        }
        StringBuilder text = new StringBuilder("\n==== How the game last closed, newest first ====\n");
        List<ApplicationExitInfo> exits = context.getSystemService(ActivityManager.class)
            .getHistoricalProcessExitReasons(null, 0, EXITS);
        for (ApplicationExitInfo exit : exits) {
            text.append(time(exit.getTimestamp())).append("  ").append(reason(exit.getReason()))
                .append(", status ").append(exit.getStatus());
            if (exit.getRss() > 0) { // the Odin 2 gives 0 for every run
                text.append(", ").append(exit.getRss() / 1024).append(" MB in use");
            }
            if (exit.getDescription() != null) {
                text.append(" (").append(exit.getDescription()).append(")");
            }
            text.append("\n");
        }
        if (exits.isEmpty()) {
            text.append("Android has no record.\n");
        }
        return text.toString();
    }

    private static String reason(int reason) {
        switch (reason) {
            case ApplicationExitInfo.REASON_EXIT_SELF: return "closed itself";
            case ApplicationExitInfo.REASON_SIGNALED: return "killed by a signal";
            case ApplicationExitInfo.REASON_LOW_MEMORY: return "killed: the device was out of memory";
            case ApplicationExitInfo.REASON_CRASH: return "crashed in Java";
            case ApplicationExitInfo.REASON_CRASH_NATIVE: return "crashed";
            case ApplicationExitInfo.REASON_ANR: return "killed: it stopped answering";
            case ApplicationExitInfo.REASON_EXCESSIVE_RESOURCE_USAGE: return "killed: it used too much";
            case ApplicationExitInfo.REASON_USER_REQUESTED: return "closed by the player";
            default: return "closed, reason " + reason;
        }
    }

    private static void section(OutputStream out, String title, File log) throws IOException {
        put(out, "\n==== " + title);
        if (!log.isFile()) {
            put(out, ": none ====\n");
            return;
        }
        put(out, ", last written " + time(log.lastModified()) + " ====\n");
        try (RandomAccessFile in = new RandomAccessFile(log, "r")) {
            long size = in.length();
            if (size <= START + END) {
                copy(in, out, size);
            } else {
                copy(in, out, START);
                put(out, "\n[... " + (size - START - END) + " bytes left out ...]\n");
                in.seek(size - END);
                copy(in, out, END);
            }
        }
    }

    private static void copy(RandomAccessFile in, OutputStream out, long size) throws IOException {
        byte[] some = new byte[64 * 1024];
        while (size > 0) {
            int got = in.read(some, 0, (int) Math.min(some.length, size));
            if (got < 0) {
                return;
            }
            out.write(some, 0, got);
            size -= got;
        }
    }

    // ---- The provider ----

    @Override
    public boolean onCreate() {
        return true;
    }

    private File served(Uri uri) throws FileNotFoundException {
        if (!("/" + NAME).equals(uri.getPath())) {
            throw new FileNotFoundException(uri.toString());
        }
        return file(getContext());
    }

    @Override
    public ParcelFileDescriptor openFile(Uri uri, String mode) throws FileNotFoundException {
        if (!"r".equals(mode)) {
            throw new FileNotFoundException("read-only");
        }
        return ParcelFileDescriptor.open(served(uri), ParcelFileDescriptor.MODE_READ_ONLY);
    }

    /** The file's name and size, which the app it is shared to shows. */
    @Override
    public Cursor query(Uri uri, String[] columns, String where, String[] with, String order) {
        File file;
        try {
            file = served(uri);
        } catch (FileNotFoundException e) {
            return null;
        }
        String[] wanted = columns != null ? columns : new String[] {OpenableColumns.DISPLAY_NAME, OpenableColumns.SIZE};
        MatrixCursor cursor = new MatrixCursor(wanted, 1);
        MatrixCursor.RowBuilder row = cursor.newRow();
        for (String column : wanted) {
            if (OpenableColumns.DISPLAY_NAME.equals(column)) {
                row.add(NAME);
            } else if (OpenableColumns.SIZE.equals(column)) {
                row.add(file.length());
            } else {
                row.add(null);
            }
        }
        return cursor;
    }

    @Override
    public String getType(Uri uri) {
        return "text/plain";
    }

    @Override
    public Uri insert(Uri uri, ContentValues values) {
        throw new UnsupportedOperationException();
    }

    @Override
    public int update(Uri uri, ContentValues values, String where, String[] with) {
        throw new UnsupportedOperationException();
    }

    @Override
    public int delete(Uri uri, String where, String[] with) {
        throw new UnsupportedOperationException();
    }
}
