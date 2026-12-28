//! The game's Rust as one static library (cmake/SkiesRust.cmake). Two libraries would each bring a
//! copy of Rust's standard library, and the linker would refuse the second. A part's C functions are
//! kept by naming the crate here.

#[cfg(feature = "launcher")]
pub use skies_launcher;
#[cfg(feature = "scene")]
pub use skies_scene;
#[cfg(feature = "traffic")]
pub use skies_traffic;
