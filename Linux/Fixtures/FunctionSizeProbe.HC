// Function size queries from Terry A. Davis's Compiler/PrsExp.HC and CHash.HC.
extern U0 COCInit(CCmpCtrl *cc);
extern U0 COCDel(CCmpCtrl *cc,CCodeCtrl *coc);
extern U0 PrsSizeOf(CCmpCtrl *cc);

Bool FSizeMatches(U8 *name,I64 size)
{
  CHashFun *f=HashFind(name,Fs->hash_table,HTT_FUN);
  CHashExport *e;
  CDbgInfo *map;
  if (!f || size<=0 || HashEntrySize(f)!=size)
    return FALSE;
  if (!(map=f->dbg_info)) {
    e=HashFind(name,Fs->hash_table,HTT_EXPORT_SYS_SYM);
    if (!e || e->val!=f->exe_addr || !(map=e->dbg_info))
      return FALSE;
  }
  return map->body[map->max_line+1-map->min_line]-map->body[0]==size;
}

I64 FSizeAsm()
{
  I64 noreg n;
  asm {
    MOV RAX,sizeof(CAlloc)
    MOV U64 &n[RBP],RAX
  }
  return n;
}

U0 FunctionSizeProbe()
{
  CCmpCtrl *cc=CmpCtrlNew("CAlloc;",CCF_DONT_FREE_BUF);
  CIntermediateCode *ic;
  CHashFun copy,*f=HashFind("CAlloc",Fs->hash_table,HTT_FUN);
  CHashExport *e=HashFind("CAlloc",Fs->hash_table,HTT_EXPORT_SYS_SYM);
  I64 bits=0,n,uses=0;
  Bool silent;

  if (FSizeMatches("CAlloc",sizeof(CAlloc)) &&
      FSizeMatches("ACAlloc",sizeof(ACAlloc))) bits|=1;
  if (FSizeMatches("StrNew",sizeof(StrNew)) &&
      FSizeMatches("Print",sizeof(Print))) bits|=2;
  if (FSizeMatches("FileRead",sizeof(FileRead)) &&
      FSizeMatches("BlkRead",sizeof(BlkRead))) bits|=4;
  if (FSizeMatches("Uf",sizeof(Uf)) && FSizeMatches("DocRead",sizeof(DocRead)))
    bits|=8;
  if (FSizeAsm==sizeof(CAlloc) && sizeof(CAlloc *)==8)
    bits|=16;
  COCInit(cc);
  Lex(cc);
  PrsSizeOf(cc);
  ic=cc->coc.coc_head.next;
  if (cc->token==';' && ic->ic_code==IC_IMM_I64 && ic->ic_data==sizeof(CAlloc))
    bits|=32;
  COCDel(cc,&cc->coc);
  CmpCtrlDel(cc);
  if (e)
    uses=e->use_cnt;
  n=HashEntrySize(f);
  MemCpy(&copy,f,sizeof(CHashFun));
  copy.dbg_info=NULL;
  copy.exe_addr++;
  if (HashEntrySize(&copy)==-1) bits|=64;
  if (n==sizeof(CAlloc) && (!e || e->use_cnt==uses))
    bits|=512;
  if (HashEntrySize(HashFind("MAlloc",Fs->hash_table,HTT_FUN))==-1 &&
      HashEntrySize(HashFind("MemCpy",Fs->hash_table,HTT_FUN))==-1 &&
      HashEntrySize(HashFind("Sqrt",Fs->hash_table,HTT_FUN))==-1)
    bits|=128;
  silent=Silent;
  try {
    ExePutS2("sizeof(MAlloc);");
  } catch {
    Fs->catch_except=TRUE;
    if (Fs->except_ch=='Compiler')
      bits|=256;
  }
  Silent(silent);
  "Function sizes %X DONE\n",bits;
}
FunctionSizeProbe;
