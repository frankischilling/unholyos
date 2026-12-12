// Exercise Terry A. Davis's Adam/Gr/GrBitMap.HC through Adam's own entries.
I64 bmp_data[24][32][12],bmp_times[15];
U8 bmp_src[1024],bmp_out[4096];
U8 *(*bmp_one)(U8 *,U8 *,I64,I64);
U8 *(*bmp_four)(U8 *,U8 *,I64,I64);
I64 (*bmp_minus)(CDC *,I64,I64);
I64 (*bmp_ray)(CDC *,I64 *,I64,I64,I32 *);
CTask *bmp_task;

U8 *BitmapEntry(U8 *name)
{
  CHashFun *fn=HashFind(name,adam_task->hash_table,HTT_FUN);
  if (fn) return fn->exe_addr;
  return NULL;
}

U64 BitmapBytes(U8 *p,I64 n)
{
  U64 h=0;
  while (n-->0) h=h*31+*p++;
  return h;
}

U0 BitmapPlanes(I64 i,I64 j)
{
  U8 data[352],*src=data+48,*dst=data+64,*end;
  I64 k,n=i+1,key=i%16,*a=bmp_data[j][i];
  if (j<2) dst=data+89;
  else if (j<4) dst=src;
  else if (j<6) dst=src-1;
  else dst=src+1;
  if (i==0) n=0;
  if (i==1) n=-1;
  if (i==16) key=-1;
  if (i==17) key=16;
  if (i==18) key=0x100;
  if (i==19) key=TRANSPARENT;
  for (k=0;k<352;k++) data[k]=k*49+i*7;
  if (j&1) end=(*bmp_four)(dst,src,n,key);
  else end=(*bmp_one)(dst,src,n,key);
  a[0]=end-dst;
  a[1]=BitmapBytes(data,352);
}

U0 BitmapCase(CDC *dc,CDC *img,I64 i,I64 j)
{
  I64 *a=bmp_data[j][i],k,x=i%23,y=i%7,w=dc->width_internal,
      size=w*dc->height,n=0,x1=i-5;
  CDC *res=NULL,*copy;
  I32 *db=NULL;
  dc->flags=0;
  DCRst(dc);
  DCDepthBufRst(dc);
  dc->cur_x=8; dc->cur_y=5;
  dc->nearest_dist=I64_MAX;
  dc->db_z=i%11-1;
  dc->color=CYAN;
  dc->bkcolor=WHITE;
  dc->color2=RED;
  if (i&1) dc->flags|=DCF_RECORD_EXTENTS|DCF_LOCATE_NEAREST;
  if (i&2) dc->flags|=DCF_DONT_DRAW;
  if (i&4) dc->flags|=DCF_FILL_NOT_COLOR;
  if (i&8) db=dc->depth_buf;
  if (i&16) dc->color2=RED+ROP_XOR;
  switch (i%7) {
    case 0: dc->color=ROP_XOR+YELLOW; break;
    case 1: dc->color=ROPF_DITHER+(CYAN<<16)+GREEN; break;
    case 2: dc->color=ROP_COLLISION; break;
    case 3:
      dc->color=ROPF_PROBABILITY_DITHER+(BLUE<<16)+RED;
      dc->dither_probability_u16=1789*i;
      break;
    case 4: dc->color=ROP_MONO+BLUE; break;
    case 5: dc->color=ROPF_DITHER+(RED<<16)+ROP_XOR+GREEN; break;
  }
  for (k=0;k<size;k++) {
    dc->body[k]=(k+i)%16;
    if (10<=j<=12) {
      dc->body[k]=RED;
      if (k%w==18 && i&1) dc->body[k]=WHITE;
      if (k%w==3 && i&2) dc->depth_buf[k]=1;
    }
  }
  if (j==12 || j==13 || j==14 && i&1 || j>=16 && i&8) {
    dc->flags|=DCF_SCRN_BITMAP|DCF_ON_TOP;
    dc->win_task=bmp_task;
  }
  Seed(1223+i);
  switch (j) {
    case 8:
      dc->depth_buf[y*w+x]=i%6;
      n=GrPlot0(dc,x,y);
      a[10]=GrPeek0(dc,x,y);
      break;
    case 9:
    case 13: n=GrRect(dc,x-5,y-3,i%18+2,i%9+1); break;
    case 10:
    case 11:
    case 12:
      if (j==11) {
        dc->color2=ROPF_DITHER+RED;
        x1=8+i%8;
      }
      a[10]=(*bmp_minus)(dc,x1,y);
      n=(*bmp_ray)(dc,&x1,y,dc->db_z,db);
      a[11]=x1;
      break;
    case 14: res=DCExt(dc,x+5,8,x-4,y-3); break;
    case 15:
      dc->flags=0;
      copy=DCCopy(dc);
      if (i) copy->body[i*7%size]^=5;
      if (i&1) copy->body[(i%9)*w+w-1]^=3;
      res=DCDiff(dc,copy);
      DCDel(copy);
      break;
    case 16...23:
      img->flags=0;
      if (j>=20) img->flags|=DCF_NO_TRANSPARENTS;
      dc->flags&=~DCF_DONT_DRAW;
      switch (j%4) {
        case 0: dc->color=ROP_EQU+BLUE; break;
        case 1: dc->color=ROP_XOR+BLUE; break;
        case 2: dc->color=ROP_MONO+BLUE; break;
        case 3: dc->color=ROP_COLLISION; break;
      }
      if (i&16) dc->color|=ROPF_PROBABILITY_DITHER+(RED<<16);
      if (j>=20 && i&2) {
        x=i%3*8-8;
        if (i&8) x--;
      } else x=i%19-6;
      n=GrBlot(dc,x,y-2,img);
      a[10]=dc->color;
      a[11]=ToBool(dc->depth_buf);
      break;
  }
  if (res) {
    a[10]=res->width+res->height*65536;
    a[11]=res->x0+res->y0*65536;
    n=BitmapBytes(res->body,res->width_internal*res->height);
    DCDel(res);
  }
  a[0]=n;
  a[1]=BitmapBytes(dc->body,size);
  a[2]=BitmapBytes(dc->depth_buf,size*4);
  a[3]=Fs->rand_seed;
  a[4]=dc->collision_cnt;
  a[5]=dc->nearest_dist;
  a[6]=dc->min_x; a[7]=dc->max_x;
  a[8]=dc->min_y; a[9]=dc->max_y;
  dc->win_task=Fs;
}

