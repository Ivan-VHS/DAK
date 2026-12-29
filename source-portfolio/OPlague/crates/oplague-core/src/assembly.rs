//! Bounded, read-only inspection of assembly source text.
//!
//! This inventory records source facts and heuristic hints. It does not parse
//! complete instruction grammars, assemble, link, load, or execute code.

use std::collections::HashSet;

/// Maximum UTF-8 source size accepted by one inspection.
pub const MAX_ASSEMBLY_SOURCE_BYTES: usize = 1024 * 1024;
/// Maximum source lines accepted by one inspection.
pub const MAX_ASSEMBLY_LINES: usize = 65_536;
/// Maximum UTF-8 byte length of a source line.
pub const MAX_ASSEMBLY_LINE_BYTES: usize = 4096;
/// Maximum retained records in each report category.
pub const MAX_RETAINED_FINDINGS: usize = 2048;

/// Best-effort instruction-set family inferred from source markers.
#[derive(Debug, Clone, Copy, PartialEq, Eq)]
pub enum AssemblyArchitecture {
    /// Intel x86.
    X86,
    /// Intel x86-64.
    X86_64,
    /// 32-bit ARM.
    Arm32,
    /// AArch64.
    Aarch64,
    /// RISC-V.
    RiscV,
    /// Conflicting source markers.
    Mixed,
    /// Insufficient evidence.
    Unknown,
}

/// Best-effort source syntax style.
#[derive(Debug, Clone, Copy, PartialEq, Eq)]
pub enum AssemblyDialect {
    /// GNU assembler with AT&T operand spelling.
    GnuAtt,
    /// GNU assembler with Intel syntax directive.
    GnuIntel,
    /// NASM/YASM-like Intel syntax.
    NasmIntel,
    /// ARM unified syntax.
    ArmUnified,
    /// RISC-V syntax.
    RiscV,
    /// No reliable syntax marker.
    Unknown,
}

/// A label definition found in the source.
#[derive(Debug, Clone, PartialEq, Eq)]
pub struct AssemblyLabel {
    /// One-based source line.
    pub line: u32,
    /// Label name, without the colon.
    pub name: String,
    /// Whether this definition duplicates an earlier one.
    pub duplicate: bool,
}

/// A candidate instruction mnemonic.
#[derive(Debug, Clone, PartialEq, Eq)]
pub struct AssemblyInstruction {
    /// One-based source line.
    pub line: u32,
    /// One-based UTF-8 byte column.
    pub column: u32,
    /// Lowercase mnemonic spelling.
    pub mnemonic: String,
    /// Broad instruction class, when recognised.
    pub class: Option<&'static str>,
    /// Whether the mnemonic/operands match a sensitive system operation.
    pub sensitive: bool,
}

/// A directive or data declaration.
#[derive(Debug, Clone, PartialEq, Eq)]
pub struct AssemblyDirective {
    /// One-based source line.
    pub line: u32,
    /// Lowercase directive spelling.
    pub name: String,
}

/// A non-fatal observation about the input.
#[derive(Debug, Clone, PartialEq, Eq)]
pub struct AssemblyDiagnostic {
    /// One-based source line.
    pub line: u32,
    /// Stable diagnostic identifier.
    pub code: &'static str,
    /// Human-readable explanation.
    pub message: String,
}

/// Read-only source inventory and heuristic classification.
#[derive(Debug, Clone, PartialEq, Eq)]
pub struct AssemblyReport {
    /// Best-effort architecture classification.
    pub architecture: AssemblyArchitecture,
    /// Best-effort source dialect classification.
    pub dialect: AssemblyDialect,
    /// Number of logical source lines.
    pub line_count: usize,
    /// Exact number of candidate instructions seen.
    pub instruction_count: usize,
    /// Exact number of directives seen.
    pub directive_count: usize,
    /// Retained labels.
    pub labels: Vec<AssemblyLabel>,
    /// Retained instructions.
    pub instructions: Vec<AssemblyInstruction>,
    /// Retained directives.
    pub directives: Vec<AssemblyDirective>,
    /// Retained non-fatal diagnostics.
    pub diagnostics: Vec<AssemblyDiagnostic>,
    /// True when one or more retained-record limits were reached.
    pub findings_truncated: bool,
}

