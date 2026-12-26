#![no_std]

//! Safe, allocation-free Rust facade over the Duck user-space Polyglot ABI v2.
//! The C implementation validates every descriptor and never retains the
//! borrowed string pointers passed by this wrapper.

use core::ffi::c_char;

pub const ABI_MAJOR: u32 = 2;
pub const ABI_MINOR: u32 = 0;

/// Canonical Duck language identifiers accepted for metadata admission only.
pub mod languages {
    pub const C11: &str = "c11";
    pub const CPP17: &str = "cpp17";
    pub const RUST: &str = "rust";
    pub const REAPER: &str = "reaper";
    pub const PYTYLIKI: &str = "pytyliki";
    pub const X86_64_ASM: &str = "x86_64-asm";
    pub const PYTHON: &str = "python";
    pub const CSHARP: &str = "csharp";
    pub const TYPESCRIPT: &str = "typescript";
    pub const QML: &str = "qml";
    pub const LUA: &str = "lua";
    pub const ZIG: &str = "zig";
    pub const ODIN: &str = "odin";
    pub const DART: &str = "dart";
    pub const GLSL: &str = "glsl";
    pub const ADA: &str = "ada";
    pub const SPARK: &str = "spark";
    pub const ALL: [&str; 17] = [
        C11, CPP17, RUST, REAPER, PYTYLIKI, X86_64_ASM, PYTHON, CSHARP,
        TYPESCRIPT, QML, LUA, ZIG, ODIN, DART, GLSL, ADA, SPARK,
    ];
}

pub const CAP_FILE_READ: u64 = 1 << 0;
pub const CAP_FILE_WRITE: u64 = 1 << 1;
pub const CAP_UI_RENDER: u64 = 1 << 2;
pub const CAP_NETWORK_CLIENT: u64 = 1 << 3;
pub const CAP_DEVICE_DISCOVERY: u64 = 1 << 4;
pub const CAP_DEVICE_CONTROL: u64 = 1 << 5;
pub const CAP_PROCESS_SPAWN: u64 = 1 << 6;
pub const CAP_AUDIO: u64 = 1 << 7;
pub const CAP_SETTINGS_WRITE: u64 = 1 << 8;

pub const EFFECT_READ_STORAGE: u64 = 1 << 0;
pub const EFFECT_WRITE_STORAGE: u64 = 1 << 1;
pub const EFFECT_NETWORK: u64 = 1 << 2;
pub const EFFECT_DEVICE_IO: u64 = 1 << 3;
pub const EFFECT_PROCESS_SPAWN: u64 = 1 << 4;
pub const EFFECT_UI_RENDER: u64 = 1 << 5;
pub const EFFECT_AUDIO_OUTPUT: u64 = 1 << 6;
pub const EFFECT_AUDIO_CAPTURE: u64 = 1 << 7;
pub const EFFECT_SETTINGS_WRITE: u64 = 1 << 8;

pub const OK: i32 = 0;
pub const E_CAPABILITY_DENIED: i32 = 9;
pub const E_EFFECT_DENIED: i32 = 10;
pub const E_MEMORY_LIMIT: i32 = 11;
pub const E_EXECUTION_LIMIT: i32 = 12;
pub const E_INVALID_TEXT: i32 = 5;
pub const E_EFFECT_CAPABILITY_MISMATCH: i32 = 17;

#[repr(C)]
#[derive(Clone, Copy)]
struct RawText {
    data: *const c_char,
    bytes: u32,
    reserved: u32,
}

#[repr(C)]
struct RawModule {
    struct_size: u32,
    abi_major: u32,
    abi_minor: u32,
    flags: u32,
    module_id: RawText,
    module_version: RawText,
    language_id: RawText,
    language_version: RawText,
    required_capabilities: u64,
    declared_effects: u64,
    memory_limit_bytes: u64,
    execution_budget_us: u64,
    reserved: [u64; 2],
}

#[repr(C)]
struct RawHostPolicy {
    struct_size: u32,
    abi_major: u32,
    abi_minor: u32,
    flags: u32,
    granted_capabilities: u64,
    allowed_effects: u64,
    max_memory_bytes: u64,
    max_execution_budget_us: u64,
    reserved: [u64; 2],
}

