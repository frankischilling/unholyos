// Exercise Terry A. Davis's FileWrite and DirMk paths on two temporary
// RAM volumes. A raw directory write does not fill in the dot entries.
Bool MkStack(I64 m,Bool fat)
{
  I64 i,j=m%4,n=0,*bp=Fs->except_rbp,off;
  CHash *h;
  U8 *sites[14];
  if (m<16) {
    sites[n++]="BlkWrite";
    sites[n++]="DrvFATBlkClean";
    if (fat) sites[n++]="FAT32AllocClus";
    else sites[n++]="RedSeaAllocClus";
    sites[n++]="ClusAlloc";
  } else {
    if (m<20) {
      sites[n++]="Let2Drv";
      sites[n++]="BlkDevInit";
    }
    sites[n++]="BlkRead";
    if (fat) {
      sites[n++]="ClusBlkRead";
      sites[n++]="ClusRead";
      sites[n++]="FAT32FileFind";
    } else sites[n++]="RedSeaFileFind";
    sites[n++]="Name2DirClus";
    if (j<2) {
      if (fat) sites[n++]="FAT32FilesDel";
      else sites[n++]="RedSeaFilesDel";
    }
    if (j==3) sites[n++]="FileFind";
  }
  if (m<16 || j<2) {
    if (fat) sites[n++]="FAT32FileWrite";
    else sites[n++]="RedSeaFileWrite";
    if (j) sites[n++]="FileWrite";
  }
  if (j==2 || m==15) {
    if (fat) sites[n++]="FAT32MkDir";
    else sites[n++]="RedSeaMkDir";
  }
  if (j==3) sites[n++]="DirMk";
  sites[n++]="MkOne";
  sites[n++]="MakeDirectories";
  for (i=0;i<n && i<TASK_EXCEPT_CALLERS;i++) {
    if (!bp || !ChkPtr(bp) || bp[1]!=Fs->except_callers[i]) return FALSE;
    h=FunSegFind(bp[1],&off);
    if (!h || !ChkPtr(h) || !h->str || !ChkPtr(h->str) ||
        off<=0 || StrCmp(h->str,sites[i])) return FALSE;
    bp=*bp;
  }
  return TRUE;
}

I64 mk_switches[36]={
  8,12,16,28, 8,12,16,28, 8,12,16,28, 5,5,7,15, 3,3,3,3, 3,3,3,3,
  8,12,14,18, 8,12,16,28, 8,12,16,28
};
I64 mk_red[36]={
  16,17,18,19,20,21,22,31,40,41,42,43,0,0,0,0,0,0,0,0,0,0,0,0,
  44,45,46,47,48,49,50,51,52,53,54,55
};
I64 mk_fat[36]={
  7,8,9,10,11,12,13,17,21,23,25,27,0,0,0,0,0,0,0,0,0,0,0,0,
  28,29,30,32,33,34,35,36,37,38,39,40
};

Bool MkContents(CDrv *dv,Bool fat,U8 *name,I64 m,I64 c,U8 *buf)
{
  CDirEntry *head,*up,de;
  CFAT32DirEntry *slot=buf;
  I64 clus=mk_red[m],size=BLK_SIZE,attr=RS_ATTR_DIR|RS_ATTR_CONTIGUOUS;
  I64 below=Name2DirClus(dv,"/P"),parent=below,i,n=1;
  U8 *path=name;
  if (m==32) path="A:/Dir32";
  if (m==34) parent=dv->root_clus;
  if (fat) {
    attr=RS_ATTR_DIR;
    clus=mk_fat[m];
    size=0;
  }
  if (m==6 || m==7) {
    if (fat) n=3;
    else size=9*BLK_SIZE;
  }
  if (!FileFind(path,&de,FUF_JUST_DIRS)) return FALSE;
  Free(de.full_name);
  if (de.attr!=attr || de.clus!=clus || de.size!=size || StrCmp(de.name,name) ||
      !BlkRead(dv,buf,Clus2Blk(dv,clus),1)) return FALSE;
  if (fat) {
    if (m==6 && ClusNumNext(dv,below)!=16) return FALSE;
    if (m==26 && ClusNumNext(dv,16)!=31) return FALSE;
    for (i=1;i<n;i++)
      if (ClusNumNext(dv,clus+i-1)!=clus+i) return FALSE;
    if (ClusNumNext(dv,clus+n-1)!=INVALID_CLUS) return FALSE;
  }
  if (m%4<2)
    return c==clus && buf[127]==0x5A && buf[511]==0xA5;
  if (c!=1) return FALSE;
  if (fat) {
    if (slot[0].attr!=attr || slot[1].attr!=attr ||
        MemCmp(slot[0].name,".          ",11) || MemCmp(slot[1].name,"..         ",11) ||
        slot[0].clus_lo!=clus || slot[1].clus_lo!=parent ||
        slot[0].clus_hi || slot[1].clus_hi || slot[0].size || slot[1].size ||
        !slot[0].WrtDate || !slot[1].WrtDate) return FALSE;
    i=2*sizeof(CFAT32DirEntry);
  } else {
    head=buf-offset(CDirEntry.start);
    up=head(U8 *)+CDIR_SIZE;
    if (head->attr!=attr || up->attr!=attr || StrCmp(head->name,name) ||
        StrCmp(up->name,"..") || head->clus!=clus || up->clus!=parent ||
        head->size!=size || up->size || !head->datetime || !up->datetime)
      return FALSE;
    i=2*CDIR_SIZE;
  }
  for (;i<BLK_SIZE;i++) if (buf[i]) return FALSE;
  return !DirMk(name);
}

