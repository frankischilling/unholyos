// Exercise DskCFile.HC, DskClus.HC and the directory writers on a
// fresh RAM disk per case. Read the rejected sector while the stack is live.
I64 open_state,open_callers,open_frames,open_blocks;

Bool OpenSite(U8 *pc,U8 *name)
{
  I64 off;
  CHash *h=FunSegFind(pc,&off);
  return h && off>0 && !StrCmp(h->str,name);
}

Bool OpenCallers(I64 m,Bool fat)
{
  U8 **p=Fs->except_callers;
  switch (m) {
    case 0: case 13: case 22:
      if (!OpenSite(*p++,"Let2Drv")) return FALSE;
      break;
    case 1...3: case 7: case 9: case 14: case 15:
      if (fat && m==15) break;
      if (m==7 || m==9)
        if (!OpenSite(*p++,"BlkWrite") || !OpenSite(*p++,"DrvFATBlkClean"))
          return FALSE;
      if (!fat) {
        if (!OpenSite(*p++,"RedSeaAllocClus")) return FALSE;
      } else if (m==2 || m==9 || m==14) {
        if (!OpenSite(*p++,"FAT32AllocContiguousClus")) return FALSE;
      } else if (!OpenSite(*p++,"FAT32AllocClus")) return FALSE;
      if (!OpenSite(*p++,"ClusAlloc")) return FALSE;
      break;
    case 4: case 18: case 19:
      if (!OpenSite(*p++,"BlkWrite")) return FALSE;
      if (fat) {
        if (!OpenSite(*p++,"FAT32DirNew")) return FALSE;
      } else if (!OpenSite(*p++,"RedSeaDirNew")) return FALSE;
      if (!OpenSite(*p++,"DirNew")) return FALSE;
      break;
    case 5: case 23:
      if (!OpenSite(*p++,"Let2Drv") || !OpenSite(*p++,"DirContextNew"))
        return FALSE;
      break;
    case 8: case 16: case 20:
      if (!OpenSite(*p++,"BlkWrite")) return FALSE;
      if (fat) {
        if (!OpenSite(*p++,"FAT32FilesDel")) return FALSE;
      } else if (!OpenSite(*p++,"RedSeaFilesDel")) return FALSE;
      if (!OpenSite(*p++,"Del")) return FALSE;
      break;
    case 10...12:
      if (m==12 && !OpenSite(*p++,"DrvChk")) return FALSE;
      if (!OpenSite(*p++,"ClusAlloc")) return FALSE;
      break;
  }
  switch (m) {
    case 4: case 5: case 18:
      if (!OpenSite(*p++,"FClose")) return FALSE;
      break;
    case 23:
      if (!OpenSite(*p++,"Del")) return FALSE;
      break;
    case 11: case 12: case 14: case 16: case 19: case 20: break;
    default:
      if (!OpenSite(*p++,"FOpen")) return FALSE;
  }
  return OpenSite(*p++,"OpenTry") && OpenSite(*p,"OpenCases");
}

Bool OpenFrames()
{
  I64 i,*bp=Fs->except_rbp;
  for (i=0;i<TASK_EXCEPT_CALLERS;i++) {
    if (!bp || !ChkPtr(bp) || bp[1]!=Fs->except_callers[i]) return FALSE;
    if (OpenSite(bp[1],"OpenCases")) return TRUE;
    bp=*bp;
  }
  return FALSE;
}

Bool OpenBlock(CDrv *dv,I64 m,Bool fat)
{
  I64 *bp=Fs->except_rbp,b;
  U8 *buf,*disk;
  Bool del=m==8 || m==16 || m==20;
  if (!bp || !ChkPtr(bp)) return FALSE;
  bp=*bp;
  if (!bp || !ChkPtr(bp) || bp[2]!=dv || bp[5]!=1) return FALSE;
  buf=bp[3];
  b=bp[4];
  if (!buf || !ChkPtr(buf) || b<0 || b>dv->bd->max_blk) return FALSE;
  disk=dv->bd->RAM_dsk+b*BLK_SIZE;
  if (m==7 || m==9)
    return b==dv->fat1 && buf==dv->cur_fat_blk && dv->fat_blk_dirty&1 &&
          MemCmp(buf,disk,BLK_SIZE);
  if (fat) {
    if (b!=dv->data_area+dv->root_clus*dv->spc) return FALSE;
    if (del) return buf[0]==0xE5 && buf[32]==0xE5 && disk[0]==0x41;
    if (m==18 && disk[0]) return FALSE;
    return buf[0]==0x41;
  }
  if (b!=dv->root_clus || disk[128](U16)&RS_ATTR_DELETED) return FALSE;
  if (m==18) return buf[130]=='F' && !disk[130];
  return buf[130]=='T' && disk[130]=='T' &&
        ToBool(buf[128](U16)&RS_ATTR_DELETED)==del;
}

