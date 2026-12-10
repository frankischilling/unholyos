#ifaot
import U0 HashSrcFileSet(U8 *cc,U8 *sym,I64i line_num_offset=0);
import U0 HashDel(U8 *sym);
import U0 ProgressBarsRst(U8 *path=0);
public
#endif
U0 KernelCActions(I64i op,U8 *cc,U8 *sym)
{
  switch (op) {
    case 0: HashSrcFileSet(cc,sym); break;
    case 1: HashSrcFileSet(cc,sym,-8); break;
    case 2: HashDel(sym); break;
    case 3: ProgressBarsRst; break;
  }
}

#ifjit
#assert offset(CCmpCtrl.class_dol_offset)==64
#assert offset(CCmpCtrl.dollar_buf)==72
#assert offset(CCmpCtrl.dollar_cnt)==80
#assert offset(CCmpCtrl.cur_help_idx)==88

I64 KernelCChecks(U0 (*action)(I64 op,U8 *cc,U8 *sym))
{
  I64 checks=0,before;
  CCmpCtrl *cc=CmpCtrlNew("",CCF_DONT_FREE_BUF,"KernelCProbe.HC");
  U8 *expected;
  CHashSrcSym *sym;
  CProgress zero[4];
  Bool suspended;

  cc->lex_include_stk->line_num=7;
  cc->cur_help_idx=StrNew("KernelC probe");
  cc->opts|=1<<OPTf_KEEP_PRIVATE;
  expected=MStrPrint("FL:%s,7",cc->lex_include_stk->full_name);
  sym=CAlloc(sizeof(CHashSrcSym));
  sym->type=HTT_EXPORT_SYS_SYM;
  sym->str=StrNew("KernelC temp");
  (*action)(0,cc,sym);
  if (!StrCmp(sym->src_link,expected) &&
      !StrCmp(sym->idx,"KernelC probe") && sym->type&HTF_PRIVATE)
    checks|=1;
  Free(expected);
  expected=MStrPrint("FL:%s,1",cc->lex_include_stk->full_name);
  *cc->cur_help_idx=0;
  (*action)(1,cc,sym);
  if (!StrCmp(sym->src_link,expected) && !sym->idx)
    checks|=2;
  Free(expected);
  (*action)(2,NULL,sym);

  before=Fs->data_heap->used_u8s;
  sym=CAlloc(sizeof(CHashSrcSym));
  sym->type=HTT_EXPORT_SYS_SYM;
  sym->str=StrNew("KernelC cleanup");
  (*action)(0,cc,sym);
  (*action)(2,NULL,sym);
  if (Fs->data_heap->used_u8s==before)
    checks|=4;
  CmpCtrlDel(cc);

  suspended=Suspend(sys_winmgr_task);
  MemSet(zero,0,sizeof(zero));
  progress1=1;
  progress2_max=20;
  progress3_t0=1.0;
  progress4_desc[0]='x';
  (*action)(3,NULL,NULL);
  if (!MemCmp(&progress1,zero,sizeof(zero)))
    checks|=8;
  Suspend(sys_winmgr_task,suspended);
  return checks;
}

U0 KernelCProbe()
{
  U8 *source="::/KernelCProbe.HC",*module="B:/KernelCProbe.BIN.Z";
  I64 jit=KernelCChecks(&KernelCActions),errors,aot=-1;
  CBlkDev *bd;
  CHash *entry;
  if (!Let2Drv('B',FALSE)) {
    bd=BlkDevNextFreeSlot('B',BDT_RAM);
    bd->max_blk=511;
    if (BlkDevAdd(bd,,FALSE,TRUE)!=1)
      return;
  }
  if (!FileFind(source))
    source="B:/KernelCProbe.HC";
  errors=Cmp(source,,module);
  if (!errors && Load(module,LDF_SILENT) &&
      (entry=HashFind("KernelCActions",Fs->hash_table,HTT_EXPORT_SYS_SYM)))
    aot=KernelCChecks(HashVal(entry));
  "KernelC ABI %X %d %X DONE\n",jit,errors,aot;
}
KernelCProbe;
#endif
