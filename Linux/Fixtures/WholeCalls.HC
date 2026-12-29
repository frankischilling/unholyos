// Run the calls in DskFile.HC and DskCopy.HC on separate RAM disks.
// Keep each public entry on the stack until the original throw reaches us.
I64 whole_state[2],whole_callers[2],whole_frames[2];

Bool WholeSite(U8 *pc,U8 *name)
{
  I64 off;
  CHash *sym;
  if (!pc || !name) return FALSE;
  sym=FunSegFind(pc,&off);
  return sym && ChkPtr(sym) && sym->str && ChkPtr(sym->str) &&
        off>0 && !StrCmp(sym->str,name);
}

Bool WholeStack(CDrv *dv,I64 m,Bool fat)
{
  I64 i,*bp=Fs->except_rbp;
  for (i=0;i<TASK_EXCEPT_CALLERS;i++) {
    if (!bp || !ChkPtr(bp) || bp[1]!=Fs->except_callers[i]) return FALSE;
    if (WholeSite(bp[1],"WholeTry")) {
      bp=*bp;
      return bp && ChkPtr(bp) && bp[2]==dv && bp[3]==m && bp[4]==fat &&
            i+1<TASK_EXCEPT_CALLERS && bp[1]==Fs->except_callers[i+1] &&
            WholeSite(bp[1],"WholeCases");
    }
    bp=*bp;
  }
  return FALSE;
}

Bool WholeCallers(I64 m,Bool fat)
{
  U8 **p=Fs->except_callers,*name;
  if (m<=2 || m==15 || m==20 || m==24) {
    if (!WholeSite(*p++,"Let2Drv")) return FALSE;
    if (m!=2 && m!=20)
      if (!WholeSite(*p++,"DirContextNew")) return FALSE;
  } else if (3<=m<=6) {
    if (!WholeSite(*p++,"ExpandBuf")) return FALSE;
  } else {
    if (m<21 && !WholeSite(*p++,"BlkWrite")) return FALSE;
    if (m==8 || m==11 || m==14 || m==17) {
      if (fat) name="FAT32FilesDel"; else name="RedSeaFilesDel";
      if (!WholeSite(*p++,name)) return FALSE;
      if (m==11 && !WholeSite(*p++,"Del")) return FALSE;
    } else if (m==9 || m==12 || m==18) {
      if (fat) name="FAT32DirNew"; else name="RedSeaDirNew";
      if (!WholeSite(*p++,name)) return FALSE;
      if (m==12 && !WholeSite(*p++,"DirNew")) return FALSE;
    } else {
      if (m<21 && !WholeSite(*p++,"DrvFATBlkClean")) return FALSE;
      if (!fat) name="RedSeaAllocClus";
      else if (m==19 || m==23) name="FAT32AllocContiguousClus";
      else name="FAT32AllocClus";
      if (!WholeSite(*p++,name) || !WholeSite(*p++,"ClusAlloc")) return FALSE;
      if (m>=25) {
        if (fat) name="FAT32DirNew"; else name="RedSeaDirNew";
        if (!WholeSite(*p++,name)) return FALSE;
        if (m>=27 && !WholeSite(*p++,"DirNew")) return FALSE;
      }
    }
    if (m<10 || 13<=m<=26) {
      if (fat) name="FAT32FileWrite"; else name="RedSeaFileWrite";
      if (!WholeSite(*p++,name)) return FALSE;
    }
  }
  switch (m) {
    case 0: case 3...6:
      if (!WholeSite(*p++,"FileRead")) return FALSE;
      break;
    case 2: case 10: case 11: case 20: case 29: case 30:
      if (!WholeSite(*p++,"FOpen")) return FALSE;
      break;
    case 12: case 27: case 28:
      if (!WholeSite(*p++,"FClose")) return FALSE;
      break;
    case 16...18: case 22: break;
    default:
      if (!WholeSite(*p++,"FileWrite")) return FALSE;
  }
  if (m==4 || m==5 || m==14 || m==15)
    if (!WholeSite(*p++,"CopySingleZ")) return FALSE;
  if (m==2 || m==4 || 10<=m<=12 || m==14 || m==20)
    if (!WholeSite(*p++,"CopySingle")) return FALSE;
  return WholeSite(*p++,"WholeTry") && WholeSite(*p,"WholeCases");
}

// Leave two free FAT slots or one RedSea entry at the end of TEST.
// The last allocation is for the directory itself.
U8 *WholeFill(CDrv *dv,I64 m,Bool fat,U8 *data)
{
  I64 i,n=5,clusters=1020;
  U8 *name;
  if (fat) {
    n++;
    clusters=972;
  }
  if (!DirMk("TEST") || !Cd("TEST")) throw('Dir');
  for (i=0;i<n;i++) {
    name=MStrPrint("Ab%d.Txt",i);
    if (!FileWrite(name,data,0)) throw('File');
    Free(name);
  }
  if (m>=29) clusters--;
  if (ClusAlloc(dv,,clusters,TRUE)!=4) throw('File');
  if (m&1) return "New.BIN.C";
  return "LongNameOver14.BIN.C";
}

Bool WholeEnd(CDrv *dv,I64 m,Bool fat,U8 *name)
{
  U8 *ram=dv->bd->RAM_dsk,*path=FileNameAbs(name),*slots;
  Bool ok=!HashFind(path,adam_task->hash_table,HTT_FILE);
  Free(path);
  if (!ok || StrCmp(Fs->cur_dir,"/TEST")) return FALSE;
  if (!fat)
    return ram[BLK_SIZE]==0xFB && !FileFind(name);
  slots=ram+51*BLK_SIZE+14*32;
  if (m&1) return slots[0]==0x41 && slots[32]=='N' && FileFind(name);
  return slots[0]==0xE5 && slots[32]==0xE5 && !FileFind(name);
}

