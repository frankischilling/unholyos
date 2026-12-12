// Exercise Terry A. Davis's GrBitMap.HC, GrPrimatives.HC and GrComposites.HC.
I64 ink_data[24][32][8],ink_times[9],ink_calls;
CTask *ink_window;

U0 InkTransform(CDC *dc,I64 *x,I64 *y,I64 *z)
{
  ink_calls=ink_calls*31+*x*11+*y*7+*z;
  *x+=dc->x+*z;
  *y+=dc->y-*z;
  *z+=dc->z;
}

U0 InkReset(CDC *dc,I64 i)
{
  dc->flags=0;
  dc->win_task=Fs;
  DCRst(dc);
  DCFill(dc,WHITE);
  DCDepthBufRst(dc);
  dc->x=4; dc->y=3; dc->z=7;
  dc->cur_x=23; dc->cur_y=17;
  dc->nearest_dist=I64_MAX;
  dc->db_z=3;
  dc->color=BLUE;
  if (i&1) dc->color=ROP_XOR+RED;
  if (i&2) dc->color=ROP_MONO+GREEN;
  if (i&4) dc->color|=ROPF_DITHER+(BLACK<<16);
  if (i&8) {
    dc->flags|=DCF_TRANSFORMATION;
    dc->transform=&InkTransform;
  }
  if (i&16) {
    DCExtentsInit(dc);
    dc->flags|=DCF_LOCATE_NEAREST;
  }
  ink_calls=0;
}

U0 InkRecord(CDC *dc,I64 i,I64 j,I64 n)
{
  I64 *a=ink_data[j][i],k,h=0,d=0;
  for (k=0;k<dc->width_internal*dc->height;k++) {
    h=h*31+dc->body[k];
    d=d*31+dc->depth_buf[k];
  }
  a[0]=n; a[1]=h; a[2]=d;
  a[3]=dc->color+dc->thick<<32;
  a[4]=dc->collision_cnt; a[5]=dc->nearest_dist;
  a[6]=dc->flags; a[7]=ink_calls;
  if (dc->flags&DCF_RECORD_EXTENTS) {
    a[3]=a[3]*31+dc->min_x*257+dc->max_x;
    a[6]=a[6]*31+dc->min_y*257+dc->max_y;
  }
}

I64 InkGlyphs(CDC *dc,I64 i,I64 x,I64 y)
{
  I64 k,n=0;
  for (k=0;k<8;k++)
    n+=GrPutChar(dc,x+8*k,y+k,i*8+k);
  return n;
}

I64 InkCovered(CDC *dc,I64 i)
{
  U16 saved[11*8];
  I64 x,y,n,flags=GetRFlags;
  dc->win_task=ink_window;
  dc->flags|=DCF_SCRN_BITMAP;
  if (i&4) dc->flags|=DCF_ON_TOP;
  CLI
  for (y=0;y<8;y++)
    for (x=0;x<11;x++) {
      saved[y*11+x]=gr.win_z_buf[y*TEXT_COLS+x];
      gr.win_z_buf[y*TEXT_COLS+x]=1+((x^y)&1);
    }
  n=InkGlyphs(dc,i,i%13-5,i%10-6);
  n+=InkGlyphs(dc,i,i%9+15,i%15+43);
  for (y=0;y<8;y++)
    for (x=0;x<11;x++)
      gr.win_z_buf[y*TEXT_COLS+x]=saved[y*11+x];
  SetRFlags(flags);
  dc->win_task=Fs;
  return n;
}

