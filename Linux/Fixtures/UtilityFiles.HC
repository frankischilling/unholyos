// Exercise the file utilities in Terry A. Davis's Adam/Opt/Utils.
// The only drive made read-only here is the private B RAM disk.
Bool UtilityError(I64 item,U8 *src,U8 *dst,U8 *link)
{
  I64 flags=0,res=0,code=0;
  U8 *bad="?:/Bad.TXT";
  CDirEntry de,other;
  I64 df=0,expected='Drv';
  CTaskSettings *ss=Fs->next_settings;
  Bool pushed;
  CBlkDev *bd=Let2Drv('B')->bd;
  I64 saved=bd->flags;
  Bool old=Silent;
  MemSet(&de,0,sizeof(CDirEntry));
  de.full_name=bad;
  if (item==2)
    expected='DivZero';
  if (17<=item<=28) {
    expected='BlkDev';
    bd->flags|=BDF_READ_ONLY;
  }
  try {
    switch (item) {
      case 0: res=Sort(bad,dst); break;
      case 1: res=Sort(src,bad); break;
      case 2: res=Sort(src,dst,0); break;
      case 3: res=DocWordsFile(,bad,char_bmp_alpha); break;
      case 4: res=LongLinesFile(bad,80); break;
      case 5: SUFile(bad,SUF_TO_UPPER,0); break;
      case 6: CursorRemFile(bad); break;
      case 7: CollapseFile(bad,TRUE); break;
      case 8: res=DocOptFile(bad,0); break;
      case 9: res=LinkChkFile(bad,&flags); break;
      case 10: res=FindFile("a",bad,&flags,NULL); break;
      case 11: ToTXT(bad,dst); break;
      case 12: ToTXT(src,bad); break;
      case 13: res=LongLinesFile(src,I64_MAX); break;
      case 14: res=LineRep1(&de); break;
      case 15: flags=0x20; res=Diff(bad,src,&flags); break;
      case 16: flags=0x20; res=Diff(src,bad,&flags); break;
      case 17: res=Sort(src,dst); break;
      case 18: ToTXT(src,dst); break;
      case 19: ToDolDoc(src); break;
      case 20: CursorRemFile(src); break;
      case 21: CollapseFile(src); break;
      case 22: SUFile(src,SUF_TO_UPPER,0); break;
      case 23: flags=FUF_REPLACE|FUF_ALL; res=FindFile("a",src,&flags,"m"); break;
      case 24: CursorRem(src); break;
      case 25: Collapse(src); break;
      case 26: SU(src,SUF_TO_UPPER); break;
      case 27: res=Find("a",src,"+a","m"); break;
      case 28: res=DocOptFile(link,0); break;
      case 29:
        MemSet(&other,0,sizeof(CDirEntry));
        other.full_name=src;
        other.datetime=CDATE_FREQ*3;
        flags=FUF_DIFF;
        Merge2(&other,&de,&flags,&df);
        break;
      case 30: res=Sort(bad,dst,0); break;
      case 31:
        MemSet(&other,0,sizeof(CDirEntry));
        other.attr=RS_ATTR_DIR;
        other.sub=&de;
        res=LineRep1(&other);
        break;
      case 32: res=Sort(bad,dst,-1); break;
      case 33:
        FileWrite(src,"\n\n",2);
        res=Sort(src,dst,-1);
        break;
    }
  } catch {
    code=Fs->except_ch;
    Fs->catch_except=TRUE;
  }
  bd->flags=saved;
  Silent(old);
  pushed=Fs->next_settings!=ss;
  if (pushed) SettingsPop;
  if (item==33)
    return !code && !res && !pushed && FileFind(dst,&de) && !de.size;
  if (item==13)
    return !code && res==2 && !pushed;
  return code==expected && pushed==(item==11) && !res;
}

