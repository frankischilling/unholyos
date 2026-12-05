// Run in an ordinary terminal, using the inherited Adam source namespace.
// No include of AMath.HC, AMem.HC or TaskRep.HC is needed.
#assert sizeof(CHashAC)==32
#assert sizeof(CAutoCompleteGlbls)==232
#assert offset(CAutoCompleteGlbls.hash_table)==8
#assert offset(CAutoCompleteGlbls.fillin_hits)==56
#assert offset(CAutoCompleteGlbls.fillin_matches)==144
#assert AC_FILLINS_NUM==10 && CH_CTRLS==0x13 && CH_SHIFT_SPACE==0x1F
#assert RECALCt_NORMAL==0

I64 adam_startup_options=0;
if (!Option(OPTf_NO_REG_VAR,ON) && GetOption(OPTf_NO_REG_VAR))
  adam_startup_options|=1;
I64 AdamStartupStack(I64 x)
{
  I64 y=x+2;
  return y*y+y;
}
if (Option(OPTf_NO_REG_VAR,OFF) && !GetOption(OPTf_NO_REG_VAR))
  adam_startup_options|=2;

U0 AdamStartupChild(U8 *unused)
{
  while (TRUE) Sleep(1);
}

CHash *AdamStartupHash(CHashTable *table,U8 *name,I64 type)
{
  // Room for any of the three record kinds under test.
  CHash *entry=CAlloc(sizeof(CHashFun));
  entry->str=StrNew(name);
  entry->type=type;
  HashAdd(entry,table);
  return entry;
}

Bool AdamStartupDocEntry()
{
  CDoc *src=DocNew,*dst=DocNew;
  CDocEntry *entry,*copy,*newline,*soft;
  Bool okay=FALSE;
  DocPrint(src,"Adam entry");
  entry=src->head.next;
  copy=DocEntryCopy(dst,entry);
  if (copy) {
    okay=copy!=entry && copy->tag!=entry->tag &&
         !StrCmp(copy->tag,"Adam entry") && copy->next==copy && copy->last==copy;
    DocInsEntry(dst,copy);
    okay=okay && dst->head.next==copy && dst->head.last==copy;
    DocEntryDel(dst,copy);
    okay=okay && dst->head.next==&dst->head && !StrCmp(entry->tag,"Adam entry");
  }

  DocPrint(dst,"left\nright\n");
  entry=dst->head.next;
  newline=entry->next;
  soft=DocEntryCopy(dst,newline);
  copy=DocEntryCopy(dst,entry);
  if (soft && copy) {
    soft->type=DOCT_SOFT_NEW_LINE;
    QueIns(soft,entry);
    dst->cur_entry=soft;
    dst->cur_col=0;
    DocInsEntry(dst,copy);
    okay=okay && dst->cur_entry==newline && dst->cur_col==newline->min_col &&
         copy->next==newline && newline->last==copy;
  } else {
    if (soft)
      DocEntryDel(dst,soft);
    if (copy)
      DocEntryDel(dst,copy);
    okay=FALSE;
  }
  DocDel(dst);
  DocDel(src);
  return okay;
}

U0 AdamStartupProbe()
{
  I64 res=0,before,flags;
  CHashFun *stack_fun=HashFind("AdamStartupStack",Fs->hash_table,HTT_FUN);
  CHashFun *math=HashFind("DistSqrI64",Fs->hash_table,HTT_FUN);
  CHashTable *parent=HashTableNew(16),*table=HashTableNew(16);
  CHash *raw,*invalid,*typed,*other;
  CTask *child;
  CDoc *doc=DocNew,*saved=Fs->put_doc;
  U8 *report,*link,*p;
  CHashAC word;
  CAutoCompleteGlbls matches;
  Bool old_raw=Raw(FALSE);
  if (adam_startup_options==3 && AdamStartupStack(4)==42 &&
      !(stack_fun->used_reg_mask & 0xF000)) res|=1;
  if (math && !HashSingleTableFind("DistSqrI64",Fs->hash_table,HTT_FUN) &&
      DistSqrI64(1,2,4,6)==25) res|=2;
  before=TaskMemUsed;
  p=MAlloc(128);
  if (TaskMemUsed==before+MSize2(p) && TaskMemAlloced>=TaskMemUsed) res|=4;
  Free(p);
  if (TaskMemUsed==before) res|=8;

  table->next=parent;
  raw=AdamStartupHash(parent,"StartupPurge",HTT_EXPORT_SYS_SYM);
  invalid=AdamStartupHash(table,"StartupInvalid",HTT_INVALID);
  other=AdamStartupHash(table,"StartupOther",HTT_EXPORT_SYS_SYM);
  AdamStartupHash(table,"StartupPurge",HTT_EXPORT_SYS_SYM);
  typed=AdamStartupHash(table,"StartupPurge",HTT_FUN);
  AdamStartupHash(table,"StartupInvalid",HTT_FUN);
  flags=GetRFlags;
  if (HashTablePurge(table)==2 && !((flags^GetRFlags)&0x200) &&
      HashSingleTableFind("StartupPurge",table,HTT_FUN)==typed &&
      !HashSingleTableFind("StartupPurge",table,HTT_EXPORT_SYS_SYM) &&
      HashFind("StartupPurge",table,HTT_EXPORT_SYS_SYM)==raw &&
      HashSingleTableFind("StartupOther",table,HTT_EXPORT_SYS_SYM)==other &&
      HashTablePurge(table)==0 && HashTablePurge(NULL)==0) res|=16;
  HashTableDel(table);
  HashTableDel(parent);

  child=Spawn(&AdamStartupChild,,"Startup child",,Fs);
  if (TaskValidate(child) && !Kill(NULL) && !Kill(Gs->seth_task) &&
      !Kill(sys_winmgr_task)) res|=32;
  if (doc && TaskValidate(child)) {
    StrCpy(child->task_title,"Startup child");
    doc->flags|=DOCF_NO_CURSOR;
    Fs->put_doc=doc;
    TaskRep;
    Fs->put_doc=saved;
    report=DocSave(doc);
    link=MStrPrint("Kill(0x%X);",child);
    if (report && StrMatch("Startup child",report) && StrMatch(link,report))
      res|=64;
    Free(report);
    // Run exactly the command emitted by the original report.
    ExePutS(link);
    Free(link);
  }
  Fs->put_doc=saved;
  Raw(old_raw);
  DocDel(doc);
  if (!TaskValidate(child)) res|=128;
  else Kill(child);
  word.type=HTT_WORD;
  word.num=-2;
  word.hits=0xFEDCBA98;
  matches.fillin_hits[AC_FILLINS_NUM]=word.hits;
  matches.fillin_matches[AC_FILLINS_NUM]=&word;
  if (&ac && matches.fillin_hits[AC_FILLINS_NUM]==0xFEDCBA98 &&
      matches.fillin_matches[AC_FILLINS_NUM]->type==HTT_WORD &&
      matches.fillin_matches[AC_FILLINS_NUM]->num==-2 &&
      matches.fillin_matches[AC_FILLINS_NUM]->hits==0xFEDCBA98) res|=256;
  if (AdamStartupDocEntry()) res|=512;
  "Adam startup %X\n",res;
}

AdamStartupProbe;