U0 InkCase(CDC *dc,I64 i)
{
  I64 j,n,x=i%13-4,y=i%17-4,z=i%8-2;
  for (j=0;j<24;j++) {
    InkReset(dc,i);
    switch (j) {
      case 0: n=InkGlyphs(dc,i,8,4); break;
      case 1: n=InkGlyphs(dc,i,x,y); break;
      case 2: n=InkGlyphs(dc,i,x+31,y+49); break;
      case 3:
        dc->color=ROP_COLLISION;
        n=InkGlyphs(dc,i,x,y);
        break;
      case 4:
        dc->flags|=DCF_DONT_DRAW;
        n=InkGlyphs(dc,i,x-10,y);
        break;
      case 5: n=InkCovered(dc,i); break;
      case 6: n=GrPrint(dc,x,y,"Z\tX\n%s%d","%",i); break;
      case 7: n=GrVPrint(dc,x,y,"A\tB\nC%02X",i); break;
      case 8: n=GrPrint(dc,x,y,"%s","A$$SX,-3$$B$$SY,5$$C\nX"); break;
      case 9: n=GrVPrint(dc,x,y,"%s","A$$SX,4$$B$$SY,-5$$C\nX"); break;
      case 10: n=GrPutChar3(dc,x,y,z,i+128); break;
      case 11: n=GrPrint3(dc,x,y,z,"%02X\n%c %s",i,'A'+i,"[]"); break;
      case 12: n=GrVPrint3(dc,x,y,z,"%d\n%03d",-i,i*3); break;
      case 13: n=GrPrint3(dc,x,y,z,"OK 100%%"); break;
      case 14: n=GrTextBox3(dc,x,y,z,"a\tb\n\r",i%5); break;
      case 15: n=GrTextDiamond3(dc,36+x,27+y,z," X  \n\t\nA\rB ",i%4); break;
      case 16: n=GrTextDiamond3(dc,41,31,z,"abcdefghij",i%7); break;
      case 17: n=GrTextDiamond3(dc,34,31,z,"1\n2\n3\n4\n5\n6\n7",i%3); break;
      case 18:
        dc->thick=i%6+1;
        n=GrArrow3(dc,x,y,z,47,27,3);
        break;
      case 19:
        dc->thick=i%4+1;
        DCSymmetrySet(dc,32,0,32,1);
        dc->flags|=DCF_SYMMETRY;
        if (i&1) dc->flags|=DCF_JUST_MIRROR;
        n=GrArrow3(dc,43,31,5,x+5,27-y,8,1.125,i%3+1,i%6);
        break;
      case 20:
        dc->thick=5;
        DrawStdMs(dc,x,y);
        n=dc->db_z;
        break;
      case 21:
        dc->thick=2;
        DrawWaitMs(dc,x+5,y+7);
        n=dc->db_z;
        break;
      case 22: n=GrArrow3(dc,22,17,z,22,17,5); break;
      case 23:
        n=GrPrint(dc,x,y,"%d%d%d%d%d%d%d%d",i,1,2,3,4,5,6,7);
        n+=GrVPrint3(dc,x+3,y,z,"zero");
        break;
    }
    InkRecord(dc,i,j,n);
  }
}

U0 InkRun()
{
  CDC *dc=DCNew(85,61);
  I64 i,j;
  F64 start;
  ink_window=CAlloc(sizeof(CTask));
  ink_window->pix_left=3; ink_window->pix_top=2;
  ink_window->pix_right=75; ink_window->pix_bottom=55;
  ink_window->scroll_x=-3; ink_window->scroll_y=2;
  ink_window->win_z_num=1;
  DCDepthBufAlloc(dc);
  for (i=0;i<32;i++) InkCase(dc,i);
  DCDel(dc);
  Free(ink_window);
  dc=DCNew(640,480);
  for (j=0;j<3;j++) {
    dc->color=GREEN;
    start=tS;
    for (i=0;i<32768;i++)
      GrPutChar(dc,i%79*8,i%59*8,i);
    ink_times[j]=ToI64((tS-start)*1000000);
    start=tS;
    for (i=0;i<32768;i++)
      GrPutChar(dc,i%79*8+1+(i&3),i%59*8,i);
    ink_times[j+3]=ToI64((tS-start)*1000000);
    start=tS;
    for (i=0;i<2048;i++)
      GrPrint3(dc,i%60*8,i%59*8,0,"Value %04X",i);
    ink_times[j+6]=ToI64((tS-start)*1000000);
  }
  DCDel(dc);
  "INKDATA %X %X %X\n",ink_data,ink_times,gr.fp_draw_ms;
}
