// Follow DskCFile.HC and DskClus.HC on two disposable RAM drives.
// The file already owns four sectors before any drive state changes.
I64 stream_callers,stream_state;

Bool StreamPC(U8 *pc,U8 *name)
{
  I64 off;
  CHash *h=FunSegFind(pc,&off);
  return h && off>0 && !StrCmp(h->str,name);
}

Bool StreamStack(I64 mode)
{
  U8 **p=Fs->except_callers;
  switch (mode) {
    case 2: case 3:
      if (!StreamPC(*p++,"Clus2Blk")) return FALSE;
      break;
    case 15: case 17:
      if (!StreamPC(*p++,"ClusBlkRead")) return FALSE;
      break;
    case 16:
      if (!StreamPC(*p++,"ClusNumNext")) return FALSE;
      break;
    case 0: case 5: case 7: case 9: case 12: case 14: case 18:
      if (!StreamPC(*p++,"BlkRead")) return FALSE;
      if (mode && !StreamPC(*p++,"ClusBlkRead")) return FALSE;
      break;
    default:
      if (!StreamPC(*p++,"BlkWrite")) return FALSE;
      if (mode>=5 && !StreamPC(*p++,"ClusBlkWrite")) return FALSE;
  }
  if (mode==7 || mode==18) {
    if (!StreamPC(*p++,"ClusRead")) return FALSE;
  } else if (mode==8 || mode==11 || mode==19) {
    if (!StreamPC(*p++,"ClusWrite")) return FALSE;
  } else if (9<=mode<=15 && !StreamPC(*p++,"FSetClus")) return FALSE;
  switch (mode) {
    case 0: case 2: case 9: case 14: case 15: case 16:
      if (!StreamPC(*p++,"FBlkRead")) return FALSE;
      break;
    case 1: case 3: case 4: case 13:
      if (!StreamPC(*p++,"FBlkWrite")) return FALSE;
      break;
    case 11:
      if (!StreamPC(*p++,"FClose")) return FALSE;
      break;
  }
  return StreamPC(*p++,"StreamRequest") && StreamPC(*p,"StreamCalls");
}

Bool StreamRequest(CFile *f,I64 mode,U8 *buf)
{
  CDrv *dv=f->dv;
  CBlkDev *bd=dv->bd;
  I64 flags=bd->flags,size=dv->size,type=dv->fs_type,c=f->de.clus;
  I64 error=0,n,swaps,expect='Drv',yields=2;
  I64 (*on_clus)(CFile *f,I64 c,I64 blk,Bool read);
  CDoc *doc;
  Bool restore=FALSE,hold=mode>=18,ok=FALSE;
  on_clus=&FSetClus;
  if (Fs==adam_task && (doc=DocPut))
    restore=!LBts(&doc->flags,DOCf_DONT_SWAP_OUT);
  if (hold) DrvLock(dv);
  switch (mode) {
    case 0: case 1: case 5: case 7: case 9: case 12: case 14: case 18:
      dv->size=2;
      break;
    case 2: case 3: case 15: case 16: case 17:
      Bts(&dv->fs_type,FStf_DISABLE);
      break;
    default:
      bd->flags|=BDF_READ_ONLY;
      expect='BlkDev';
  }
  if (mode==2 || mode==3 || hold) yields=0;
  if (mode==13 || mode==14) yields=4;
  if (Fs!=adam_task && !IsSingleUser) yields++;
  f->fblk_num=3;
  f->file_clus_num=f->clus=INVALID_CLUS;
  f->flags&=~(FF_BUF_DIRTY|FF_CONTIGUOUS);
  if (mode<5) f->flags|=FF_CONTIGUOUS;
  if (mode==10 || mode==11 || mode==13) {
    f->flags|=FF_BUF_DIRTY;
    f->file_clus_num=0;
    f->clus=c;
  }
  PUSHFD
  CLI
  n=Fs->swap_cnter;
  try {
    switch (mode) {
      case 0: case 2: case 9: case 15: ok=FBlkRead(f,buf,0,1); break;
      case 1: case 3: case 4: ok=FBlkWrite(f,buf,0,1); break;
      case 5: case 17: ClusBlkRead(dv,buf,c,1); break;
      case 6: ClusBlkWrite(dv,buf,c,1); break;
      case 7: case 18: ClusRead(dv,buf,c,1); break;
      case 8: case 19: ClusWrite(dv,buf,c,1); break;
      case 10: case 12: (*on_clus)(f,c+1,1,TRUE); break;
      case 11: FClose(f); break;
      case 13: ok=FBlkWrite(f,buf,1); break;
      case 14: case 16: ok=FBlkRead(f,buf,1); break;
    }
  } catch {
    error=Fs->except_ch;
    Fs->catch_except=TRUE;
  }
  swaps=Fs->swap_cnter-n;
  POPFD
  dv->fs_type=type;
  dv->size=size;
  bd->flags=flags;
  if (restore) LBtr(&doc->flags,DOCf_DONT_SWAP_OUT);
  if (!error && mode==11) return FALSE;
  if (error==expect && StreamStack(mode))
    Bts(&stream_callers,mode);
  if (!ok && error==expect && swaps==yields && f->fblk_num==3 &&
      (!hold && !dv->owning_task && !bd->owning_task ||
       hold && dv->owning_task==Fs && bd->owning_task==Fs)) {
    ok=TRUE;
    switch (mode) {
      case 9: case 15:
        ok=f->clus==c && !f->file_clus_num;
        break;
      case 12: case 14:
        ok=f->clus==c+1 && f->file_clus_num==1;
        break;
      case 10: case 11: case 13:
        ok=f->flags&FF_BUF_DIRTY && f->clus==c && !f->file_clus_num;
        break;
    }
    if (ok) Bts(&stream_state,mode);
  }
  if (hold) DrvUnlock(dv);
  return TRUE;
}

