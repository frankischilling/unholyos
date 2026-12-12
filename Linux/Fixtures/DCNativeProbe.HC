// Device contexts from Terry A. Davis's Adam/Gr/GrDC.HC.
I64 dr_data[17][32][8],dr_times[6],dr_seed;

I64 DRNext()
{
  dr_seed=dr_seed*6364136223846793005+1442695040888963407;
  return dr_seed;
}

U64 DRHash(U8 *p,I64 size)
{
  U64 h=0;
  while (size--) h=h*31+*p++;
  return h;
}

U0 DRLight(CDC *dc,I64 *a,CD3I32 *p,CD3I32 *q,CD3I32 *r,I64 color)
{
  I64 j;
  for (j=0;j<4;j++) {
    (*dc->lighting)(dc,p,q,r,color+(j<<12));
    *a++=dc->color;
    *a++=dc->dither_probability_u16;
  }
}

U0 DRLights(I64 i,CDC *dc)
{
  CD3I32 p,q,r;
  I64 j,k;
  MemSet(&q,0,sizeof(q));
  p.x=i+1; p.y=p.z=0;
  r.x=r.z=0; r.y=1;
  DRLight(dc,dr_data[0][i],&p,&q,&r,i&15);
  r.z=i-15;
  DRLight(dc,dr_data[1][i],&r,&q,&p,i&15);
  DRLight(dc,dr_data[2][i],&p,&q,&p,i&15);
  dc->ls.x=65536;
  dc->ls.y=-65536;
  dc->ls.z=1;
  for (j=i;j<64;j+=32) {
    if (j<32) k=54; else k=32;
    p.x=DRNext>>k; p.y=DRNext>>k; p.z=DRNext>>k;
    q.x=DRNext>>k; q.y=DRNext>>k; q.z=DRNext>>k;
    r.x=DRNext>>k; r.y=DRNext>>k; r.z=DRNext>>k;
    DRLight(dc,dr_data[3+j/32][j%32],&p,&q,&r,j&15);
  }
  p.x=i+1; p.y=p.z=0;
  MemSet(&q,0,sizeof(q));
  r.x=r.z=0; r.y=12345+i;
  dc->ls.z=65536;
  DRLight(dc,dr_data[5][i],&p,&q,&r,i&15);
  // Rounding the square sum before Sqrt moves a component by one.
  p.x=1;
  switch (i&3) {
    case 0: r.z=-1189260739; r.y=1565609870; break;
    case 1: r.z=-1714380523; r.y=962482388; break;
    case 2: r.z=-1961820253; r.y=129355550; break;
    case 3: r.z=-1963980496; r.y=90846740; break;
  }
  if (i&4) p.x=-1;
  dc->ls.y=65536;
  dc->ls.z=0;
  DRLight(dc,dr_data[14][i],&p,&q,&r,i&15);
}

