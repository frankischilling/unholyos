U32 FileBMPHash(CFileBMP *bmp)
{
  U32 hash=0x811C9DC5;
  I64 i;
  U8 *ptr=bmp;
  if (bmp)
    for (i=0;i<bmp->file_size;i++)
      hash=(hash^ptr[i])*0x01000193;
  return hash;
}

I64 BMPProtected(CDC *dc)
{
  CBlkDev *bd=Let2BlkDev('B');
  I64 flags=bd->flags,i,bits=0;
  U8 *dst="B:/BMPProbe/Color.BMP",*dir=DirCur;
  bd->flags|=BDF_READ_ONLY;
  for (i=0;i<3;i++) {
    try {
      switch (i) {
        case 0: BMPWrite(dst,dc,24); break;
        case 1: BMPScrnCapture(dst); break;
        case 2: GR2BMPLst("B:/BMPProbe/A.GR.Z","+d",dst); break;
      }
    } catch {
      if (Fs->except_ch=='BlkDev') bits|=1<<i;
      Fs->catch_except=TRUE;
    }
    Cd(dir);
  }
  bd->flags=flags;
  Free(dir);
  if (!progress1 && progress1_max==1 && FileFind("B:/BMPProbe/A.GR.Z"))
    bits|=8;
  progress1=progress1_max=0;
  return bits;
}

