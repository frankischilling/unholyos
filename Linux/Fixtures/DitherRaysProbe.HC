// Compare both directions of Terry A. Davis's GrRayLen on alternating rows.
U8 *dr_rows;

U0 DitherBoundaries()
{
  CDC *dc=DCNew(16,1);
  I64 i,n,*out;
  U8 flag;
  dc->color=RED;
  for (i=0;i<8;i++) {
    flag=0xFF800100>>(8*(i&3));
    MemSet(dc->body,RED,16);
    MemSet(dc->body+3,BLUE,4);
    MemSet(dc->body+7,WHITE,6);
    if (i&4)
      n=GrFloodFill3(dc,4,0,0,flag);
    else
      n=GrFloodFill(dc,4,0,flag);
    out=dr_rows+8192*80+i*24;
    out[0]=n;
    MemCpy(out+1,dc->body,16);
  }
  DCDel(dc);
}

U0 DitherRays()
{
  CDC *dc=DCNew(31,2);
  I64 i,x,y,l,r,seed,*out;
  dr_rows=CAlloc(8192*80+8*24);
  dc->flags&=~(DCF_LOCATE_NEAREST|DCF_RECORD_EXTENTS);
  for (i=0;i<8192;i++) {
    l=i&7;
    r=24+(i>>3&7);
    seed=i>>6&31;
    y=i>>11&1;
    dc->color=ROPF_DITHER|(0xEB<<16)|0x82;
    if (i&4096) {
      dc->flags|=DCF_FILL_NOT_COLOR;
      dc->color|=ROP_MONO;
      dc->color2=0xFE;
    } else {
      dc->flags&=~DCF_FILL_NOT_COLOR;
      dc->color2=0x11;
    }
    MemSet(dc->body,0xFE,64);
    for (x=l;x<=r;x++)
      dc->body[y*32+x]=0x11;
    out=dr_rows+i*80;
    out[0]=GrRayLen(dc,&seed,y);
    out[1]=seed;
    MemCpy(out+2,dc->body,64);
  }
  DCDel(dc);
  DitherBoundaries;
  "DITHERROWS %X %X %X\n",dr_rows,&GrRayLen,&GrRayLenMinus;
}