U0 DRBitmap(I64 i,CDC *dc)
{
  I64 *a=dr_data[6][i],j,n=dc->width_internal*dc->height,sz,used;
  CDC *alias,*copy,*loaded;
  U8 *raw;
  dc->color=LTGREEN;
  dc->bkcolor=RED;
  dc->color2=BLUE;
  dc->x=i;
  dc->thick=23;
  dc->collision_cnt=123;
  dc->flags|=DCF_SYMMETRY|DCF_TRANSFORMATION|DCF_JUST_MIRROR;
  dc->r[0]=7<<32;
  dc->palette[RED]=0x123456789ABC;
  DCExtentsInit(dc);
  DCFill(dc,0x1AA);
  DCRst(dc);
  a[0]=DRHash(dc,offset(CDC.brush));
  a[1]=DRHash(dc->r,128);
  a[2]=dc->r_norm;
  a[3]=DRHash(&dc->x,16);
  a[4]=DRHash(&dc->collision_cnt,48);
  a[5]=DRHash(dc->body,n);
  a[6]=dc->transform==&DCTransform && dc->lighting==&DCLighting;
  a[7]=dc->mem_task==Fs && dc->win_task==Fs;
  DCDepthBufAlloc(dc);
  dc->depth_buf[n-1]=-123;
  dc->palette[BLUE]=i;
  dc->r[5]=-3<<32;
  alias=DCAlias(dc);
  a=dr_data[7][i];
  a[0]=DRHash(alias,offset(CDC.brush));
  a[1]=DRHash(alias->r,128);
  a[2]=alias->body==dc->body && alias->depth_buf==dc->depth_buf;
  a[3]=alias->alias==dc && alias->r!=dc->r;
  a[4]=alias->transform==&DCTransform && alias->lighting==&DCLighting;
  a[5]=alias->mem_task==Fs && alias->win_task==Fs;
  alias->body[n-1]=i;
  a[6]=dc->body[n-1];
  a[7]=alias->depth_buf[n-1];
  alias->depth_buf=NULL;
  DCDel(alias);
  a=dr_data[8][i];
  copy=DCCopy(dc);
  a[0]=DRHash(copy,offset(CDC.brush));
  a[1]=DRHash(copy->r,128);
  a[2]=copy->body!=dc->body && copy->depth_buf!=dc->depth_buf;
  a[3]=copy->r_norm;
  a[4]=copy->transform==&DCTransform && copy->lighting==&DCLighting;
  a[5]=!copy->mem_task && copy->win_task==Fs;
  a[6]=DRHash(copy->depth_buf,n*4);
  DCDepthBufRst(copy);
  a[7]=DRHash(copy->depth_buf,n*4);
  DCDel(copy);
  a=dr_data[9][i];
  for (j=0;j<n;j++) dc->body[j]=(j*37+i)&15;
  a[0]=DCColorChg(dc,i&15,0x1FF);
  a[1]=DRHash(dc->body,n);
  a[2]=DCColorChg(dc,0x1FF,0);
  a[3]=DCColorChg(dc,-1,3);
  a[4]=DCColorChg(dc,0,0);
  DCMono(dc,TRANSPARENT,0x123,-1);
  a[5]=DRHash(dc->body,n);
  DCMono(dc,0x1FF,GREEN,BLUE);
  a[6]=DRHash(dc->body,n);
  DCClear(dc);
  a[7]=DRHash(dc->body,n);
  for (j=0;j<n;j++)
    if (j%7) dc->body[j]=i; else dc->body[j]=j;
  dc->x0=-i;
  dc->y0=i;
  if (i&1) MemCpy(dc->palette,gr_palette_std,COLORS_NUM*sizeof(CBGR48));
  for (j=0;j<2;j++) {
    a=dr_data[10+j][i];
    raw=DCSave(dc,&sz,j*DCSF_COMPRESSED);
    loaded=DCLoad(raw,&used);
    a[0]=sz;
    a[1]=DRHash(raw,sz);
    a[2]=used;
    a[3]=DRHash(loaded,offset(CDC.brush));
    a[4]=DRHash(loaded->body,n);
    a[5]=!loaded->transform && !loaded->lighting;
    a[6]=loaded->r_norm;
    a[7]=DRHash(loaded->r,128);
    Free(raw);
    DCDel(loaded);
  }
  a=dr_data[12][i];
  copy=DCNew(1+i,3,,TRUE);
  a[0]=DRHash(copy,offset(CDC.brush));
  a[1]=!copy->body && !copy->depth_buf;
  a[2]=copy->transform==&DCTransform && copy->lighting==&DCLighting;
  a[3]=copy->mem_task==Fs && copy->win_task==Fs;
  a[4]=DCSize(NULL);
  a[5]=!DCCopy(NULL);
  a[6]=!DCDepthBufRst(copy);
  a[7]=DCSize(dc)==MSize2(dc)+MSize2(dc->body)+MSize2(dc->depth_buf);
  DCDel(copy);
  a=dr_data[13][i];
  for (j=0;j<n;j++) dc->body[j]=j+i;
  for (j=0;j<4;j++) {
    a[2*j]=DCColorChg(dc,(i+j*64)&255,7);
    a[2*j+1]=DRHash(dc->body,n);
  }
  // An edited CDC may have a short final word. Include the untouched tail.
  a=dr_data[15][i];
  dc->height=1;
  dc->width_internal=9+i%8;
  for (j=0;j<24;j++) dc->body[j]=i+((j&1)<<7);
  a[0]=DCColorChg(dc,i+128,255);
  a[1]=DRHash(dc->body,24);
  a[2]=DCColorChg(dc,i,0);
  a[3]=DRHash(dc->body,24);
  DCMono(dc,255,-1,1);
  a[4]=DRHash(dc->body,24);
  DCMono(dc,1,0x201,0x101);
  a[5]=DRHash(dc->body,24);
  a[6]=DCColorChg(dc,-255,0);
  a[7]=DRHash(dc->body,24);
}

I64 DRScreen(CDC *dc,I64 i)
{
  I64 r=dc->palette[i&15];
  if (dc->lighting==&DCLighting) r|=1<<56;
  if (dc->transform==&DCTransform) r|=1<<57;
  return r;
}

U0 DRRun()
{
  CD3I32 p,q,r;
  I64 i,j;
  F64 t;
  CDC *dc;
  dr_seed=97531;
  for (i=0;i<32;i++) {
    dc=DCNew(i+1,i%9+3);
    DRLights(i,dc);
    DRBitmap(i,dc);
    DCDel(dc);
    dr_data[16][i][0]=DRScreen(gr.dc,i);
    dr_data[16][i][1]=DRScreen(gr.dc1,i);
    dr_data[16][i][2]=DRScreen(gr.dc2,i);
    dr_data[16][i][3]=DRScreen(gr.dc_cache,i);
    dr_data[16][i][4]=DRScreen(gr.scrn_image,i);
    dr_data[16][i][5]=DRScreen(gr.zoomed_dc,i);
    dr_data[16][i][6]=DRScreen(gr.pen_brushes[1],i);
    dr_data[16][i][7]=DRScreen(gr.even_pen_brushes[1],i);
  }
  dc=DCNew(640,480);
  p.x=13; p.y=37; p.z=-11;
  q.x=-7; q.y=0; q.z=12;
  r.x=25; r.y=-9; r.z=2;
  for (j=0;j<3;j++) {
    t=tS;
    for (i=0;i<8192;i++) (*dc->lighting)(dc,&p,&q,&r,i&15);
    dr_times[j]=ToI64((tS-t)*1000000);
    for (i=0;i<640*480;i++) dc->body[i]=i&15;
    t=tS;
    DCColorChg(dc,3,5);
    DCColorChg(dc,5,7);
    DCMono(dc,7,3,4);
    DCMono(dc,4,1,2);
    dr_times[3+j]=ToI64((tS-t)*1000000);
  }
  DCDel(dc);
  "DRDATA %X %X %X\n",dr_data,dr_times,gr.dc2->lighting;
}
