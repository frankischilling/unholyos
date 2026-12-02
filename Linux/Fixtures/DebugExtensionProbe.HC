// Exercise the external debugger dispatch in Terry A. Davis's Kernel/KDbg.HC.
asm {
_DEBUG_EXTENSION_TRAP::
  DU8 0xCC;
  RET
}
_extern _DEBUG_EXTENSION_TRAP U0 DebugExtensionTrap();

I64 debug_extension_checks;

I64 DebugExtensionResume(I64 fault,I64 err)
{
  debug_extension_checks|=1;
  if (fault==3 && !err && Fs->fault_num==fault && Fs->fault_err_code==err)
    debug_extension_checks|=2;
  if (Fs->rip==&DebugExtensionTrap)
    debug_extension_checks|=4;
  if (!sys_focus_task && Fs->dbg_task==adam_task)
    debug_extension_checks|=8;
  Fs->rip++;
  return 0;
}

U0 DebugExtensionProbe()
{
  CTask *old_debugger=Fs->dbg_task,*old_focus=sys_focus_task;
  I64 (*saved)(...);
  I64 old_if=GetRFlags&0x200;
  saved=ext[EXT_DBG_RESUME];
  debug_extension_checks=0;
  ext[EXT_DBG_RESUME]=&DebugExtensionResume;
  Fs->dbg_task=adam_task;
  DebugExtensionTrap;
  if ((GetRFlags&0x200)==old_if)
    debug_extension_checks|=16;
  Fs->dbg_task=old_debugger;
  ext[EXT_DBG_RESUME]=saved;
  sys_focus_task=old_focus;
  "Debug extension %X DONE\n",debug_extension_checks;
}

DebugExtensionProbe;