I64 UtilityErrors()
{
  I64 i,bits=0;
  U8 *src="B:/UTIn.DD",*dst="B:/UTOut.TXT",*link="B:/UTLink.DD",
     *text="$$LK,\"B:/UTIn.DD\",A=\"FI:B:/UTIn.DD\"$$\n";
  if (Let2Drv('B')->bd->type!=BDT_RAM || FileFind(src) ||
      FileFind(dst) || FileFind(link))
    return 0;
  U8 *saved=DirCur;
  CDrv *dv=Fs->cur_dv;
  FileWrite(src,"b\na\n",4);
  FileWrite(link,text,StrLen(text));
  // FileWrite enters the output directory before it tries to write.
  // The first read-only failure leaves this task there.
  for (i=0;i<34;i++) {
    if (i==17) dv=Let2Drv('B');
    if (UtilityError(i,src,dst,link) && Fs->cur_dv==dv)
      bits|=1<<i;
  }
  Cd(saved);
  Free(saved);
  Del(src,,,FALSE);
  Del(link,,,FALSE);
  if (FileFind(dst)) Del(dst,,,FALSE);
  return bits;
}

// Compare the four callers printed by Terry A. Davis's StrPrint.HC::PrintErr.
CTask *uf_call_owner;
U8 uf_call_text[384];
I64 uf_call_count;

Bool UFText(U8 *s)
{
  if (Fs!=uf_call_owner) return FALSE;
  if (StrMatch("ERROR:",s)) {
    uf_call_count++;
    if (StrLen(s)<sizeof(uf_call_text))
      StrCpy(uf_call_text,s);
  }
  return TRUE;
}

I64 UtilityCallers()
{
  U8 *missing="B:/MissFile.DD",*dst="B:/NewFile.TXT";
  I64 i,flags=0,bits=0;
  U8 *want,*names="Sort\0DocWordsFile\0LongLinesFile\0SUFile\0LinkChkFile\0"
                  "DocOptFile\0LineRep1\0FindFile\0Diff\0ToTXT\0CursorRemFile\0CollapseFile\0";
  CDirEntry de;
  CKeyDevEntry *hook;
  Bool raw;
  MemSet(&de,0,sizeof(CDirEntry));
  de.full_name=missing;
  if (Let2Drv('B')->bd->type!=BDT_RAM || FileFind(missing) || FileFind(dst))
    return 0;
  raw=Raw(ON);
  uf_call_count=0;
  uf_call_owner=Fs;
  hook=KeyDevAdd(NULL,&UFText,0x20000000);
  try {
    for (i=0;i<12;i++) {
      *uf_call_text=0;
      switch (i) {
        case 0: Sort(missing,dst); break;
        case 1: DocWordsFile(,missing,char_bmp_alpha); break;
        case 2: LongLinesFile(missing,80); break;
        case 3: SUFile(missing,0,0); break;
        case 4: LinkChkFile(missing,&flags); break;
        case 5: DocOptFile(missing,0); break;
        case 6: LineRep1(&de); break;
        case 7: FindFile("a",missing,&flags,NULL); break;
        case 8: Diff(missing,missing); break;
        case 9: ToTXT(missing,dst); break;
        case 10: CursorRemFile(missing); break;
        case 11: CollapseFile(missing); break;
      }
      want=MStrPrint("&FileRead &DocRead &%s &UtilityCallers "
                     "$$LTRED$$$$BK,1$$ERROR:$$FG$$$$BK,0$$ File not found: \"%s\".\n",
                     names,missing);
      if (!StrCmp(uf_call_text,want)) bits|=1<<i;
      names+=StrLen(names)+1;
      Free(want);
      if (FileFind(missing)) Del(missing,,,FALSE);
      if (FileFind(dst)) Del(dst,,,FALSE);
    }
  } catch {
    KeyDevRem(hook);
    Raw(raw);
    uf_call_owner=NULL;
    throw;
  }
  KeyDevRem(hook);
  Raw(raw);
  uf_call_owner=NULL;
  // Diff reads both names, so there is one extra error.
  if (uf_call_count==13) bits|=4096;
  return bits;
}

"Utility files %X %X DONE\n",UtilityErrors,UtilityCallers;