// A copied handle lets us check the dirty buffer without flushing it.
I64 StreamHits(CFile *f,U8 *buf,Bool fat)
{
  CFile t;
  CDrv *dv=f->dv;
  I64 type=dv->fs_type,spc=dv->spc,bits=0;
  MemCpy(&t,f,sizeof(CFile));
  t.flags=FF_WRITE|FF_BUF_DIRTY;
  t.file_clus_num=t.fblk_num=1;
  t.clus=t.de.clus+1;
  t.max_blk=3;
  t.clus_buf=MAlloc(1024);
  MemSet(t.clus_buf,0x33,512);
  MemSet(t.clus_buf+512,0x77,512);
  MemSet(buf,0,1024);
  if (FBlkRead(&t,buf,1) && t.fblk_num==2 && !MemCmp(buf,t.clus_buf,512))
    bits|=1;
  t.fblk_num=1;
  if (FBlkRead(&t,buf+512) && t.fblk_num==2 && !MemCmp(buf,buf+512,512))
    bits|=2;
  t.max_blk=0;
  if (!FBlkRead(&t,buf,1) && t.fblk_num==2) bits|=4;
  t.max_blk=3;
  Bts(&dv->fs_type,FStf_DISABLE);
  *buf=0;
  if (FBlkRead(&t,buf,1) && *buf==0x33 && t.flags==(FF_WRITE|FF_BUF_DIRTY))
    bits|=8;
  t.flags=FF_WRITE;
  t.de.size=0;
  MemSet(buf,0x25,512);
  if (FBlkWrite(&t,buf,1) && t.fblk_num==2 && !MemCmp(buf,t.clus_buf,512) &&
      t.flags==(FF_WRITE|FF_BUF_DIRTY) && t.de.size==1024 && t.file_clus_num==1)
    bits|=16;
  dv->fs_type=type;
  t.flags=FF_BUF_DIRTY;
  t.fblk_num=1;
  MemSet(buf,0x33,512);
  if (!FBlkWrite(&t,buf,1) && t.fblk_num==1 && *t.clus_buf==0x25) {
    t.flags|=FF_WRITE;
    if (FBlkWrite(&t,buf) && t.fblk_num==2 && !MemCmp(buf,t.clus_buf,512) &&
        t.de.size==1024 && t.clus_buf[512]==0x77) bits|=32;
  }
  if (fat) {
    dv->spc=2;
    if (FBlkRead(&t,buf,2,2) && t.fblk_num==4 && !MemCmp(buf,t.clus_buf,1024))
      bits|=64;
    *buf=0x55;
    if (FBlkWrite(&t,buf,3) && *t.clus_buf==0x33 && t.clus_buf[512]==0x55 &&
        t.file_clus_num==1 && t.fblk_num==4 && t.de.size==2048)
      bits|=128;
    dv->spc=spc;
  }
  Free(t.clus_buf);
  return bits;
}

U0 StreamCalls()
{
  I64 i,j,hits=0,red_state=0,red_callers=0,letter=DrvNextFreeLet('A');
  CBlkDev *bd=BlkDevNextFreeSlot(letter,BDT_RAM);
  CFile *f;
  U0 (*fmt)(U8,Bool);
  U8 *saved=DirCur,*buf=CAlloc(1024),*ram;
  fmt=&FAT32Fmt;
  bd->max_blk=1023;
  if (BlkDevAdd(bd,,FALSE,TRUE)==1 && Drv(letter)) {
    ram=bd->RAM_dsk;
    for (j=0;j<2;j++) {
      if (j) (*fmt)(letter,TRUE);
      stream_callers=stream_state=0;
      f=FOpen("Calls.BIN","w",4);
      if (f) {
        for (i=0;i<20;i++)
          if (!StreamRequest(f,i,buf)) break;
        if (i==20) {
          hits|=StreamHits(f,buf,j)<<(j*6);
          f->flags&=~FF_BUF_DIRTY;
          FClose(f);
        }
      }
      if (!j) {
        red_state=stream_state;
        red_callers=stream_callers;
      }
    }
    "Stream calls %X %X %X %X %X DONE\n",
          red_state,red_callers,stream_state,stream_callers,hits;
    Cd(saved);
    BlkDevDel(bd);
    Free(ram);
  }
  Free(saved);
  Free(buf);
}
StreamCalls;
