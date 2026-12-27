#!/usr/bin/env python3
"""Every step of tools/checks.sh in three lanes at once, and with --builds what that script leaves out.

    checks.py             tools/checks.sh, about three times as fast as in its own order
    checks.py --builds    then the Linux program, the arm64 library, and the model tools' tests in both Blenders

Nothing is dropped: the steps are read from the script itself, and their number is printed. Steps that build stay in
one lane, since they share a build folder. The logs are in build/bench/checks. The exit code is 1 when a step failed.
Tools are looked for where setup.sh puts them ($SKIES_TOOLS); a build or a Blender that is not there is told of.
"""
import argparse
import os
import re
import subprocess
import sys
import threading
import time

ROOT = os.path.dirname(os.path.dirname(os.path.dirname(os.path.abspath(__file__))))
TOOLS = os.environ.get("SKIES_TOOLS") or os.path.join(os.path.dirname(ROOT), "skies-tools")
LOGS = os.path.join(ROOT, "build", "bench", "checks")
NDK = "30.0.16248370"
failed, ran = [], []


def step(title, body, env=None):
    began, log = time.time(), os.path.join(LOGS, re.sub(r"\W+", "_", title)[:60] + ".log")
    with open(log, "w", encoding="utf-8") as f:
        code = subprocess.run(["bash", "-c", "set -euo pipefail\n" + body], cwd=ROOT, stdout=f, env=env,
                              stderr=subprocess.STDOUT).returncode
    ran.append(title)
    print(f"{'FAIL' if code else 'ok':4} {time.time() - began:6.1f}s {title[:110]}", flush=True)
    if code:
        failed.append(title)
        with open(log, encoding="utf-8", errors="replace") as f:
            print(f.read()[-2500:], flush=True)


def together(*lanes):
    def run(lane):
        for args in lane:
            step(*args)

    threads = [threading.Thread(target=run, args=(lane,)) for lane in lanes]
    for t in threads:
        t.start()
    for t in threads:
        t.join()


def steps_of_the_script():
    with open(os.path.join(ROOT, "tools", "checks.sh"), encoding="utf-8") as f:
        text = f.read()
    parts = re.split(r'(?m)^(?=step ")', text)[1:]
    parts[-1] = parts[-1].split("printf '\\nAll configuration")[0]
    build, port, tools = [], [], []
    for n, part in enumerate(parts):
        title, body = part.split("\n", 1)
        title = f"{n:02d} {title[6:-1]}"
        if "Tool tests" in title:                           # a folder's tests a line
            tools += [(f"{title}: {line.split('-s ')[1].split()[0]}", line) for line in body.splitlines()
                      if line.strip()]
        elif "cmake" in body or "build/units-only" in body:
            build.append((title, body))
        else:
            (port if "tools/port/" in body else tools).append((title, body))
    return len(parts), build, port, tools


def android():
    ndk = os.environ.get("ANDROID_NDK_HOME") or os.path.join(TOOLS, "ndk", NDK)
    if not os.path.isdir(ndk):
        print("no NDK at", ndk, "(setup.sh android): the arm64 library is not built")
        return []
    folder = os.path.join(ndk, "toolchains", "llvm", "prebuilt", "linux-x86_64", "bin")
    clang = os.path.join(folder, "aarch64-linux-android28-clang")
    env = {**os.environ, "ANDROID_NDK_HOME": ndk}
    for name, value in (("CC", clang), ("CXX", clang + "++"), ("CFLAGS", "--target=aarch64-linux-android28"),
                        ("AR", os.path.join(folder, "llvm-ar")),
                        ("CXXFLAGS", "--target=aarch64-linux-android28")):
        env[name + "_aarch64_linux_android"] = value
    # FreeType's and SQLite's own hosts are not among those a cloud session reaches: from setup.sh's folder.
    own = {"FREETYPE": os.path.join(TOOLS, "freetype"), "SQLITE3": os.path.join(TOOLS, "sqlite", "build")}
    given = " ".join(f"-DFETCHCONTENT_SOURCE_DIR_{name}={path}" for name, path in own.items() if os.path.isdir(path))
    return [("arm64 library", f"cmake --preset android-arm64-release {given}\n"
                              "cmake --build --preset android-arm64-release", env)]


def blenders():
    out = []
    for version in ("5.2.2", "5.3.1"):
        python = os.path.join(TOOLS, "blender-" + version, "bin", "python")
        if os.path.exists(python):
            out.append([(f"model tools in Blender {version}",
                         "cd tools/models; python3 -m unittest test_room test_stage test_island",
                         {**os.environ, "BLENDER": python})])
        else:
            print("no Blender at", python, "(setup.sh blender): its tests are not run")
    return out


def main():
    p = argparse.ArgumentParser(description=__doc__, formatter_class=argparse.RawDescriptionHelpFormatter)
    p.add_argument("--builds", action="store_true")
    args = p.parse_args()
    os.makedirs(LOGS, exist_ok=True)
    os.environ["PATH"] = os.path.join(TOOLS, "python", "bin") + os.pathsep + os.environ["PATH"]
    os.environ["PYTHONDONTWRITEBYTECODE"] = "1"
    subprocess.run(["cmake", "--preset", "units-only"], cwd=ROOT, check=True, stdout=subprocess.DEVNULL)
    count, *lanes = steps_of_the_script()
    together(*lanes)
    print(f"steps in checks.sh: {count}; run, a folder of tool tests each: {len(ran)}; failed: {len(failed)}")
    if args.builds:
        together([("Linux program", "cmake --preset linux-x64-release\ncmake --build build/linux-x64-release")])
        together(android())
        together(*blenders())
    print("FAILED: " + "; ".join(failed) if failed else f"all {len(ran)} passed")
    return 1 if failed else 0


if __name__ == "__main__":
    sys.exit(main())