U0 FileBMPProbe()
{
  I64 checks=0,x,size;
  U32 raw_hash,rle_hash,rgb_hash;
  CDC *dc=DCNew(8,2),*decoded;
  CDoc *doc;
  CDocBin *bin;
  CBlkDev *ram;
  CFileBMP *raw,*rle,*rgb,*bmp;
  U8 *ptr,*name="B:/BMPProbe/Test.BMP.Z";

  if (!Let2Drv('B',FALSE)) {
    ram=BlkDevNextFreeSlot('B',BDT_RAM);
    ram->max_blk=4095;
    BlkDevAdd(ram,,FALSE,TRUE);
  }
  for (x=0;x<8;x++) {
    dc->body[x]=x;
    dc->body[dc->width_internal+x]=LTRED;
  }
  raw=BMP4To(dc);
  rle=BMPRLE4To(dc);
  rgb=BMP24To(dc);
  raw_hash=FileBMPHash(raw);
  rle_hash=FileBMPHash(rle);
  rgb_hash=FileBMPHash(rgb);
  if (sizeof(CBGR24)==4 && sizeof(CFileBMP)==118 &&
      offset(CFileBMP.end)==54 && offset(CFileBMP.palette)==54 &&
      BMP_COLORS_NUM==16)
    checks|=1;
  if (raw && raw->file_size==126 && raw->header_size==40 &&
      raw->data_offset==118 && raw->bit_cnt==4 &&
      raw->width==8 && raw->height==2 && raw->image_size==8) {
    ptr=raw(U8 *)+raw->data_offset;
    if (ptr[0]==0xCC && ptr[4]==0x01 && ptr[7]==0x67)
      checks|=2;
  }
  if (rle && rle->compression==2 && rle->file_size==132) {
    ptr=rle(U8 *)+rle->data_offset;
    if (ptr[0]==8 && ptr[1]==0xCC && ptr[2]==0 && ptr[3]==0 &&
        ptr[4]==2 && ptr[5]==0x01 && ptr[10]==2 && ptr[11]==0x67 &&
        ptr[12]==0 && ptr[13]==0)
      checks|=4;
  }
  if (rgb && rgb->file_size==118 && rgb->data_offset==54 &&
      rgb->image_size==64 && rgb->bit_cnt==32) {
    ptr=rgb(U8 *)+rgb->data_offset;
    if (ptr[0]==0 && ptr[1]==0 && ptr[2]==255 && ptr[3]==0 &&
        ptr[36]==127 && ptr[37]==0 && ptr[38]==0 && ptr[39]==0)
      checks|=8;
  }
  if (DirMk("B:/BMPProbe") && BMPWrite(name,dc)==126) {
    bmp=FileRead(name,&size);
    if (bmp && size==126 && !MemCmp(bmp,raw,size))
      checks|=0x10;
    Free(bmp);
    decoded=BMPRead(name,,TRUE);
    if (decoded && decoded->body[1]==RED && decoded->body[2]==GREEN &&
        decoded->body[decoded->width_internal]==LTBLUE)
      checks|=0x20;
    DCDel(decoded);
    doc=DocNew;
    DocBMP(doc,name);
    bin=doc->bin_head.next;
    if (doc->head.next!=doc && doc->head.next->type_u8==DOCT_SPRITE &&
        bin!=&doc->bin_head && bin->size)
      checks|=0x40;
    DocDel(doc);
  }
  name="B:/BMPProbe/Fallback.BMP";
  if (BMPWrite(name,dc)==126) {
    bmp=FileRead(name,&size);
    if (bmp && size==126 && !MemCmp(bmp,raw,size))
      checks|=0x1000;
    Free(bmp);
  }
  Free(raw);
  Free(rle);
  Free(rgb);
  DCDel(dc);

  dc=DCNew(16,2);
  MemSet(dc->body,RED,32);
  name="B:/BMPProbe/Flat.BMP";
  if (BMPWrite(name,dc)==126) {
    bmp=FileRead(name,&size);
    decoded=BMPRead(name);
    if (bmp && bmp->compression==2 && decoded &&
        !MemCmp(decoded->body,dc->body,32))
      checks|=0x80;
    DCDel(decoded);
    if (bmp && bmp->compression==2 && size==126) {
      ptr=bmp;
      ptr[size-1]=1;
      if (FileWrite(name,bmp,size)) {
        decoded=BMPRead(name);
        if (decoded && !MemCmp(decoded->body,dc->body,32))
          checks|=0x2000;
        DCDel(decoded);
      }
    }
    Free(bmp);
  }

  name="B:/BMPProbe/Color.BMP";
  if (BMPWrite(name,dc,24)==182) {
    decoded=BMPRead(name);
    if (decoded && !MemCmp(decoded->body,dc->body,32))
      checks|=0x100;
    DCDel(decoded);
  }
  bmp=CAlloc(62);
  bmp->type='BM';
  bmp->file_size=62;
  bmp->data_offset=54;
  bmp->header_size=40;
  bmp->width=1;
  bmp->height=2;
  bmp->planes=1;
  bmp->bit_cnt=24;
  bmp->image_size=8;
  ptr=bmp;
  ptr[54]=255;
  ptr[60]=127;
  name="B:/BMPProbe/RGB24.BMP";
  if (FileWrite(name,bmp,62)) {
    decoded=BMPRead(name);
    if (decoded && decoded->body[0]==RED &&
        decoded->body[decoded->width_internal]==LTBLUE)
      checks|=0x200;
    DCDel(decoded);
  }
  Free(bmp);

  dc->cdt(I64)=1000;
  GRWrite("B:/BMPProbe/A.GR.Z",dc);
  dc->cdt(I64)=5971;
  dc->x0=16;
  MemSet(dc->body,BLUE,32);
  GRWrite("B:/BMPProbe/B.GR.Z",dc);
  checks|=BMPProtected(dc)<<14;
  DCDel(dc);
  if (GR2BMPLst("B:/BMPProbe/?.GR.Z","+d","B:/BMPProbe/Frame%d.BMP.Z",10.0)==2) {
    decoded=BMPRead("B:/BMPProbe/Frame1.BMP.Z");
    if (decoded && decoded->width==640 && decoded->height==480 &&
        decoded->body[0]==RED && decoded->body[16]==BLUE &&
        !FileFind("B:/BMPProbe/A.GR.Z") && !FileFind("B:/BMPProbe/B.GR.Z"))
      checks|=0x400;
    DCDel(decoded);
  }

  name="B:/BMPProbe/Screen.BMP.Z";
  if (BMPScrnCapture(name)==118+640*480/2) {
    bmp=FileRead(name,&size);
    if (bmp && size==118+640*480/2 && bmp->width==640 && bmp->height==480)
      checks|=0x800;
    Free(bmp);
  }
  "BMP bytes %08X %08X %08X\n",raw_hash,rle_hash,rgb_hash;
  "BMP checks %X DONE\n",checks;
}

FileBMPProbe;
