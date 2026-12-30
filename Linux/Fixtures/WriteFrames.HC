CTask *wf_owner;
I64 wf_state[48],wf_sector[48];
I64 wf_n,wf_size[48],wf_pc[48][9];
U8 *wf_p[48];
Bool wf_add[48];

U0 WfAlloc(U8 *p)
{
  I64 i,j;
  if (Fs==wf_owner && wf_n<48) {
    j=wf_n++;
    wf_p[j]=p;
    wf_sector[j]=Fs->cur_dv->cur_fat_blk_num;
    wf_state[j]=Bt(&Fs->task_flags,TASKf_BREAK_LOCKED)+
        2*(Fs->cur_dv->owning_task==Fs)+4*(Fs->cur_dv->bd->owning_task==Fs);
    wf_add[j]=TRUE;
    wf_size[j]=MSize(p);
    for (i=0;i<9;i++) wf_pc[j][i]=Caller(i);
  }
}

U0 WfFree(U8 *p)
{
  I64 i,j;
  if (Fs==wf_owner && wf_n<48) {
    j=wf_n++;
    wf_p[j]=p;
    wf_sector[j]=Fs->cur_dv->cur_fat_blk_num;
    wf_state[j]=Bt(&Fs->task_flags,TASKf_BREAK_LOCKED)+
        2*(Fs->cur_dv->owning_task==Fs)+4*(Fs->cur_dv->bd->owning_task==Fs);
    wf_add[j]=FALSE;
    for (i=0;i<9;i++) wf_pc[j][i]=Caller(i);
  }
}

I64 WfCall(CDrv *dv,I64 i,Bool fat)
{
  I64 n=0;
  switch (i) {
    case 0:return ClusAlloc(dv,7,0);
    case 1:return ClusAlloc(dv,0,1);
    case 2:return ClusAlloc(dv,0,3,TRUE);
    case 3:
      if (fat) {
        dv->fis->most_recently_alloced=125;
        n=3;
      } else n=4097;
      return ClusAlloc(dv,0,n);
    case 4:return ClusAlloc(dv,0,2);
  }
  return 0;
}

I64 wf_event;
Bool wf_ok;
U8 *wf_alloc;

Bool WfSite(I64 j,I64 k,U8 *name)
{
  I64 off;
  CHash *h=FunSegFind(wf_pc[j][k],&off);
  return h && h->str && !StrCmp(h->str,name) && off>0;
}

// The bitmap flush can run inside DrvFATBlkSet or at the end of
// the allocation. The two paths have different caller chains.
U0 WfEvent(I64 pair,I64 flags,I64 sector,U8 *io=NULL,
           Bool clean=FALSE,Bool set=FALSE)
{
  I64 j=wf_event++,k=3;
  if (j>=wf_n) {
    wf_ok=FALSE;
    return;
  }
  if (wf_state[j]!=flags || wf_sector[j]!=sector) wf_ok=FALSE;
  if (pair<0) {
    if (!wf_add[j] || wf_size[j]!=sizeof(CExcept) ||
        !WfSite(j,0,"WfAlloc") || !WfSite(j,1,"MAlloc") ||
        !WfSite(j,2,"SysTry")) wf_ok=FALSE;
  } else if (wf_add[j] || wf_p[j]!=wf_p[pair] ||
             !WfSite(j,0,"WfFree") || !WfSite(j,1,"Free") ||
             !WfSite(j,2,"SysUntry")) wf_ok=FALSE;
  if (io && !WfSite(j,k++,io)) wf_ok=FALSE;
  if (clean && !WfSite(j,k++,"DrvFATBlkClean")) wf_ok=FALSE;
  if (set && !WfSite(j,k++,"DrvFATBlkSet")) wf_ok=FALSE;
  if (!WfSite(j,k++,wf_alloc) || !WfSite(j,k++,"ClusAlloc") ||
      !WfSite(j,k,"WfCall")) wf_ok=FALSE;
}

U0 WfBlock(I64 sector,U8 *io,Bool clean=FALSE,Bool set=FALSE)
{
  I64 pair=wf_event;
  WfEvent(-1,7,sector,io,clean,set);
  WfEvent(pair,7,sector,io,clean,set);
}