/// Input rejected before source inspection.
#[derive(Debug, Clone, PartialEq, Eq)]
pub enum AssemblyInspectionError {
    /// Source exceeds the configured byte limit.
    SourceTooLarge,
    /// Source contains a NUL byte.
    EmbeddedNul,
    /// Source has too many logical lines.
    TooManyLines,
    /// A line exceeds the configured byte limit.
    LineTooLong {
        /// One-based source line.
        line: usize,
        /// Measured UTF-8 byte length.
        bytes: usize,
    },
}

impl std::fmt::Display for AssemblyInspectionError {
    fn fmt(&self, formatter: &mut std::fmt::Formatter<'_>) -> std::fmt::Result {
        match self {
            Self::SourceTooLarge => write!(formatter, "assembly source exceeds the 1 MiB limit"),
            Self::EmbeddedNul => write!(formatter, "assembly source contains an embedded NUL byte"),
            Self::TooManyLines => write!(formatter, "assembly source exceeds the line-count limit"),
            Self::LineTooLong { line, bytes } => write!(
                formatter,
                "assembly line {line} contains {bytes} bytes; the limit is {MAX_ASSEMBLY_LINE_BYTES}"
            ),
        }
    }
}

impl std::error::Error for AssemblyInspectionError {}

const X86_64_MARKERS: &[&str] = &[
    "rax", "rbx", "rcx", "rdx", "rsi", "rdi", "rsp", "rbp", "r8", "r9",
    "r10", "r11", "r12", "r13", "r14", "r15", "movabs", "syscall", "endbr64",
];
const X86_MARKERS: &[&str] = &[
    "eax", "ebx", "ecx", "edx", "esi", "edi", "esp", "ebp", "eip", "pushl",
    "popl", "movl", "retl", "cli", "hlt", "in", "out",
];
const ARM32_MARKERS: &[&str] = &[
    "ldmia", "stmia", "ldmfd", "stmfd", "bx", "blx", "rfe", "swi",
];
const AARCH64_MARKERS: &[&str] = &[
    "adrp", "stp", "ldp", "blr", "br", "cbz", "cbnz", "tbz", "tbnz", "csel",
    "cset", "eret", "mrs", "msr", "svc",
];
const RISCV_MARKERS: &[&str] = &[
    "addi", "slti", "sltiu", "xori", "ori", "andi", "slli", "srli", "srai",
    "lui", "auipc", "jal", "jalr", "beq", "bne", "blt", "bge", "bltu",
    "bgeu", "lb", "lh", "lw", "lbu", "lhu", "sb", "sh", "sw", "ecall",
    "ebreak", "fence", "fence.i", "mret", "sret", "wfi", "sfence.vma",
];

fn is_identifier_start(byte: u8) -> bool {
    byte.is_ascii_alphabetic() || matches!(byte, b'_' | b'.' | b'$')
}

fn is_identifier_continue(byte: u8) -> bool {
    byte.is_ascii_alphanumeric() || matches!(byte, b'_' | b'.' | b'$')
}

fn is_valid_label(name: &str) -> bool {
    let bytes = name.as_bytes();
    !bytes.is_empty()
        && is_identifier_start(bytes[0])
        && bytes[1..].iter().copied().all(is_identifier_continue)
}

fn strip_line_comment(line: &str) -> &str {
    let bytes = line.as_bytes();
    let mut quoted = false;
    let mut escaped = false;

    for index in 0..bytes.len() {
        let byte = bytes[index];
        if quoted {
            if escaped {
                escaped = false;
            } else if byte == b'\\' {
                escaped = true;
            } else if byte == b'"' {
                quoted = false;
            }
            continue;
        }

        if byte == b'"' {
            quoted = true;
        } else if byte == b';' || (byte == b'/' && bytes.get(index + 1) == Some(&b'/')) {
            return &line[..index];
        } else if byte == b'#' {
            let previous = line[..index].trim_end().chars().last();
            if previous != Some(',') {
                return &line[..index];
            }
        } else if byte == b'@' && (index == 0 || bytes[index - 1].is_ascii_whitespace()) {
            let previous = line[..index].trim_end().chars().last();
            if previous != Some(',') {
                return &line[..index];
            }
        }
    }

    line
}

fn contains_marker(text: &str, marker: &str) -> bool {
    text.split(|character: char| {
        !(character.is_ascii_alphanumeric() || character == '_')
    })
    .any(|token| token.eq_ignore_ascii_case(marker))
}