U0 OpenTry(CDrv *dv,I64 m,Bool fat)
{
  I64 noreg err=0,c=-1,bit=fat*24+m;
  I64 type=dv->fs_type,flags=dv->bd->flags,expect='Drv';
  CFile noreg *f=NULL;
  CDirEntry d;
  U8 *path="Test.BIN.C";
  U0 (*clean)(CDrv *,I64);
  Bool old=Silent(TRUE);
  clean=&DrvFATBlkClean;
  if (m==6 || m==17 || m==21) expect=0;
  if (m==15 && fat) expect='File';
  if (m==4 || m==7 || m==8 || m==9 || m==16 || m>=18 && m<=20)
    expect='BlkDev';
  if (m>=4 && m<=6 || m==8 || m==16 || m==17 || m==19 || m==20) {
    f=FOpen(path,"w",2);
    if (!f) throw('File');
    if (m==8 || m>=16) {
      FClose(f);
      f=NULL;
      if (!FileFind(path,&d)) throw('File');
    }
  }
  if (m==18) f=FOpen("Fresh.TXT","w");
  if (m==4 || m==7 || m==8 || m==9 || m>=16 && m<=20)
    dv->bd->flags=(flags|BDF_READ_ONLY)&~BDF_READ_ONLY_OVERRIDE;
  if (m==5) *f->de.full_name='?';
  if (m==10 || m==11) Bts(&dv->fs_type,FStf_DISABLE);
  try {
    switch (m) {
      case 0: f=FOpen("?:/Bad.TXT","r"); break;
      case 1: f=FOpen(path,"w+",2048); break;
      case 2: f=FOpen(path,"wc",2048); break;
      case 3: f=FOpen(path,"w",2048); break;
      case 4: case 5: FClose(f); f=NULL; break;
      case 6: FClose(f); f=FOpen(path,"w+",4096); break;
      case 7: f=FOpen("Other.TXT","w",1); break;
      case 8: f=FOpen(path,"w",0); break;
      case 9: f=FOpen("More.BIN.C","wc",1); break;
      case 10: f=FOpen("Other.TXT","w+",1); break;
      case 11: ClusAlloc(dv); break;
      case 12: ClusAlloc(NULL); break;
      case 13: f=FOpen("?:/Missing/BAD.HC","w+"); break;
      case 14: ClusAlloc(dv,0,2048,TRUE); break;
      case 15: f=FOpen("Plain.TXT","wc",2048); break;
      case 16: Del(path,,,FALSE); break;
      case 17: f=FOpen(path,"w+",16); break;
      case 18: FClose(f); f=NULL; break;
      case 19: DirNew(dv,Fs->cur_dir,&d,FALSE); break;
      case 20: Del("T*.BIN.C",,,FALSE); break;
      case 21: c=ClusAlloc(dv,73,0,TRUE); break;
      case 22: f=FOpen("?:/Fail","wc",8); break;
      case 23: Del("?:/Bad.TXT",,,FALSE); break;
    }
  } catch {
    err=Fs->except_ch;
    Fs->catch_except=TRUE;
    if (err=='BlkDev' && OpenBlock(dv,m,fat)) Bts(&open_blocks,bit);
    if (OpenCallers(m,fat)) Bts(&open_callers,bit);
    if (OpenFrames) Bts(&open_frames,bit);
  }
  dv->bd->flags=flags;
  dv->fs_type=type;
  Silent(old);
  if (err==expect && !dv->owning_task && !dv->bd->owning_task)
    switch (m) {
      case 4: case 5: case 6: case 17: case 18:
        if (f && f->flags&FF_NEEDS_WRITE &&
              (m==18 && !f->de.size || m!=18 && f->de.size==1024))
          Bts(&open_state,bit);
        break;
      case 21:
        if (c==73) Bts(&open_state,bit);
        break;
      default: Bts(&open_state,bit);
    }
  if (dv->fat_blk_dirty&1) (*clean)(dv,3);
  if (m==5 && f) *f->de.full_name=dv->drv_let;
  if (m>=16 && m!=18 && m<=20 || m==8) Free(d.full_name);
  FClose(f);
  if (m==4 || m==5 || m==18) {
    if (m==18) path="Fresh.TXT";
    if (!FileFind(path,&d)) throw('File');
    if (m==18 && d.size || m!=18 && d.size!=1024) throw('File');
    Free(d.full_name);
  }
}

