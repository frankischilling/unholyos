CTask *lf_owner;
CFile *lf_file;
I64 lf_n,lf_size[96],lf_pc[96][12];
U8 *lf_p[96];
Bool lf_add[96];

U0 LfAlloc(U8 *p)
{
  I64 i,j;
  if (Fs==lf_owner && lf_n<96) {
    j=lf_n++;
    lf_p[j]=p;
    lf_add[j]=TRUE;
    lf_size[j]=MSize(p);
    for (i=0;i<12;i++) lf_pc[j][i]=Caller(i);
  }
}

U0 LfFree(U8 *p)
{
  I64 i,j;
  if (Fs==lf_owner && lf_n<96) {
    j=lf_n++;
    lf_p[j]=p;
    lf_add[j]=FALSE;
    for (i=0;i<12;i++) lf_pc[j][i]=Caller(i);
  }
}

I64 LfCall(CDrv *dv,I64 i,Bool fat,U8 *buf)
{
  CDirEntry de;
  Bool (*find)(CDrv *,I64,U8 *,CDirEntry *,I64);
  I64 (*clus)(CDrv *,U8 *),(*parent)(CDrv *,U8 *);
  U8 *(*read)(CDrv *,U8 *,U8 *,I64 *,I64 *),*p;
  I64 attr,size,result=0,root=dv->root_clus;
  clus=&Name2DirClus;
  parent=&Name2ParentDirClus;
  if (fat) {find=&FAT32FileFind;read=&FAT32FileRead;}
  else {find=&RedSeaFileFind;read=&RedSeaFileRead;}
  switch (i) {
    case 0:return BlkRead(dv,buf,0,1);
    case 1:return BlkWrite(dv,buf,0,1);
    case 2:return BlkRead(dv,buf,0,0);
    case 3:return BlkWrite(dv,buf,0,-1);
    case 4:return (*find)(dv,root,"Alpha",&de,FUF_JUST_DIRS);
    case 5:return !(*find)(dv,root,"Missing",&de,FUF_JUST_DIRS);
    case 6:return (*clus)(dv,"/")==root;
    case 7:return (*clus)(dv,"/Alpha")!=root;
    case 8:return (*parent)(dv,"/Alpha/Beta")!=root;
    case 9:return Cd("Alpha");
    case 10:
      if (p=(*read)(dv,"/","Root.TXT",&size,&attr)) {
        result=size==4 && !StrCmp(p,"Root");
        Free(p);
      }
      return result;
    case 11:
      if (FileFind("Alpha",&de,FUF_JUST_DIRS)) {
        result=1;
        Free(de.full_name);
      }
      return result;
    case 12:
      p=FileRead("Root.TXT",&size,&attr);
      if (p) {
        result=size==4 && !StrCmp(p,"Root");
        Free(p);
      }
      return result;
    case 13:return IsDir("Alpha");
    case 14:
      if (p=(*read)(dv,"/","Long.BIN",&size,&attr)) {
        result=size==4096 && !MemCmp(p,buf,size) && !p[size];
        Free(p);
      }
      return result;
    case 15:return FBlkRead(lf_file,buf,0,8);
    case 16:return FBlkWrite(lf_file,buf,0,8);
    case 17:return Del("Long.BIN",,,FALSE)==1 && !StrCmp(Fs->cur_dir,"/");
  }
  return 0;
}

I64 lf_event,lf_depth;
U8 *lf_stack[10],*lf_prev;
Bool lf_ok,lf_fat;

Bool LfSite(I64 j,I64 k,U8 *name)
{
  I64 off;
  CHash *h=FunSegFind(lf_pc[j][k],&off);
  return h && h->str && !StrCmp(h->str,name) && off>0;
}

// Positive sizes come from MSize. A negative index names the allocation
// being freed, counting from one. Zero is the old working directory.
U0 LfEvent(I64 size,U8 *via=NULL)
{
  I64 j=lf_event++,i,k=2;
  if (j>=lf_n) {
    lf_ok=FALSE;
    return;
  }
  if (size>0) {
    if (!lf_add[j] || lf_size[j]!=size ||
        !LfSite(j,0,"LfAlloc") || !LfSite(j,1,"MAlloc")) lf_ok=FALSE;
  } else if (lf_add[j] || (!size && lf_p[j]!=lf_prev) ||
             (size<0 && (-size>j || !lf_add[-size-1] || lf_p[j]!=lf_p[-size-1])) ||
             !LfSite(j,0,"LfFree") || !LfSite(j,1,"Free")) lf_ok=FALSE;
  if (via && !LfSite(j,k++,via)) lf_ok=FALSE;
  for (i=lf_depth-1;i>=0;i--)
    if (!LfSite(j,k++,lf_stack[i])) lf_ok=FALSE;
  if (!LfSite(j,k,"LfCall")) lf_ok=FALSE;
}

