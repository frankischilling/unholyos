// Terry A. Davis's Kernel/BlkDev/DskBlkDev.HC. Open images before
// BlkDevAdd has installed any forwarding links.
U8 *piso_outer[8]={
  "","DskCacheInvalidate ","DskChg ","Drv ",
  "BlkRead ","BlkWrite ","BlkWrite BlkWriteZero ","BlkRead RedSeaValidate "
};

Bool PISOStack(I64 m)
{
  I64 i,n,off,*bp=Fs->except_rbp;
  CHash *h;
  U8 *a="",*b=piso_outer[m&7],*c="PISOOpen PrivateImages";
  if (m<8) a="BlkRead RedSeaValidate BlkDevInit ";
  if (m==32) a="Let2Drv FOpen BlkDevInit ";
  for (i=0;i<TASK_EXCEPT_CALLERS;i++) {
    if (!bp || !ChkPtr(bp) || bp[1]!=Fs->except_callers[i]) return FALSE;
    h=FunSegFind(bp[1],&off);
    if (!h || !ChkPtr(h) || !h->str || !ChkPtr(h->str) || off<=0) return FALSE;
    if (!*a) {
      a=b;
      b="";
      if (!*a) a=c;
    }
    n=StrLen(h->str);
    if (!n || StrNCmp(a,h->str,n) || a[n] && a[n]!=' ') return FALSE;
    a+=n;
    if (*a) a++;
    else if (!StrCmp(h->str,"PrivateImages")) return TRUE;
    bp=*bp;
  }
  return FALSE;
}

Bool PISODisk(U8 *name,I64 n)
{
  CFile *f=FOpen(name,"rc");
  U8 *buf,*desc,*root;
  CRedSeaBoot *br;
  CDirEntry *dot;
  Bool ok;
  I64 i;
  if (!f) return FALSE;
  buf=MAlloc(256*BLK_SIZE);
  desc=buf+64*BLK_SIZE;
  br=buf+88*BLK_SIZE;
  root=buf+90*BLK_SIZE;
  dot=root-offset(CDirEntry.start);
  ok=f->de.size==256*BLK_SIZE && FBlkRead(f,buf,0,256) &&
     *desc==1 && !MemCmp(desc+1,"CD001",5) &&
     *(desc+80)(U32 *)==64 && *(desc+152)(U32 *)==90 &&
     desc[DVD_BLK_SIZE]==0 && desc[2*DVD_BLK_SIZE]==2 &&
     desc[3*DVD_BLK_SIZE]==255 && br->signature==MBR_PT_REDSEA &&
     br->signature2==0xAA55 && br->sects==168 && br->root_clus==90 &&
     br->bitmap_sects==1 && br->drv_offset==88 && buf[89*BLK_SIZE]==15 &&
     !StrCmp(dot->name,".") && dot->size==3*BLK_SIZE && dot->clus==90;
  if (n==5 || n==6)
    for (i=0;i<BLK_SIZE;i++)
      if (buf[100*BLK_SIZE+i]!=0x77*(n==5)) ok=FALSE;
  Free(buf);
  FClose(f);
  return ok;
}

