U64 BitmapTransformHash(CDC *dc,U64 hash)
{
  I64 i;
  for (i=0;i<dc->width_internal*dc->height;i++) {
    hash=(hash^dc->body[i])*0x100000001B3;
    if (dc->depth_buf)
      hash=(hash^(dc->depth_buf[i]&0xFFFFFFFF))*0x100000001B3;
  }
  return hash;
}

U0 BitmapTransformImage(CDC *img)
{
  I64 x,y,c;
  MemSet(img->body,0xA5,img->width_internal*img->height);
  for (y=0;y<img->height;y++)
    for (x=0;x<img->width;x++) {
      c=(3*x+7*y)%19;
      if (c>=16) c=TRANSPARENT;
      img->body[y*img->width_internal+x]=c;
    }
}

U0 BitmapTransformCases()
{
  CDC *dc,*img=DCNew(33,23),*src;
  U64 hash,old_seed=Fs->rand_seed;
  Bool old_non_timer=Bt(&Fs->task_flags,TASKf_NONTIMER_RAND);
  I64 k,i,x,y,z,ret,checks=0;
  CColorROPU32 color;
  BitmapTransformImage(img);
  for (k=0;k<7;k++) {
    dc=DCNew(97,71);
    BitmapTransformImage(dc);
    if (k!=1) {
      DCDepthBufAlloc(dc);
      for (i=0;i<dc->width_internal*dc->height;i++)
        dc->depth_buf[i]=i%17-2;
    }
    x=-6;y=9;z=7;
    src=img;
    if (k==1 || k==2 || k==6) {
      dc->flags|=DCF_TRANSFORMATION;
      dc->r[0]=3<<31;
      dc->r[1]=1<<31;
      dc->r[4]=-(1<<31);
      dc->r[5]=1<<32;
      dc->r[8]=1<<30;
      dc->r[9]=-(1<<30);
      dc->x=15;dc->y=18;dc->z=4;
      if (k==2) dc->r[0]=-(3<<31);
      if (k==6) DCExtentsInit(dc);
    }
    if (k==3)
      dc->color=ROP_MONO|GREEN|ROPF_DITHER|(YELLOW<<16);
    if (k==4) {
      // Read from the same raster while drawing; traversal order matters.
      src=dc;
      x=3;y=4;z=5;
    }
    if (k==5) {
      dc->color=ROP_MONO|RED|ROPF_PROBABILITY_DITHER|(BLUE<<16);
      dc->dither_probability_u16=32768;
    }
    Seed(0x123456789ABCDEF);
    dc->brush=img;
    dc->db_z=77;
    color=dc->color;
    ret=GrBlot3(dc,x,y,z,src);
    if (ret==1 && dc->color==color && dc->brush==img)
      checks|=1<<k;
    hash=BitmapTransformHash(dc,0xCBF29CE484222325);
    hash=(hash^dc->db_z)*0x100000001B3;
    hash=(hash^Fs->rand_seed)*0x100000001B3;
    if (k==6) {
      hash=(hash^dc->min_x)*0x100000001B3;
      hash=(hash^dc->min_y)*0x100000001B3;
      hash=(hash^dc->max_x)*0x100000001B3;
      hash=(hash^dc->max_y)*0x100000001B3;
    }
    "Bitmap case %d %016X %d %016X\n",k,hash,dc->db_z,Fs->rand_seed;
    dc->brush=NULL;
    DCDel(dc);
  }
  Fs->rand_seed=old_seed;
  if (!old_non_timer) Btr(&Fs->task_flags,TASKf_NONTIMER_RAND);
  DCDel(img);
  "Bitmap cases %X DONE\n",checks;
}

U0 BitmapTransformMeasure()
{
  CDC *dc=DCNew(160,112),*img=DCNew(61,37);
  I64 i,j,elapsed;
  F64 start;
  U64 hash;
  BitmapTransformImage(img);
  DCDepthBufAlloc(dc);
  dc->flags|=DCF_TRANSFORMATION;
  dc->r[0]=3<<31;
  dc->r[1]=1<<31;
  dc->r[4]=-(1<<31);
  dc->r[5]=1<<32;
  dc->x=12;dc->y=42;
  for (j=0;j<3;j++) {
    DCFill(dc,WHITE);
    DCDepthBufRst(dc);
    start=tS;
    for (i=0;i<384;i++)
      GrBlot3(dc,i%13,i%7,16-i%9,img);
    elapsed=ToI64((tS-start)*1000000);
    hash=BitmapTransformHash(dc,0xCBF29CE484222325);
    "Bitmap time %d %016X %d DONE\n",j,hash,elapsed;
  }
  DCDel(img);
  DCDel(dc);
}

BitmapTransformCases;
BitmapTransformMeasure;