Bool WfCheck(I64 i,Bool fat)
{
  I64 sector=i>=3;
  if (!i) return !wf_n;
  wf_event=0;
  wf_ok=TRUE;
  wf_alloc="RedSeaAllocClus";
  if (fat) {
    if (i==2) wf_alloc="FAT32AllocContiguousClus";
    else wf_alloc="FAT32AllocClus";
  }
  WfEvent(-1,0,i==4);
  if (i==3) {
    WfBlock(0,"BlkWrite",TRUE,TRUE);
    if (fat) WfBlock(0,"BlkWrite",TRUE,TRUE);
    WfBlock(1,"BlkRead",FALSE,TRUE);
    if (fat) {
      // Linking cluster 127 to 128 reselects the previous sector.
      WfBlock(0,"BlkRead",FALSE,TRUE);
      WfBlock(0,"BlkWrite",TRUE,TRUE);
      WfBlock(0,"BlkWrite",TRUE,TRUE);
      WfBlock(1,"BlkRead",FALSE,TRUE);
    }
  }
  WfBlock(sector,"BlkWrite",TRUE);
  if (fat) {
    WfBlock(sector,"BlkWrite",TRUE);
    if (i!=2) WfBlock(sector,"BlkWrite");
    WfEvent(0,7,sector);
  } else WfEvent(0,0,sector);
  return wf_ok && wf_event==wf_n;
}

Bool WfData(CDrv *dv,I64 i,Bool fat,I64 first)
{
  U8 *data=dv->bd->RAM_dsk;
  U32 *a=data+dv->fat1*BLK_SIZE,*b=data+dv->fat2*BLK_SIZE;
  I64 j,n=1,start,end,next;
  if (!i) return first==7;
  if (fat) {
    switch (i) {
      case 1:start=4;break;
      case 2:start=5;n=3;break;
      case 3:start=126;n=3;break;
      case 4:start=129;n=2;break;
    }
  } else {
    switch (i) {
      case 1:start=5;break;
      case 2:start=6;n=3;break;
      case 3:start=9;n=4097;break;
      case 4:start=4106;n=2;break;
    }
  }
  if (first!=start) return FALSE;
  end=start+n;
  for (j=start;j<end;j++)
    if (fat) {
      next=j+1;
      if (next==end) next=0x0FFFFFFF;
      if (a[j]!=next || b[j]!=next) return FALSE;
    } else if (!Bt(a,j-dv->data_area)) return FALSE;
  if (fat)
    return !a[end] && !b[end] &&
        !MemCmp(dv->fis,data+dv->file_system_info_sect*BLK_SIZE,BLK_SIZE);
  return !Bt(a,end-dv->data_area);
}

I64 NdCall(CDrv *dv,I64 i,Bool fat)
{
  CDirEntry de;
  Bool (*put)(CDrv *,U8 *,CDirEntry *,Bool);
  I64 (*drop)(CDrv *,U8 *,U8 *,I64,Bool,Bool);
  if (fat) drop=&FAT32FilesDel;
  else drop=&RedSeaFilesDel;
  if (fat) put=&FAT32DirNew;
  else put=&RedSeaDirNew;
  if (i>=6) {
    MemSet(&de,0,sizeof(CDirEntry));
    if (i==8) StrCpy(de.name,"R3.TXT");
    else StrCpy(de.name,"New.TXT");
    de.datetime=Now;
    return (*put)(dv,"/",&de,i==8);
  }
  switch (i) {
    case 0:return FilesFindMatch("R1.TXT","R*");
    case 1:return FilesFindMatch("Alpha/R1.TXT","*.TXT;!*.Z",FUF_JUST_TXT);
    case 2:return (*drop)(dv,"/","Missing",0,FALSE,FALSE);
    case 3:return (*drop)(dv,"/","R1.TXT",0,FALSE,FALSE);
    case 4:return (*drop)(dv,"/","*;!Alpha",FUF_JUST_TXT,FALSE,FALSE);
    case 5:return (*drop)(dv,"/","Alpha",0,TRUE,FALSE);
  }
  return 0;
}

