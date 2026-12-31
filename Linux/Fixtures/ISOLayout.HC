// Build small RedSea DVDs on a RAM disk. Compare the directory, extent
// and loader fields from Terry A. Davis's DskISORedSea.HC.
U8 *layout_src="B:/LayoutDir",*layout_iso="B:/Layout.ISO.C",
   *layout_stage="B:/LayoutDir/Stage.BIN.C",*layout_pad="B:/LayoutDir/A.BIN.C";
I64 layout_bytes,layout_header,layout_shift;

U0 LayoutDisc(I64 m,U8 *data)
{
  I64 n=m%8*BLK_SIZE+1,pad=m/8,len,clus,ret,sectors,blocks;
  U8 *image,*boot;
  CRedSeaBoot *br;
  CDirEntry *de;
  if (m==32) n=pad=0;
  if (!(m&7)) {
    if (m>8) Del(layout_pad);
    if (pad) FileWrite(layout_pad,data,pad*BLK_SIZE);
  }
  FileWrite(layout_stage,data,n);
  ret=RedSeaISO(layout_iso,layout_src,layout_stage);
  image=FileRead(layout_iso,&len);
  blocks=CeilI64(90+ret,4);
  if (ret!=1+pad+CeilI64(n,BLK_SIZE)/BLK_SIZE || !image ||
      len!=blocks*BLK_SIZE) goto done;
  br=image+88*BLK_SIZE;
  boot=image+21*DVD_BLK_SIZE;
  if (br->signature!=0x88 || br->signature2!=0xAA55 ||
      br->root_clus!=90 || br->drv_offset!=88 || br->sects!=blocks-88 ||
      br->bitmap_sects!=1 || *(image+16*DVD_BLK_SIZE+80)(U32 *)!=blocks/4 ||
      *(image+16*DVD_BLK_SIZE+152)(U32 *)!=br->root_clus) goto done;
  de=image+90*BLK_SIZE+2*CDIR_SIZE-offset(CDirEntry.start);
  if (pad) {
    if (StrCmp(de->name,"A.BIN.C") || de->size!=pad*BLK_SIZE ||
        de->clus!=91 || MemCmp(image+91*BLK_SIZE,data,de->size)) goto done;
    de(U8 *)+=CDIR_SIZE;
  }
  if (StrCmp(de->name,"Stage.BIN.C") || de->size!=n) goto done;
  clus=de->clus;
  if (!n && clus || n && (clus!=91+pad || clus*BLK_SIZE+n>len ||
      MemCmp(image+clus*BLK_SIZE,data,n))) goto done;
  Bts(&layout_bytes,m);
  sectors=CeilI64(n,DVD_BLK_SIZE)/DVD_BLK_SIZE+!!(clus&3);
  if (StrCmp(boot+71,"Loading TempleOS") ||
      *(boot+136)(U32 *)!=clus/4 || *(boot+140)(U16 *)!=sectors ||
      *(boot+142)(U16 *)!=(clus&3)) goto done;
  if (n) Bts(&layout_shift,clus&3);
  Bts(&layout_header,m);
done:
  Free(image);
  Del(layout_iso);
}

U0 LayoutCacheOff(CDrv *dv)
{
  DskCacheInvalidate(dv);
  dv->bd->flags&=~BDF_READ_CACHE;
}

// Only setup and cleanup enable the read cache. Restore the drive before
// RedSeaISO walks the tree and writes the image.
Bool LayoutTree(CDrv *dv,Bool remove)
{
  U8 path[256];
  I64 i;
  Bool res=FALSE,enable=!(dv->bd->flags&BDF_READ_CACHE);
  try {
    if (enable) {
      dv->bd->flags|=BDF_READ_CACHE;
      DskCacheInvalidate(dv);
    }
    if (remove) {
      DelTree(layout_src);
      res=!FileFind(layout_src);
    } else {
      StrCpy(path,layout_src);
      for (i=0;i<66;i++) {
        CatPrint(path,"/X");
        if (!DirMk(path)) break;
      }
      res=i==66;
    }
    if (enable) LayoutCacheOff(dv);
  } catch
    if (enable) LayoutCacheOff(dv);
  return res;
}

