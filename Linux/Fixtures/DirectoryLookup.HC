// Terry A. Davis's DskFind.HC, DskDirContext.HC, DskStrB.HC and DskDirB.HC.
// Check the saved callers inside catch, before the throw stack is reused.
U8 *lookup_red[28]={
  "BlkRead RedSeaFileFind",
  "BlkRead RedSeaFileFind Name2DirClus",
  "BlkRead RedSeaFileFind Name2ParentDirClus",
  "BlkRead RedSeaFileFind RedSeaCd",
  "BlkRead RedSeaFileFind RedSeaCd Cd",
  "BlkRead RedSeaFileFind FileFind",
  "BlkRead RedSeaFileFind RedSeaCd Cd DirContextNew FileFind",
  "BlkRead RedSeaFileFind RedSeaCd Cd DirContextNew",
  "",
  "Name2DirClus",
  "Name2ParentDirClus",
  "",
  "",
  "DrvChk RedSeaFileFind",
  "DrvChk Name2DirClus",
  "Let2Drv BlkDevInit BlkRead RedSeaFileFind",
  "Let2Drv BlkDevInit BlkRead RedSeaFileFind Name2DirClus",
  "Let2Drv BlkDevInit BlkRead RedSeaFileFind RedSeaCd Cd",
  "Let2Drv BlkDevInit BlkRead RedSeaFileFind FileFind",
  "RedSeaFileFind",
  "Let2Drv Cd",
  "BlkRead RedSeaFileFind RedSeaCd Cd DirContextNew IsDir",
  "BlkRead RedSeaFileFind RedSeaCd Cd DirContextNew FileFind FilesFind",
  "BlkRead RedSeaFileFind RedSeaCd Cd DirContextNew FilesFind",
  "BlkRead RedSeaFileFind RedSeaCd Cd DirContextNew FilesFind",
  "BlkRead RedSeaFileFind RedSeaCd Cd DirContextNew FilesFind",
  "BlkRead RedSeaFileFind RedSeaCd Cd DirContextNew FileRead",
  "BlkRead RedSeaFileFind FileFind FOpen"
};

U8 *lookup_fat[28]={
  "BlkRead ClusBlkRead ClusRead FAT32FileFind",
  "BlkRead ClusBlkRead ClusRead FAT32FileFind Name2DirClus",
  "BlkRead ClusBlkRead ClusRead FAT32FileFind Name2ParentDirClus",
  "BlkRead ClusBlkRead ClusRead FAT32FileFind FAT32Cd",
  "BlkRead ClusBlkRead ClusRead FAT32FileFind FAT32Cd Cd",
  "BlkRead ClusBlkRead ClusRead FAT32FileFind FileFind",
  "BlkRead ClusBlkRead ClusRead FAT32FileFind FAT32Cd Cd DirContextNew FileFind",
  "BlkRead ClusBlkRead ClusRead FAT32FileFind FAT32Cd Cd DirContextNew",
  "",
  "Name2DirClus",
  "Name2ParentDirClus",
  "",
  "",
  "DrvChk FAT32FileFind",
  "DrvChk Name2DirClus",
  "Let2Drv BlkDevInit BlkRead ClusBlkRead ClusRead FAT32FileFind",
  "Let2Drv BlkDevInit BlkRead ClusBlkRead ClusRead FAT32FileFind Name2DirClus",
  "Let2Drv BlkDevInit BlkRead ClusBlkRead ClusRead FAT32FileFind FAT32Cd Cd",
  "Let2Drv BlkDevInit BlkRead ClusBlkRead ClusRead FAT32FileFind FileFind",
  "FAT32FileFind",
  "Let2Drv Cd",
  "BlkRead ClusBlkRead ClusRead FAT32FileFind FAT32Cd Cd DirContextNew IsDir",
  "BlkRead ClusBlkRead ClusRead FAT32FileFind FAT32Cd Cd DirContextNew FileFind FilesFind",
  "BlkRead ClusBlkRead ClusRead FAT32FileFind FAT32Cd Cd DirContextNew FilesFind",
  "BlkRead ClusBlkRead ClusRead FAT32FileFind FAT32Cd Cd DirContextNew FilesFind",
  "BlkRead ClusBlkRead ClusRead FAT32FileFind FAT32Cd Cd DirContextNew FilesFind",
  "BlkRead ClusBlkRead ClusRead FAT32FileFind FAT32Cd Cd DirContextNew FileRead",
  "BlkRead ClusBlkRead ClusRead FAT32FileFind FileFind FOpen"
};