#[repr(C)]
#[derive(Clone, Copy, Debug, PartialEq, Eq)]
pub struct Negotiated {
    pub struct_size: u32,
    pub abi_major: u32,
    pub abi_minor: u32,
    pub status: i32,
    pub admitted_capabilities: u64,
    pub admitted_effects: u64,
    pub memory_limit_bytes: u64,
    pub execution_budget_us: u64,
}

#[link(name = "vhs_polyglot")]
extern "C" {
    fn vhs_polyglot_v2_validate_and_negotiate(
        module: *const RawModule,
        policy: *const RawHostPolicy,
        negotiated: *mut Negotiated,
    ) -> i32;
}

#[derive(Clone, Copy, Debug)]
pub struct HostPolicy {
    pub granted_capabilities: u64,
    pub allowed_effects: u64,
    pub max_memory_bytes: u64,
    pub max_execution_budget_us: u64,
}

impl HostPolicy {
    const fn as_raw(self) -> RawHostPolicy {
        RawHostPolicy {
            struct_size: core::mem::size_of::<RawHostPolicy>() as u32,
            abi_major: ABI_MAJOR,
            abi_minor: ABI_MINOR,
            flags: 0,
            granted_capabilities: self.granted_capabilities,
            allowed_effects: self.allowed_effects,
            max_memory_bytes: self.max_memory_bytes,
            max_execution_budget_us: self.max_execution_budget_us,
            reserved: [0; 2],
        }
    }
}

#[derive(Clone, Copy, Debug)]
pub struct ModuleSpec<'a> {
    pub module_id: &'a str,
    pub module_version: &'a str,
    pub language_id: &'a str,
    pub language_version: &'a str,
    pub required_capabilities: u64,
    pub declared_effects: u64,
    pub memory_limit_bytes: u64,
    pub execution_budget_us: u64,
    pub restartable: bool,
    pub deterministic: bool,
}

fn raw_text(value: &str) -> RawText {
    RawText {
        data: value.as_ptr().cast::<c_char>(),
        bytes: value.len() as u32,
        reserved: 0,
    }
}

/// Validate and negotiate a module descriptor through the canonical C11 ABI.
///
/// This safe wrapper only performs a synchronous metadata admission call.
/// It does not load, start, or execute the module. The native contract does
/// not retain any of the string pointers borrowed from ModuleSpec.
pub fn validate_module(
    module: ModuleSpec<'_>,
    host: HostPolicy,
) -> Result<Negotiated, i32> {
    if module.module_id.len() > 96
        || module.module_version.len() > 48
        || module.language_id.len() > 32
        || module.language_version.len() > 48
    {
        return Err(E_INVALID_TEXT);
    }

    let mut flags = 1u32; // VHS_POLYGLOT_V2_FLAG_USER_MODE_ONLY
    if module.restartable {
        flags |= 1u32 << 1;
    }
    if module.deterministic {
        flags |= 1u32 << 2;
    }

    let raw_module = RawModule {
        struct_size: core::mem::size_of::<RawModule>() as u32,
        abi_major: ABI_MAJOR,
        abi_minor: ABI_MINOR,
        flags,
        module_id: raw_text(module.module_id),
        module_version: raw_text(module.module_version),
        language_id: raw_text(module.language_id),
        language_version: raw_text(module.language_version),
        required_capabilities: module.required_capabilities,
        declared_effects: module.declared_effects,
        memory_limit_bytes: module.memory_limit_bytes,
        execution_budget_us: module.execution_budget_us,
        reserved: [0; 2],
    };
    let raw_host = host.as_raw();
    let mut negotiated = Negotiated {
        struct_size: core::mem::size_of::<Negotiated>() as u32,
        abi_major: ABI_MAJOR,
        abi_minor: ABI_MINOR,
        status: 0,
        admitted_capabilities: 0,
        admitted_effects: 0,
        memory_limit_bytes: 0,
        execution_budget_us: 0,
    };

    // SAFETY: all raw descriptors remain alive for this synchronous call.
    // The C contract accepts borrowed strings and does not retain pointers.
    let status = unsafe {
        vhs_polyglot_v2_validate_and_negotiate(
            &raw_module,
            &raw_host,
            &mut negotiated,
        )
    };

    if status == OK {
        Ok(negotiated)
    } else {
        Err(status)
    }
}