fn has_any_marker(mnemonic: &str, operands: &str, markers: &[&str]) -> bool {
    markers.iter().any(|marker| {
        mnemonic.eq_ignore_ascii_case(marker) || contains_marker(operands, marker)
    })
}

fn instruction_class(mnemonic: &str) -> Option<&'static str> {
    match mnemonic {
        "mov" | "movabs" | "movq" | "movl" | "lea" | "leaq" | "ldr" | "str"
        | "ldp" | "stp" | "lb" | "lh" | "lw" | "lbu" | "lhu" | "sb" | "sh" | "sw"
        | "push" | "pushq" | "pushl" | "pop" | "popq" | "popl" => Some("data-movement"),
        "add" | "addq" | "addl" | "sub" | "subq" | "subl" | "inc" | "dec"
        | "imul" | "mul" | "idiv" | "div" | "addi" | "slti" | "sltiu" | "lui"
        | "auipc" | "slli" | "srli" | "srai" | "sll" | "srl" | "sra" => Some("arithmetic"),
        "and" | "andi" | "or" | "ori" | "xor" | "xori" | "test" | "cmp"
        | "slt" | "sltu" => Some("logic"),
        "call" | "callq" | "jmp" | "je" | "jne" | "jz" | "jnz" | "ja" | "jb"
        | "jae" | "jbe" | "jal" | "jalr" | "beq" | "bne" | "blt" | "bge"
        | "bltu" | "bgeu" | "br" | "blr" | "cbz" | "cbnz" | "b" | "bl"
        | "ret" | "retq" | "bx" | "blx" => Some("control-flow"),
        "syscall" | "sysenter" | "int" | "int3" | "ud2" | "ecall" | "ebreak"
        | "svc" | "hvc" | "smc" | "mret" | "sret" | "wfi" | "wfe" | "sfence.vma"
        | "fence" | "fence.i" | "eret" | "cli" | "sti" | "hlt" | "rdmsr" | "wrmsr"
        | "lgdt" | "lidt" | "invlpg" | "dsb" | "isb" | "tlbi" | "mrs" | "msr" => {
            Some("system")
        }
        "nop" | "nopw" | "nopq" | "leave" | "leaveq" | "cld" | "std" => Some("other"),
        _ => None,
    }
}

fn is_sensitive_instruction(mnemonic: &str, operands: &str) -> bool {
    let fixed = [
        "cli", "sti", "hlt", "in", "out", "rdmsr", "wrmsr", "lgdt", "lidt",
        "lldt", "ltr", "lmsw", "invlpg", "wbinvd", "clts", "mret", "sret",
        "wfi", "wfe", "sfence.vma", "hfence.vvma", "hfence.gvma", "eret",
        "dsb", "isb", "tlbi", "smc", "hvc",
    ];

    fixed.contains(&mnemonic)
        || (mnemonic == "mov"
            && ["cr", "Cr", "dr", "Dr", "msr", "MSR"]
                .iter()
                .any(|marker| operands.contains(marker)))
}

fn classify_architecture(
    mnemonic: &str,
    operands: &str,
    scores: &mut [u32; 5],
    syntax: &mut SyntaxMarkers,
) {
    let lower_mnemonic = mnemonic.to_ascii_lowercase();
    let lower_operands = operands.to_ascii_lowercase();

    if operands.contains('%') {
        syntax.gnu_att = true;
    }
    if lower_mnemonic == ".intel_syntax" {
        syntax.gnu_intel = true;
    }
    if matches!(lower_mnemonic.as_str(), "bits" | "section" | "global" | "extern") {
        if lower_operands.contains(".text") || lower_mnemonic != "extern" {
            syntax.nasm = true;
        }
    }
    if matches!(
        lower_mnemonic.as_str(),
        ".globl" | ".global" | ".type" | ".section" | ".cfi_startproc"
    ) {
        syntax.gas_directive = true;
    }

    if has_any_marker(&lower_mnemonic, &lower_operands, X86_64_MARKERS)
        || matches!(
            lower_mnemonic.as_str(),
            "movq" | "movabsq" | "leaq" | "addq" | "subq" | "xorq"
                | "cmpq" | "testq" | "pushq" | "popq" | "retq"
        )
    {
        scores[1] = scores[1].saturating_add(3);
    }
    if has_any_marker(&lower_mnemonic, &lower_operands, X86_MARKERS) {
        scores[0] = scores[0].saturating_add(2);
    }
    if has_any_marker(&lower_mnemonic, &lower_operands, ARM32_MARKERS)
        || lower_operands.split(|character: char| !character.is_ascii_alphanumeric()).any(
            |token| {
                token.len() > 1
                    && token.starts_with('r')
                    && token[1..].bytes().all(|byte| byte.is_ascii_digit())
            },
        )
    {
        scores[2] = scores[2].saturating_add(2);
    }
    if has_any_marker(&lower_mnemonic, &lower_operands, AARCH64_MARKERS)
        || lower_operands.split(|character: char| !character.is_ascii_alphanumeric()).any(
            |token| {
                token.len() > 1
                    && token.starts_with('w')
                    && token[1..].bytes().all(|byte| byte.is_ascii_digit())
            },
        )
    {
        scores[3] = scores[3].saturating_add(3);
    }
    if has_any_marker(&lower_mnemonic, &lower_operands, RISCV_MARKERS) {
        scores[4] = scores[4].saturating_add(3);
    }

    if matches!(lower_mnemonic.as_str(), ".option" | ".attribute" | ".insn") {
        scores[4] = scores[4].saturating_add(1);
    }
}

