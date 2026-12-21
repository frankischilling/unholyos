// Rebuild Terry A. Davis's compiler tables with room for each allocation in turn.
#ifaot
import U0 CmpFillTables();
import U0 UAsmHashLoad();
#else
extern U0 CmpFillTables();
extern U0 UAsmHashLoad();
#endif

Bool CompilerHeapTable(U8 *now,U8 *old,CHeapCtrl *hc,I64 size,Bool changed)
{
  if (!changed) return now==old;
  return now && MHeapCtrl(now)==hc && !MemCmp(now,old,size);
}

U0 CompilerHeapProbe()
{
  CCmpGlbls old;
  CUAsmGlbls saved;
  CHeapCtrl *heap=Fs->data_heap,*hc;
  CBlkPool *bp=CAlloc(sizeof(CBlkPool));
  U8 *arena=MAllocAligned(32*MEM_PAG_SIZE,MEM_PAG_SIZE),*slot;
  I64 i,flags,mask=0,pags;
  Bool caught,good;
  MemCpy(&old,&cmp,sizeof(CCmpGlbls));
  MemCpy(&saved,&uasm,sizeof(CUAsmGlbls));
  for (i=0;i<=9;i++) {
    MemSet(bp,0,sizeof(CBlkPool));
    hc=HeapCtrlInit(,Fs,bp);
    caught=FALSE;
    if (i<7) {
      // One small chunk for both register maps, then three pages per token table.
      if (i) BlkPoolAdd(bp,arena,16+MaxI64(0,i-2)*3);
      if (i==1) {
        slot=MAlloc(REG_REGS_NUM,hc);
        Free(slot);
        hc->malloc_free_lst=NULL;
      }
    } else {
      pags=(saved.table_16_32_entries*8+sizeof(CMemBlk)+sizeof(CMemUsed)+
            MEM_PAG_SIZE-1)>>MEM_PAG_BITS;
      if (i==8) BlkPoolAdd(bp,arena,pags);
      if (i==9) BlkPoolAdd(bp,arena,32);
    }
    flags=GetRFlags;
    CLI
    if (i<7)
      cmp.num_reg_vars=cmp.num_non_ptr_vars=-1;
    else {
      uasm.table_16_32_entries=uasm.table_64_entries=-1;
      uasm.ins64_arg_mask=uasm.signed_arg_mask=uasm.mem_arg_mask=0;
    }
    try {
      Fs->data_heap=hc;
      if (i<7) CmpFillTables;
      else UAsmHashLoad;
      Fs->data_heap=heap;
    } catch {
      Fs->data_heap=heap;
      caught=Fs->except_ch=='OutMem';
      Fs->catch_except=TRUE;
    }
    good=caught==(i!=6 && i!=9) && !Bt(&hc->locked_flags,HClf_LOCKED) &&
         !Bt(&bp->locked_flags,BPlf_LOCKED);
    if (i<7) {
      if (i) good=good && cmp.num_reg_vars==6;
      else good=good && cmp.num_reg_vars==-1;
      if (i>1) good=good && cmp.num_non_ptr_vars==2;
      else good=good && cmp.num_non_ptr_vars==-1;
      good=good &&
          CompilerHeapTable(cmp.to_reg_vars_map,old.to_reg_vars_map,hc,REG_REGS_NUM,i>0) &&
          CompilerHeapTable(cmp.non_ptr_vars_map,old.non_ptr_vars_map,hc,REG_REGS_NUM,i>1) &&
          CompilerHeapTable(cmp.dual_U16_tokens1,old.dual_U16_tokens1,hc,4*TK_TKS_NUM,i>2) &&
          CompilerHeapTable(cmp.dual_U16_tokens2,old.dual_U16_tokens2,hc,4*TK_TKS_NUM,i>3) &&
          CompilerHeapTable(cmp.dual_U16_tokens3,old.dual_U16_tokens3,hc,4*TK_TKS_NUM,i>4) &&
          CompilerHeapTable(cmp.binary_ops,old.binary_ops,hc,4*TK_TKS_NUM,i>5);
      MemCpy(&cmp,&old,sizeof(CCmpGlbls));
    } else {
      good=good && uasm.table_16_32_entries==saved.table_16_32_entries &&
           uasm.table_64_entries==saved.table_64_entries &&
           uasm.ins64_arg_mask==saved.ins64_arg_mask &&
           uasm.signed_arg_mask==saved.signed_arg_mask &&
           uasm.mem_arg_mask==saved.mem_arg_mask;
      if (i>7) good=good && uasm.table_16_32 && MHeapCtrl(uasm.table_16_32)==hc;
      else good=good && uasm.table_16_32==saved.table_16_32;
      if (i>8) good=good && uasm.table_64 && MHeapCtrl(uasm.table_64)==hc;
      else good=good && uasm.table_64==saved.table_64;
      if (i==9 && good)
        good=good && !MemCmp(uasm.table_16_32,saved.table_16_32,8*saved.table_16_32_entries) &&
                     !MemCmp(uasm.table_64,saved.table_64,8*saved.table_64_entries);
      MemCpy(&uasm,&saved,sizeof(CUAsmGlbls));
    }
    SetRFlags(flags);
    if (good) mask|=1<<i;
    HeapCtrlDel(hc);
  }
  Free(bp);
  Free(arena);
  "Compiler heap %X DONE\n",mask;
}

CompilerHeapProbe;