I64 nd_lock,nd_depth,nd_txt;
U8 *nd_stack[6];

// Positive sizes come from MSize. A negative index names the allocation
// being freed, counting from one. Zero checks Free(NULL).
U0 NdEvent(I64 size,U8 *via=NULL)
{
  I64 j=wf_event++,i,k=2;
  if (j>=wf_n) {
    wf_ok=FALSE;
    return;
  }
  if (wf_sector[j] || wf_state[j]!=nd_lock) wf_ok=FALSE;
  if (size>0) {
    if (!wf_add[j] || wf_size[j]!=size ||
        !WfSite(j,0,"WfAlloc") || !WfSite(j,1,"MAlloc")) wf_ok=FALSE;
  } else if (wf_add[j] || (!size && wf_p[j]) ||
             (size<0 && (-size>j || !wf_add[-size-1] || wf_p[j]!=wf_p[-size-1])) ||
             !WfSite(j,0,"WfFree") || !WfSite(j,1,"Free")) wf_ok=FALSE;
  if (via && !WfSite(j,k++,via)) wf_ok=FALSE;
  for (i=nd_depth-1;i>=0;i--)
    if (!WfSite(j,k++,nd_stack[i])) wf_ok=FALSE;
  if (!WfSite(j,k,"NdCall")) wf_ok=FALSE;
}

I64 NdTry(U8 *name)
{
  nd_stack[nd_depth++]=name;
  NdEvent(sizeof(CExcept),"SysTry");
  return -wf_event;
}

U0 NdUntry(I64 frame)
{
  NdEvent(frame,"SysUntry");
  nd_depth--;
}

U0 NdIO(U8 *name)
{
  I64 frame=NdTry(name);
  NdUntry(frame);
}

U0 NdMatch(I64 i,Bool nested=FALSE)
{
  I64 n=8,m,a,b=0,c=0;
  nd_stack[nd_depth++]="FilesFindMatch";
  if (i==1 || i==4) n=16;
  m=n;
  if (nested) m=nd_txt;
  NdEvent(m);
  a=-wf_event;
  NdEvent(m);
  if (i==1) {
    NdEvent(n);
    b=-wf_event;
    NdEvent(n);
    c=-wf_event;
  }
  if (!nested && (i==1 || i==4)) NdMatch(i,TRUE);
  NdEvent(b);
  NdEvent(c);
  NdEvent(a);
  NdEvent(a-1);
  nd_depth--;
}

U0 NdRelease(Bool fat,Bool add)
{
  I64 frame;
  if (fat) frame=NdTry("FAT32FreeClus");
  else frame=NdTry("RedSeaFreeClus");
  if (!fat && add) NdEvent(sizeof(CFreeLst),"AMAlloc");
  nd_stack[nd_depth++]="DrvFATBlkClean";
  NdIO("BlkWrite");
  if (fat) NdIO("BlkWrite");
  nd_depth--;
  NdUntry(frame);
}

Bool NdCheck(I64 i,Bool fat)
{
  I64 frame,first,second,read;
  wf_event=nd_lock=nd_depth=0;
  wf_ok=TRUE;
  if (i<2)
    NdMatch(i);
  else {
    if (fat) {
      if (i<6) frame=NdTry("FAT32FilesDel");
      else frame=NdTry("FAT32DirNew");
    } else {
      if (i<6) frame=NdTry("RedSeaFilesDel");
      else frame=NdTry("RedSeaDirNew");
    }
    nd_lock=7;
    nd_stack[nd_depth++]="Name2DirClus";
    NdEvent(8,"StrNew");NdEvent(8,"StrNew");
    NdEvent(sizeof(CExcept),"SysTry");
    NdEvent(-4,"SysUntry");
    NdEvent(-2);NdEvent(-3);
    nd_depth--;
    NdEvent(BLK_SIZE);
    first=-wf_event;
    if (fat) {
      NdEvent(BLK_SIZE,"CAlloc");
      second=-wf_event;
      nd_stack[nd_depth++]="ClusRead";
      read=NdTry("ClusBlkRead");
      NdIO("BlkRead");NdIO("ClusNumNext");
      NdUntry(read);
      nd_depth--;
    } else {
      NdIO("BlkRead");
      NdEvent(BLK_SIZE);
      second=-wf_event;
      NdIO("BlkRead");
      NdEvent(first);
    }
    if (i<6) {
      NdMatch(i);
      if (i!=2) {
        NdIO("BlkWrite");
        NdRelease(fat,i==3);
      }
      if (i<4) NdMatch(i);
      if (fat) NdEvent(first);
      NdEvent(second);
    } else {
      if (i==8) NdRelease(fat,FALSE);
      NdIO("BlkWrite");
      if (!fat && i==6) NdIO("BlkWrite");
      NdEvent(second);
      if (fat) NdEvent(first);
    }
    nd_lock=0;
    NdUntry(frame);
  }
  return wf_ok && wf_event==wf_n && !nd_depth;
}