I64 piso_states,piso_frames,piso_bytes;
U0 PISOOpen(I64 m,U8 *name)
{
  I64 n=m&7,expect=0,noreg err=0,flags=0;
  Bool writing=24<=m<=33,valid=8<=m<16 || 24<=m<32 || m==33;
  Bool (*init)(CBlkDev *),(*validate)(U8);
  U0 (*invalidate)(CDrv *);
  Bool noreg first=FALSE,noreg again=FALSE,noreg caught=FALSE;
  Bool good,selected=FALSE;
  U8 *dir=DirCur,letter='M',boot=blkdev.boot_drv_let,buf[BLK_SIZE],*rsp;
  CRedSeaBoot *seen=buf;
  CDrv *old,*prev=Fs->cur_dv,dv;
  CBlkDev bd;
  CFile *f;
  init=&BlkDevInit;
  invalidate=&DskCacheInvalidate2;
  validate=&RedSeaValidate;
  if (writing) letter='Q';
  else flags=BDF_READ_ONLY;
  if (m&8) flags|=BDF_READ_CACHE;
  if (m<8 || m==20 || m==23 || m==32) expect='Drv';
  if (m==13 || m==14 || m==21 || m==22) expect='BlkDev';
  if (m>=32) n=0;
  if (!expect && (n==2 || n==3)) selected=TRUE;
  old=blkdev.let_to_drv[letter-'A'];
  MemSet(&dv,0,sizeof(CDrv));
  MemSet(&bd,0,sizeof(CBlkDev));
  MemSet(buf,0x77,BLK_SIZE);
  dv.dv_signature=DRV_SIGNATURE_VAL;
  dv.bd=&bd;
  bd.bd_signature=BD_SIGNATURE_VAL;
  bd.first_drv_let=letter;
  bd.type=BDT_ISO_FILE_READ;
  if (writing) bd.type=BDT_ISO_FILE_WRITE;
  bd.flags=flags;
  bd.blk_size=BLK_SIZE;
  bd.init_root_dir_blks=3;
  bd.drv_offset=dv.drv_offset=88;
  bd.max_blk=255;
  if (m==33) blkdev.boot_drv_let='A';
  else bd.file_dsk_name=AStrNew(name);
  DrvMap(letter,&dv);
  rsp=GetRSP;
  try {
    switch (n) {
      case 0: first=(*init)(&bd); break;
      case 1: DskCacheInvalidate(&dv); first=TRUE; break;
      case 2: DskChg(letter); first=TRUE; break;
      case 3: first=Drv(letter); break;
      case 4: first=BlkRead(&dv,buf,88,1); break;
      case 5: first=BlkWrite(&dv,buf,100,1); break;
      case 6: BlkWriteZero(&dv,100,1); first=TRUE; break;
      case 7: dv.fs_type=FSt_REDSEA; first=(*validate)(letter); break;
    }
    again=(*init)(&bd);
  } catch {
    Fs->catch_except=TRUE;
    err=Fs->except_ch;
    caught=PISOStack(m);
  }
  blkdev.boot_drv_let=boot;
  if (GetRSP==rsp && err==expect && !!err==caught) Bts(&piso_frames,m);
  flags|=BDF_INITIALIZED;
  if (m<8 || m==32) flags|=BDF_INIT_IN_PROGRESS;
  f=bd.file_dsk;
  good=bd.flags==flags && !bd.owning_task && !dv.owning_task && !bd.lock_fwding &&
       Let2Drv(letter)==&dv && selected==(Fs->cur_dv==&dv) &&
       (selected || Fs->cur_dv==prev) && err==expect && again==!expect &&
       first==(!expect && (valid || m==17 || m==18));
  if (valid) {
    good=good && f && f->clus_buf && dv.fs_type==FSt_REDSEA && dv.spc==1 &&
         dv.root_clus==90 && dv.cur_fat_blk && dv.fat1==89 &&
         f->flags==FF_CONTIGUOUS+(FF_WRITE|FF_NEEDS_WRITE)*writing &&
         !StrCmp(bd.file_dsk_name,name);
    if (writing)
      good=good && bd.max_blk==255 && dv.size==168 && f->max_blk==255 &&
           f->de.size==256*BLK_SIZE;
    else
      good=good && bd.max_blk==127 && dv.size==40 && f->max_blk==128 &&
           f->de.size==128*BLK_SIZE+17;
    if (good && !err)
      good=BlkRead(&dv,buf,88,1) && f->fblk_num==89 &&
           seen->root_clus==90;
    else if (good) good=f->fblk_num==90;
  } else if (m<8)
    good=good && f && bd.max_blk==87 && f->max_blk==87 && !f->fblk_num &&
         !dv.size && dv.fs_type==FSt_REDSEA && !dv.cur_fat_blk;
  else if (m==34)
    good=good && f && f->fblk_num==89 && bd.max_blk==255 &&
         dv.size==168 && dv.fs_type==FSt_REDSEA && !dv.cur_fat_blk;
  else if (m==35)
    good=good && !f && bd.max_blk==127 && Fs->except_ch=='File' && !dv.size;
  else good=good && !f && bd.max_blk==255 && !dv.size && !dv.cur_fat_blk;
  if (good) Bts(&piso_states,m);
  if (Fs->cur_dv!=prev) Cd(dir);
  blkdev.let_to_drv[letter-'A']=old;
  if (flags&BDF_READ_CACHE) (*invalidate)(&dv);
  DrvDel(&dv);
  BlkDevDel(&bd);
  if (writing && valid) {
    if (PISODisk(name,n)) Bts(&piso_bytes,m-24);
    Del(name,,,FALSE);
  }
  Free(dir);
}

U0 PrivateImages()
{
  CBlkDev *bd;
  CRedSeaBoot *br;
  U8 *ram=CAlloc(2048*BLK_SIZE),*data=CAlloc(256*BLK_SIZE),*dir=DirCur;
  I64 i;
  U0 (*fmt)(U8,Bool);
  Bool old=Silent(TRUE);
  fmt=&FAT32Fmt;
  piso_frames=piso_states=piso_bytes=0;
  if (DrvNextFreeLet('A')!='A' || Let2Drv('Q',FALSE) || Let2Drv('M',FALSE))
    throw('Drive');
  bd=BlkDevNextFreeSlot('A',BDT_RAM);
  bd->max_blk=2047;
  bd->drv_offset=88;
  bd->RAM_dsk=ram;
  if (BlkDevAdd(bd,,FALSE,TRUE)!=1 || !Drv('A') || Fs->cur_dv->bd!=bd)
    throw('RAM');
  FileWrite("A:/Bad.ISO.C",data,256*BLK_SIZE);
  FileWrite("A:/Short.ISO.C",data,88*BLK_SIZE);
  MemCpy(data,ram,91*BLK_SIZE);
  br=data+88*BLK_SIZE;
  br->sects=40;
  FileWrite("A:/Tail.ISO.C",data,128*BLK_SIZE+17);
  for (i=0;i<8;i++) PISOOpen(i,"A:/Short.ISO.C");
  for (i=8;i<16;i++) PISOOpen(i,"A:/Tail.ISO.C");
  for (i=16;i<24;i++) PISOOpen(i,"A:/Missing.ISO.C");
  for (i=24;i<32;i++) PISOOpen(i,"A:/Write.ISO.C");
  PISOOpen(32,"!:/Bad.ISO.C");
  PISOOpen(33,"A:/DrvQ.ISO.C");
  PISOOpen(34,"A:/Bad.ISO.C");
  (*fmt)('A',TRUE);
  FileWrite("A:/NoAttr.ISO",data,128*BLK_SIZE);
  PISOOpen(35,"A:/NoAttr.ISO");
  Cd(dir);
  BlkDevDel(bd);
  Free(ram);
  Free(data);
  Free(dir);
  Silent(old);
  "Private images %X %X %X DONE\n",piso_states,piso_frames,piso_bytes;
}
PrivateImages;