#[derive(Default)]
struct SyntaxMarkers {
    gnu_att: bool,
    gnu_intel: bool,
    nasm: bool,
    gas_directive: bool,
}

fn architecture_from_scores(scores: [u32; 5]) -> AssemblyArchitecture {
    let mut best_index = 0usize;
    let mut best_score = 0u32;
    let mut second_score = 0u32;
    let mut active_architectures = 0usize;

    for (index, score) in scores.iter().copied().enumerate() {
        if score > 0 {
            active_architectures += 1;
        }
        if score > best_score {
            second_score = best_score;
            best_score = score;
            best_index = index;
        } else if score > second_score {
            second_score = score;
        }
    }

    if best_score == 0 {
        return AssemblyArchitecture::Unknown;
    }
    if active_architectures > 1 && second_score >= 3 && second_score.saturating_mul(2) >= best_score {
        return AssemblyArchitecture::Mixed;
    }

    match best_index {
        0 => AssemblyArchitecture::X86,
        1 => AssemblyArchitecture::X86_64,
        2 => AssemblyArchitecture::Arm32,
        3 => AssemblyArchitecture::Aarch64,
        4 => AssemblyArchitecture::RiscV,
        _ => AssemblyArchitecture::Unknown,
    }
}

fn dialect_from_markers(
    architecture: AssemblyArchitecture,
    markers: &SyntaxMarkers,
) -> AssemblyDialect {
    if markers.gnu_att {
        AssemblyDialect::GnuAtt
    } else if markers.gnu_intel {
        AssemblyDialect::GnuIntel
    } else if markers.nasm {
        AssemblyDialect::NasmIntel
    } else {
        match architecture {
            AssemblyArchitecture::Arm32 | AssemblyArchitecture::Aarch64 => {
                AssemblyDialect::ArmUnified
            }
            AssemblyArchitecture::RiscV => AssemblyDialect::RiscV,
            AssemblyArchitecture::X86 | AssemblyArchitecture::X86_64
                if markers.gas_directive =>
            {
                AssemblyDialect::GnuIntel
            }
            _ => AssemblyDialect::Unknown,
        }
    }
}

fn push_diagnostic(
    report: &mut AssemblyReport,
    line: usize,
    code: &'static str,
    message: String,
) {
    if report.diagnostics.len() < MAX_RETAINED_FINDINGS {
        report.diagnostics.push(AssemblyDiagnostic {
            line: line as u32,
            code,
            message,
        });
    } else {
        report.findings_truncated = true;
    }
}

