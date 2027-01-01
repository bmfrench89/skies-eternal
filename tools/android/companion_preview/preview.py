#!/usr/bin/env python3
"""Draws the second screen's pages to pictures, with no handheld and no disc (docs/companion.md, "Trying it out").

    preview.py                  every page of a made-up game, on light paper and by night
    preview.py --size 1920x1080 960x640     for other screens, all at once

The app's own CompanionBoard draws, with the phone's own drawing code (Skia, by Robolectric, on this machine's
Java 21 or later). The first run fetches about 460 MB from Maven Central into $SKIES_TOOLS (by default the folder skies-tools
beside the clone). The pictures go to build/companion-preview, a folder for each size. The exit code is 0 when
everything drew.
"""
import argparse
import hashlib
import os
import shutil
import subprocess
import sys
import time
import urllib.error
import urllib.request

HERE = os.path.dirname(os.path.abspath(__file__))
ROOT = os.path.dirname(os.path.dirname(os.path.dirname(HERE)))
TOOLS = os.environ.get("SKIES_TOOLS") or os.path.join(os.path.dirname(ROOT), "skies-tools")
JARS = os.path.join(TOOLS, "robolectric")
WORK = os.path.join(ROOT, "build", "companion-preview")
APP = os.path.join(ROOT, "platforms/android/app/src/main/java/io/github/itsendymion/skieseternal")
CLASSES = ("CompanionState", "CompanionArt", "CompanionBoard")
FONT = os.path.join(ROOT, "assets", "launcher", "IMFellEnglishSC-Regular.ttf")
PACKAGE = "io.github.itsendymion.skieseternal."

# Robolectric asks for a few classes of androidx.test, which Maven Central doesn't have. Nothing here uses them.
STAND_INS = {
    "androidx.test.platform.app": {
        "InstrumentationRegistry": """final class InstrumentationRegistry {
            private static android.app.Instrumentation held;
            private static android.os.Bundle given;
            public static void registerInstance(android.app.Instrumentation i, android.os.Bundle b) {
                held = i; given = b; }
            public static android.app.Instrumentation getInstrumentation() { return held; }
            public static android.os.Bundle getArguments() { return given; } }"""},
    "androidx.test.runner.intent": {
        "IntentStubberRegistry": """final class IntentStubberRegistry {
            public static boolean isLoaded() { return false; }
            public static IntentStubber getInstance() { return null; } }""",
        "IntentStubber": """interface IntentStubber {
            android.app.Instrumentation.ActivityResult getActivityResultForIntent(android.content.Intent i); }""",
        "IntentMonitorRegistry": """final class IntentMonitorRegistry {
            public static void registerInstance(IntentMonitor m) { } }""",
        "IntentMonitor": "interface IntentMonitor { }"},
    "androidx.test.runner.lifecycle": {
        "ApplicationStage": "enum ApplicationStage { PRE_ON_CREATE, CREATED }",
        "Stage": "enum Stage { PRE_ON_CREATE, CREATED, STARTED, RESUMED, PAUSED, STOPPED, RESTARTED, DESTROYED }",
        "ApplicationLifecycleMonitor": "interface ApplicationLifecycleMonitor { }",
        "ActivityLifecycleMonitor": "interface ActivityLifecycleMonitor { }",
        "ActivityLifecycleMonitorRegistry": """final class ActivityLifecycleMonitorRegistry {
            public static void registerInstance(ActivityLifecycleMonitor m) { } }""",
        "ApplicationLifecycleMonitorRegistry": """final class ApplicationLifecycleMonitorRegistry {
            public static void registerInstance(ApplicationLifecycleMonitor m) { } }"""},
    "androidx.test.internal.runner.intent": {
        "IntentMonitorImpl": """final class IntentMonitorImpl implements androidx.test.runner.intent.IntentMonitor {
            public void signalIntent(android.content.Intent i) { } }"""},
    "androidx.test.internal.runner.lifecycle": {
        "ApplicationLifecycleMonitorImpl": """final class ApplicationLifecycleMonitorImpl
            implements androidx.test.runner.lifecycle.ApplicationLifecycleMonitor {
            public void signalLifecycleChange(android.app.Application a,
                androidx.test.runner.lifecycle.ApplicationStage s) { } }""",
        "ActivityLifecycleMonitorImpl": """final class ActivityLifecycleMonitorImpl
            implements androidx.test.runner.lifecycle.ActivityLifecycleMonitor {
            public void signalLifecycleChange(androidx.test.runner.lifecycle.Stage s, android.app.Activity a) { } }"""},
}


