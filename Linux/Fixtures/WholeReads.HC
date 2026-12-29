// Terry A. Davis's Kernel/BlkDev/DskFile.HC, FileSysRedSea.HC,
// FileSysFAT.HC and DskClus.HC. Read the saved stack while it is live.
Bool ReadStack(I64 m,Bool fat)
{
  I64 i,n=0,off,*bp=Fs->except_rbp;
  U8 *sites[12],*find,*read,*cd;
  CHash *h;
  Bool payload=m==19 || m==20 || m==27 || m==28;
  if (fat) {
    find="FAT32FileFind";
    read="FAT32FileRead";
    cd="FAT32Cd";
  } else {
    find="RedSeaFileFind";
    read="RedSeaFileRead";
    cd="RedSeaCd";
  }
  if (m==8) {
    sites[n++]="DrvChk";
    sites[n++]=read;
  } else {
    if (m==11 || m==12 || m==23) {
      sites[n++]="Let2Drv";
      sites[n++]="BlkDevInit";
    }
    if (m!=6) sites[n++]="BlkRead";
    if (fat) {
      sites[n++]="ClusBlkRead";
      if (!payload) sites[n++]="ClusRead";
    }
    if (!payload) sites[n++]=find;
    if (m==14 || m==18 || 39<=m<=42) {
      sites[n++]=cd;
      sites[n++]="Cd";
      if (m<39) sites[n++]="DirContextNew";
      else sites[n++]="DirContextDel";
      if (m==40) sites[n++]="FileFind";
      else if (m==41) sites[n++]="FileWrite";
      else if (m==42) sites[n++]="IsDir";
      else sites[n++]="FileRead";
    } else if (m==43) {
      sites[n++]="FileFind";
      sites[n++]="CopySingleZ";
    } else {
      if (m==13 || m==23) sites[n++]="Name2DirClus";
      sites[n++]=read;
      if (m==10 || m==12 || m==16 || m==17 || m==20 || m==28 || m==30 || m>=44)
        sites[n++]="FileRead";
      if (m==44) sites[n++]="DocRead";
    }
  }
  sites[n++]="WholeReadOne";
  sites[n++]="WholeReads";
  for (i=0;i<n && i<TASK_EXCEPT_CALLERS;i++) {
    if (!bp || !ChkPtr(bp) || bp[1]!=Fs->except_callers[i]) return FALSE;
    h=FunSegFind(bp[1],&off);
    if (!h || !ChkPtr(h) || !h->str || !ChkPtr(h->str) || off<=0 ||
        StrCmp(h->str,sites[i])) return FALSE;
    bp=*bp;
  }
  return TRUE;
}

I64 read_switches[46]={
  2,2,2,2,2,2,2,0,0,2,2,2,2,2,4,2,
  2,2,4,2,2,2,2,2,2,2,2,2,2,32,2,4,
  4,2,6,44,44,4,24,10,12,8,8,4,2,2
};

Bool ReadBytes(I64 m,Bool fat,U8 *data,I64 size,I64 attr)
{
  I64 expected=0;
  U8 *text;
  switch (m) {
    case 0: case 21: case 22: case 29: case 37: case 38: text="Root";break;
    case 1: case 34: text="File";break;
    case 3: case 26: case 33: text="";break;
    case 4:
      return data && size==513 && !data[size] && data[0]=='Q' && data[511]=='Q' &&
             data[512]=='N' && attr==(!fat)*RS_ATTR_CONTIGUOUS;
    case 32: case 35:
      text="Unzip";
      expected=RS_ATTR_COMPRESSED;
      break;
    case 2: case 5...7: case 9: case 11: case 13: case 15: case 19:
    case 23...25: case 27: case 31: case 36:
      return !data && !size && !attr;
    default:
      return !data && size==777 && attr==888;
  }
  if (!fat) expected|=RS_ATTR_CONTIGUOUS;
  return data && size==StrLen(text) && attr==expected && !MemCmp(data,text,size+1);
}