I64 LfTry(U8 *name)
{
  lf_stack[lf_depth++]=name;
  LfEvent(sizeof(CExcept),"SysTry");
  return -lf_event;
}

U0 LfUntry(I64 frame)
{
  LfEvent(frame,"SysUntry");
  lf_depth--;
}

U0 LfBlock(I64 blocks=1)
{
  I64 c,b;
  if (lf_fat) c=LfTry("ClusBlkRead");
  do {
    b=LfTry("BlkRead");
    LfUntry(b);
    if (lf_fat) {
      b=LfTry("ClusNumNext");
      LfUntry(b);
    }
  } while (lf_fat && --blocks);
  if (lf_fat) LfUntry(c);
}

U0 LfFind()
{
  I64 f,first,second;
  if (lf_fat) {
    f=LfTry("FAT32FileFind");
    LfEvent(512);
    first=-lf_event;
    lf_stack[lf_depth++]="ClusRead";
    LfBlock;
    lf_depth--;
    LfEvent(first);
  } else {
    f=LfTry("RedSeaFileFind");
    LfEvent(512);
    first=-lf_event;
    LfBlock;
    LfEvent(512);
    second=-lf_event;
    LfBlock;
    LfEvent(first);
    LfEvent(second);
  }
  LfUntry(f);
}

U0 LfName(I64 depth)
{
  I64 i,n=8,j=lf_event;
  if (depth==2) {
    n=16;
    lf_stack[lf_depth++]="Name2ParentDirClus";
  } else
    lf_stack[lf_depth++]="Name2DirClus";
  LfEvent(n,"StrNew");
  LfEvent(n,"StrNew");
  LfEvent(sizeof(CExcept),"SysTry");
  for (i=0;i<depth;i++) LfFind;
  LfEvent(-j-3,"SysUntry");
  LfEvent(-j-1);
  LfEvent(-j-2);
  lf_depth--;
}

I64 LfRead(I64 blocks=1)
{
  I64 c,data;
  if (lf_fat) c=LfTry("FAT32FileRead");
  else c=LfTry("RedSeaFileRead");
  LfName(0);
  LfFind;
  if (blocks==1) LfEvent(520);
  else LfEvent(9*MEM_PAG_SIZE-sizeof(CMemBlk)-offset(CMemUsed.start));
  data=-lf_event;
  LfBlock(blocks);
  LfUntry(c);
  return data;
}

I64 LfPrint(I64 n,Bool toggle)
{
  I64 j=lf_event;
  if (toggle) lf_stack[lf_depth++]="ToggleZorNotZ";
  lf_stack[lf_depth++]="MStrPrint";
  LfEvent(144,"StrPrintJoin");
  LfEvent(n,"StrNew");
  LfEvent(-j-1);
  lf_depth--;
  if (toggle) lf_depth--;
  return -j-2;
}

I64 LfTrim(I64 n)
{
  I64 j=lf_event;
  lf_stack[lf_depth++]="MStrUtil";
  LfEvent(n,"StrNew");
  LfEvent(n,"StrNew");
  LfEvent(-j-1);
  lf_depth--;
  return -j-2;
}

I64 LfCd(I64 prev,Bool alpha)
{
  I64 trim,j,dir;
  lf_stack[lf_depth++]="Cd";
  if (alpha) {
    trim=LfTrim(8);
    j=lf_event;
    LfEvent(8);
    LfEvent(8);
    LfName(0);
    if (lf_fat) lf_stack[lf_depth++]="FAT32Cd";
    else lf_stack[lf_depth++]="RedSeaCd";
    LfFind;
    lf_depth--;
  }
  LfEvent(prev);
  LfEvent(8,"StrNew");
  dir=-lf_event;
  if (!alpha) {
    trim=LfTrim(8);
    j=lf_event;
    LfEvent(8);
    LfEvent(8);
    LfEvent(dir);
    LfEvent(8,"StrNew");
    dir=-lf_event;
  }
  LfEvent(-j-2);
  LfEvent(trim);
  LfEvent(-j-1);
  lf_depth--;
  return dir;
}

