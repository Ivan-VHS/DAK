#![no_std]

use core::ffi::c_void;
use core::panic::PanicInfo;

pub type DuckComponentCallback = Option<unsafe extern "C" fn(*mut c_void) -> i32>;

pub const DUCK_COMPONENT_ABI_VERSION: u32 = 1;
pub const DUCK_COMPONENT_NAME_BYTES: usize = 48;
pub const DUCK_COMPONENT_VERSION_BYTES: usize = 24;
pub const DUCK_COMPONENT_HASH_BYTES: usize = 32;
pub const DUCK_COMPONENT_SIGNATURE_BYTES: usize = 64;

#[repr(C)]
pub struct DuckComponentManifest {
    pub abi_version: u32,
    pub struct_size: u32,
    pub component_id: u32,
    pub flags: u32,
    pub required_capabilities: u64,
    pub name: [u8; DUCK_COMPONENT_NAME_BYTES],
    pub version: [u8; DUCK_COMPONENT_VERSION_BYTES],
    pub artifact_hash: [u8; DUCK_COMPONENT_HASH_BYTES],
    pub signature: [u8; DUCK_COMPONENT_SIGNATURE_BYTES],
    pub signature_length: u32,
    pub reserved: u32,
    pub start: DuckComponentCallback,
    pub stop: DuckComponentCallback,
    pub context: *mut c_void,
}

fn terminated_ascii(bytes: &[u8]) -> bool {
    let mut found_nul = false;
    for value in bytes {
        if *value == 0 {
            found_nul = true;
            break;
        }
        if *value < 0x20 || *value > 0x7e {
            return false;
        }
    }
    found_nul
}

fn nonzero(bytes: &[u8]) -> bool {
    let mut any = false;
    for value in bytes {
        any |= *value != 0;
    }
    any
}

#[no_mangle]
pub extern "C" fn duck_rust_component_abi_version() -> u32 {
    DUCK_COMPONENT_ABI_VERSION
}

/// Validate the language-neutral manifest fields before the trusted C host
/// calls its configured cryptographic signature verifier.
#[no_mangle]
pub unsafe extern "C" fn duck_rust_component_validate(
    manifest: *const DuckComponentManifest,
    granted_capabilities: u64,
) -> i32 {
    let Some(value) = manifest.as_ref() else {
        return -1;
    };
    if value.abi_version != DUCK_COMPONENT_ABI_VERSION
        || value.struct_size as usize != core::mem::size_of::<DuckComponentManifest>()
        || value.component_id == 0
        || value.reserved != 0
        || value.signature_length == 0
        || value.signature_length as usize > DUCK_COMPONENT_SIGNATURE_BYTES
        || !terminated_ascii(&value.name)
        || !terminated_ascii(&value.version)
        || !nonzero(&value.artifact_hash)
    {
        return -2;
    }
    if value.required_capabilities & granted_capabilities != value.required_capabilities {
        return -3;
    }
    0
}

#[panic_handler]
fn panic(_info: &PanicInfo) -> ! {
    loop {
        core::hint::spin_loop();
    }
}
