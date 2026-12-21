OUTPUT_FORMAT(elf64-x86-64)
OUTPUT_ARCH(i386:x86-64)
ENTRY(_start)

PHDRS
{
    text PT_LOAD FLAGS(5);
    stack PT_GNU_STACK FLAGS(6);
}

SECTIONS
{
    . = 0x0000400000000000;
    .text ALIGN(0x1000) :
    {
        *(.text .text.*)
        *(.rodata .rodata.*)
        . = ALIGN(0x1000);
    } :text

    /DISCARD/ :
    {
        *(.comment)
        *(.eh_frame .eh_frame.*)
        *(.note .note.*)
        *(.data .data.*)
        *(.bss .bss.*)
    }
}