U0 WriteFrames(Bool directory)
{
  CBlkDev *bd;
  CDrv *dv;
  U8 *saved=DirCur,*data=CAlloc(8192*BLK_SIZE),buf[BLK_SIZE];
  U8 *m=ext[EXT_HEAPLOG_MALLOC],*f=ext[EXT_HEAPLOG_FREE];
  U0 (*fmt)(U8,Bool);
  I64 i,l,bits[2],result,count=5;
  CExcept *prev=Fs->last_except;
  U8 *sp=GetRSP;
  Bool old=Silent(TRUE);
  bits[0]=bits[1]=0;
  if (directory) {
    count=9;
    nd_txt=CeilU64(StrLen(FILEMASK_TXT)+1,8);
  }
  fmt=&FAT32Fmt;
  if (DrvNextFreeLet('A')!='A') throw('Drive');
  bd=BlkDevNextFreeSlot('A',BDT_RAM);
  bd->max_blk=8191;
  bd->RAM_dsk=data;
  if (BlkDevAdd(bd,,FALSE,TRUE)!=1 || !Drv('A')) throw('RAM');
  dv=Fs->cur_dv;
  for (l=0;l<2;l++) {
    if (l) (*fmt)('A',TRUE);
    DirMk("Alpha");
    if (directory) {
      MemSet(buf,77,BLK_SIZE);
      FileWrite("R1.TXT",buf,BLK_SIZE);
      FileWrite("R2.TXT",buf,BLK_SIZE);
    }
    Cd("Alpha");Cd("/");
    for (i=0;i<count;i++) {
      if (i==8) FileWrite("R3.TXT",buf,BLK_SIZE);
      Cd("/");
      wf_n=0;
      wf_owner=Fs;
      result=-1;
      PUSHFD
      CLI
      if (!Bt(&sys_semas[SEMA_HEAPLOG_ACTIVE],0)) {
        ext[EXT_HEAPLOG_MALLOC]=&WfAlloc;
        ext[EXT_HEAPLOG_FREE]=&WfFree;
        LBts(&sys_semas[SEMA_HEAPLOG_ACTIVE],0);
        if (directory) result=NdCall(dv,i,l);
        else result=WfCall(dv,i,l);
        LBtr(&sys_semas[SEMA_HEAPLOG_ACTIVE],0);
        ext[EXT_HEAPLOG_MALLOC]=m;
        ext[EXT_HEAPLOG_FREE]=f;
      }
      POPFD
      wf_owner=NULL;
      if (sp==GetRSP && prev==Fs->last_except && !dv->owning_task &&
          !bd->owning_task && !Bt(&Fs->task_flags,TASKf_BREAK_LOCKED) &&
          !Bt(&dv->fat_blk_dirty,0)) {
        if (directory) {
          if (result==(i<2 || i==3 || i==4) && NdCheck(i,l)) Bts(&bits[l],i);
        } else if (WfData(dv,i,l,result) && WfCheck(i,l))
          Bts(&bits[l],i);
      }
    }
  }
  Cd(saved);
  BlkDevDel(bd);
  Free(saved);
  Free(data);
  Silent(old);
  if (directory) "Directory frames %X %X DONE\n",bits[0],bits[1];
  else "Write frames %X %X\n",bits[0],bits[1];
}
WriteFrames(FALSE);
WriteFrames(TRUE);