/// Inventory assembly source without invoking an assembler, linker, loader or host tool.
///
/// This is not a complete grammar or opcode validator. It never opens paths or
/// executes source; the caller supplies the UTF-8 source string.
pub fn inspect_assembly_source(
    source: &str,
) -> Result<AssemblyReport, AssemblyInspectionError> {
    if source.len() > MAX_ASSEMBLY_SOURCE_BYTES {
        return Err(AssemblyInspectionError::SourceTooLarge);
    }
    if source.as_bytes().contains(&0) {
        return Err(AssemblyInspectionError::EmbeddedNul);
    }

    let line_count = source.lines().count();
    if line_count > MAX_ASSEMBLY_LINES {
        return Err(AssemblyInspectionError::TooManyLines);
    }

    let mut report = AssemblyReport {
        architecture: AssemblyArchitecture::Unknown,
        dialect: AssemblyDialect::Unknown,
        line_count,
        instruction_count: 0,
        directive_count: 0,
        labels: Vec::new(),
        instructions: Vec::new(),
        directives: Vec::new(),
        diagnostics: Vec::new(),
        findings_truncated: false,
    };
    let mut defined_labels = HashSet::new();
    let mut architecture_scores = [0u32; 5];
    let mut syntax = SyntaxMarkers::default();

    for (line_index, raw_line) in source.lines().enumerate() {
        let line_number = line_index + 1;
        let line = raw_line.trim_end_matches('\r');
        if line.len() > MAX_ASSEMBLY_LINE_BYTES {
            return Err(AssemblyInspectionError::LineTooLong {
                line: line_number,
                bytes: line.len(),
            });
        }

        let visible = strip_line_comment(line);
        let mut statement = visible.trim_start();
        if statement.is_empty() {
            continue;
        }
        let leading_bytes = visible.len() - statement.len();

        if let Some(colon) = statement.find(':') {
            let candidate = &statement[..colon];
            if is_valid_label(candidate) {
                let duplicate = !defined_labels.insert(candidate.to_owned());
                if report.labels.len() < MAX_RETAINED_FINDINGS {
                    report.labels.push(AssemblyLabel {
                        line: line_number as u32,
                        name: candidate.to_owned(),
                        duplicate,
                    });
                } else {
                    report.findings_truncated = true;
                }
                if duplicate {
                    push_diagnostic(
                        &mut report,
                        line_number,
                        "OPL-ASM-E001",
                        format!("label {candidate:?} is defined more than once"),
                    );
                }

                statement = statement[colon + 1..].trim_start();
                if statement.is_empty() {
                    continue;
                }
            }
        }

        let token_end = statement.find(char::is_whitespace).unwrap_or(statement.len());
        let token = &statement[..token_end];
        let operands = statement[token_end..].trim();
        let mnemonic = token.to_ascii_lowercase();
        let column = (leading_bytes + visible.len() - statement.len()) as u32 + 1;

        if mnemonic.starts_with('.')
            || matches!(
                mnemonic.as_str(),
                "section" | "segment" | "bits" | "org" | "align" | "db" | "dw"
                    | "dd" | "dq" | "dt" | "resb" | "resw" | "resd" | "resq"
                    | "times" | "equ"
            )
        {
            report.directive_count = report.directive_count.saturating_add(1);
            classify_architecture(&mnemonic, operands, &mut architecture_scores, &mut syntax);
            if report.directives.len() < MAX_RETAINED_FINDINGS {
                report.directives.push(AssemblyDirective {
                    line: line_number as u32,
                    name: mnemonic,
                });
            } else {
                report.findings_truncated = true;
            }
            continue;
        }

        if token.is_empty()
            || !token.bytes().all(|byte| byte.is_ascii_alphanumeric() || matches!(byte, b'_' | b'.'))
        {
            continue;
        }

        report.instruction_count = report.instruction_count.saturating_add(1);
        classify_architecture(&mnemonic, operands, &mut architecture_scores, &mut syntax);

        let sensitive = is_sensitive_instruction(&mnemonic, operands);
        if report.instructions.len() < MAX_RETAINED_FINDINGS {
            report.instructions.push(AssemblyInstruction {
                line: line_number as u32,
                column,
                mnemonic: mnemonic.clone(),
                class: instruction_class(&mnemonic),
                sensitive,
            });
        } else {
            report.findings_truncated = true;
        }

        if sensitive {
            push_diagnostic(
                &mut report,
                line_number,
                "OPL-ASM-W001",
                format!(
                    "instruction {mnemonic:?} may require privileged execution context; this report does not execute or validate it"
                ),
            );
        }
    }

    report.architecture = architecture_from_scores(architecture_scores);
    report.dialect = dialect_from_markers(report.architecture, &syntax);
    if report.architecture == AssemblyArchitecture::Mixed {
        push_diagnostic(
            &mut report,
            1,
            "OPL-ASM-W002",
            "source contains conflicting instruction-set markers".to_owned(),
        );
    }

    Ok(report)
}

#[cfg(test)]
mod tests {
    use super::*;

