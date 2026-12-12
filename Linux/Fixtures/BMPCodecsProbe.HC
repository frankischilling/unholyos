I64 bc_results[24],bc_times[12],bc_checks[4];
U8 *bc_name="B:/Codecs.BMP";

I64 BCBytes(U8 *data,I64 size)
{
  I64 hash=0;
  while (size--)
    hash=hash*31+*data++;
  return hash;
}

I64 BCImage(CDC *dc)
{
  if (!dc)
    return -1;
  return BCBytes(dc->body,dc->width_internal*dc->height)*31+dc->color;
}

I64 BCRead(CFileBMP *bmp,Bool dither=FALSE,Bool paint=FALSE)
{
  CDC *dc;
  I64 res;
  if (!FileWrite(bc_name,bmp,bmp->file_size))
    return -1;
  Seed(12345);
  dc=BMPRead(bc_name,dither,paint);
  res=BCImage(dc);
  DCDel(dc);
  return res;
}

U0 BCBench(CFileBMP *bmp,I64 index,Bool dither)
{
  I64 i,hash;
  CDC *dc;
  F64 start;
  if (!FileWrite(bc_name,bmp,bmp->file_size)) {
    Free(bmp);
    bc_checks[1]++;
    return;
  }
  for (i=0;i<3;i++) {
    Seed(12345);
    start=tS;
    dc=BMPRead(bc_name,dither);
    bc_times[index*3+i]=ToI64((tS-start)*1000000);
    hash=BCImage(dc);
    if (i && hash!=bc_results[20+index])
      bc_checks[1]++;
    bc_results[20+index]=hash;
    DCDel(dc);
  }
  Free(bmp);
}

U0 BCMain()
{
  I64 i,j,x,y,hash,old;
  U8 *ptr,*map;
  CDC *dc;
  CBlkDev *ram;
  CFileBMP *bmp,*rle,*rgb;
  CBGR24 color;
  bc_checks[1]=0;
  if (!Let2Drv('B',FALSE)) {
    ram=BlkDevNextFreeSlot('B',BDT_RAM);
    ram->max_blk=8191;
    BlkDevAdd(ram,,FALSE,TRUE);
  }
  dc=DCNew(256,2);
  MemSet(dc->body,5,255);
  dc->body[255]=12;
  for (i=0;i<256;i++)
    dc->body[256+i]=9+i/64;
  old=dc->flags;
  dc->flags|=DCF_SCRN_BITMAP;
  bmp=BMP4To(dc);
  rle=BMPRLE4To(dc);
  rgb=BMP24To(dc);
  bc_checks[0]=BMPWrite(bc_name,dc);
  dc->flags=old;
  DCDel(dc);
  if (!bmp || !rle || !rgb)
    return;
  bc_results[0]=BCBytes(bmp,bmp->file_size);
  bc_results[1]=BCBytes(rle,rle->file_size);
  bc_results[2]=BCBytes(rgb,rgb->file_size);
  bc_results[3]=BCRead(rle);
  rle->width=253;
  bc_results[4]=BCRead(rle);
  rle->width=1;
  rle->height=1;
  ptr=rle(U8 *)+rle->data_offset;
  ptr[0]=2;
  ptr[1]=0xA3;
  ptr[2]=2;
  ptr[3]=0x75;
  ptr[4]=ptr[5]=0;
  bc_checks[2]=BCRead(rle,,TRUE);
  bc_results[5]=BCRead(rgb);
  bc_results[6]=BCRead(rgb,TRUE);
  Free(rle);
  Free(rgb);
  bmp->width=5;
  ptr=bmp(U8 *)+bmp->data_offset;
  for (i=0;i<8;i++)
    ptr[i]=0x12+i*19;
  bc_results[7]=BCRead(bmp);
  bc_results[8]=BCRead(bmp,,TRUE);
  old=ms_paint_palette[1];
  ms_paint_palette[1]=14;
  bc_results[9]=BCRead(bmp,,TRUE);
  ms_paint_palette[1]=old;
  for (i=0;i<16;i++) {
    bmp->palette[i].r=i*11;
    bmp->palette[i].g=255-i*7;
    bmp->palette[i].b=i*35;
  }
  map=BMPPaletteNew(bmp);
  bc_results[10]=BCBytes(map,16);
  Free(map);
  bc_results[11]=BCRead(bmp);
  bmp->width=bmp->height=1;
  bmp->data_offset=0;
  bc_checks[3]=BCRead(bmp,,TRUE);
  bmp->type=0;
  bmp->height=2;
  bmp->bit_cnt=24;
  bmp->data_offset=54;
  ptr=bmp(U8 *)+54;
  for (i=0;i<64;i++)
    ptr[i]=i*53+17;
  for (i=0;i<3;i++) {
    bmp->width=i+5;
    bc_results[12+i*2]=BCRead(bmp);
    bc_results[13+i*2]=BCRead(bmp,TRUE);
  }
  Free(bmp);
  for (i=0;i<2;i++) {
    hash=0;
    Seed(12345);
    for (j=0;j<256;j++) {
      color.r=j;
      color.g=j*7;
      color.b=j*31;
      hash=hash*31+BMP24Color(&color,i);
    }
    bc_results[18+i]=hash;
  }
  dc=DCNew(320,200);
  for (y=0;y<200;y++)
    for (x=0;x<320;x++)
      dc->body[y*320+x]=(y+x/32)&15;
  BCBench(BMP4To(dc),0,FALSE);
  BCBench(BMPRLE4To(dc),1,FALSE);
  BCBench(BMP24To(dc),2,FALSE);
  BCBench(BMP24To(dc),3,TRUE);
  DCDel(dc);
}

I64 bc_width[5],bc_height[5],bc_images[5];

U0 BCFile(U8 *name,I64 index,Bool dither=FALSE)
{
  CDC *dc=BMPRead(name,dither);
  bc_images[index]=BCImage(dc);
  if (dc) {
    bc_width[index]=dc->width;
    bc_height[index]=dc->height;
    DCDel(dc);
  }
}

U0 BCDisc()
{
  Seed(12345);
  BCFile("Logo128x152.BMP",0);
  BCFile("TOSTheme.BMP",1);
  BCFile("A10.BMP",2);
  BCFile("VanGogh/Cafe.BMP",3,TRUE);
  BCFile("VanGogh/Elephants.BMP",4,TRUE);
  "BCMEDIA %X %X %X\n",bc_width,bc_height,bc_images;
}

BCMain;
"CODECS %X %X %X\n",bc_results,bc_times,bc_checks;
