// Terry A. Davis, Adam/DolDoc/DocFile.HC. The test guests leave Q: absent.
I64 DocFileError(I64 which,CDoc *doc)
{
  I64 noreg err=0;
  try {
    switch (which) {
      case 0: DocDel(DocRead("Q:/Fail.DD")); break;
      case 1: DocType(doc,"Q:/Fail.DD"); break;
      case 2: Type("Q:/Fail.TXT"); break;
      case 3: DocType(doc,"Q:/Fail.GR"); break;
      case 4: Free(DocLineRead("Q:/Fail.DD",1)); break;
      case 5: DocLineWrite("Q:/Fail.DD",1,"Changed"); break;
      case 6: DocType(doc,"Broken.DD.Z"); break;
      case 7: DocType(doc,"Broken.GR.Z"); break;
      case 8: DocLineWrite("IO/Line.TXT",1,"Changed"); break;
    }
  } catch {
    err=Fs->except_ch;
    Fs->catch_except=TRUE;
  }
  return err;
}

I64 DocAutosaveErrors()
{
  CDoc *doc;
  I64 noreg err;
  I64 i,bits=0;
  for (i=0;i<4;i++) {
    err=0;
    doc=DocNew;
    DocPrint(doc,"hello");
    if (i&2)
      StrCpy(doc->filename.name,"Q:/Broken.DD");
    else
      StrCpy(doc->filename.name,"Valid.DD");
    doc->flags|=DOCF_ALLOW_UNDO|DOCF_NO_CURSOR|DOCF_AUTO_SAVE|DOCF_UNDO_DIRTY;
    if (i&1)
      DocLock(doc);
    try
      DocCaptureUndo(doc,TRUE);
    catch {
      err=Fs->except_ch;
      Fs->catch_except=TRUE;
    }
    if (doc->undo_cnt==1 && doc->undo_head.last->size==6 &&
        !(doc->flags&DOCF_UNDO_DIRTY) && doc->flags&DOCF_NO_CURSOR &&
        (doc->owning_task==Fs)==(i!=0) &&
        (i&2 && err=='Drv' || !(i&2) && !err))
      bits|=1<<i;
    DocUnlock(doc);
    DocDel(doc);
  }
  return bits;
}

I64 DocEditorErrors(CBlkDev *bd)
{
  I64 k,expected,bits=0,border=Fs->border_src,flags=GetRFlags,raw_flags=text.raw_flags;
  I64 noreg res,line,err;
  U8 *old=DirCur,*after;
  Bool raw=Raw(OFF),debug=IsDbgMode,single=IsSingleUser,lite,mode;
  FileWrite("Good.TXT","test\n",5);
  for (k=0;k<16;k++) {
    // EdLite waits for a key if either failed read looks like a new file.
    if (k==7 && bits!=0x7F)
      break;
    res=-1;
    line=99;
    err=0;
    try {
      switch (k) {
        case 0: res=DocFileEd(LK_FILE,"Broken.DD",NULL,&line,EDF_BAIL); break;
        case 1: res=DocFileEd(LK_FILE_LINE,"Broken.DD.Z",NULL,&line,EDF_BAIL); break;
        case 2: res=DocFileEd(LK_PLAIN,"Q:/Broken.DD",NULL,&line,EDF_BAIL); break;
        case 3: res=DocFileEd(LK_FILE,"absent.DD",NULL,&line,EDF_BAIL); break;
        case 4: res=Ed("FI:Broken.DD",EDF_BAIL); break;
        case 5: res=Ed("FI:Q:/Broken.DD",EDF_BAIL); break;
        case 6: res=Ed("FI:absent.DD",EDF_BAIL); break;
        case 7: res=EdLite("Q:/Broken.DD"); break;
        case 8: res=EdLite("Broken.DD"); break;
        case 9: Raw(ON); res=Ed("FI:Broken.DD",EDF_BAIL); break;
        case 10: Raw(ON); res=Ed("FI:Q:/Broken.DD",EDF_BAIL); break;
        case 11: res=Plain("Broken.DD",EDF_BAIL); break;
        case 12: res=Plain("Q:/Broken.DD",EDF_BAIL); break;
        case 13: res=EdLiteFileLine("FL:Broken.DD,3",EDF_BAIL); break;
        case 14: res=EdLiteFileLine("FL:Q:/Broken.DD,3",EDF_BAIL); break;
        case 15:
          bd->flags|=BDF_READ_ONLY;
          PostMsg(Fs,MSG_KEY_DOWN,CH_ESC,0);
          res=EdLite("Good.TXT",1,EDF_WAS_WRITE);
          break;
      }
    } catch {
      err=Fs->except_ch;
      Fs->catch_except=TRUE;
    }
    lite=7<=k<=10 || k>=13;
    mode=IsRaw==lite && IsDbgMode==(debug||lite) && IsSingleUser==(single||lite) &&
         (GetRFlags&0x200)==(flags&0x200) && Bt(&Fs->display_flags,DISPLAYf_SILENT);
    if (k==15)
      mode=mode && text.raw_flags&RWF_SHOW_DOLLAR && !(text.raw_flags&RWF_SCROLL);
    bd->flags&=~BDF_READ_ONLY;
    Raw(OFF);
    DbgMode(debug);
    SingleUser(single);
    text.raw_flags=raw_flags;
    SetRFlags(flags);
    switch (k) {
      case 2: case 5: case 7: case 10: case 12: case 14: expected='Drv'; break;
      case 3: case 6: expected=0; break;
      case 15: expected='BlkDev'; break;
      default: expected='Compress';
    }
    after=DirCur;
    if (mode && Fs->border_src==border && !StrCmp(old,after) &&
        err==expected && (expected && res==-1 || !expected && !res) &&
        (k==3 && line==1 || k!=3 && line==99))
      bits|=1<<k;
    Free(after);
  }
  Raw(raw);
  Free(old);
  return bits;
}