I64 MkOne(CDrv *dv,I64 m,Bool fat)
{
  U8 *name=MStrPrint("Dir%02d",m),*p="/P",*buf=CAlloc(BLK_SIZE);
  U8 let=dv->bd->first_drv_let;
  I64 j=m%4,k=m/4,pre=0,delta,s=dv->size,f=dv->bd->flags,rf=GetRFlags,rsp=GetRSP;
  I64 noreg c=-1,noreg ex=0,noreg chain=0,noreg stop=0,expect=mk_switches[m],bits=0;
  Bool (*mk)(CDrv *,U8 *,U8 *,I64),rest=FALSE,silent=Silent(TRUE),fail=12<=m<24;
  I64 (*w)(CDrv *,U8 *,U8 *,U8 *,I64,CDate,I64);
  CDoc *doc;
  if (fat) {
    mk=&FAT32MkDir;
    w=&FAT32FileWrite;
  } else {
    mk=&RedSeaMkDir;
    w=&RedSeaFileWrite;
  }
  buf[127]=0x5A;
  buf[511]=0xA5;
  if (k==1) pre=64;
  if (k==2 && !FileWrite(name,"Replace",7)) throw('Setup');
  if (k==3) dv->bd->flags|=BDF_READ_ONLY;
  if (k==4) dv->bd->first_drv_let='!';
  if (k==5) dv->size=0;
  if (k==6) DrvLock(dv);
  if (k==7) BreakLock;
  if (k==8) p="/";
  if (Fs==adam_task && (doc=DocPut))
    rest=!LBts(&doc->flags,DOCf_DONT_SWAP_OUT);
  CLI
  if (fail && Fs!=adam_task && !IsSingleUser) TaskWait(adam_task);
  if (fail && (Fs==adam_task || IsSingleUser)) expect--;
  delta=Fs->swap_cnter;
  try {
    switch (j) {
      case 0: c=(*w)(dv,p,name,buf,BLK_SIZE,Now,RS_ATTR_DIR);break;
      case 1: c=FileWrite(name,buf,BLK_SIZE,,RS_ATTR_DIR);break;
      case 2: c=(*mk)(dv,p,name,pre);break;
      case 3: c=DirMk(name,pre);break;
    }
  } catch {
    stop=Fs->swap_cnter;
    ex=Fs->except_ch;
    Fs->catch_except=TRUE;
    chain=MkStack(m,fat);
  }
  if (ex) delta=stop-delta;
  else delta=Fs->swap_cnter-delta;
  SetRFlags(rf);
  if (rest) LBtr(&doc->flags,DOCf_DONT_SWAP_OUT);
  dv->bd->first_drv_let=let;
  dv->size=s;
  dv->bd->flags=f;
  if (delta==expect) bits|=2;
  if (!fail && !ex || chain && (k==3 && ex=='BlkDev' || k!=3 && ex=='Drv'))
    bits|=4;
  if (!dv->owning_task && !dv->bd->owning_task && !dv->locked_flags &&
      !dv->bd->locked_flags && Bt(&Fs->task_flags,TASKf_BREAK_LOCKED)==(k==7) &&
      Fs->cur_dv==dv && !StrCmp(Fs->cur_dir,"/P") && GetRSP==rsp &&
      (dv->fat_blk_dirty&1)==(k==3)) bits|=8;
  if (k==7) BreakUnlock;
  if (dv->owning_task) DrvUnlock(dv);
  if (dv->fat_blk_dirty&1) {
    if (!BlkRead(dv,dv->cur_fat_blk,dv->fat1+dv->cur_fat_blk_num,1)) throw('Fat');
    dv->fat_blk_dirty&=~1;
  }
  if (fail) {
    if (c==-1 && !FileFind(name)) bits|=1;
  } else if (MkContents(dv,fat,name,m,c,buf)) bits|=1;
  Cd("A:/P");
  Free(name);
  Free(buf);
  Silent(silent);
  return bits;
}