U0 WholeTry(CDrv *dv,I64 m,Bool fat)
{
  I64 noreg err=0,flags=dv->bd->flags,code='BlkDev';
  U8 *src="Source.BIN",*dest="Out.BIN",*bad="?:/No.BIN",*data=CAlloc(1048576);
  CArcCompress *arc=data;
  I64 (*write)(CDrv *,U8 *,U8 *,U8 *,I64,CDate,I64);
  Bool (*z)(U8 *,U8 *);
  U0 (*clean)(CDrv *,I64);
  Bool old=Silent(TRUE);
  clean=&DrvFATBlkClean;
  z=&CopySingleZ;
  if (fat) write=&FAT32FileWrite; else write=&RedSeaFileWrite;
  if (m>=3 && m<=6) {
    arc->compressed_size=sizeof(CArcCompress);
    arc->compression_type=255;
    if (!(*write)(dv,Fs->cur_dir,"Bad.BIN.Z",data,sizeof(CArcCompress),Now,RS_ATTR_COMPRESSED)) throw('File');
  }
  if (m>=25) dest=WholeFill(dv,m,fat,data);
  else if (m>=7) {
    if (!FileWrite(src,data,BLK_SIZE)) throw('File');
    if (!FileWrite("Old.BIN",data,BLK_SIZE)) throw('File');
    if (!FileWrite("Old.BIN.Z",data,BLK_SIZE)) throw('File');
    if (!FileWrite("Empty.BIN",data,0)) throw('File');
    if (m<21) dv->bd->flags=(flags|BDF_READ_ONLY)&~BDF_READ_ONLY_OVERRIDE;
  }
  if (m<3 || m==15 || m>=20) code='Drv';
  if (3<=m<=6) code='Compress';
  try {
    switch (m) {
      case 0: Free(FileRead(bad)); break;
      case 1: FileWrite(bad,data,1); break;
      case 2: CopySingle(bad,dest); break;
      case 3: Free(FileRead("Bad.BIN.Z")); break;
      case 4: CopySingle("Bad.BIN.Z",dest); break;
      case 5: (*z)("Bad.BIN.Z",dest); break;
      case 6: Free(FileRead("Bad.BIN")); break;
      case 7: FileWrite(dest,data,BLK_SIZE); break;
      case 8: FileWrite("Old.BIN",data,1); break;
      case 9: FileWrite(dest,data,0); break;
      case 10: CopySingle(src,dest); break;
      case 11: CopySingle(src,"Old.BIN"); break;
      case 12: CopySingle("Empty.BIN",dest); break;
      case 13: FileWrite("Other.BIN.Z",data,BLK_SIZE); break;
      case 14: CopySingle(src,"Old.BIN.Z"); break;
      case 15: (*z)(src,bad); break;
      case 16: (*write)(dv,Fs->cur_dir,dest,data,1,Now,0); break;
      case 17: (*write)(dv,Fs->cur_dir,"Old.BIN",data,1,Now,0); break;
      case 18: (*write)(dv,Fs->cur_dir,dest,data,0,Now,0); break;
      case 19: FileWrite("New.BIN.C",data,1); break;
      case 20: CopySingle(src,bad); break;
      case 21: FileWrite(dest,data,1048576); break;
      case 22: (*write)(dv,Fs->cur_dir,dest,data,1048576,Now,0); break;
      case 23: FileWrite("New.BIN.C",data,1048576); break;
      case 24: FileWrite("?:/X.Y.Z",data,123); break;
      case 25: case 26: FileWrite(dest,data,0,,RS_ATTR_RESIDENT); break;
      case 27: case 28: FClose(FOpen(dest,"w")); break;
      case 29: case 30: FClose(FOpen(dest,"wc",1)); break;
    }
  } catch {
    err=Fs->except_ch;
    Fs->catch_except=TRUE;
    if (WholeCallers(m,fat)) {
      Bts(&whole_callers[fat],m);
      if (WholeStack(dv,m,fat)) Bts(&whole_frames[fat],m);
    }
  }
  dv->bd->flags=flags;
  Silent(old);
  if (err==code && !dv->owning_task && !dv->bd->owning_task &&
        Fs->cur_dv==dv && ((m<25 && !StrCmp(Fs->cur_dir,"/")) ||
        (m>=25 && WholeEnd(dv,m,fat,dest))))
    Bts(&whole_state[fat],m);
  if (dv->fat_blk_dirty&1) (*clean)(dv,3);
  Free(data);
}

U0 WholeCases()
{
  I64 i,j,letter=DrvNextFreeLet('A');
  CBlkDev *bd;
  U0 (*fmt)(U8,Bool);
  U8 *saved=DirCur,*ram;
  fmt=&FAT32Fmt;
  for (j=0;j<2;j++) {
    whole_state[j]=whole_callers[j]=whole_frames[j]=0;
    for (i=0;i<31;i++) {
      bd=BlkDevNextFreeSlot(letter,BDT_RAM);
      bd->max_blk=1023;
      bd->RAM_dsk=CAlloc(1024*BLK_SIZE);
      if (BlkDevAdd(bd,,FALSE,TRUE)!=1 || !Drv(letter)) throw('Drv');
      ram=bd->RAM_dsk;
      if (j) (*fmt)(letter,TRUE);
      WholeTry(Fs->cur_dv,i,j);
      Cd(saved);
      BlkDevDel(bd);
      Free(ram);
    }
  }
  Free(saved);
}
WholeCases;
"Whole calls %X %X %X %X %X %X DONE\n",whole_state[0],whole_state[1],
      whole_callers[0],whole_callers[1],whole_frames[0],whole_frames[1];