U0 OpenCases()
{
  I64 i,j,letter=DrvNextFreeLet('A');
  CBlkDev *bd;
  U0 (*fmt)(U8,Bool);
  U8 *saved=DirCur,*ram;
  open_state=open_callers=open_frames=open_blocks=0;
  fmt=&FAT32Fmt;
  for (j=0;j<2;j++) {
    for (i=0;i<24;i++) {
      bd=BlkDevNextFreeSlot(letter,BDT_RAM);
      bd->max_blk=1023;
      bd->RAM_dsk=CAlloc(1024*BLK_SIZE);
      if (BlkDevAdd(bd,,FALSE,TRUE)!=1 || !Drv(letter)) throw('Drv');
      ram=bd->RAM_dsk;
      if (j) (*fmt)(letter,TRUE);
      OpenTry(Fs->cur_dv,i,j);
      Cd(saved);
      BlkDevDel(bd);
      Free(ram);
    }
  }
  Free(saved);
}

// The allocator steps into two other FAT sectors. ClusRead in
// FAT32DirNew and FAT32FileFind finishes on the root's sector.
Bool OpenRootSelected(CDrv *dv)
{
  return !dv->cur_fat_blk_num && !(dv->fat_blk_dirty&1) &&
        !MemCmp(dv->cur_fat_blk,dv->bd->RAM_dsk+dv->fat1*BLK_SIZE,BLK_SIZE);
}

// Change the mode in FileNameAbs, after FOpen counted 'c' but before
// it checks 'w' and '+'. Keep the allocation hooks free of symbol lookups.
CTask *mode_owner;
CFile *mode_file;
U8 mode_text[260],*mode_buf,*mode_name;
I64 mode_allocs,mode_late,mode_dirs,mode_flags[2],mode_names,mode_release;

U0 OpenModeAlloc(U8 *p)
{
  if (Fs!=mode_owner) return;
  mode_allocs++;
  if (mode_allocs==1)
    mode_file=p;
  else if (mode_allocs==2 && mode_late)
    mode_text[1]=mode_late;
  else if (mode_dirs<2 && MSize(p)==sizeof(CDirContext)) {
    if (mode_file->de.full_name) Bts(&mode_names,mode_dirs);
    mode_flags[mode_dirs++]=mode_file->flags;
  }
}

U0 OpenModeFree(U8 *p)
{
  if (Fs!=mode_owner || mode_file->clus_buf!=mode_buf ||
      mode_file->de.full_name!=mode_name) return;
  if (!mode_release && p==mode_buf) mode_release=1;
  else if (mode_release==1 && p==mode_name) mode_release=2;
  else if (mode_release==2 && p==mode_file) mode_release=3;
}

Bool OpenModeClose(CFile *f)
{
  U8 *s=ext[EXT_HEAPLOG_FREE];
  mode_release=0;
  mode_buf=f->clus_buf;
  mode_name=f->de.full_name;
  PUSHFD
  CLI
  if (!Bt(&sys_semas[SEMA_HEAPLOG_ACTIVE],0)) {
    ext[EXT_HEAPLOG_FREE]=&OpenModeFree;
    LBts(&sys_semas[SEMA_HEAPLOG_ACTIVE],0);
    FClose(f);
    LBtr(&sys_semas[SEMA_HEAPLOG_ACTIVE],0);
    ext[EXT_HEAPLOG_FREE]=s;
  } else FClose(f);
  POPFD
  return mode_release==3;
}