I64 lookup_result[44]={
  1,3,3,1,1,1,1,1,2,2,1,0,0,0,1,0,
  -1,-1,-1,-1,-1,-1,-1,-1,2,-1,-1,0,0,-1,-1,-1,-1,-1,-1,-1,-1,
  -1,-1,-1,-1,-1,-1,-1
};

I64 lookup_swaps[44]={
  2,2,2,2,4,4,8,4,2,2,30,60,4,16,8,2,
  2,2,2,2,4,4,4,4,2,2,2,2,2,0,0,2,2,4,4,0,0,
  4,4,4,4,4,4,4
};

Bool LookupChain(I64 m,Bool fat)
{
  I64 i,n,off,*bp=Fs->except_rbp;
  U8 *names;
  CHash *h;
  if (fat) names=lookup_fat[m-16];
  else names=lookup_red[m-16];
  for (i=0;i<TASK_EXCEPT_CALLERS;i++) {
    if (!bp || !ChkPtr(bp) || bp[1]!=Fs->except_callers[i]) return FALSE;
    h=FunSegFind(bp[1],&off);
    if (!h || !ChkPtr(h) || !h->str || !ChkPtr(h->str) || off<=0) return FALSE;
    if (!*names) return !StrCmp(h->str,"LookupOne");
    n=StrLen(h->str);
    if (!n || StrNCmp(names,h->str,n) || names[n] && names[n]!=' ') return FALSE;
    names+=n;
    if (*names) names++;
    bp=*bp;
  }
  return TRUE;
}

