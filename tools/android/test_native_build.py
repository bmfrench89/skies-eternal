"""A debug build can't pass for one to play (docs/android.md, "Building and installing").

On 2026-12-21 an APK holding the unoptimised android-arm64-debug library went onto the Thor in
place of a release one, and its 24 pictures a second were taken for a slowdown in v1.5.0. These
hold what now tells the two apart: the version a debug build carries, and the packaging step's
default and refusal, which a merge from upstream could undo without a word."""
import os
import re
import shutil
import subprocess
import sys
import tempfile
import unittest
from pathlib import Path

ROOT = Path(__file__).resolve().parents[2]
GRADLE = ROOT / "platforms/android/app/build.gradle.kts"


def configured_version(build_type, version):
    """The version string cmake/SkiesVersion.cmake writes for a build type."""
    with tempfile.TemporaryDirectory() as folder:
        env = dict(os.environ, SKIES_VERSION=version)
        subprocess.run(["cmake", "-DCMAKE_BUILD_TYPE=" + build_type, "-P", str(ROOT / "cmake/SkiesVersion.cmake")],
                       cwd=folder, env=env, check=True, capture_output=True)
        text = (Path(folder) / "generated/skies_version.c").read_text()
    return re.search(r'skies_version\[\] = "([^"]*)"', text).group(1)


@unittest.skipUnless(shutil.which("cmake"), "no cmake")
class Version(unittest.TestCase):
    def test_debug_says_so(self):
        self.assertEqual(configured_version("Debug", "v1.5.0-72-g74e7db9"), "v1.5.0-72-g74e7db9-debug")

    def test_release_is_unchanged(self):
        self.assertEqual(configured_version("RelWithDebInfo", "1.5.0"), "1.5.0")
        self.assertEqual(configured_version("Release", "v1.5.0-72-g74e7db9"), "v1.5.0-72-g74e7db9")


class Packaging(unittest.TestCase):
    def setUp(self):
        self.text = GRADLE.read_text()

    def test_the_release_library_is_the_default(self):
        default = re.search(r'gradleProperty\("skiesNativeBuildDir"\)\s*\.getOrElse\("([^"]*)"\)', self.text)
        self.assertIsNotNone(default, "build.gradle.kts no longer has a default for skiesNativeBuildDir")
        self.assertEqual(default.group(1), "../../build/android-arm64-release")

    def test_a_debug_library_is_refused(self):
        refusal = re.search(r'if \(cmakeCacheValue\("CMAKE_BUILD_TYPE"\) == "Debug" &&\s*'
                            r'providers\.gradleProperty\("skiesDebugNative"\)\.orNull != "true"\) \{\s*'
                            r'throw GradleException\(', self.text)
        self.assertIsNotNone(refusal, "build.gradle.kts packages an unoptimised library without a word")

    def test_a_missing_shader_cache_is_said(self):
        """The warning looks for the very file that pipeline_seed.py install writes."""
        warning = re.search(r'if \(!File\(nativeBuildDir, "([^"]*)"\)\.exists\(\)\) \{\s*logger\.warn\(', self.text)
        self.assertIsNotNone(warning, "build.gradle.kts no longer says that the starter shader cache is missing")
        with tempfile.TemporaryDirectory() as build:
            subprocess.run([sys.executable, str(ROOT / "tools/android/pipeline_seed.py"), "install", "--build", build],
                           check=True, capture_output=True)
            self.assertTrue((Path(build) / warning.group(1)).is_file(), warning.group(1))


if __name__ == "__main__":
    unittest.main()
