// Compare Terry A. Davis's Adam/Gr/SpriteBitMap.HC with the native editor.
I64 paint_data[16][16][16],paint_times[9];
U8 paint_pixels[16][16][20][32];

I64 PaintHash(U8 *p,I64 n)
{
  I64 h=0;
  while (n-->0) h=h*31+*p++;
  return h;
}

U0 PaintCase(I64 j,I64 i)
{
  I64 w=1+(i*7+j*3)%31,h=1+(i*3+j*5)%17;
  CDC *img=DCNew(w,h),*dc=DCNew(32,20),*brush=NULL;
  I64 x,y,n=i%5-1,x1=4-i,y1=5-j,x2=x1+w,y2=y1+h;
  I64 c=LTRED,b=WHITE,*a=paint_data[j][i];
  I64 old_x=gr_x_offsets[0],old_y=gr_y_offsets[4];
  Seed(j*16+i+1);
  if (j==2 || j==3) b=TRANSPARENT;
  if (j==12) b=BLUE;
  DCFill(img,b);
  if (j!=4)
    for (y=0;y<h;y++)
      for (x=0;x<w;x++) {
        if (j==5) {
          if (x==w-1 && y==h-1) img->body[y*img->width_internal+x]=RED;
        } else if (j==6)
          img->body[y*img->width_internal+x]=YELLOW;
        else if ((x*3+y*7+i)%17<5)
          img->body[y*img->width_internal+x]=(x+y)&15;
        else if ((x*11+y*5)%23==1)
          img->body[y*img->width_internal+x]=TRANSPARENT;
      }
  img->color=ROPF_DITHER+(CYAN<<16)+GREEN;
  img->bkcolor=b;
  img->thick=3;
  DCExtentsInit(img);
  img->cur_x=6; img->cur_y=3;
  img->nearest_dist=I64_MAX;
  img->flags|=DCF_LOCATE_NEAREST;
  switch (j) {
    case 7: c=ROPF_DITHER+(LTBLUE<<16)+CYAN; break;
    case 8: c=ROP_XOR+YELLOW; break;
    case 9: c=ROP_COLLISION; break;
    case 10:
      gr_x_offsets[0]=3;
      gr_y_offsets[4]=-4;
      break;
    case 11:
      c=ROPF_PROBABILITY_DITHER+(RED<<16)+GREEN;
      img->dither_probability_u16=3999*i;
      break;
    case 12: img->flags|=DCF_DONT_DRAW; break;
    case 13:
      brush=img->brush=DCNew(2,2);
      DCFill(brush,RED);
      brush->body[1]=TRANSPARENT;
      break;
    case 14: DCDepthBufAlloc(img); break;
  }
  if (j==1 || j==3 || j==6 || (j==10 && i&1))
    GrBitMapEdEtch(img,n,b);
  else if (j!=4 && j!=5 && j!=15)
    GrBitMapEdAddOutline(img,n,c,b);
  gr_x_offsets[0]=old_x;
  gr_y_offsets[4]=old_y;
  a[0]=img->color;
  a[1]=img->collision_cnt;
  a[2]=img->nearest_dist;
  a[3]=img->min_x; a[4]=img->min_y;
  a[5]=img->max_x; a[6]=img->max_y;
  a[7]=PaintHash(img->body,img->width_internal*h);
  a[8]=RandU16;
  if (img->depth_buf)
    a[8]^=PaintHash(img->depth_buf,img->width_internal*h*4);
  img->brush=NULL;
  DCDel(brush);
  if (j==15 || j==4 || j==5 || i&1)
    GrBitMapEdTrimToExtents(&img,&x1,&y1,&x2,&y2,b);
  a[9]=x1; a[10]=y1; a[11]=x2; a[12]=y2;
  a[13]=img->width;
  a[14]=img->height;
  a[15]=PaintHash(img->body,img->width_internal*img->height);
  DCFill(dc,BLUE);
  GrBitMapEdPrepPersistentDC(dc,x1,y1,img);
  MemCpy(paint_pixels[j][i],dc->body,32*20);
  DCDel(img);
  DCDel(dc);
}

