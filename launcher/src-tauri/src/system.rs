//! The few things only Windows can answer.
use std::path::Path;

#[cfg(windows)]
pub fn free_space(path: &Path) -> Option<u64> {
    use std::os::windows::ffi::OsStrExt;
    use windows_sys::Win32::Storage::FileSystem::GetDiskFreeSpaceExW;
    let wide: Vec<u16> = path.as_os_str().encode_wide().chain(Some(0)).collect();
    let mut free = 0u64;
    // SAFETY: `wide` is null terminated and outlives the call; the unused
    // outputs are allowed to be null.
    let ok = unsafe { GetDiskFreeSpaceExW(wide.as_ptr(), &mut free, std::ptr::null_mut(), std::ptr::null_mut()) };
    (ok != 0).then_some(free)
}

/// Sizes the main monitor supports, largest first.
#[cfg(windows)]
pub fn resolutions() -> Vec<(u32, u32)> {
    use windows_sys::Win32::Graphics::Gdi::{EnumDisplaySettingsW, DEVMODEW};
    let mut out = Vec::new();
    for i in 0.. {
        // SAFETY: DEVMODEW is plain data; the size field is what the call needs.
        let mut mode: DEVMODEW = unsafe { std::mem::zeroed() };
        mode.dmSize = std::mem::size_of::<DEVMODEW>() as u16;
        if unsafe { EnumDisplaySettingsW(std::ptr::null(), i, &mut mode) } == 0 { break; }
        if mode.dmPelsWidth >= 1280 && mode.dmPelsHeight >= 720 {
            out.push((mode.dmPelsWidth, mode.dmPelsHeight));
        }
    }
    out.sort_unstable_by(|a, b| b.cmp(a));
    out.dedup();
    out
}

#[cfg(not(windows))]
pub fn free_space(_: &Path) -> Option<u64> { None }
#[cfg(not(windows))]
pub fn resolutions() -> Vec<(u32, u32)> { Vec::new() }