I64 LfAbs()
{
  I64 trim,dir;
  lf_stack[lf_depth++]="FileNameAbs";
  trim=LfTrim(16);
  LfEvent(16,"StrNew");
  LfEvent(16);
  lf_stack[lf_depth++]="DirNameAbs";
  dir=LfTrim(8);
  LfEvent(8,"StrNew");
  LfEvent(8,"StrNew");
  LfEvent(8);
  LfEvent(8);
  LfEvent(-9);
  LfEvent(8);
  LfEvent(-10);
  LfEvent(-11);
  LfEvent(-12);
  LfEvent(dir);
  lf_depth--;
  LfEvent(-4);
  LfEvent(16);
  LfEvent(-5);
  LfEvent(-14);
  LfEvent(trim);
  lf_depth--;
  return -20;
}

U0 LfRestore(I64 ctx,I64 prev)
{
  lf_stack[lf_depth++]="DirContextDel";
  lf_stack[lf_depth++]="Drv";
  LfEvent(prev);
  LfEvent(8,"StrNew");
  prev=-lf_event;
  lf_depth--;
  LfCd(prev,FALSE);
  LfEvent(ctx-1);
  LfEvent(ctx-6);
  LfEvent(ctx);
  lf_depth--;
}

U0 LfLookup(I64 i)
{
  I64 absname,altname,trim,ctx,n=8,prev=0,buf;
  switch (i) {
    case 11:
      lf_stack[lf_depth++]="FileFind";
      altname=LfPrint(8,TRUE);
      break;
    case 12:
      lf_stack[lf_depth++]="FileRead";
      absname=LfAbs;
      altname=LfPrint(16,TRUE);
      n=16;
      break;
    case 13:
      lf_stack[lf_depth++]="IsDir";
      altname=LfPrint(8,FALSE);
      break;
  }
  lf_stack[lf_depth++]="DirContextNew";
  LfEvent(sizeof(CDirContext),"CAlloc");
  ctx=-lf_event;
  LfEvent(8,"StrNew");
  trim=LfTrim(n);
  if (i==13) n=16;
  LfEvent(n);
  LfEvent(n);
  if (i!=11) prev=LfCd(0,i==13);
  LfEvent(ctx-5);
  LfEvent(trim);
  lf_depth--;
  if (i==11) {
    LfName(0);
    LfFind;
    buf=LfPrint(16,FALSE);
  } else if (i==12)
    buf=LfRead;
  LfRestore(ctx,prev);
  if (i==12) LfEvent(absname);
  LfEvent(altname);
  lf_depth--;
  if (i!=13) LfEvent(buf);
}

U0 LfStream(Bool write)
{
  I64 j,c;
  if (write) lf_stack[lf_depth++]="FBlkWrite";
  else lf_stack[lf_depth++]="FBlkRead";
  if (!lf_fat) {
    if (write) LfUntry(LfTry("BlkWrite"));
    else LfBlock;
  } else if (write) {
    // The last cluster stays dirty until FClose.
    for (j=1;j<8;j++) {
      LfUntry(LfTry("ClusNumNext"));
      lf_stack[lf_depth++]="FSetClus";
      c=LfTry("ClusBlkWrite");
      LfUntry(LfTry("BlkWrite"));
      LfUntry(LfTry("ClusNumNext"));
      LfUntry(c);
      lf_depth--;
    }
  } else {
    lf_stack[lf_depth++]="FSetClus";
    for (j=0;j<8;j++) LfBlock;
    lf_depth--;
  }
  lf_depth--;
}

Bool LfCheck(I64 i,Bool fat)
{
  lf_depth=lf_event=0;
  lf_fat=fat;
  lf_ok=TRUE;
  switch (i) {
    case 0:LfUntry(LfTry("BlkRead"));break;
    case 1:LfUntry(LfTry("BlkWrite"));break;
    case 2:
    case 3:break;
    case 4:
    case 5:LfFind;break;
    case 6...8:LfName(i-6);break;
    case 9:LfCd(0,TRUE);break;
    case 10:LfEvent(LfRead);break;
    case 14:LfEvent(LfRead(8));break;
    case 15:LfStream(FALSE);break;
    case 16:LfStream(TRUE);break;
    case 17:
      lf_stack[lf_depth++]="Del";
      lf_stack[lf_depth++]="DirContextNew";
      LfEvent(sizeof(CDirContext),"CAlloc");
      LfEvent(8,"StrNew");
      lf_depth--;
      // FilesDel visits each directory entry. Check the restore after it.
      if (lf_n<26 || lf_n==96) return FALSE;
      lf_event=lf_n-17;
      LfRestore(-1,0);
      lf_depth--;
      break;
    default:LfLookup(i);
  }
  return lf_ok && !lf_depth && lf_event==lf_n;
}

