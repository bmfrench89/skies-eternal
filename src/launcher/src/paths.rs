//! Paths as the settings keep them: bytes, not necessarily UTF-8 on Linux. On Windows they are
//! UTF-8, as they are on the command line.

use std::ffi::OsStr;
use std::path::{Path, PathBuf};

#[cfg(unix)]
pub fn to_path(bytes: &[u8]) -> PathBuf {
    <OsStr as std::os::unix::ffi::OsStrExt>::from_bytes(bytes).into()
}

#[cfg(unix)]
pub fn name_bytes(name: &OsStr) -> Vec<u8> {
    std::os::unix::ffi::OsStrExt::as_bytes(name).to_vec()
}

#[cfg(not(unix))]
pub fn to_path(bytes: &[u8]) -> PathBuf {
    String::from_utf8_lossy(bytes).as_ref().into()
}

#[cfg(not(unix))]
pub fn name_bytes(name: &OsStr) -> Vec<u8> {
    name.to_string_lossy().into_owned().into_bytes()
}

pub fn from_path(path: &Path) -> Vec<u8> {
    name_bytes(path.as_os_str())
}
