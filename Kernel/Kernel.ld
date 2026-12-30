ENTRY(SYS_KERNEL)

PHDRS
{
  text PT_LOAD FLAGS(5);
  data PT_LOAD FLAGS(6);
  bss PT_LOAD FLAGS(6);
}

SECTIONS
{
  . = 0x7C00;
  .boot16 : { KEEP(*(.boot16)) } :text
  .boot32 : { KEEP(*(.boot32)) }
  .boot64 : { KEEP(*(.boot64)) }
  .text : {
    *(.text)
    /* Adam can throw from these bodies before MakeHome loads Kernel.MAP. */
    *(.text.JobQue)   __job_que_end = .;
    *(.text.SpawnQue) __spawn_que_end = .;
    *(.text.Spawn)    __spawn_end = .;
    *(.text.ExeCmdLineRetainedCpp) __exe_cmd_line_end = .;
    *(.text.*)
  }
  /* Pack the most aligned constants first. Leave each input section intact. */
  .rodata : { *(SORT_BY_ALIGNMENT(.rodata*)) }
  .data : { *(SORT_BY_ALIGNMENT(.data*)) } :data
  /* MakeBIN writes the boot image's patch table at this address. */
  .kernel_exports ALIGN(16) : {
    SYS_KERNEL_END = .;
    KEEP(*(.kernel_exports))
    KEEP(*(.kernel_export_names))
  } :data
  __core0_32bit_offset = CORE0_32BIT_INIT - SYS_KERNEL;
  __sys_run_level_offset = SYS_RUN_LEVEL - SYS_KERNEL;
  __patch_table_offset = ADDR(.kernel_exports) - ADDR(.boot16);
  __kernel_image_limit = 0x96600;

  /* Leave the fixed bootstrap records at 0x100000 through 0x101fff. */
  .bss 0x102000 (NOLOAD) : {
    __bss_start = .;
    *(SORT_BY_ALIGNMENT(.bss*))
    *(COMMON)
    __bss_end = .;
  } :bss
  __page_table_base = ALIGN(__bss_end, 0x1000);

  /DISCARD/ : { *(.comment .eh_frame .note*) }
}

ASSERT(SYS_KERNEL == 0x7C20, "Kernel boot header address differs from the DVD loader")
ASSERT(SYS_COMPILE_TIME + 8 - ADDR(.boot16) <= 512, "DVD probe timestamp does not fit in the first kernel block")
ASSERT(ADDR(.boot16) + SIZEOF(.boot16) <= 0x17C20, "Real-mode kernel exceeds its segment")
ASSERT(ADDR(.kernel_exports) < __kernel_image_limit,
       "Kernel leaves no room for boot patch records before the relocated DVD loader")
ASSERT(__page_table_base < 0x1000000,
       "Native BSS leaves no space for the initial page tables")