I64 WholeReadOne(CDrv *dv,I64 m,Bool fat)
{
  I64 size=dv->size,drive=dv->dv_signature,type=dv->fs_type;
  I64 u,rf=GetRFlags,noreg exc=0,noreg stop=0,rsp=GetRSP,sz=777,attr=888;
  U8 let=dv->bd->first_drv_let,*data=NULL,*n="Root.TXT",*path="/";
  I64 noreg chain=FALSE,yields=read_switches[m],bits=0;
  Bool fail=(m==6 && fat || 8<=m<=30 && m!=21 && m!=22 && m!=26 && m!=29 || m>=39);
  Bool restore=FALSE;
  CDoc *doc;
  CDirEntry d;
  U8 *(*read)(CDrv *,U8 *,U8 *,I64 *,I64 *);
  Bool silent=Silent(TRUE),(*copy)(U8 *,U8 *);
  copy=&CopySingleZ;
  if (fat) read=&FAT32FileRead;
  else read=&RedSeaFileRead;
  if (m==1 || m==13 || m==14 || m==23) {
    path="/Alpha";
    n="Gamma.TXT";
  }
  if (m==2) n="NoFile.TXT";
  if (m==3 || m==26) n="Zero.BIN";
  if (m==4 || m==19 || m==20 || m==27 || m==28) n="Data.BIN";
  if (m==5) n="ThisNameIsCertainlyMuchTooLong.TXT";
  if (m==6) path="/Other";
  if (m==7) dv->fs_type=0;
  if (m==8) dv->dv_signature=0;
  if (m==9 || m==10 || 13<=m<=18 || m==24 || m==25 || m==30) dv->size=0;
  if (m==11 || m==12 || m==23) dv->bd->first_drv_let='!';
  if (m==19 || m==20 || m==27 || m==28) {
    if (!FileFind(n,&d)) throw('Setup');
    Free(d.full_name);
    dv->size=Clus2Blk(dv,d.clus)+1;
  }
  if (39<=m<=42) {
    if (!FileFind("Alpha",&d) || !Cd("Alpha/Beta")) throw('Setup');
    Free(d.full_name);
    dv->size=Clus2Blk(dv,d.clus);
  }
  if (43<=m<=45) dv->size=0;
  if (m==15 || m==16 || m==21 || m==22 || m==25 || m==26 || m==27 || m==28) DrvLock(dv);
  if (Fs==adam_task && (doc=DocPut))
    restore=!LBts(&doc->flags,DOCf_DONT_SWAP_OUT);
  CLI
  // AdamLog waits for Adam before it queues the exception message.
  // Finish any previous job outside the switch count.
  if (fail && Fs!=adam_task && !IsSingleUser) {
    TaskWait(adam_task);
    yields++;
  }
  u=Fs->swap_cnter;
  try {
    switch (m) {
      case 10: case 12: case 16: case 22: data=FileRead("A:/Root.TXT",&sz,&attr);break;
      case 14: data=FileRead("A:/Alpha/Gamma.TXT",&sz,&attr);break;
      case 17: data=FileRead("A:/Missing.TXT",&sz,&attr);break;
      case 18: case 29: data=FileRead("A:/Alpha/Beta/Root.TXT",&sz,&attr);break;
      case 20: case 28: data=FileRead("A:/Data.BIN",&sz,&attr);break;
      case 24: case 25: data=(*read)(dv,path,"NoFile.TXT",&sz,&attr);break;
      case 30: data=FileRead("A:/Root.TXT");break;
      case 31: data=FileRead("A:/Absent.BIN",&sz,&attr);break;
      case 32: data=FileRead("A:/Zip.BIN",&sz,&attr);break;
      case 33: data=FileRead("A:/Zero.BIN",&sz,&attr);break;
      case 34: data=FileRead("A:/Alpha/Gamma.TXT",&sz,&attr);break;
      case 35: data=FileRead("A:/Alpha/Beta/Zip.BIN",&sz,&attr);break;
      case 36: data=FileRead("A:/Alpha/Beta/NoFile",&sz,&attr);break;
      case 37: data=FileRead("A:/Root.TXT.Z",&sz,&attr);break;
      case 38: data=FileRead("A:/Alpha/Root.TXT.Z",&sz,&attr);break;
      case 39: data=FileRead("A:/Zero.BIN",&sz,&attr);break;
      case 40: FileFind("A:/Zero.BIN");break;
      case 41: FileWrite("A:/Bad*Name",NULL,0);break;
      case 42: IsDir("A:/");break;
      case 43: (*copy)("A:/Root.TXT","A:/Other.TXT");break;
      case 44: DocDel(DocRead("A:/Root.TXT"));break;
      case 45: data=FileRead("A:/No.TXT",&sz,&attr);break;
      default: data=(*read)(dv,path,n,&sz,&attr);
    }
  } catch {
    stop=Fs->swap_cnter;
    Fs->catch_except=TRUE;
    exc=Fs->except_ch;
    chain=ReadStack(m,fat);
  }
  if (exc) u=stop-u;
  else u=Fs->swap_cnter-u;
  SetRFlags(rf);
  if (restore) LBtr(&doc->flags,DOCf_DONT_SWAP_OUT);
  Silent(silent);
  dv->size=size;
  dv->fs_type=type;
  dv->dv_signature=drive;
  dv->bd->first_drv_let=let;
  if (GetRSP==rsp && !dv->owning_task && !dv->bd->owning_task &&
      !dv->locked_flags && !dv->bd->locked_flags && Fs->cur_dv==dv && !StrCmp(Fs->cur_dir,"/") &&
      ReadBytes(m,fat,data,sz,attr)) bits|=1;
  if (u==yields) bits|=2;
  if (fail && exc=='Drv' && chain || !fail && !exc) bits|=4;
  if (dv->owning_task) DrvUnlock(dv);
  Free(data);
  Cd("A:/");
  return bits;
}

