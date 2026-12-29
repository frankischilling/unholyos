// Error paths in Terry A. Davis's DocFile.HC, DocLink.HC, DocEd.HC and
// Kernel/EdLite.HC. Q: is absent in both guests.
I64 doc_file_state,doc_file_sites,doc_file_frames;

Bool DocFileSite(I64 i,U8 *name)
{
  I64 off;
  CHash *sym;
  if (i>=TASK_EXCEPT_CALLERS || !Fs->except_callers[i]) return FALSE;
  sym=FunSegFind(Fs->except_callers[i],&off);
  return sym && ChkPtr(sym) && sym->str && ChkPtr(sym->str) &&
         off>0 && !StrCmp(name,sym->str);
}

Bool DocFileSites(I64 n)
{
  I64 i=0,m=n>>1;

  if (n<28) {
    if (n&1) {
      if (!DocFileSite(i++,"DrvChk") || !DocFileSite(i++,"Let2Drv") ||
          !DocFileSite(i++,"DirContextNew")) return FALSE;
    } else if (!DocFileSite(i++,"ExpandBuf")) return FALSE;
    if (!DocFileSite(i++,"FileRead")) return FALSE;
    if (8<=m<=10 || m==12) {
      if (!DocFileSite(i++,"EdLite")) return FALSE;
      if (m>=10 && !DocFileSite(i++,"EdLiteFileLine")) return FALSE;
    } else {
      if (!DocFileSite(i++,"DocRead")) return FALSE;
      if ((1<=m<=3 || m==11 || m==13) && !DocFileSite(i++,"DocFileEd")) return FALSE;
      if (4<=m<=5 && !DocFileSite(i++,"DocType")) return FALSE;
      if (m==5 && !DocFileSite(i++,"Type")) return FALSE;
      if (m==6 && !DocFileSite(i++,"DocLineRead")) return FALSE;
      if (m==7 && !DocFileSite(i++,"DocLineWrite")) return FALSE;
    }
    if ((m==2 || m==3 || m==9 || m==11 || m==13) && !DocFileSite(i++,"Ed")) return FALSE;
    if (m==3 && !DocFileSite(i++,"Plain")) return FALSE;
    if (11<=m<=12 && !DocFileSite(i++,"Fix")) return FALSE;
    if (m==13 && !DocFileSite(i++,"DocLinkChk")) return FALSE;
  } else {
    if (!DocFileSite(i++,"BlkWrite")) return FALSE;
    if (!(n&1)) {
      if (!DocFileSite(i++,"RedSeaFilesDel")) return FALSE;
    } else if (n==33) {
      if (!DocFileSite(i++,"RedSeaDirNew")) return FALSE;
    } else if (!DocFileSite(i++,"DrvFATBlkClean") ||
               !DocFileSite(i++,"RedSeaAllocClus") || !DocFileSite(i++,"ClusAlloc"))
      return FALSE;
    if (!DocFileSite(i++,"RedSeaFileWrite") || !DocFileSite(i++,"FileWrite"))
      return FALSE;
    if (n>=32) {
      if (!DocFileSite(i++,"EdLite")) return FALSE;
    } else if (!DocFileSite(i++,"DocWrite")) return FALSE;
    if (n==30 && !DocFileSite(i++,"DocLineWrite")) return FALSE;
    if (n==31 && !DocFileSite(i++,"DocCaptureUndo")) return FALSE;
  }
  return i==TASK_EXCEPT_CALLERS || DocFileSite(i,"DocFileTrap");
}

Bool DocFileFrames(CDrv *dv,I64 n)
{
  I64 i,*bp=Fs->except_rbp;

  for (i=0;i<TASK_EXCEPT_CALLERS;i++) {
    if (!bp || !ChkPtr(bp) || bp[1]!=Fs->except_callers[i]) return FALSE;
    bp=*bp;
    if (DocFileSite(i,"DocFileTrap"))
      return bp && ChkPtr(bp) && bp[2]==dv && bp[3]==n &&
             (i+1==TASK_EXCEPT_CALLERS || bp[1]==Fs->except_callers[i+1] &&
              DocFileSite(i+1,"DocFileCalls"));
  }
  return TRUE;
}