def sha256(path):
    with open(path, "rb") as f:
        return hashlib.file_digest(f, "sha256").hexdigest()


def fetch(address, path, digest):
    """One file of Maven Central, which asks a caller in a hurry to come back later (429)."""
    os.makedirs(os.path.dirname(path), exist_ok=True)
    for wait in (5, 15, 30, 60, 0):
        try:
            with urllib.request.urlopen(address, timeout=120) as f, open(path + ".part", "wb") as out:
                shutil.copyfileobj(f, out)
            break
        except urllib.error.URLError as e:
            if not wait or (isinstance(e, urllib.error.HTTPError) and e.code not in (429, 500, 502, 503, 504)):
                sys.exit(f"{address}: {e}")
            time.sleep(wait)
    if sha256(path + ".part") != digest:
        sys.exit(f"{address} is not the file that jars.txt names")
    os.replace(path + ".part", path)


def jars():
    with open(os.path.join(HERE, "jars.txt"), encoding="utf-8") as f:
        rows = [line.split() for line in f if line.strip() and line[0] != "#"]
    for folder, package, digest in rows:
        group, name, version = package.split(":")
        path = os.path.join(JARS, folder, f"{name}-{version}.jar")
        if not os.path.isfile(path):
            print("fetching", package, flush=True)
            fetch(f"https://repo1.maven.org/maven2/{group.replace('.', '/')}/{name}/{version}/{name}-{version}.jar",
                  path, digest)


def compile_all(classes):
    shutil.rmtree(classes, ignore_errors=True)
    sources = [os.path.join(APP, name + ".java") for name in CLASSES]
    sources += [os.path.join(HERE, name) for name in ("Preview.java",)]
    for package, files in STAND_INS.items():
        folder = os.path.join(classes, "from", *package.split("."))
        os.makedirs(folder)
        for name, body in files.items():
            sources.append(os.path.join(folder, name + ".java"))
            with open(sources[-1], "w", encoding="utf-8") as f:
                f.write(f"package {package};\npublic {body}\n")
    # Against the plain Android, whose classes are as an app sees them; run on Robolectric's.
    subprocess.run(["javac", "-nowarn", "-Xlint:none", "-cp", f"{JARS}/lib/*{os.pathsep}{JARS}/api/*", "-d", classes,
                    *sources], check=True)


def main():
    p = argparse.ArgumentParser(description=__doc__, formatter_class=argparse.RawDescriptionHelpFormatter)
    p.add_argument("--size", nargs="+", default=["1240x1080"], metavar="WIDTHxHEIGHT")
    args = p.parse_args()
    os.makedirs(WORK, exist_ok=True)
    jars()
    classes = os.path.join(WORK, "classes")
    compile_all(classes)
    running = []
    for size in args.size:
        width, height = size.split("x")
        out = os.path.join(WORK, size)
        os.makedirs(out, exist_ok=True)
        given = {"robolectric.offline": "true", "robolectric.dependency.dir": os.path.join(JARS, "sdk"),
                 "preview.out": out, "preview.font": FONT, "preview.w": width, "preview.h": height}
        command = ["java", *(f"-D{k}={v}" for k, v in given.items()), "-cp",
                   os.pathsep.join((classes, f"{JARS}/lib/*", f"{JARS}/sdk/*")), "org.junit.runner.JUnitCore",
                   PACKAGE + "Preview"]
        running.append((out, subprocess.Popen(command, stdout=subprocess.PIPE, stderr=subprocess.STDOUT, text=True)))
    failed = 0
    for out, process in running:
        said = process.communicate()[0]
        failed |= process.returncode
        print(said.strip() if process.returncode else f"ok: pictures in {out}")
    return 1 if failed else 0


if __name__ == "__main__":
    sys.exit(main())
