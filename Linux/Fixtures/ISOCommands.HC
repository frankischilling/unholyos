// Compare Terry A. Davis's DskISORedSea.HC on a scratch RAM disk.
// Large sizes below occur only in the directory records passed to Pass1.
I64 iso_states,iso_callers;

I64 ISOCountExtents()
{
  CDirEntry *p=CAlloc(100*sizeof(CDirEntry));
  I64 (*count)(CDirEntry *);
  I64 i,total=0,bits=0;
  count=&RedSeaISOPass1;
  for (i=0;i<15;i++) {
    if (i) p[i-1].next=&p[i];
    p[i].size=i*257;
    total+=CeilU64(p[i].size,BLK_SIZE);
    if ((*count)(p)==total+CeilU64((i+4)*64,BLK_SIZE)) Bts(&bits,i);
  }
  p->next=NULL;
  p->size=0x1FFFFFFFE00;
  if ((*count)(p)==0x20000000000) bits|=1<<15;
  p->size=0x20000000001;
  if ((*count)(p)==0x20000000400) bits|=1<<16;
  p->size=I64_MAX;
  if ((*count)(p)==0x8000000000000200) bits|=1<<17;
  p->size=-1;
  if ((*count)(p)==512) bits|=1<<18;
  p->size=-513;
  if (!(*count)(p)) bits|=1<<19;
  MemSet(p,0,100*sizeof(CDirEntry));
  for (i=0;i<90;i++) {
    p[i].attr=RS_ATTR_DIR;
    p[i].sub=&p[i+1];
    p[i+1].size=865;
    if ((*count)(p)!=(i+4)*BLK_SIZE) break;
  }
  if (i==90) bits|=1<<20;
  if ((*count)(NULL)==512) bits|=1<<21;
  p->sub=NULL;
  if ((*count)(p)==1024) bits|=1<<22;
  p->next=&p[1];
  if ((*count)(p)==0xBA00 && p->next==&p[1]) bits|=1<<23;
  Free(p);
  return bits;
}

Bool ISOSite(I64 i,U8 *name)
{
  I64 j,off,*bp=Fs->except_rbp;
  CHash *h;
  for (j=0;j<=i;j++) {
    if (!bp || !ChkPtr(bp) || bp[1]!=Fs->except_callers[j]) return FALSE;
    if (j<i) bp=*bp;
  }
  h=FunSegFind(bp[1],&off);
  return h && ChkPtr(h) && h->str && ChkPtr(h->str) && off>0 &&
         !StrCmp(h->str,name);
}

Bool ISOStack(I64 m)
{
  I64 i=0;
  if (m==7 || m==8) {
    if (!ISOSite(i++,"BlkWrite") || !ISOSite(i++,"FBlkWrite")) return FALSE;
  } else {
    if (!ISOSite(i++,"Let2Drv")) return FALSE;
    if (m!=1 && !ISOSite(i++,"FOpen")) return FALSE;
  }
  if (m==4 || m==8) {
    if (!ISOSite(i++,"RedSeaISO9660Stage1")) return FALSE;
  } else if (!ISOSite(i++,"RedSeaISO9660")) return FALSE;
  return ISOSite(i++,"ISOPrefixView") && ISOSite(i,"ISOCommands");
}

// Check variable fields separately, then compare the full sector with
// the value measured on the original DVD, including its zero padding.
Bool ISOSector(U8 *x,I64 i,I64 size,U32 root,I64 stage,Bool empty)
{
  I64 j,digest=0,n=!empty+!!(stage&3);
  U32 noreg lba=stage>>2;
  if (i==16 || i==18) {
    if (*(x+80)(U32 *)!=size || *(x+84)(U32 *)!=EndianU32(size) ||
        *(x+152)(U32 *)!=root || *(x+156)(U32 *)!=EndianU32(root))
      return FALSE;
    MemSet(x+80,0,8);
    MemSet(x+152,0,8);
  }
  if (i==21) {
    if (*(x+136)(U32 *)!=lba || *(x+140)(U16 *)!=n ||
        *(x+142)(U16 *)!=(stage&3)) return FALSE;
    MemSet(x+136,0,8);
  }
  for (j=0;j<DVD_BLK_SIZE;j++) digest=digest*33+x[j];
  switch (i) {
    case 16: return digest==0xDE7E8A9808E2046C;
    case 17: return digest==0x7FD5BE80A9AA8420;
    case 18: return digest==0x86036A6118C2884D;
    case 19: return digest==0xEF78EB98BEA0A058;
    case 20: return digest==0x49C075105BA0AE7F;
    case 21: return digest==0x49C8D9B34318A12C;
  }
  return FALSE;
}

Bool ISOInspect(U8 *buf,I64 m,I64 count,I64 offset,U32 root,I64 stage)
{
  I64 i,j,n;
  Bool desc=!m || 10<=m<=15;
  U8 *x;
  I64 val;
  for (i=0;i*4<count;i++) {
    x=buf+i*DVD_BLK_SIZE;
    n=MinI64(4,count-i*4)*BLK_SIZE;
    if (n==DVD_BLK_SIZE && (desc && 16<=i<=20 || (m==2 || m==9) && i==21)) {
      if (!ISOSector(x,i,count/4,root,stage,m==9)) return FALSE;
    } else {
      val=0x57;
      if (desc && n==DVD_BLK_SIZE && i*4<offset) val=0;
      for (j=0;j<n;j++)
        if (x[j]!=val) return FALSE;
    }
  }
  return TRUE;
}