U0 DocFileTrap(CDrv *dv,I64 n)
{
  I64 m=n>>1,line=1,raw_flags=text.raw_flags,flags=GetRFlags,border=Fs->border_src;
  I64 noreg err=0,expected='Compress';
  Bool raw=IsRaw,debug=IsDbgMode,single=IsSingleUser,lite=8<=m<=10 || m==12 || m==16;
  U8 *name="Bad.DD",*fl="FL:Bad.DD,3",*link="FF:Bad.DD,a",*path="/";
  CDoc *doc=DocNew;
  U0 (*clean)(CDrv *,I64);
  clean=&DrvFATBlkClean;
  if (n&1) {
    name="Q:/Bad.DD";
    fl="FL:Q:/Bad.DD,3";
    link="FF:Q:/Bad.DD,a";
    expected='Drv';
  }
  if (m==13) {
    StrCpy(doc->filename.name,"Reviews/Bad.DD");
    path="/Reviews";
  }
  if (n>=28) {
    if (n&1) name="New.TXT"; else name="Good.TXT";
    StrCpy(doc->filename.name,name);
    doc->flags|=DOCF_NO_CURSOR|DOCF_ALLOW_UNDO|DOCF_AUTO_SAVE|DOCF_UNDO_DIRTY;
    DocPrint(doc,"updated");
    dv->bd->flags|=BDF_READ_ONLY;
    expected='BlkDev';
  }
  try {
    switch (m) {
      case 0: DocDel(DocRead(name)); break;
      case 1: DocFileEd(LK_FILE,name,NULL,&line,EDF_BAIL); break;
      case 2: Ed(fl,EDF_BAIL); break;
      case 3: Plain(name,EDF_BAIL); break;
      case 4: DocType(doc,name); break;
      case 5: Type(name); break;
      case 6: Free(DocLineRead(name,1)); break;
      case 7: Free(DocLineWrite(name,1,"changed")); break;
      case 8: EdLite(name); break;
      case 9: Raw(ON); Ed(fl,EDF_BAIL); break;
      case 10: EdLiteFileLine(fl,EDF_BAIL); break;
      case 11: FixSet(name,3); Fix(EDF_BAIL); break;
      case 12: FixSet(name,3); Raw(ON); Fix(EDF_BAIL); break;
      case 13: DocLinkChk(doc,link); break;
      case 14: DocWrite(doc); break;
      case 15:
        if (n&1) DocCaptureUndo(doc,TRUE);
        else DocLineWrite(name,1,"new");
        break;
      case 16:
        PostMsg(Fs,MSG_KEY_DOWN,CH_ESC,0);
        EdLite(name,1,EDF_WAS_WRITE);
        break;
    }
  } catch {
    err=Fs->except_ch;
    Fs->catch_except=TRUE;
    if (DocFileSites(n)) {
      Bts(&doc_file_sites,n);
      if (DocFileFrames(dv,n)) Bts(&doc_file_frames,n);
    }
  }
  if (err==expected && !dv->bd->owning_task && !dv->owning_task &&
      Fs->cur_dv==dv && !StrCmp(Fs->cur_dir,path) && Fs->border_src==border &&
      Bt(&Fs->display_flags,DISPLAYf_SILENT) && IsRaw==(raw||lite) &&
      IsDbgMode==(debug||lite) && IsSingleUser==(single||lite) &&
      (n!=31 || doc->undo_cnt==1 && doc->owning_task==Fs))
    Bts(&doc_file_state,n);
  Raw(raw);
  DbgMode(debug);
  SingleUser(single);
  text.raw_flags=raw_flags;
  SetRFlags(flags);
  DocUnlock(doc);
  DocDel(doc);
  dv->bd->flags&=~BDF_READ_ONLY;
  if (dv->fat_blk_dirty&1) (*clean)(dv,3);
}

U0 DocFileCalls()
{
  I64 i,letter=DrvNextFreeLet('A');
  CBlkDev *bd;
  U8 *saved=DirCur,*ram,*fix=dbg.fix_file_line,storage[BLK_SIZE];
  CArcCompress *arc=storage;
  I64 (*write)(CDrv *,U8 *,U8 *,U8 *,I64,CDate,I64);
  Bool raw=Raw(OFF),silent=Silent(ON);
  write=&RedSeaFileWrite;
  dbg.fix_file_line=NULL;
  doc_file_state=doc_file_sites=doc_file_frames=0;
  MemSet(storage,0,sizeof(storage));
  arc->compressed_size=sizeof(CArcCompress);
  arc->compression_type=255;
  for (i=0;i<34;i++) {
    bd=BlkDevNextFreeSlot(letter,BDT_RAM);
    bd->max_blk=511;
    ram=bd->RAM_dsk=CAlloc(512*BLK_SIZE);
    if (Let2Drv('Q',FALSE) || BlkDevAdd(bd,,FALSE,TRUE)!=1 || !Drv(letter)) throw('Drv');
    if (i<28) {
      if (i>=26 && (!DirMk("Reviews") || !Cd("Reviews"))) throw('Dir');
      if (!(*write)(Fs->cur_dv,Fs->cur_dir,"Bad.DD.Z",storage,sizeof(CArcCompress),Now,
                   RS_ATTR_COMPRESSED)) throw('File');
      Cd("/");
    } else if (!FileWrite("Good.TXT","test\n",5)) throw('File');
    DocFileTrap(Fs->cur_dv,i);
    Cd(saved);
    BlkDevDel(bd);
    Free(ram);
  }
  Free(dbg.fix_file_line);
  dbg.fix_file_line=fix;
  Free(saved);
  Silent(silent);
  Raw(raw);
}
DocFileCalls;
"Doc file calls %X %X %X DONE\n",doc_file_state,doc_file_sites,doc_file_frames;