// Place all 512 three-by-three neighborhoods at different byte alignments.
U0 PaintWindows(I64 b,I64 c)
{
  CDC *img=DCNew(161,81),*copy;
  I64 i,k,x,y;
  DCFill(img,b);
  for (i=0;i<512;i++) {
    x=i%32*5+2;
    y=i/32*5+2;
    for (k=0;k<9;k++)
      if (Bt(&i,k))
        img->body[(y+k/3-1)*img->width_internal+x+k%3-1]=c;
  }
  copy=DCExt(img,0,0,160,80);
  GrBitMapEdAddOutline(img,1,c,b);
  GrBitMapEdEtch(copy,1,b);
  for (i=0;i<512;i++) {
    x=i%32*5+2;
    y=i/32*5+2;
    if ((GrPeek(img,x,y)==c)!=(i!=0)) throw('Outline');
    if ((GrPeek(copy,x,y)==c)!=(i==511)) throw('Etch');
  }
  DCDel(copy);
  DCDel(img);
}

U0 PaintTime()
{
  I64 j,x,y,x1,y1,x2,y2;
  F64 t;
  CDC *img;
  for (j=0;j<3;j++) {
    img=DCNew(128,96);
    DCFill(img,WHITE);
    for (y=14;y<80;y+=7)
      for (x=16;x<112;x+=9)
        img->body[y*128+x]=RED;
    t=tS;
    GrBitMapEdAddOutline(img,3,BLUE,WHITE);
    paint_times[j]=ToI64((tS-t)*1000000);
    t=tS;
    GrBitMapEdEtch(img,3,WHITE);
    paint_times[3+j]=ToI64((tS-t)*1000000);
    t=tS;
    x1=y1=0; x2=128; y2=96;
    GrBitMapEdTrimToExtents(&img,&x1,&y1,&x2,&y2,WHITE);
    paint_times[6+j]=ToI64((tS-t)*1000000);
    DCDel(img);
  }
}

U0 PaintRun()
{
  I64 i,j;
  CHashDefineStr *old=HashFind("ST_SPRITE_BITMAP_MENU",Fs->hash_table,HTT_DEFINE_STR),*fresh;
  GrInit4;
  fresh=HashFind("ST_SPRITE_BITMAP_MENU",Fs->hash_table,HTT_DEFINE_STR);
  if (!fresh || fresh==old || fresh->cnt!=27) throw('Menu');
  for (i=0;i<27;i++)
    if (fresh->sub_idx[i]!=old->sub_idx[i]) throw('MenuIdx');
  MemSet(paint_data,0,sizeof(paint_data));
  for (j=0;j<16;j++)
    for (i=0;i<16;i++)
      PaintCase(j,i);
  PaintWindows(0,1);
  PaintWindows(128,129);
  PaintWindows(255,127);
  PaintTime;
  "PAINTDATA %X %X %X\n",paint_data,paint_pixels,paint_times;
}

// Use the original map from Terry A. Davis's Sup1Games/Pilgrims.
I64 paint_map[5];
U8 *paint_src;
CDC *paint_dc;

U0 PaintMap(U8 *path)
{
  F64 t;
  I64 b;
  paint_src=FileRead(path,&paint_map[0]);
  if (!paint_src) throw('NoMap');
  paint_dc=DCLoad(paint_src);
  paint_map[1]=paint_dc->width;
  paint_map[2]=paint_dc->height;
  b=GrPeek(paint_dc,0,0);
  t=tS;
  GrBitMapEdAddOutline(paint_dc,1,LTRED,b);
  paint_map[3]=ToI64((tS-t)*1000000);
  t=tS;
  GrBitMapEdEtch(paint_dc,1,b);
  paint_map[4]=ToI64((tS-t)*1000000);
  "PAINTMAP %X %X %X\n",paint_src,paint_map,paint_dc->body;
}
