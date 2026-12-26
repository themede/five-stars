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

/// The addresses of the adapters that have a router behind them, the preferred
/// one first. A VPN or a virtual machine's network usually has none.
#[cfg(windows)]
pub fn router_addresses() -> Vec<std::net::Ipv4Addr> {
    use windows_sys::Win32::NetworkManagement::IpHelper::{
        GetIpAddrTable, GetIpForwardTable, MIB_IPADDRROW_XP, MIB_IPADDRTABLE, MIB_IPFORWARDROW, MIB_IPFORWARDTABLE,
    };
    /// Both calls take a buffer, and say how large it should have been. In words
    /// of four bytes, which is how every field of both tables is aligned.
    fn table(call: impl Fn(*mut u32, *mut u32) -> u32) -> Option<Vec<u32>> {
        let mut size = 0u32;
        call(std::ptr::null_mut(), &mut size);
        for _ in 0..3 {
            let mut b = vec![0u32; size as usize / 4 + 1];
            size = b.len() as u32 * 4;
            if call(b.as_mut_ptr(), &mut size) == 0 { return Some(b); }
        }
        None
    }
    // SAFETY: the buffer has the size it is said to have; each table is a count
    // followed by that many rows, all plain numbers, and lives in `b` as read.
    let routes = table(|b, n| unsafe { GetIpForwardTable(b as *mut MIB_IPFORWARDTABLE, n, 0) });
    let addresses = table(|b, n| unsafe { GetIpAddrTable(b as *mut MIB_IPADDRTABLE, n, 0) });
    let (Some(routes), Some(addresses)) = (routes, addresses) else { return Vec::new() };
    let routes = unsafe { std::slice::from_raw_parts(routes[1..].as_ptr() as *const MIB_IPFORWARDROW, routes[0] as usize) };
    let addresses = unsafe { std::slice::from_raw_parts(addresses[1..].as_ptr() as *const MIB_IPADDRROW_XP, addresses[0] as usize) };
    let mut out: Vec<&MIB_IPFORWARDROW> =
        routes.iter().filter(|r| r.dwForwardDest == 0 && r.dwForwardMask == 0 && r.dwForwardNextHop != 0).collect();
    out.sort_by_key(|r| r.dwForwardMetric1);
    out.iter().flat_map(|r| addresses.iter().filter(move |a| a.dwIndex == r.dwForwardIfIndex))
        .map(|a| std::net::Ipv4Addr::from(a.dwAddr.to_ne_bytes())).collect()
}
#[cfg(not(windows))]
pub fn router_addresses() -> Vec<std::net::Ipv4Addr> { Vec::new() }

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

/// Whether a graphics card here can trace rays, asked of Vulkan the way the
/// game asks it. The answer cannot change while the launcher runs.
pub fn ray_tracing() -> bool {
    static ANSWER: std::sync::OnceLock<bool> = std::sync::OnceLock::new();
    *ANSWER.get_or_init(|| vulkan_has(&["VK_KHR_acceleration_structure", "VK_KHR_ray_query"]).unwrap_or(false))
}

#[cfg(windows)]
fn vulkan_has(wanted: &[&str]) -> Option<bool> {
    use std::ffi::{c_char, c_void, CStr};
    use std::ptr::{null, null_mut};
    use windows_sys::Win32::System::LibraryLoader::{GetProcAddress, LoadLibraryExW, LOAD_LIBRARY_SEARCH_SYSTEM32};

    #[repr(C)]
    struct AppInfo { kind: i32, next: *const c_void, name: *const c_char, version: u32, engine: *const c_char, engine_version: u32, api: u32 }
    #[repr(C)]
    struct InstanceInfo {
        kind: i32, next: *const c_void, flags: u32, app: *const AppInfo,
        layers: u32, layer_names: *const *const c_char, extensions: u32, extension_names: *const *const c_char,
    }
    #[repr(C)]
    #[derive(Clone, Copy)]
    struct Extension { name: [c_char; 256], version: u32 }
    type Handle = *mut c_void;
    type Create = unsafe extern "system" fn(*const InstanceInfo, *const c_void, *mut Handle) -> i32;
    type Destroy = unsafe extern "system" fn(Handle, *const c_void);
    type Cards = unsafe extern "system" fn(Handle, *mut u32, *mut Handle) -> i32;
    type Extensions = unsafe extern "system" fn(Handle, *const c_char, *mut u32, *mut Extension) -> i32;

    // SAFETY: the signatures and structures are those of vulkan_core.h, every
    // count is asked for before the array of that size is, and the library is
    // never unloaded.
    unsafe {
        let file: Vec<u16> = "vulkan-1.dll\0".encode_utf16().collect();
        let lib = LoadLibraryExW(file.as_ptr(), null_mut(), LOAD_LIBRARY_SEARCH_SYSTEM32);
        if lib.is_null() { return None; }
        let create: Create = std::mem::transmute(GetProcAddress(lib, c"vkCreateInstance".as_ptr().cast())?);
        let destroy: Destroy = std::mem::transmute(GetProcAddress(lib, c"vkDestroyInstance".as_ptr().cast())?);
        let cards: Cards = std::mem::transmute(GetProcAddress(lib, c"vkEnumeratePhysicalDevices".as_ptr().cast())?);
        let extensions: Extensions = std::mem::transmute(GetProcAddress(lib, c"vkEnumerateDeviceExtensionProperties".as_ptr().cast())?);

        let app = AppInfo { kind: 0, next: null(), name: null(), version: 0, engine: null(), engine_version: 0, api: (1 << 22) | (3 << 12) };
        let info = InstanceInfo { kind: 1, next: null(), flags: 0, app: &app, layers: 0, layer_names: null(), extensions: 0, extension_names: null() };
        let mut instance: Handle = null_mut();
        if create(&info, null(), &mut instance) != 0 { return None; }

        let mut n = 0u32;
        cards(instance, &mut n, null_mut());
        let mut list = vec![null_mut(); n as usize];
        cards(instance, &mut n, list.as_mut_ptr());
        list.truncate(n as usize);
        let found = list.iter().any(|&card| {
            let mut n = 0u32;
            extensions(card, null(), &mut n, null_mut());
            let mut have = vec![Extension { name: [0; 256], version: 0 }; n as usize];
            extensions(card, null(), &mut n, have.as_mut_ptr());
            have.truncate(n as usize);
            wanted.iter().all(|w| have.iter().any(|e| CStr::from_ptr(e.name.as_ptr()).to_bytes() == w.as_bytes()))
        });
        destroy(instance, null());
        Some(found)
    }
}

#[cfg(not(windows))]
fn vulkan_has(_: &[&str]) -> Option<bool> { None }
#[cfg(not(windows))]
pub fn free_space(_: &Path) -> Option<u64> { None }
#[cfg(not(windows))]
pub fn resolutions() -> Vec<(u32, u32)> { Vec::new() }

#[cfg(all(test, windows))]
mod tests {
    use super::*;

    #[test]
    fn the_router_is_asked_about() {
        let all = router_addresses();
        println!("behind a router: {all:?}");
        assert!(all.iter().all(|a| !a.is_loopback() && !a.is_unspecified()));
    }

    // Whatever the card is, the question must come back, and the same twice.
    #[test]
    fn the_card_can_be_asked() {
        assert_ne!(vulkan_has(&["VK_no_such_extension"]), Some(true));
        assert_eq!(ray_tracing(), ray_tracing());
        println!("ray tracing: {:?}", vulkan_has(&["VK_KHR_acceleration_structure", "VK_KHR_ray_query"]));
    }
}
