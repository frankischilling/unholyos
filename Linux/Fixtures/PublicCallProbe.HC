// Public call declarations in Terry A. Davis's Kernel/KernelB.HH.
I64 PublicCallZero()
{
  return 42;
}

I64 PublicCallThree(I64 a,I64 b,I64 c)
{
  return a+2*b+4*c;
}

I64 PublicCallSum(...)
{
  I64 i,sum=0;
  for (i=0;i<argc;i++)
    sum+=argv[i];
  return sum;
}

Bool PublicCallArgs(CHashFun *fun,I64 offset)
{
  if (!fun) return FALSE;
  CMemberLst *a=MemberFind("argc",fun),*v=MemberFind("argv",fun);
  return a && v && a->offset==offset && v->offset==offset+8 &&
        v->dim.next && v->dim.next->cnt==127;
}

U0 PublicCallProbe()
{
  I64 checks=0;
  I64 (*saved)(...);
  CHashFun *ind=HashFind("CallInd",Fs->hash_table,HTT_FUN);
  CHashGlblVar *table=HashFind("ext",Fs->hash_table,HTT_GLBL_VAR);
  CHash *var_type=HashFind("CHashGlblVar",Fs->hash_table,HTT_CLASS);
  CHash *heap_type=HashFind("CAOTHeapGlbl",Fs->hash_table,HTT_CLASS);
  CHash *ref_type=HashFind("CAOTHeapGlblRef",Fs->hash_table,HTT_CLASS);
  CMemberLst *fp;

  if (Call(&PublicCallZero)==42 && CallInd(&PublicCallZero)==42 &&
      CallInd(&PublicCallThree,2,3,4)==24)
    checks|=1;
  if (CallExtStr("PublicCallThree",2,3,4)==24 &&
      CallExtStr("_CLAMP_U64",11,3,7)==7)
    checks|=2;
  if (EXT_WIN_TO_TOP==0 && EXT_WIN_FOCUS==1 && EXT_HEAPLOG_MALLOC==2 &&
      EXT_HEAPLOG_FREE==3 && EXT_DBG_RESUME==4 && EXT_EXTS_NUM==5)
    checks|=4;
  saved=ext[EXT_DBG_RESUME];
  ext[EXT_DBG_RESUME]=&PublicCallThree;
  if (CallExtNum(EXT_DBG_RESUME,2,3,4)==24)
    checks|=8;
  ext[EXT_DBG_RESUME]=&PublicCallSum;
  if (ext[EXT_DBG_RESUME](20,17,5)==42)
    checks|=16;
  ext[EXT_DBG_RESUME]=NULL;
  if (!CallExtNum(EXT_DBG_RESUME,1,2) && !CallInd(NULL,3,4) &&
      !CallExtStr("AbsentPublicCallProbe",5,6))
    checks|=32;
  ext[EXT_DBG_RESUME]=saved;
  if (PublicCallArgs(ind,24)) {
    fp=MemberFind("fp_addr",ind);
    if (fp && fp->fun_ptr && PublicCallArgs(fp->fun_ptr-1,16))
      checks|=64;
  }
  if (table && table->fun_ptr && PublicCallArgs(table->fun_ptr-2,16))
    checks|=128;
  if (sizeof(CHashGlblVar)==136 && offset(CHashGlblVar.size)==offset(CHashClass.size) &&
      offset(CHashGlblVar.heap_glbl)==offset(CHashGlblVar.data_addr_rip) &&
      sizeof(CAOTHeapGlbl)==32 && offset(CAOTHeapGlbl.references)==24 &&
      sizeof(CAOTHeapGlblRef)==16 && offset(CAOTHeapGlblRef.rip)==8)
    checks|=256;
  if (ext[EXT_WIN_TO_TOP]==&WinToTop && ext[EXT_WIN_FOCUS]==&WinFocus)
    checks|=512;
  "Public calls %X\n",checks;
  "Call record visibility %d %d %d DONE\n",!!(var_type->type&HTF_PUBLIC),
        !!(heap_type->type&HTF_PUBLIC),!!(ref_type->type&HTF_PUBLIC);
}

PublicCallProbe;
