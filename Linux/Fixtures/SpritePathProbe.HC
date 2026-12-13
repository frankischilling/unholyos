// Terry A. Davis's Adam/Gr/GrSpritePlot.HC reads a polyline length
// at every segment, but captures the number of packed steps once.
I64 path_data[16][16][112],path_times[10];
I64 path_calls,path_order,path_group,path_index;
CSprite *path_elem;

U0 PathTransform(CDC *dc,I64 *x,I64 *y,I64 *z)
{
  I32 *p;
  path_order=path_order*31+*x*37+*y*13+*z;
  if (++path_calls==1) {
    if (path_group==13) {
      path_elem->nu.num=2+path_index%6;
      p=&path_elem->nu.u;
      p[2]=14;
      p[4]=4;
    } else {
      path_elem->npu.num=1;
      path_elem->npu.u[1]^=0xE7;
    }
  }
}

U0 PathCase(I64 j,I64 i)
{
  CDC *dc=DCNew(29,24);
  U8 buf[512],*b=buf;
  I64 *a=path_data[j][i],k,x=14,y=12,z=i-3,n=8+i;
  CSprite *sp;
  I32 *p;
  MemSet(buf,0,sizeof(buf));
  MemSet(dc->body,WHITE,32*24);
  dc->color=i+1;
  dc->cur_x=7; dc->cur_y=11;
  dc->db_z=77;
  dc->nearest_dist=111;
  dc->min_x=dc->min_y=I64_MAX;
  dc->max_x=dc->max_y=I64_MIN;
  path_calls=path_order=0;
  path_group=j; path_index=i;
  if (j>=14) {
    b=dc->body+8*32;
    MemSet(b,0,64);
    y=8;
  }
  path_elem=sp=b-offset(CSprite.start);
  switch (j) {
    case 0: n=i; break;
    case 1: n=256+i; dc->color|=ROP_MONO; break;
    case 2: n=768+i; dc->color|=ROP_XOR; break;
    case 3: x=i*2-2; y=i-3; break;
    case 4: x=30-i; y=26-i; dc->color|=ROP_XOR; break;
    case 5: x=I64_MAX-i; z=I64_MIN+i; break;
    case 6: dc->flags|=DCF_DONT_DRAW|DCF_RECORD_EXTENTS; x=i-4; break;
    case 7: dc->flags|=DCF_RECORD_EXTENTS|DCF_LOCATE_NEAREST; break;
    case 8: dc->color=ROP_COLLISION; dc->bkcolor=BLACK; break;
    case 9: dc->color=ROPF_DITHER+(BLUE<<16)+RED; break;
    case 10: DCDepthBufAlloc(dc); dc->color|=ROP_XOR; break;
    case 11: dc->thick=i%5+2; break;
    case 12:
    case 13:
      dc->flags|=DCF_TRANSFORMATION;
      dc->transform=&PathTransform;
      break;
    case 14: x=13+i%3; n=32+i; break;
    case 15: x=10+i%5; break;
  }
  if (j==13) {
    sp->type=SPT_POLYLINE;
    sp->nu.num=7-i%6;
    p=&sp->nu.u;
    for (k=0;k<14;k++) p[k]=(i+k*5)%13-6;
  } else if (j==15) {
    sp->type=SPT_TEXT;
    StrCpy(sp->ps.st,"Wxyz");
  } else {
    sp->type=SPT_POLYPT;
    sp->npu.num=n;
    for (k=0;k<(n*3+7)/8;k++) sp->npu.u[k]=i*79+k*37;
  }
  Sprite3(dc,x,y,z,b,TRUE);
  a[0]=dc->flags; a[1]=dc->color; a[2]=dc->db_z;
  a[3]=dc->thick; a[4]=dc->nearest_dist; a[5]=dc->collision_cnt;
  a[6]=dc->min_x; a[7]=dc->min_y; a[8]=dc->max_x; a[9]=dc->max_y;
  a[10]=path_calls; a[11]=path_order;
  if (dc->depth_buf)
    for (k=0;k<32*24;k++) a[12]=a[12]*31+dc->depth_buf[k];
  MemCpy(a+16,dc->body,32*24);
  DCDel(dc);
}

U0 PathRun()
{
  CDC *dc;
  CSprite *sp;
  U8 *b=CAlloc(16384);
  I64 i,j;
  F64 start;
  MemSet(path_data,0,sizeof(path_data));
  for (j=0;j<16;j++)
    for (i=0;i<16;i++)
      PathCase(j,i);
  dc=DCNew(29,24);
  dc->color=ROP_XOR+GREEN;
  sp=b-offset(CSprite.start);
  sp->type=SPT_POLYPT;
  sp->npu.num=32768;
  for (i=0;i<12288;i+=3) {
    sp->npu.u[i]=0x88;
    sp->npu.u[i+1]=0xC6;
    sp->npu.u[i+2]=0xFA;
  }
  for (j=0;j<2;j++) {
    if (j) dc->flags|=DCF_RECORD_EXTENTS|DCF_DONT_DRAW;
    Sprite3(dc,14,12,5,b);
    for (i=0;i<5;i++) {
      start=tS;
      Sprite3(dc,14,12,5,b);
      path_times[5*j+i]=ToI64((tS-start)*1000000);
    }
  }
  DCDel(dc);
  Free(b);
  "PATHDATA %X %X %X\n",path_data,path_times,&Sprite3;
}