Bool LayoutLinks(U8 *img)
{
  I64 i,parent=90,attr=RS_ATTR_DIR|RS_ATTR_CONTIGUOUS;
  U8 *self=".";
  CDirEntry *de;
  for (i=90;i<=156;i++) {
    de=img+i*BLK_SIZE-offset(CDirEntry.start);
    if (de->attr!=attr || StrCmp(de->name,self) ||
        de->clus!=i || de->size!=BLK_SIZE) return FALSE;
    de(U8 *)+=CDIR_SIZE;
    if (de->attr!=attr || StrCmp(de->name,"..") ||
        de->clus!=parent || de->size) return FALSE;
    de(U8 *)+=CDIR_SIZE;
    if (i<156) {
      if (de->attr!=attr || StrCmp(de->name,"X") ||
          de->clus!=i+1 || de->size!=BLK_SIZE) return FALSE;
      de(U8 *)+=CDIR_SIZE;
    }
    if (*de->name) return FALSE;
    self="X";
    parent=i;
  }
  return TRUE;
}

I64 LayoutDepth(CDrv *dv)
{
  U8 *img;
  I64 n,res=0,cache=dv->bd->flags&BDF_READ_CACHE;
  CRedSeaBoot *br;
  if (LayoutTree(dv,FALSE) && (dv->bd->flags&BDF_READ_CACHE)==cache &&
      RedSeaISO(layout_iso,layout_src)==67) {
    img=FileRead(layout_iso,&n);
    br=img+88*BLK_SIZE;
    if (img && n==160*BLK_SIZE && br->sects==72 && br->root_clus==90)
      res=LayoutLinks(img);
    Free(img);
    Del(layout_iso);
  }
  if (!LayoutTree(dv,TRUE) || (dv->bd->flags&BDF_READ_CACHE)!=cache) res=0;
  return res;
}

Bool LayoutSite(I64 i,U8 *name)
{
  I64 j,off,*bp=Fs->except_rbp;
  CHash *h;
  for (j=0;j<=i;j++) {
    if (!bp || !ChkPtr(bp) || bp[1]!=Fs->except_callers[j]) return FALSE;
    if (j<i) bp=*bp;
  }
  h=FunSegFind(bp[1],&off);
  return h && ChkPtr(h) && h->str && ChkPtr(h->str) &&
         off>0 && !StrCmp(h->str,name);
}

Bool LayoutStack(I64 m)
{
  I64 i=0;
  if (m==0) {
    if (!LayoutSite(i++,"DrvChk") || !LayoutSite(i++,"Let2Drv") ||
        !LayoutSite(i++,"DirContextNew") || !LayoutSite(i++,"IsDir")) return FALSE;
  } else if (m==1 || m==3) {
    if (!LayoutSite(i++,"DrvNextFreeLet")) return FALSE;
  } else if (m==4) {
    if (!LayoutSite(i++,"DrvMakeFreeSlot")) return FALSE;
  } else if (!LayoutSite(i++,"BlkDevNextFreeSlot")) return FALSE;
  if (m<3 && !LayoutSite(i++,"RedSeaISO")) return FALSE;
  if ((m==6 || m==7) && !LayoutSite(i++,"ATAMount")) return FALSE;
  return LayoutSite(i++,"LayoutFailure") && LayoutSite(i,"ISOLayout");
}