U0 ISOPrefixView(I64 m)
{
  U8 *name="B:/ICommand.ISO.C",*stage="B:/ICommand.BIN.C";
  U8 *buf=MAlloc(96*BLK_SIZE),*stk=GetRSP;
  U0 (*desc)(U8 *,U8),(*loader)(U8 *,U8 *);
  CDrv *dv=Let2Drv('B'),fake,*old=blkdev.let_to_drv['S'-'A'];
  CBlkDev dev;
  CDirEntry de;
  CFile *f;
  I64 noreg error=0;
  I64 base[5],count=96,code=0,offset=dv->bd->drv_offset,root=dv->root_clus;
  Bool ok;
  desc=&RedSeaISO9660;
  loader=&RedSeaISO9660Stage1;
  MemSet(buf,0x57,96*BLK_SIZE);
  if (m==10) count=70;
  if (m==16) count=85;
  if (m==1 || m==4 || 6<=m<=8) code='Drv';
  if (m!=7 && m!=8) FileWrite(name,buf,count*BLK_SIZE);
  if (m==9) FileWrite(stage,buf,0);
  else FileWrite(stage,buf,781);
  if (!FileFind(stage,&de,FUF_JUST_FILES)) goto done;
  Free(de.full_name);
  if (11<=m<=15) {
    base[0]=0; base[1]=3; base[2]=17; base[3]=80; base[4]=92;
    MemSet(&fake,0,sizeof(CDrv));
    MemSet(&dev,0,sizeof(CBlkDev));
    fake.dv_signature=DRV_SIGNATURE_VAL;
    fake.bd=&dev;
    fake.root_clus=root=0x123456789ABC;
    dev.drv_offset=offset=base[m-11];
    DrvMap('S',&fake);
  }
  try {
    switch (m) {
      case 0: case 7: case 10: (*desc)(name,'B'); break;
      case 1: (*desc)(name,'!'); break;
      case 2: case 8: case 9: case 16: (*loader)(name,stage); break;
      case 3: (*loader)(name,"B:/IMissing.BIN.C"); break;
      case 4: (*loader)("!:/Bad.ISO.C",stage); break;
      case 5: (*loader)(name,"!:/Bad.BIN.C"); break;
      case 6: (*desc)("!:/Bad.ISO.C",'B'); break;
      default: (*desc)(name,'S');
    }
  } catch {
    error=Fs->except_ch;
    Fs->catch_except=TRUE;
    if (error==code && ISOStack(m)) Bts(&iso_callers,m);
  }
  if (11<=m<=15) blkdev.let_to_drv['S'-'A']=old;
  if (!code && !error && GetRSP==stk) Bts(&iso_callers,m);
  f=FOpen(name,"rc");
  if (m==7 || m==8) ok=!f;
  else ok=f && FSize(f)==count*BLK_SIZE && FBlkRead(f,buf,0,count) &&
          ISOInspect(buf,m,count,offset,root,de.clus);
  if (ok && code==error && GetRSP==stk) Bts(&iso_states,m);
  FClose(f);
done:
  Del(stage);
  Del(name);
  Free(buf);
}

I64 ISOCursor()
{
  U8 *name="B:/ICommand.ISO.C",*buf=MAlloc(BLK_SIZE);
  I64 q=DrvNextFreeLet('Q');
  CBlkDev *bd=BlkDevNextFreeSlot(q,BDT_ISO_FILE_WRITE);
  CFile *f,*owner;
  I64 bits=0;
  bd->file_dsk_name=AStrNew(name);
  bd->drv_offset=88;
  bd->max_blk=255;
  bd->init_root_dir_blks=2;
  if (BlkDevAdd(bd,,TRUE,TRUE)==1) {
    owner=bd->file_dsk;
    owner->fblk_num=33;
    RedSeaISO9660(name,q);
    if (owner->fblk_num==33) bits|=1;
    f=FOpen(name,"wc+");
    if (f && FBlkRead(f,buf,64,1) && buf[0]==1 &&
        owner->fblk_num==33 && f->fblk_num==65) bits|=2;
    if (bits&2 && FBlkWrite(f,buf,64,1) && owner->fblk_num==33 &&
        f->fblk_num==65) bits|=4;
    FClose(f);
    if (owner->fblk_num==33) bits|=8;
    BlkDevDel(bd);
    Del(name);
  }
  Free(buf);
  return bits;
}

U0 ISOCommands()
{
  I64 i,sizes=ISOCountExtents,cursor=0;
  CDrv *dv=Let2Drv('B',FALSE);
  CBlkDev *ram=NULL;
  U8 *data=NULL;
  iso_states=iso_callers=0;
  if (!dv) {
    ram=BlkDevNextFreeSlot('B',BDT_RAM);
    ram->max_blk=1023;
    ram->RAM_dsk=data=CAlloc(1024*BLK_SIZE);
    if (BlkDevAdd(ram,,FALSE,TRUE)==1) dv=Let2Drv('B');
  }
  if (dv && dv->bd->type==BDT_RAM && dv->fs_type==FSt_REDSEA &&
      dv->drv_offset>=88 && !Let2Drv('S',FALSE)) {
    for (i=0;i<17;i++) ISOPrefixView(i);
    cursor=ISOCursor;
  }
  if (ram && ram->bd_signature==BD_SIGNATURE_VAL) BlkDevDel(ram);
  Free(data);
  "ISO commands %X %X %X %X DONE\n",sizes,iso_states,iso_callers,cursor;
}
ISOCommands;
