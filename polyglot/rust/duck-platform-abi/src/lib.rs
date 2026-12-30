//! Safe descriptor construction for Duck's C ABI v2.
//!
//! This crate does not load modules. The native ABI is the final authority for
//! validation and capability enforcement; the wrapper only keeps borrowed
//! string storage alive for the duration of each call.

use std::ffi::c_char;
use std::mem::size_of;

pub const ABI_VERSION: u32 = 2;
pub const MODULE_HOSTED: u32 = 1;
pub const MODULE_FREESTANDING: u32 = 2;
const INVALID_MODULE_ID: i32 = 4;
const INVALID_MODULE_VERSION: i32 = 5;
const INVALID_FLAGS: i32 = 6;

#[repr(C)]
#[derive(Clone, Copy, Debug)]
pub struct ModuleV2 {
    pub abi_version: u32,
    pub struct_size: u32,
    pub module_id_utf8: *const c_char,
    pub module_id_bytes: u32,
    pub module_version_utf8: *const c_char,
    pub module_version_bytes: u32,
    pub required_capabilities: u64,
    pub optional_capabilities: u64,
    pub flags: u32,
    pub reserved: u32,
}

#[link(name = "vhs_polyglot")]
extern "C" {
    fn duck_platform_abi_version() -> u32;
    fn duck_platform_validate_module_v2(module: *const ModuleV2) -> i32;
    fn duck_platform_authorize_module_v2(
        module: *const ModuleV2,
        granted_capabilities: u64,
        enabled_optional_capabilities: *mut u64,
    ) -> i32;
}

#[derive(Clone, Debug)]
pub struct Module<'a> {
    pub id: &'a str,
    pub version: &'a str,
    pub required_capabilities: u64,
    pub optional_capabilities: u64,
    pub flags: u32,
}

impl<'a> Module<'a> {
    pub fn hosted(id: &'a str, version: &'a str) -> Self {
        Self {
            id,
            version,
            required_capabilities: 0,
            optional_capabilities: 0,
            flags: MODULE_HOSTED,
        }
    }

    fn descriptor(&self) -> Result<ModuleV2, i32> {
        let id = self.id.as_bytes();
        let version = self.version.as_bytes();
        if id.is_empty() || id.len() > 128 || !id.is_ascii() {
            return Err(INVALID_MODULE_ID);
        }
        if version.is_empty() || version.len() > 64 || !version.is_ascii() {
            return Err(INVALID_MODULE_VERSION);
        }
        if id.iter().any(|byte| {
            !byte.is_ascii_alphanumeric() && !matches!(*byte, b'.' | b'_' | b'-')
        }) || !id[0].is_ascii_alphanumeric() {
            return Err(INVALID_MODULE_ID);
        }
        if version.iter().any(|byte| {
            !byte.is_ascii_alphanumeric() && !matches!(*byte, b'.' | b'-' | b'+')
        }) {
            return Err(INVALID_MODULE_VERSION);
        }
        if self.required_capabilities & self.optional_capabilities != 0 {
            return Err(INVALID_FLAGS);
        }
        if self.flags & !(MODULE_HOSTED | MODULE_FREESTANDING) != 0
            || self.flags == (MODULE_HOSTED | MODULE_FREESTANDING)
        {
            return Err(INVALID_FLAGS);
        }

        Ok(ModuleV2 {
            abi_version: ABI_VERSION,
            struct_size: size_of::<ModuleV2>() as u32,
            module_id_utf8: self.id.as_ptr().cast(),
            module_id_bytes: id.len() as u32,
            module_version_utf8: self.version.as_ptr().cast(),
            module_version_bytes: version.len() as u32,
            required_capabilities: self.required_capabilities,
            optional_capabilities: self.optional_capabilities,
            flags: self.flags,
            reserved: 0,
        })
    }

    /// Calls the native validator. The host must link/load the Duck ABI library.
    pub fn validate_with_native(&self) -> Result<(), i32> {
        let descriptor = self.descriptor()?;
        // SAFETY: descriptor pointers refer to self-owned string slices and are
        // used synchronously by a validator that does not retain the pointers.
        let status = unsafe { duck_platform_validate_module_v2(&descriptor) };
        if status == 0 { Ok(()) } else { Err(status) }
    }

    /// Checks grants through the native authority boundary.
    pub fn authorize_with_native(&self, granted: u64) -> Result<u64, i32> {
        let descriptor = self.descriptor()?;
        let mut optional = 0u64;
        // SAFETY: descriptor is valid for this call and output points to a live u64.
        let status = unsafe {
            duck_platform_authorize_module_v2(&descriptor, granted, &mut optional)
        };
        if status == 0 { Ok(optional) } else { Err(status) }
    }

    pub fn native_abi_version() -> u32 {
        // SAFETY: no arguments or pointer ownership are involved.
        unsafe { duck_platform_abi_version() }
    }
}

#[cfg(test)]
mod tests {
    use super::*;

    #[test]
    fn descriptor_layout_is_stable() {
        assert_eq!(size_of::<ModuleV2>(), 64);
    }

    #[test]
    fn local_descriptor_rejects_bad_ids() {
        let bad = Module::hosted("../escape", "1.0.0");
        assert!(bad.descriptor().is_err());
    }

    #[test]
    fn local_descriptor_rejects_overlapping_capabilities() {
        let mut module = Module::hosted("duck.storage.vfs", "1.0.0");
        module.required_capabilities = 0x03;
        module.optional_capabilities = 0x02;
        assert!(module.descriptor().is_err());
    }

    #[test]
    fn native_abi_checks_and_attenuates_capabilities() {
        assert_eq!(Module::native_abi_version(), ABI_VERSION);
        let mut module = Module::hosted("duck.rust.smoke", "2.0.0");
        module.required_capabilities = 0x01;
        module.optional_capabilities = 0x06;
        assert_eq!(module.validate_with_native(), Ok(()));
        assert_eq!(module.authorize_with_native(0x03), Ok(0x02));
        assert_eq!(module.authorize_with_native(0x00), Err(7));
    }
}