I64 LookupOne(CDrv *dv,I64 m,Bool fat)
{
  I64 size=dv->size,root=dv->root_clus,drive=dv->dv_signature,type=dv->fs_type;
  I64 u,rf=GetRFlags,rsp=GetRSP,noreg res=-1,noreg exc=0,noreg chain=0,n=0;
  I64 noreg stop=0;
  U8 let=dv->bd->first_drv_let,*name="Alpha",*path="/";
  Bool ok;
  CDirEntry d;
  CDirContext *dirc=NULL;
  Bool (*find)(CDrv *,I64,U8 *,CDirEntry *,I64),(*cd)(U8 *,I64);
  I64 (*clus)(CDrv *,U8 *),(*parent)(CDrv *,U8 *);
  Bool silent=Silent(TRUE);
  I64 yields=lookup_swaps[m];
  CDoc *doc;
  Bool restore=FALSE;
  clus=&Name2DirClus;
  parent=&Name2ParentDirClus;
  if (fat) { find=&FAT32FileFind;cd=&FAT32Cd; }
  else { find=&RedSeaFileFind;cd=&RedSeaCd; }
  MemSet(&d,0,sizeof(CDirEntry));
  if (16<=m<=23 || 37<=m<=43) dv->size=0;
  if (24<=m<=28) dv->fs_type=0;
  if (m==29 || m==30) dv->dv_signature=0;
  if (31<=m<=34) dv->bd->first_drv_let='!';
  if (Fs==adam_task && (doc=DocPut))
    restore=!LBts(&doc->flags,DOCf_DONT_SWAP_OUT);
  CLI
  if (lookup_result[m]<0 && Fs!=adam_task && !IsSingleUser) {
    TaskWait(adam_task);
    yields++;
  }
  u=Fs->swap_cnter;
  try {
    switch (m) {
      case 0: case 16: case 29: case 31: res=(*find)(dv,root,name,&d,0);break;
      case 1: case 17: case 25: case 30: case 32: res=(*clus)(dv,"/Alpha");break;
      case 2: case 18: case 26: res=(*parent)(dv,"/Alpha/Beta");break;
      case 3: case 19: res=(*cd)(name,root);break;
      case 4: case 20: case 27: case 33: res=Cd("Alpha");break;
      case 5: case 21: case 34: res=FileFind(name,&d,FUF_JUST_DIRS);break;
      case 6: case 22: case 28: res=FileFind("A:/Alpha/Gamma.TXT",&d);break;
      case 7: case 23: dirc=DirContextNew("Alpha/Test");res=!!dirc;break;
      case 8: case 24: res=(*clus)(dv,"/");break;
      case 9: res=(*parent)(dv,"/Alpha/");break;
      case 10: res=FileFind("A:/Alpha/Beta/Root.TXT",&d,FUF_SCAN_PARENTS);break;
      case 11: res=FileFind("A:/Alpha/Beta/Bad.BIN",&d,FUF_SCAN_PARENTS|FUF_Z_OR_NOT_Z);break;
      case 12: res=FileFind("A:/Missing.TXT",&d);break;
      case 13: res=FileFind("A:/Alpha/Missing.TXT",&d,FUF_Z_OR_NOT_Z);break;
      case 14: res=Cd("Alpha/Beta");break;
      case 15: res=(*find)(dv,root,"Missing",&d,0);break;
      case 35: res=(*find)(dv,root,"Missing",&d,0x4000000000000);break;
      case 36: res=Cd("!:/");break;
      case 37: res=IsDir("A:/Alpha");break;
      case 38: res=!!FilesFind("A:/Alpha/Root",FUF_SINGLE);break;
      case 39: res=!!FilesFind("A:/Alpha/*");break;
      case 40: res=!!FilesFind("A:/Alpha");break;
      case 41: res=!!FilesFind("A:/Alpha/Gamma.*",FUF_RECURSE);break;
      case 42: res=!!FileRead("A:/Alpha/Gamma.TXT");break;
      case 43: res=!!FOpen("A:/Root.TXT","r");break;
    }
  } catch {
    stop=Fs->swap_cnter;
    Fs->catch_except=TRUE;
    exc=Fs->except_ch;
    if (m>=16) chain=LookupChain(m,fat);
  }
  if (exc) u=stop-u;
  else u=Fs->swap_cnter-u;
  SetRFlags(rf);
  if (restore) LBtr(&doc->flags,DOCf_DONT_SWAP_OUT);
  dv->size=size;
  dv->fs_type=type;
  dv->dv_signature=drive;
  dv->bd->first_drv_let=let;
  if (m==4 || m==7) path="/Alpha";
  if (m==14) path="/Alpha/Beta";
  ok=rsp==GetRSP && res==lookup_result[m] && Fs->cur_dv==dv &&
     !StrCmp(Fs->cur_dir,path) && !dv->owning_task && !dv->bd->owning_task &&
     !dv->locked_flags && !dv->bd->locked_flags;
  if (!m || m==5) ok=ok && d.clus==3 && !StrCmp(d.name,"Alpha");
  if (m==5) ok=ok && d.full_name && !StrCmp(d.full_name,"A:/Alpha");
  if (m==6) ok=ok && d.size==4 && d.full_name && !StrCmp(d.full_name,"A:/Alpha/Gamma.TXT");
  if (m==7) ok=ok && dirc && !StrCmp(dirc->mask,"Test");
  if (m==10) ok=ok && d.size==4 && d.full_name && !StrCmp(d.full_name,"A:/Root.TXT");
  if (ok) n|=1;
  if (u==yields) n|=2;
  if (lookup_result[m]<0) {
    if ((m==35 && exc=='FUF' || m!=35 && exc=='Drv') && chain) n|=4;
  } else if (!exc) n|=4;
  Free(d.full_name);
  if (dirc) DirContextDel(dirc);
  Cd("A:/");
  Silent(silent);
  return n;
}