// Only this clean, in-memory FAT sector changes. The 513-byte file
// requires the link after its first cluster. Restore the link each time.
I64 read_links[6]={-1,0,1,0x0FFFFFF7,0x0FFFFFFF,0x10000008};

I64 ReadLinks(CDrv *dv)
{
  CDirEntry de;
  U32 *fat;
  U8 sector[BLK_SIZE],*buf;
  I64 i,c,save,sz,attr,bits=0,noreg err;
  Bool ok;
  U0 (*clean)(CDrv *,I64);
  clean=&DrvFATBlkClean;
  (*clean)(dv,3);
  if (!FileFind("Data.BIN",&de)) return 0;
  Free(de.full_name);
  c=de.clus;
  fat=dv->cur_fat_blk;
  if (dv->spc!=1 || !fat || dv->cur_fat_blk_num || dv->fat_blk_dirty || c>=128)
    return 0;
  BlkRead(dv,sector,dv->data_area+1,1);
  save=fat[c];
  for (i=0;i<6;i++) {
    if (!i) fat[c]=c;
    else fat[c]=read_links[i];
    err=0;
    sz=777;
    attr=888;
    buf=NULL;
    try {
      buf=FileRead("A:/Data.BIN",&sz,&attr);
    } catch {
      err=Fs->except_ch;
      Fs->catch_except=TRUE;
    }
    fat[c]=save;
    if (!i || i==2) {
      ok=!err && buf && sz==513 && !attr && buf[0]=='Q' && buf[511]=='Q' && !buf[513];
      if (!i) ok=ok && buf[512]=='Q';
      else ok=ok && buf[512]==*sector;
    } else
      ok=err=='Drv' && !buf && sz==777 && attr==888;
    if (ok && !dv->owning_task && !dv->bd->owning_task && !dv->fat_blk_dirty) Bts(&bits,i);
    Free(buf);
  }
  return bits;
}

