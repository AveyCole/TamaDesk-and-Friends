//! Share TamaDesk's Mametchi icon between the pet window and the tray.
use crate::win32::*;

#[link(name = "user32")]
extern "system" {
    fn LoadImageW(module: HINSTANCE, resource: usize, kind: u32, cx: i32, cy: i32, flags: u32) -> isize;
}

fn make(size: i32) -> isize {
    // The C# /win32icon resource is IDI_APPLICATION in the host EXE.
    const IDI_APPLICATION: usize = 32512;
    const IMAGE_ICON: u32 = 1;
    const LR_SHARED: u32 = 0x8000;
    unsafe {
        LoadImageW(GetModuleHandleW(std::ptr::null()), IDI_APPLICATION, IMAGE_ICON, size, size, LR_SHARED)
    }
}

pub fn big_and_small() -> (isize, isize) {
    static ICONS: std::sync::OnceLock<(isize, isize)> = std::sync::OnceLock::new();
    *ICONS.get_or_init(|| {
        let (big, small) = unsafe { (GetSystemMetrics(SM_CXICON), GetSystemMetrics(SM_CXSMICON)) };
        (make(big.max(32)), make(small.max(16)))
    })
}
