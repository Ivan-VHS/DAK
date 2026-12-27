//! Stable C-layout diagnostics records shared with the Pytyliki C11 ABI.
//!
//! This module owns only versioned status values and the wire-layout contract.
//! Native calls and domain calculations live in `distance`.

use core::ffi::c_char;
use core::mem::{align_of, offset_of, size_of};

pub const CORE_ABI_VERSION: u32 = 1;
pub const DIAGNOSTICS_ABI_VERSION: u32 = 1;
pub const DIAGNOSTIC_V1_SIZE: usize = 144;
pub const DIAGNOSTIC_MESSAGE_CAP: usize = 96;

pub const STATUS_OK: i32 = 0;
pub const STATUS_INVALID_ARGUMENT: i32 = -1;
pub const STATUS_UNSUPPORTED_ABI: i32 = -2;
pub const STATUS_BUFFER_TOO_SMALL: i32 = -3;
pub const STATUS_LIMIT_EXCEEDED: i32 = -5;
pub const STATUS_NON_FINITE_INPUT: i32 = -6;
pub const STATUS_NUMERIC_OVERFLOW: i32 = -7;

pub const DIAG_OK: i32 = 0;
pub const DIAG_INVALID_ARGUMENT: i32 = 1001;
pub const DIAG_BUFFER_TOO_SMALL: i32 = 1002;
pub const DIAG_UNSUPPORTED_ABI: i32 = 1003;
pub const DIAG_LIMIT_EXCEEDED: i32 = 1004;
pub const DIAG_NON_FINITE_INPUT: i32 = 1005;
pub const DIAG_NUMERIC_OVERFLOW: i32 = 1006;

#[repr(C, align(8))]
#[derive(Clone, Copy, Debug, PartialEq, Eq)]
pub struct DiagnosticV1 {
    pub struct_size: u32,
    pub abi_version: u32,
    pub code: i32,
    pub severity: u32,
    pub source_offset: u64,
    pub source_length: u64,
    pub detail: u64,
    pub message_size: u32,
    pub reserved: u32,
    pub message: [c_char; DIAGNOSTIC_MESSAGE_CAP],
}

/*
 * Keep the Rust consumer's binary contract checked by rustc itself, not only
 * by tests that may be omitted from a downstream build. These assertions
 * mirror the public C11 header and intentionally cover every field.
 */
const _: [(); DIAGNOSTIC_V1_SIZE] = [(); size_of::<DiagnosticV1>()];
const _: [(); 8] = [(); align_of::<DiagnosticV1>()];
const _: [(); 0] = [(); offset_of!(DiagnosticV1, struct_size)];
const _: [(); 4] = [(); offset_of!(DiagnosticV1, abi_version)];
const _: [(); 8] = [(); offset_of!(DiagnosticV1, code)];
const _: [(); 12] = [(); offset_of!(DiagnosticV1, severity)];
const _: [(); 16] = [(); offset_of!(DiagnosticV1, source_offset)];
const _: [(); 24] = [(); offset_of!(DiagnosticV1, source_length)];
const _: [(); 32] = [(); offset_of!(DiagnosticV1, detail)];
const _: [(); 40] = [(); offset_of!(DiagnosticV1, message_size)];
const _: [(); 44] = [(); offset_of!(DiagnosticV1, reserved)];
const _: [(); 48] = [(); offset_of!(DiagnosticV1, message)];

impl Default for DiagnosticV1 {
    fn default() -> Self {
        Self {
            struct_size: size_of::<Self>() as u32,
            abi_version: DIAGNOSTICS_ABI_VERSION,
            code: DIAG_OK,
            severity: 0,
            source_offset: u64::MAX,
            source_length: 0,
            detail: 0,
            message_size: 0,
            reserved: 0,
            message: [0; DIAGNOSTIC_MESSAGE_CAP],
        }
    }
}

impl DiagnosticV1 {
    pub fn message(&self) -> &str {
        let size = self.message_size as usize;
        if size == 0 || size > self.message.len() {
            return "";
        }

        // SAFETY: the message is a fixed-size field owned by self, and size
        // has been checked against that field's capacity.
        let bytes =
            unsafe { core::slice::from_raw_parts(self.message.as_ptr().cast::<u8>(), size) };
        let Some(end) = bytes.iter().position(|byte| *byte == 0) else {
            return "";
        };

        core::str::from_utf8(&bytes[..end]).unwrap_or("")
    }
}