U0 BitmapRun()
{
  CDC *dc=DCNew(23,9),*img=DCNew(19,6);
  I64 i,j;
  F64 start;
  U8 *src;
  bmp_one=BitmapEntry("GrBitMap1ToBitMap8");
  bmp_four=BitmapEntry("GrBitMap4ToBitMap8");
  bmp_minus=BitmapEntry("GrRayLenMinus");
  bmp_ray=BitmapEntry("GrRayLen");
  for (i=0;i<256;i++) {
    bmp_src[i]=i; bmp_src[i+256]=i*13;
    bmp_src[i+512]=i^0x63; bmp_src[i+768]=i*29+3;
  }
  (*bmp_one)(bmp_out,bmp_src,256,-1);
  (*bmp_four)(bmp_out+2048,bmp_src,1024,7);
  bmp_task=CAlloc(sizeof(CTask));
  bmp_task->pix_left=3; bmp_task->pix_top=2;
  bmp_task->pix_right=18; bmp_task->pix_bottom=7;
  bmp_task->scroll_x=-2; bmp_task->scroll_y=1; bmp_task->scroll_z=2;
  bmp_task->next_task=sys_winmgr_task;
  DCDepthBufAlloc(dc);
  for (i=0;i<img->width_internal*img->height;i++) {
    img->body[i]=i*13;
    if (!(i%5)) img->body[i]=TRANSPARENT;
    if (!(i%7)) img->body[i]=0;
  }
  for (j=0;j<24;j++)
    for (i=0;i<32;i++)
      if (j<8) BitmapPlanes(i,j);
      else BitmapCase(dc,img,i,j);
  DCDel(img);
  DCDel(dc);
  Free(bmp_task);
  dc=DCNew(640,480);
  img=DCNew(640,480);
  for (i=0;i<640*480;i++) img->body[i]=i*13;
  src=MAlloc(153600);
  for (i=0;i<153600;i++) src[i]=i*37;
  for (j=0;j<3;j++) {
    start=tS;
    for (i=0;i<8;i++) (*bmp_one)(dc->body,src,38400,-1);
    bmp_times[j]=ToI64((tS-start)*1000000);
    start=tS;
    for (i=0;i<8;i++) (*bmp_four)(dc->body,src,153600,i);
    bmp_times[j+3]=ToI64((tS-start)*1000000);
    dc->color=RED;
    start=tS;
    for (i=0;i<8;i++) GrRect(dc,0,0,640,480);
    bmp_times[j+6]=ToI64((tS-start)*1000000);
    dc->color=ROP_XOR;
    img->flags=0;
    start=tS;
    for (i=0;i<8;i++) GrBlot(dc,0,0,img);
    bmp_times[j+9]=ToI64((tS-start)*1000000);
    img->flags=DCF_NO_TRANSPARENTS;
    start=tS;
    for (i=0;i<8;i++) GrBlot(dc,0,0,img);
    bmp_times[j+12]=ToI64((tS-start)*1000000);
  }
  Free(src);
  DCDel(img);
  DCDel(dc);
  "BITMAPDATA %X %X %X\n",bmp_data,bmp_times,bmp_out;
}