U0 DocFileErrors()
{
  I64 letter=DrvNextFreeLet('A');
  CBlkDev *bd=BlkDevNextFreeSlot(letter,BDT_RAM);
  CDrv *dv;
  CDoc *doc;
  I64 k,err,size,lines=0,errors=0,autosave=0,edits=0;
  U8 *buf,*dir,*saved=DirCur,storage[BLK_SIZE];
  CArcCompress *arc=storage;
  I64 (*write)(CDrv *,U8 *,U8 *,U8 *,I64,CDate,I64);
  Bool silent=Silent(ON);
  write=&RedSeaFileWrite;
  bd->max_blk=511;
  if (!Let2Drv('Q',FALSE) && BlkDevAdd(bd,,FALSE,TRUE)==1 && Drv(letter)) {
    dv=Fs->cur_dv;
    DirMk("IO");
    FileWrite("IO/Line.TXT","alpha\nbeta\n",11);
    MemSet(storage,0,sizeof(storage));
    arc->compressed_size=sizeof(CArcCompress);
    arc->compression_type=255;
    (*write)(dv,"/","Broken.DD.Z",storage,sizeof(CArcCompress),Now,RS_ATTR_COMPRESSED);
    (*write)(dv,"/","Broken.GR.Z",storage,sizeof(CArcCompress),Now,RS_ATTR_COMPRESSED);
    for (k=-3;k<4;k++) {
      doc=DocNew;
      DocLock(doc);
      doc->flags|=DOCF_NO_CURSOR;
      if (DocType(doc,"IO/Line.TXT",k) && doc->owning_task==Fs) {
        buf=DocSave(doc,&size);
        if (size==11+MaxI64(k,0) && !MemCmp(buf,"alpha\nbeta\n\n\n\n",size))
          lines|=1<<(k+3);
        Free(buf);
      }
      DocUnlock(doc);
      DocDel(doc);
    }
    autosave=DocAutosaveErrors;
    edits=DocEditorErrors(bd);
    for (k=0;k<9;k++) {
      doc=DocNew;
      doc->flags|=DOCF_NO_CURSOR;
      DocPrint(doc,"seed");
      if (k&1)
        DocLock(doc);
      if (k==8)
        bd->flags|=BDF_READ_ONLY;
      err=DocFileError(k,doc);
      buf=DocSave(doc,&size);
      dir=DirCur;
      if (size==4 && !MemCmp(buf,"seed",4) &&
          (doc->owning_task==Fs)==(k&1) && !bd->owning_task && !dv->owning_task &&
          Fs->cur_dv==dv && (k<8 && !StrCmp(dir+2,"/") ||
                              k==8 && !StrCmp(dir+2,"/IO")) &&
          (k<6 && err=='Drv' || 6<=k<8 && err=='Compress' || k==8 && err=='BlkDev'))
        errors|=1<<k;
      Free(dir);
      Free(buf);
      DocUnlock(doc);
      DocDel(doc);
    }
    bd->flags&=~BDF_READ_ONLY;
    Cd(saved);
    BlkDevDel(bd);
  }
  Silent(silent);
  Free(saved);
  "Doc file errors %X %X %X %X DONE\n",errors,lines,autosave,edits;
}

DocFileErrors;