// Check forward byte copies on the disposable drive, including a destination
// one byte into the source. Restore both sectors before the next mount.
I64 LfBlocks(CDrv *dv)
{
  I64 i,blk=dv->drv_offset+dv->size-2,res=0;
  U8 *p=dv->bd->RAM_dsk+blk*BLK_SIZE;
  U8 old[1024],buf[1025];
  MemCpy(old,p,1024);
  for (i=0;i<1024;i++) p[i]=i*13+7;
  if (BlkRead(dv,buf,blk,2) && !MemCmp(buf,p,1024)) res|=1;
  if (BlkRead(dv,buf+1,blk,2) && !MemCmp(buf+1,p,1024)) res|=2;
  if (BlkRead(dv,p+8,blk,1)) {
    for (i=0;i<512 && p[i+8]==(i&7)*13+7;i++);
    if (i==512) res|=4;
  }
  if (BlkRead(dv,p+1,blk,1)) {
    for (i=0;i<512 && p[i+1]==7;i++);
    if (i==512) res|=8;
  }
  MemCpy(p,old,1024);
  return res;
}

U0 LookupFrames()
{
  CBlkDev *bd;
  CDrv *dv;
  U8 *saved=DirCur,*data=CAlloc(2048*BLK_SIZE),buf[4096],*check;
  U8 *m=ext[EXT_HEAPLOG_MALLOC],*f=ext[EXT_HEAPLOG_FREE];
  U0 (*fmt)(U8,Bool);
  I64 i,j,l,n,bits[2],blocks=0;
  Bool okay;
  U8 *sp=GetRSP;
  Bool old=Silent(TRUE);
  bits[0]=bits[1]=0;
  fmt=&FAT32Fmt;
  if (DrvNextFreeLet('A')!='A') throw('Drive');
  bd=BlkDevNextFreeSlot('A',BDT_RAM);
  bd->max_blk=2047;
  bd->RAM_dsk=data;
  if (BlkDevAdd(bd,,FALSE,TRUE)!=1 || !Drv('A')) throw('RAM');
  dv=Fs->cur_dv;
  for (l=0;l<2;l++) {
    if (l) (*fmt)('A',TRUE);
    DirMk("Alpha");
    DirMk("Alpha/Beta");
    FileWrite("Root.TXT","Root",4);
    Cd("Alpha");Cd("/");
    for (i=0;i<18;i++) {
      Cd("/");
      if (i==14) {
        for (j=0;j<4096;j++) buf[j]=j*73+(j>>7);
        if (!FileWrite("Long.BIN",buf,4096)) throw('File');
      } else if (i==15) {
        MemSet(buf,0,sizeof(buf));
        lf_file=FOpen("Long.BIN","r");
        if (!lf_file) throw('File');
      } else if (i==16) {
        for (j=0;j<4096;j++) buf[j]^=0xA5;
        lf_file=FOpen("Long.BIN","w+",8);
        if (!lf_file) throw('File');
      }
      lf_prev=Fs->cur_dir;
      lf_n=0;
      lf_owner=Fs;
      okay=FALSE;
      PUSHFD
      CLI
      if (!Bt(&sys_semas[SEMA_HEAPLOG_ACTIVE],0)) {
        ext[EXT_HEAPLOG_MALLOC]=&LfAlloc;
        ext[EXT_HEAPLOG_FREE]=&LfFree;
        LBts(&sys_semas[SEMA_HEAPLOG_ACTIVE],0);
        okay=LfCall(dv,i,l,buf);
        LBtr(&sys_semas[SEMA_HEAPLOG_ACTIVE],0);
        ext[EXT_HEAPLOG_MALLOC]=m;
        ext[EXT_HEAPLOG_FREE]=f;
      }
      POPFD
      lf_owner=NULL;
      if (i==15 || i==16) {
        okay=okay && lf_file->fblk_num==8;
        FClose(lf_file);
        lf_file=NULL;
        if (i==15) {
          for (j=0;j<4096;j++)
            if (buf[j]!=((j*73+(j>>7))&255)) okay=FALSE;
        } else {
          check=FileRead("Long.BIN",&n);
          if (!check || n!=4096 || MemCmp(check,buf,n)) okay=FALSE;
          Free(check);
        }
      }
      if (okay && sp==GetRSP && LfCheck(i,l)) Bts(&bits[l],i);
    }
    blocks|=LfBlocks(dv)<<(l*4);
  }
  Cd(saved);
  BlkDevDel(bd);
  Free(saved);
  Free(data);
  Silent(old);
  "Lookup frames %X %X %X DONE\n",bits[0],bits[1],blocks;
}
LookupFrames;