I64 MkShort(CDrv *dv)
{
  I64 m,size,read_size,c,delta,rf=GetRFlags,bits=0;
  U8 *name="Short.BIN",*data,*buf;
  Bool silent=Silent(TRUE);
  for (m=0;m<4;m++) {
    size=11+(m&1)*BLK_SIZE;
    if (m&2) buf=MAlloc((1+(m&1))*BLK_SIZE);
    else buf=MAlloc(size);
    MemSet(buf,0x57,MSize(buf));
    CLI
    delta=Fs->swap_cnter;
    c=FileWrite(name,buf,size);
    delta=Fs->swap_cnter-delta;
    SetRFlags(rf);
    if (c && delta==12 && !dv->owning_task && !dv->bd->owning_task &&
        !dv->locked_flags && !dv->bd->locked_flags) Bts(&bits,m);
    data=FileRead(name,&read_size);
    if (data && read_size==size && !MemCmp(data,buf,size) && !data[size] &&
        (!(m&2) || data[size+1]==0x57)) Bts(&bits,m+4);
    Free(data);
    Free(buf);
    if (!Del(name)) throw('Short');
  }
  Silent(silent);
  return bits;
}

I64 MkExtent(CDrv *dv,Bool fat)
{
  I64 i,c,n,pre,expected,bits=0;
  CDirEntry de;
  U8 *name;
  for (i=0;i<3;i++) {
    pre=I64_MAX;
    expected=1;
    if (i==1) {
      pre=0x4000000000000040;
      if (fat) expected=3;
      else expected=9;
    }
    if (i==2) pre=-1;
    name=MStrPrint("Large%d",i);
    if (DirMk(name,pre) && FileFind(name,&de,FUF_JUST_DIRS)) {
      n=de.size/BLK_SIZE;
      if (fat) {
        c=de.clus;
        n=0;
        while (0<c<0x0FFFFFF8 && n<=expected) {
          n++;
          c=ClusNumNext(dv,c);
        }
        if (c!=INVALID_CLUS) n=0;
      }
      if (n==expected) Bts(&bits,i);
      Free(de.full_name);
    }
    Free(name);
  }
  return bits;
}

U0 MakeDirectories()
{
  CBlkDev *bd;
  CDrv *dv;
  U8 *saved=DirCur,*data=CAlloc(2048*BLK_SIZE);
  U0 (*fmt)(U8,Bool);
  I64 i,j,bits,contents[2],swaps[2],frames[2],state[2],writes[2],extents[2];
  fmt=&FAT32Fmt;
  if (DrvNextFreeLet('A')!='A') throw('Drive');
  bd=BlkDevNextFreeSlot('A',BDT_RAM);
  bd->max_blk=2047;
  bd->RAM_dsk=data;
  if (BlkDevAdd(bd,,FALSE,TRUE)!=1 || !Drv('A')) throw('RAM');
  dv=Fs->cur_dv;
  for (j=0;j<2;j++) {
    if (j) (*fmt)('A',TRUE);
    if (!DirMk("P",96) || !Cd("P")) throw('Setup');
    contents[j]=swaps[j]=frames[j]=state[j]=0;
    for (i=0;i<36;i++) {
      bits=MkOne(dv,i,j);
      if (bits&1) Bts(&contents[j],i);
      if (bits&2) Bts(&swaps[j],i);
      if (bits&4) Bts(&frames[j],i);
      if (bits&8) Bts(&state[j],i);
    }
    writes[j]=MkShort(dv);
    extents[j]=MkExtent(dv,j);
    Cd("/");
  }
  Cd(saved);
  BlkDevDel(bd);
  Free(saved);
  Free(data);
  "Directory writes %X %X %X %X\n",contents[0],contents[1],swaps[0],swaps[1];
  "Make frames %X %X %X %X\n",frames[0],frames[1],state[0],state[1];
  "Short writes %X %X\n",writes[0],writes[1];
  "Large counts %X %X DONE\n",extents[0],extents[1];
}

MakeDirectories;