// Test the long transfer before changing the selected sector. Each
// following comparison changes one link or one request boundary.
I64 ReadClusters(CDrv *dv)
{
  I64 (*read)(CDrv *,U8 *,I64,I64);
  U0 (*select)(CDrv *,I64,I64),(*clean)(CDrv *,I64),(*invalidate)(CDrv *);
  I64 c,i,n=270*BLK_SIZE,sz,flags=dv->bd->flags,size=dv->size,res=0,next;
  CDirEntry d;
  U32 *fat;
  U8 *src=MAlloc(n),*buf=MAlloc(n),*file,*copy;
  read=&ClusBlkRead;
  select=&DrvFATBlkSet;
  clean=&DrvFATBlkClean;
  invalidate=&DskCacheInvalidate;
  for (i=0;i<270;i++) MemSet(src+i*BLK_SIZE,11+i,BLK_SIZE);
  if (!FileWrite("Run.BIN",src,n-37) || !FileFind("Run.BIN",&d)) goto done;
  Free(d.full_name);
  c=d.clus;
  if (c<2 || c>=100 || dv->spc!=1) goto done;
  (*clean)(dv,3);
  file=FileRead("Run.BIN",&sz);
  if (file && sz==n-37 && !file[sz] && !MemCmp(file,src,sz) &&
      dv->cur_fat_blk_num==(c+269)/128) res|=1;
  Free(file);
  (*select)(dv,c,3);
  fat=dv->cur_fat_blk;
  if (fat[c]!=c+1 || fat[c+7]!=c+8) goto done;
  if ((*read)(dv,buf,c,130)==c+130 && dv->cur_fat_blk_num==1 &&
      !MemCmp(buf,src,130*BLK_SIZE)) res|=2;
  (*select)(dv,c,3);
  fat[c+3]=c+6;
  next=(*read)(dv,buf,c,8);
  if (next==c+10 && !MemCmp(buf,src,4*BLK_SIZE) &&
      !MemCmp(buf+4*BLK_SIZE,src+6*BLK_SIZE,4*BLK_SIZE)) res|=4;
  fat[c+3]=c+4;
  MemSet(buf,0,8*BLK_SIZE);
  dv->size=Clus2Blk(dv,c)+3-dv->drv_offset;
  try {
    (*read)(dv,buf,c,8);
  } catch {
    Fs->catch_except=TRUE;
    if (Fs->except_ch=='Drv' && !MemCmp(buf,src,3*BLK_SIZE) && !buf[3*BLK_SIZE] &&
        !dv->owning_task && !dv->bd->owning_task) res|=8;
  }
  dv->size=size;
  // The first data sector doubles as the selected FAT sector. Its
  // new link changes which sector the second transfer must fetch.
  copy=MAlloc(BLK_SIZE*2);
  MemCpy(copy,fat,BLK_SIZE);
  src(U32 *)[c]=c+5;
  BlkWrite(dv,src,Clus2Blk(dv,c),1);
  dv->cur_fat_blk=copy;
  (*read)(dv,copy,c,2);
  dv->cur_fat_blk=fat;
  if (!MemCmp(copy,src,BLK_SIZE) && !MemCmp(copy+BLK_SIZE,src+5*BLK_SIZE,BLK_SIZE))
    res|=16;
  Free(copy);
  (*invalidate)(dv);
  dv->bd->flags|=BDF_READ_CACHE;
  if ((*read)(dv,buf,c,8)==c+8 && !MemCmp(buf,src,8*BLK_SIZE)) res|=32;
  (*invalidate)(dv);
  dv->bd->flags=flags;
done:
  Free(buf);
  Free(src);
  return res;
}

U0 WholeReads()
{
  CBlkDev *bd;
  CDrv *dv;
  U8 *saved=DirCur,*data=CAlloc(2048*BLK_SIZE);
  U0 (*fmt)(U8,Bool);
  I64 i,j,bits,links,clusters,state[2],swaps[2],frames[2];
  U8 *src=MAlloc(1024);
  MemSet(src,'Q',512);
  MemSet(src+512,'N',512);
  fmt=&FAT32Fmt;
  if (DrvNextFreeLet('A')!='A') throw('Drive');
  bd=BlkDevNextFreeSlot('A',BDT_RAM);
  bd->max_blk=2047;
  bd->RAM_dsk=data;
  if (BlkDevAdd(bd,,FALSE,TRUE)!=1 || !Drv('A')) throw('RAM');
  dv=Fs->cur_dv;
  for (j=0;j<2;j++) {
    if (j) (*fmt)('A',TRUE);
    DirMk("Alpha");
    DirMk("Alpha/Beta");
    FileWrite("Root.TXT","Root",4);
    FileWrite("Alpha/Gamma.TXT","File",4);
    FileWrite("Zero.BIN","",0);
    FileWrite("Data.BIN",src,513);
    FileWrite("Zip.BIN.Z","Unzip",5);
    state[j]=swaps[j]=frames[j]=0;
    for (i=0;i<46;i++) {
      bits=WholeReadOne(dv,i,j);
      if (bits&1) Bts(&state[j],i);
      if (bits&2) Bts(&swaps[j],i);
      if (bits&4) Bts(&frames[j],i);
    }
  }
  links=ReadLinks(dv);
  clusters=ReadClusters(dv);
  Cd(saved);
  BlkDevDel(bd);
  Free(saved);
  Free(data);
  Free(src);
  "Whole reads %X %X %X %X\n",state[0],state[1],swaps[0],swaps[1];
  "Read frames %X %X %X %X DONE\n",frames[0],frames[1],links,clusters;
}
WholeReads;