Bool LayoutFailure(I64 m)
{
  CBlkDev *slots[3],*saved=blkdev.blkdevs,*table=NULL;
  U8 buf[STR_LEN],*rsp;
  I64 i,n=0,tag='Drv';
  Bool ok=FALSE;
  if (m==2 || m>=5) tag='BlkDev';
  if (m==1) {
    // Nest Q, R and S so that each file has its own writable parent.
    for (i=0;i<3;i++) {
      slots[i]=BlkDevNextFreeSlot('Q'+i,BDT_ISO_FILE_WRITE);
      slots[i]->drv_offset=88;
      slots[i]->max_blk=639-i*256;
      StrPrint(buf,"B:/Layout%d.ISO.C",i);
      if (i) *buf='Q'+i-1;
      slots[i]->file_dsk_name=AStrNew(buf);
      if (BlkDevAdd(slots[i],,TRUE,TRUE)!=1) goto done;
      n++;
    }
  }
  if (m==2 || m==7) {
    table=CAlloc(BLKDEVS_NUM*sizeof(CBlkDev));
    for (i=0;i<BLKDEVS_NUM;i++) table[i].bd_signature=BD_SIGNATURE_VAL;
    blkdev.blkdevs=table;
  }
  rsp=GetRSP;
  try {
    switch (m) {
      case 0: RedSeaISO(layout_iso,"Z:/Absent");break;
      case 1: case 2: RedSeaISO(layout_iso,layout_src);break;
      case 3: DrvNextFreeLet('!');break;
      case 4: DrvMakeFreeSlot('!');break;
      case 5: BlkDevNextFreeSlot('A',BDT_ATA);break;
      case 6: ATAMount('A',BDT_ATA,0,0,0);break;
      case 7: ATAMount('Z',BDT_ATAPI,0,0,0);break;
    }
  } catch {
    Fs->catch_except=TRUE;
    if (table) blkdev.blkdevs=saved;
    ok=Fs->except_ch==tag && LayoutStack(m);
  }
  if (table) blkdev.blkdevs=saved;
  if (GetRSP!=rsp) ok=FALSE;
done:
  Free(table);
  while (n) {
    i=--n;
    BlkDevDel(slots[i]);
    StrPrint(buf,"B:/Layout%d.ISO.C",i);
    if (i) *buf='Q'+i-1;
    Del(buf);
  }
  return ok && !FileFind(layout_iso);
}

U0 ISOLayout()
{
  I64 i,deep=0,errors=0;
  CDrv *dv=Let2Drv('B',FALSE);
  CBlkDev *ram=NULL;
  U8 *disk=NULL,*data=MAlloc(4096);
  Bool old=Silent(TRUE);
  layout_bytes=layout_header=layout_shift=0;
  if (!dv) {
    ram=BlkDevNextFreeSlot('B',BDT_RAM);
    ram->max_blk=2047;
    ram->RAM_dsk=disk=CAlloc(2048*BLK_SIZE);
    if (BlkDevAdd(ram,,FALSE,TRUE)==1) dv=Let2Drv('B');
  }
  if (dv && dv->bd->type==BDT_RAM && dv->fs_type==FSt_REDSEA &&
      !Let2Drv('Q',FALSE) && !Let2Drv('R',FALSE) && !Let2Drv('S',FALSE) &&
      !FileFind(layout_iso) && DirMk(layout_src)) {
    for (i=0;i<4096;i++) data[i]=i*97+(i>>6);
    for (i=0;i<=32;i++) LayoutDisc(i,data);
    Del(layout_stage);
    for (i=0;i<8;i++)
      if (LayoutFailure(i)) Bts(&errors,i);
    // A missing directory prints a diagnostic and returns to its caller.
    RedSeaISO(layout_iso,"B:/NoInput");
    if (!FileFind(layout_iso) && DrvNextFreeLet('Q')=='Q') errors|=256;
    deep=LayoutDepth(dv);
  }
  if (ram && ram->bd_signature==BD_SIGNATURE_VAL) BlkDevDel(ram);
  Free(disk);
  Free(data);
  Silent(old);
  "ISO layout %X %X %X %d %X DONE\n",
      layout_bytes,layout_header,layout_shift,deep,errors;
}
ISOLayout;
