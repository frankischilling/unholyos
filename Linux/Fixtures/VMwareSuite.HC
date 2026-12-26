// Run Terry A. Davis's original DVD suite from Home/Once.HC on a private disk.
U0 VMNote(U8 *text)
{
  U8 *p=text;
  OutU8(0x3FB,3);
  while (*p) {
    while (!(InU8(0x3FD)&32)) {}
    OutU8(0x3F8,*p++);
  }
  Free(text);
}

I64 vm_stages=0;
U8 *vm_module="::/Compiler/Compiler.BIN.Z";

U0 VMStep(I64 stage)
{
  VMNote(MStrPrint("OS step %d %d %.3f %s\n",++vm_stages,stage,tS,progress3_desc));
}

U0 VMFinish(I64 count)
{
  I64 i,n=0;
  I64 sum=0;
  CBinFile *b=FileRead(vm_module,&n);
  Bool valid=b && n>sizeof(CBinFile) && b->bin_signature==BIN_SIGNATURE_VAL &&
    b->file_size==n && sizeof(CBinFile)<=b->patch_table_offset<n;
  if (valid)
    for (i=0;i<n;i++)
      sum=sum*31+b(U8 *)[i];
  VMNote(MStrPrint("OS suite end %d %d %d %d %d\n",
		    count,vm_stages,valid,n,sum));
  Free(b);
}

// Once runs alongside ACInit. Starting BlackDiamond before ACTask runs
// can kill it before its callback has a chance to clear ac.task.
F64 vm_limit=tS+60;
while (!TaskValidate(ac.task) || !ac.task->task_end_cb) {
  if (tS>vm_limit) {
    VMNote(StrNew("OS suite timeout waiting for AutoComplete\n"));
    Exit;
  }
  Sleep(10);
}
VMNote(MStrPrint("OS suite begin %d %d %d %c\n",
		mp_cnt,!!DrvIsWritable(':'),!!FileFind(vm_module),Let2Let(':')));
// Both help boxes have been seen, as in the installed disk test.
RegWrite("TempleOS/XCaliber","I64 best_score=0;\nI64 msg_flags=3;\n");
RegWrite("TempleOS/OSTestSuite","VMStep(ts_i);\n");
ExeFile("::/Misc/OSTestSuite.HC");
VMFinish(ts_i);