I64 LookupSectors(CDrv *dv,Bool fat)
{
  I64 i,c,blk,size=dv->size,bits=0,bytes=BLK_SIZE*dv->spc;
  U8 *data;
  CDirEntry de,*p;
  CFAT32DirEntry *slot;
  Bool (*find)(CDrv *,I64,U8 *,CDirEntry *,I64);
  if (fat) find=&FAT32FileFind;
  else {
    find=&RedSeaFileFind;
    bytes=BLK_SIZE;
  }
  // The second cluster contains the only live file entry.
  data=CAlloc(2*bytes);
  if (fat) {
    slot=data;
    for (i=0;i<bytes/sizeof(CFAT32DirEntry);i++) *slot[i].name=0xE5;
    slot=data+bytes;
    MemCpy(slot->name,"CHECK   TXT",11);
    slot->clus_lo=0x248;
    slot->clus_hi=0xF071;
    slot->size=73;
  } else {
    p=data-offset(CDirEntry.start);
    p->size=bytes*2;
    p->attr=RS_ATTR_DIR;
    for (i=0;i<bytes/CDIR_SIZE;i++) {
      StrCpy(p->name,"CHECK.TXT");
      if (i) p->attr=RS_ATTR_DELETED;
      p(U8 *)+=CDIR_SIZE;
    }
    StrCpy(p->name,"CHECK.TXT");
    p->clus=0xF0710248;
    p->size=73;
  }
  if (FileWrite("List.BIN",data,bytes*2) && FileFind("List.BIN",&de) && de.size==bytes*2) {
    c=de.clus;
    Free(de.full_name);
    blk=Clus2Blk(dv,c);
    if ((*find)(dv,c,"CHECK.TXT",&de,0) && de.clus==0xF0710248 &&
        de.size==73 && !de.full_name && !StrCmp(de.name,"CHECK.TXT"))
      bits|=1;
    MemSet(&de,0x55,sizeof(CDirEntry));
    if (!(*find)(dv,c,"CHECK.TXT",&de,FUF_JUST_DIRS) &&
        !de.clus && !de.size && !*de.name && !de.full_name)
      bits|=2;
    if (DrvLock(dv)) {
      if ((*find)(dv,c,"CHECK.TXT",&de,FUF_JUST_FILES) && dv->owning_task==Fs)
        bits|=4;
      DrvUnlock(dv);
    }
    dv->size=blk-dv->drv_offset+bytes/BLK_SIZE;
    try {
      (*find)(dv,c,"CHECK.TXT",&de,0);
    } catch {
      Fs->catch_except=TRUE;
      if (Fs->except_ch=='Drv' && !dv->owning_task && !dv->bd->owning_task)
        bits|=8;
    }
    dv->size=size;
    if ((*find)(dv,c,"CHECK.TXT",&de,0) && de.size==73) bits|=16;
    Del("List.BIN",,,FALSE);
  }
  if (Cd("/Alpha/Beta") && Cd(Fs->cur_dir) && !StrCmp(Fs->cur_dir,"/Alpha/Beta")) bits|=32;
  Cd("/");
  Free(data);
  return bits;
}

U0 DirectoryLookup()
{
  CBlkDev *bd;
  CDrv *dv;
  U8 *saved=DirCur,*data=CAlloc(2048*BLK_SIZE);
  U0 (*fmt)(U8,Bool);
  I64 i,j,n,state[2],swaps[2],frames[2],sectors[2];
  Bool old=Silent(TRUE);
  fmt=&FAT32Fmt;
  if (DrvNextFreeLet('A')!='A') throw('Drive');
  bd=BlkDevNextFreeSlot('A',BDT_RAM);
  bd->max_blk=2047;
  bd->RAM_dsk=data;
  if (BlkDevAdd(bd,,FALSE,TRUE)!=1 || !Drv('A')) throw('RAM');
  dv=Fs->cur_dv;
  for (j=0;j<2;j++) {
    state[j]=swaps[j]=frames[j]=0;
    if (j) (*fmt)('A',TRUE);
    DirMk("Alpha");
    DirMk("Alpha/Beta");
    FileWrite("Root.TXT","Root",4);
    FileWrite("Alpha/Gamma.TXT","File",4);
    for (i=0;i<44;i++) {
      n=LookupOne(dv,i,j);
      if (n&1) Bts(&state[j],i);
      if (n&2) Bts(&swaps[j],i);
      if (n&4) Bts(&frames[j],i);
    }
    sectors[j]=LookupSectors(dv,j);
  }
  Cd(saved);
  BlkDevDel(bd);
  Free(saved);
  Free(data);
  Silent(old);
  "Directory lookup %X %X %X %X\n",state[0],state[1],swaps[0],swaps[1];
  "Lookup calls %X %X %X %X DONE\n",frames[0],frames[1],sectors[0],sectors[1];
}
DirectoryLookup;
