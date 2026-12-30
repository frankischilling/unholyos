// Adam/DolDoc/DocLink.HC follows the current task's live source link.
// A user definition can shadow a document value even on the boot DVD.
Bool IndexShadow(U8 *name,Bool printed=FALSE)
{
  CHashDefineStr *orig=HashFind(name,Fs->hash_table,HTT_DEFINE_STR);
  CHashDefineStr *def;
  if (printed) {
    DefinePrint(name,"local");
    def=HashFind(name,Fs->hash_table,HTT_DEFINE_STR);
  } else
    def=DefineLoad(name,"local");
  CHashDefineStr *other=HashFind("ST_DOC_CMDS",Fs->hash_table,HTT_DEFINE_STR);
  U8 *link=MStrPrint("MN:%s",name),*actual=NULL,*expected=NULL;
  I64 line,want;
  Bool ok=FALSE;
  if (printed) other=def;
  if (other && other->src_link) {
    if (!printed) {
      Free(def->src_link);
      def->src_link=StrNew(other->src_link);
    }
    if (EdLinkCvt(other->src_link,&expected,,&want,EDF_BAIL)==LK_FILE_LINE &&
        EdLinkCvt(link,&actual,,&line,EDF_BAIL)==LK_FILE_LINE &&
        actual && expected && !StrCmp(actual,expected) && line==want)
      ok=TRUE;
  }
  Free(actual);
  Free(expected);
  Free(link);
  HashRemDel(def,Fs->hash_table);
  return ok && HashFind(name,Fs->hash_table,HTT_DEFINE_STR)==orig;
}

// Check the raw address as well as MN. The name index can resolve a
// definition even if the return address lands in an assembly adapter.
I64 index_lists;
Bool IndexListAddress(CHashSrcSym *sym,U8 *file,I64 line)
{
  U8 *path=NULL;
  I64 row=0;
  Bool match=sym && sym->type&HTT_DEFINE_STR && sym->src_link &&
      !StrNCmp(sym->src_link,"AD:0x",5) &&
      EdLinkCvt(sym->src_link,&path,,&row,EDF_BAIL)==LK_FILE_LINE &&
      path && !StrCmp(path,file) && row==line;
  Free(path);
  return match;
}

I64 IndexDestination(U8 *name,U8 *target,CHashSrcSym *sym)
{
  U8 *link=MStrPrint("MN:%s",name),*path=MStrPrint("FL:::/%s",target);
  U8 *file=NULL,*expected=NULL,*found;
  I64 line=0,want=0,res=0;
  if (EdLinkCvt(link,&file,,&line,EDF_BAIL)==LK_FILE_LINE && file && line>0 &&
      *file==blkdev.boot_drv_let) {
    found=DocLinkFile(link);
    // Lex.HC records the requested include name. DocLinkFile searches
    // parent directories when a Home file has no local override.
    if (found && StrCmp(file,found) && sym && sym->src_link && !FileFind(file)) {
      U8 *actual=FileNameAbs(file,FUF_Z_OR_NOT_Z|FUF_SCAN_PARENTS);
      if (actual && !StrCmp(actual,found) && FileFind(actual) &&
          EdLinkCvt(sym->src_link,&expected,,&want,EDF_BAIL)==LK_FILE_LINE &&
          expected && !StrCmp(file,expected) && line==want) {
        Free(expected);
        expected=NULL;
        if (EdLinkCvt(path,&expected,,&want,EDF_BAIL)==LK_FILE_LINE &&
            expected && !StrCmp(actual,expected) && line==want)
          res=2;
      }
      Free(actual);
    }
    if (found && !StrCmp(file,found) && FileFind(file)) {
      if (EdLinkCvt(path,&expected,,&want,EDF_BAIL)==LK_FILE_LINE &&
          expected && !StrCmp(file,expected) && line==want)
        res=1;
      else if (sym && sym->src_link && FilesFindMatch(file,FILEMASK_AOT)) {
        Free(expected);
        expected=NULL;
        if (EdLinkCvt(sym->src_link,&expected,,&want,EDF_BAIL)==LK_FILE_LINE &&
            expected && !StrCmp(file,expected) && line==want)
          res=2;
      }
    }
    Free(found);
  }
  if (res && !StrNCmp(name,"ST_",3) && StrMatch(".UCPP,",target) &&
      StrCmp(name,"ST_BIBLE_LINES")) {
    if (res==1 && IndexListAddress(sym,file,line)) index_lists++;
    else res=0;
  }
  if (!res)
    "Bad name %s %s\nOpened %s,%d\n",name,target,file,line;
  Free(file);
  Free(expected);
  Free(link);
  Free(path);
  return res;
}

Bool IndexExportLinks()
{
  CHashTable *tab=Fs->hash_table;
  CHashSrcSym *sym;
  I64 i;
  while (tab && !HashSingleTableFind("SYS_KERNEL",tab,HTT_EXPORT_SYS_SYM))
    tab=tab->next;
  if (!tab)
    return FALSE;
  for (i=0;i<=tab->mask;i++) {
    sym=tab->body[i];
    while (sym) {
      if (sym->type&HTT_EXPORT_SYS_SYM &&
          (!sym->src_link || StrNCmp(sym->src_link,"FL:",3))) {
        "Missing source for %s\n",sym->str;
        return FALSE;
      }
      sym=sym->next;
    }
  }
  return TRUE;
}

U0 DocIndexProbe()
{
  I64 size=0,total=0,checked=0,matched=0,live=0;
  U8 *table=FileRead("::/Doc/Source/Symbols.TXT.Z",&size),*p=table,*tab,*end;
  Bool writable=DrvIsWritable(blkdev.boot_drv_let)!=NULL;
  CHashSrcSym *sym;
  index_lists=0;
  while (p && *p && checked-matched-live<5) {
    tab=StrFirstOcc(p,"\t");
    end=StrFirstOcc(p,"\n");
    if (!tab || !end || tab<=p || tab+1>=end)
      break;
    *tab++=0;
    *end++=0;
    sym=HashFind(p,Fs->hash_table,HTG_SRC_SYM);
    // A writable drive can change the archive between calls. Sample
    // the table there and always check native definitions and labels.
    if (!writable || !(total&127) || !StrNCmp(p,"DD_",3) || !StrNCmp(p,"ST_",3) ||
        !StrNCmp(p,"INS_REG_",8) || !StrCmp(p,"Tmp") ||
        sym && sym->type&HTT_EXPORT_SYS_SYM && StrMatch(".asm,",tab)) {
      checked++;
      switch (IndexDestination(p,tab,sym)) {
        case 1: matched++; break;
        case 2: live++; break;
      }
    }
    total++;
    p=end;
  }
  if (!table || p!=table+size || checked!=matched+live || index_lists!=37 ||
      !HashFind("DD_TEMPLEOS_LOC",Fs->hash_table,HTT_DEFINE_STR) ||
      !IndexShadow("DD_TEMPLEOS_LOC") ||
      !IndexShadow("DD_TEMPLEOS_LOC",TRUE) ||
      HashFind("GrPlot1Cpp",Fs->hash_table,HTG_SRC_SYM) ||
      !IndexShadow("GrPlot1Cpp") || !IndexExportLinks)
    "Index check failed %d %d %d %d DONE\n",total,checked,matched,live;
  else
    "Index rows %d %d %d %d DONE\n",total,checked,matched,live;
  Free(table);
}

DocIndexProbe;