    #[test]
    fn detects_gnu_att_x86_64_source_and_labels() {
        let report = inspect_assembly_source(
            ".text\n.globl entry\n.type entry, @function\nentry:\n  movq $42, %rax\n  retq\n",
        )
        .expect("valid source");
        assert_eq!(report.architecture, AssemblyArchitecture::X86_64);
        assert_eq!(report.dialect, AssemblyDialect::GnuAtt);
        assert_eq!(report.instruction_count, 2);
        assert_eq!(report.labels[0].name, "entry");
        assert!(report.instructions.iter().all(|item| item.class.is_some()));
    }

    #[test]
    fn detects_riscv_source_without_claiming_to_assemble_it() {
        let report = inspect_assembly_source(
            ".text\n.globl _start\n_start:\n  addi x1, x0, 7\n  ebreak\n",
        )
        .expect("valid source");
        assert_eq!(report.architecture, AssemblyArchitecture::RiscV);
        assert_eq!(report.dialect, AssemblyDialect::RiscV);
        assert_eq!(report.instruction_count, 2);
    }

    #[test]
    fn detects_aarch64_markers_and_sensitive_instructions() {
        let report = inspect_assembly_source(
            "entry:\n  adrp x0, table\n  ldp x1, x2, [x0]\n  msr daifset, #2\n  ret\n",
        )
        .expect("valid source");
        assert_eq!(report.architecture, AssemblyArchitecture::Aarch64);
        assert!(report.instructions.iter().any(|item| item.mnemonic == "msr" && item.sensitive));
        assert!(report.diagnostics.iter().any(|item| item.code == "OPL-ASM-W001"));
    }

    #[test]
    fn flags_x86_privileged_instructions_as_static_findings() {
        let report = inspect_assembly_source("cli\nhlt\n").expect("valid source");
        assert_eq!(report.architecture, AssemblyArchitecture::X86);
        assert_eq!(report.instructions.iter().filter(|item| item.sensitive).count(), 2);
        assert_eq!(report.instruction_count, 2);
    }

    #[test]
    fn ignores_comments_and_preserves_arm_immediates() {
        let report = inspect_assembly_source(
            "start: mov r0, #1 @ comment\n  bx lr\n  # comment only\n",
        )
        .expect("valid source");
        assert_eq!(report.architecture, AssemblyArchitecture::Arm32);
        assert_eq!(report.instruction_count, 2);
    }

    #[test]
    fn reports_duplicate_labels() {
        let report = inspect_assembly_source("entry:\nentry:\n").expect("valid source");
        assert!(report.labels.iter().any(|item| item.duplicate));
        assert!(report.diagnostics.iter().any(|item| item.code == "OPL-ASM-E001"));
    }

    #[test]
    fn detects_mixed_architecture_markers() {
        let report = inspect_assembly_source("movq %rax, %rbx\naddi x1, x0, 1\n")
            .expect("valid source");
        assert_eq!(report.architecture, AssemblyArchitecture::Mixed);
        assert!(report.diagnostics.iter().any(|item| item.code == "OPL-ASM-W002"));
    }

    #[test]
    fn reports_exact_counts_when_findings_are_truncated() {
        let source = "nop\n".repeat(MAX_RETAINED_FINDINGS + 10);
        let report = inspect_assembly_source(&source).expect("bounded source");
        assert_eq!(report.instruction_count, MAX_RETAINED_FINDINGS + 10);
        assert_eq!(report.instructions.len(), MAX_RETAINED_FINDINGS);
        assert!(report.findings_truncated);
    }

    #[test]
    fn rejects_source_and_line_limits() {
        assert_eq!(
            inspect_assembly_source(&" ".repeat(MAX_ASSEMBLY_SOURCE_BYTES + 1)),
            Err(AssemblyInspectionError::SourceTooLarge),
        );
        let long_line = "x".repeat(MAX_ASSEMBLY_LINE_BYTES + 1);
        assert!(matches!(
            inspect_assembly_source(&long_line),
            Err(AssemblyInspectionError::LineTooLong { line: 1, .. }),
        ));
    }

    #[test]
    fn rejects_embedded_nul_and_excessive_lines() {
        assert_eq!(
            inspect_assembly_source("nop\0ret"),
            Err(AssemblyInspectionError::EmbeddedNul),
        );
        let too_many_lines = "nop\n".repeat(MAX_ASSEMBLY_LINES + 1);
        assert_eq!(
            inspect_assembly_source(&too_many_lines),
            Err(AssemblyInspectionError::TooManyLines),
        );
    }
}
