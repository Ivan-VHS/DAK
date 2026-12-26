use vhs_polyglot_rust::{
    validate_module, HostPolicy, ModuleSpec, CAP_FILE_READ, E_CAPABILITY_DENIED,
    E_EFFECT_CAPABILITY_MISMATCH, E_MEMORY_LIMIT, EFFECT_READ_STORAGE,
};

fn host_policy() -> HostPolicy {
    HostPolicy {
        granted_capabilities: CAP_FILE_READ,
        allowed_effects: EFFECT_READ_STORAGE,
        max_memory_bytes: 8 * 1024 * 1024,
        max_execution_budget_us: 250_000,
    }
}

fn module_spec() -> ModuleSpec<'static> {
    ModuleSpec {
        module_id: "ivan-vhs.dak.rust.integration",
        module_version: "1.0.0",
        language_id: "rust",
        language_version: "1.0",
        required_capabilities: CAP_FILE_READ,
        declared_effects: EFFECT_READ_STORAGE,
        memory_limit_bytes: 2 * 1024 * 1024,
        execution_budget_us: 100_000,
        restartable: true,
        deterministic: true,
    }
}

#[test]
fn admits_a_valid_rust_user_module_descriptor() {
    let result = validate_module(module_spec(), host_policy())
        .expect("the C ABI should admit the valid descriptor");

    assert_eq!(result.abi_major, 2);
    assert_eq!(result.admitted_capabilities, CAP_FILE_READ);
    assert_eq!(result.admitted_effects, EFFECT_READ_STORAGE);
    assert_eq!(result.memory_limit_bytes, 2 * 1024 * 1024);
}

#[test]
fn rejects_an_effect_without_its_matching_capability() {
    let mut module = module_spec();
    module.required_capabilities = 0;

    assert_eq!(
        validate_module(module, host_policy()),
        Err(E_EFFECT_CAPABILITY_MISMATCH)
    );
}

#[test]
fn rejects_capabilities_not_granted_by_the_host() {
    let mut host = host_policy();
    host.granted_capabilities = 0;

    assert_eq!(
        validate_module(module_spec(), host),
        Err(E_CAPABILITY_DENIED)
    );
}

#[test]
fn rejects_memory_budgets_above_the_host_limit() {
    let mut module = module_spec();
    module.memory_limit_bytes = 16 * 1024 * 1024;

    assert_eq!(
        validate_module(module, host_policy()),
        Err(E_MEMORY_LIMIT)
    );
}