I64 OpenModes()
{
  I64 i,bits=0,flags;
  static I64 cl[8]={303,135,304,135,307,307,307,307};
  static I64 allocs[8]={84,90,90,90,90,45,45,45};
  U8 *saved=ext[EXT_HEAPLOG_MALLOC];
  CFile *f;
  Bool okay;
  for (i=0;i<8;i++) {
    mode_allocs=mode_late=mode_dirs=mode_names=0;
    MemSet(mode_text,0,sizeof(mode_text));
    mode_text[0]='w';
    switch (i) {
      case 0:MemSet(mode_text+1,'c',256);break;
      case 1:MemSet(mode_text+1,'c',257);break;
      case 2:MemSet(mode_text,'w',256);break;
      case 3:mode_text[1]='c';mode_late=' ';break;
      case 4:mode_late='c';break;
      case 5:mode_late='+';break;
      case 6:MemSet(mode_text+1,'+',256);break;
      case 7:mode_text[1]='+';break;
    }
    f=NULL;
    PUSHFD
    CLI
    if (!Bt(&sys_semas[SEMA_HEAPLOG_ACTIVE],0)) {
      mode_owner=Fs;
      ext[EXT_HEAPLOG_MALLOC]=&OpenModeAlloc;
      LBts(&sys_semas[SEMA_HEAPLOG_ACTIVE],0);
      f=FOpen("MODE.BIN.C",mode_text,i+1);
      LBtr(&sys_semas[SEMA_HEAPLOG_ACTIVE],0);
      ext[EXT_HEAPLOG_MALLOC]=saved;
    }
    POPFD
    if (!f) throw('File');
    flags=FF_WRITE|FF_NEEDS_WRITE;
    if (i<=1 || i==3) flags|=FF_CONTIGUOUS;
    okay=mode_file==f && mode_allocs==allocs[i] && f->flags==flags &&
          mode_flags[0]==flags && f->de.clus==cl[i] &&
          f->de.size==MinI64(i+1,5)*BLK_SIZE;
    if (i<5)
      okay=okay && mode_dirs==2 && mode_names==2 &&
            mode_flags[1]==(flags|FF_NEW_FILE);
    else
      okay=okay && mode_dirs==1 && !mode_names;
    if (OpenModeClose(f) && okay) Bts(&bits,i);
    mode_owner=NULL;
  }
  if (Del("MODE.BIN.C",,,FALSE)!=1) throw('File');
  return bits;
}

I64 OpenSectors()
{
  CFile *f;
  CDirEntry d;
  I64 i,j,letter=DrvNextFreeLet('A'),c,bits=0;
  CBlkDev *bd=BlkDevNextFreeSlot(letter,BDT_RAM);
  U0 (*fmt)(U8,Bool);
  U8 *saved=DirCur,*ram;
  CDrv *dv;
  Bool okay;
  fmt=&FAT32Fmt;
  bd->max_blk=1023;
  bd->RAM_dsk=ram=CAlloc(1024*BLK_SIZE);
  if (BlkDevAdd(bd,,FALSE,TRUE)!=1 || !Drv(letter)) throw('Drv');
  dv=Fs->cur_dv;
  (*fmt)(letter,TRUE);
  c=3;
  for (j=0;j<3;j++) {
    if (j==0) f=FOpen("LARGE.BIN","w",132);
    if (j==1) f=FOpen("ONE.BIN","w",8);
    if (j==2) f=FOpen("TWO.BIN","w",128);
    if (!f || f->de.clus!=c) throw('File');
    c+=f->de.size/BLK_SIZE;
    okay=OpenRootSelected(dv);
    FClose(f);
    if (okay && OpenRootSelected(dv)) Bts(&bits,j);
  }
  for (i=0;i<4;i++,c+=8) {
    f=FOpen("ONE.BIN","w",8);
    if (!f || f->de.clus!=c) throw('File');
    okay=OpenRootSelected(dv);
    FClose(f);
    if (!OpenRootSelected(dv)) okay=FALSE;
    f=FOpen("ONE.BIN","w+",16);
    if (!f || f->de.clus!=c) throw('File');
    if (!OpenRootSelected(dv)) okay=FALSE;
    FClose(f);
    if (!OpenRootSelected(dv)) okay=FALSE;
    f=FOpen("ONE.BIN","r");
    if (!f || f->de.clus!=c) throw('File');
    if (!OpenRootSelected(dv)) okay=FALSE;
    FClose(f);
    if (!OpenRootSelected(dv)) okay=FALSE;
    if (!FileFind("ONE.BIN",&d)) throw('File');
    Free(d.full_name);
    if (okay && OpenRootSelected(dv)) Bts(&bits,3+i);
  }
  bits|=OpenModes<<8;
  Cd(saved);
  BlkDevDel(bd);
  Free(ram);
  Free(saved);
  return bits;
}

OpenCases;
"Open calls %X %X %X %X %X DONE\n",
      open_state,open_callers,open_frames,open_blocks,OpenSectors;
