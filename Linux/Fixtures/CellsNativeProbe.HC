// Text cells and VGA colors from Terry A. Davis's GrTextBase.HC
// and GrPalette.HC.
I64 cells_data[16][32][8],cells_times[9],cells_disabled[3];
U32 *cells_buf;

U0 CellsWindow(CTask *task,I64 i)
{
  task->win_left=i%8-3;
  task->win_top=i%7-2;
  task->win_right=task->win_left+20+i;
  task->win_bottom=task->win_top+10+i;
  task->scroll_x=i-15;
  task->scroll_y=15-i;
}

U0 CellsCase(CTask *task,I64 i,I64 j)
{
  U32 *old,source[32];
  U8 border[16];
  I64 *a=cells_data[j][i],k,h=0,x=i%12-4,y=i%7-1,n=0,
      c=0x1234+i,sz=TEXT_ROWS*TEXT_COLS,flags;
  CellsWindow(task,i);
  for (k=0;k<32;k++)
    source[k]=0x12670041+k*257;
  MemSetU32(cells_buf,0xABCD0000,sz);
  flags=GetRFlags;
  CLI
  old=gr.text_base;
  gr.text_base=cells_buf;
  switch (j) {
    case 0: TextBorder(task,x,17,y,9,c,i&1); break;
    case 1: TextBorder(task,-4,i+25,2,i+8,c,i&1); break;
    case 2: TextBorder(task,14,x,9,y,c,i&1); break;
    case 3:
      MemCpy(border,text.border_chars,16);
      for (k=0;k<16;k++) text.border_chars[k]=k+65;
      TextBorder(task,3,17,3,8,c,i%4);
      MemCpy(text.border_chars,border,16);
      break;
    case 4: TextRect(-6,79,i-4,i+36,0x12345600+i); break;
    case 5: TextRect(x,i+65,y,i+33,0xF0000100+i); break;
    case 6: TextRect(i,15,3,i,0xA0F00000+i); break;
    case 7: TextPrint(task,x,y,c,"Item %03d %s %X",i,"#",0xF0+i); break;
    case 8: TextPrint(task,x+14,y,c,"A\tB\nC 100%%"); break;
    case 9: n=TextChar(task,i&1,x,y,c); break;
    case 10: n=TextLenStr(task,x,y,18,c<<8,"0123456789ABCDEFGH"); break;
    case 11: n=TextLenAttrStr(task,x,y,32,source); break;
    case 12:
      TextChar(task,FALSE,10,y,0x1E41);
      n=TextLenAttr(task,x,y,32,c<<8);
      break;
    case 13:
      TextRect(0,79,0,59,i<<8);
      TextBorder(task,4,15,4,10,c,i&1);
      TextPrint(task,4,4,c,"%d%d%d%d%d%d",i,2,3,4,5,6);
      break;
  }
  gr.text_base=old;
  SetRFlags(flags);
  for (k=0;k<sz;k++) h=h*31+cells_buf[k];
  a[0]=n; a[1]=h; a[2]=cells_buf[0]; a[3]=cells_buf[sz-1];
  for (k=0;k<4;k++) a[k+4]=cells_buf[(i+k)*TEXT_COLS+k+1];
}

U0 CellsPalette()
{
  I64 i,j,*a,flags=GetRFlags,level=sys_run_level;
  CBGR48 save[16],p[16],b;
  CHashFun *fn=HashFind("GrPaletteIndicesSet",adam_task->hash_table,HTT_FUN);
  U0 (*reset_indices)();
  if (!fn) return;
  reset_indices=fn->exe_addr;
  CLI
  GrPaletteGet(save);
  InU8(VGAP_INPUT_STAT);
  for (i=0;i<16;i++) {
    OutU8(VGAP_ATTR_INDEX,i);
    OutU8(VGAP_ATTR_DATA_WRITE,15-i);
  }
  GrPaletteColorSet(WHITE,0xFFFFFFFFFFFF);
  sys_run_level=level&~(1<<RLf_VGA);
  (*reset_indices)();
  GrPaletteColorSet(WHITE,0);
  cells_disabled[0]=GrPaletteColorGet(WHITE);
  sys_run_level=level;
  InU8(VGAP_INPUT_STAT);
  OutU8(VGAP_ATTR_INDEX,0);
  cells_disabled[1]=InU8(VGAP_ATTR_DATA_READ);
  cells_disabled[2]=GrPaletteColorGet(WHITE);
  (*reset_indices)();
  for (j=0;j<64;j++) {
    a=&cells_data[14][j/2][(j&1)*4];
    b=0;
    b.r=j<<10+0x1FF;
    b.g=(63-j)<<10+0x3FF;
    b.b=(j*13&63)<<10;
    GrPaletteColorSet(j&15,b);
    a[0]=GrPaletteColorGet(j&15);
    OutU8(VGAP_REG_READ,j&15);
    a[1]=InU8(VGAP_PALETTE_DATA);
    a[2]=InU8(VGAP_PALETTE_DATA);
    a[3]=InU8(VGAP_PALETTE_DATA);
  }
  for (i=0;i<32;i++) {
    a=cells_data[15][i];
    if (i&1) GrPaletteSet(gr_palette_gray);
    else PaletteSetStd;
    GrPaletteGet(p);
    for (j=0;j<4;j++) a[j]=p[(i/2+j)&15];
    InU8(VGAP_INPUT_STAT);
    OutU8(VGAP_ATTR_INDEX,i/2);
    a[4]=InU8(VGAP_ATTR_DATA_READ);
    InU8(VGAP_INPUT_STAT);
    OutU8(VGAP_ATTR_INDEX,0x20);
    OutU8(VGAP_ATTR_DATA_WRITE,0);
    InU8(VGAP_INPUT_STAT);
    a[5]=fp_set_std_palette==&PaletteSetStd;
    a[6]=Bt(&sys_semas[SEMA_VGA],0);
    a[7]=gr_palette_std[i/2];
  }
  GrPaletteSet(save);
  SetRFlags(flags);
}

U0 CellsRun()
{
  I64 i,j,flags;
  F64 start;
  U32 *old;
  CTask *task=CAlloc(sizeof(CTask));
  cells_buf=MAlloc(TEXT_ROWS*TEXT_COLS*sizeof(U32));
  for (i=0;i<32;i++)
    for (j=0;j<14;j++)
      CellsCase(task,i,j);
  CellsPalette;
  task->win_left=task->win_top=task->scroll_x=task->scroll_y=0;
  task->win_right=TEXT_COLS-1;
  task->win_bottom=TEXT_ROWS-1;
  for (j=0;j<3;j++) {
    flags=GetRFlags;
    CLI
    old=gr.text_base;
    gr.text_base=cells_buf;
    start=tS;
    for (i=0;i<4096;i++) TextBorder(task,2,76,2,56,0x1E,i&1);
    cells_times[j]=ToI64((tS-start)*1000000);
    start=tS;
    for (i=0;i<4096;i++) TextRect(0,79,0,59,i);
    cells_times[j+3]=ToI64((tS-start)*1000000);
    start=tS;
    for (i=0;i<4096;i++) TextPrint(task,4,3,0x1E,"Cell %04X",i);
    cells_times[j+6]=ToI64((tS-start)*1000000);
    gr.text_base=old;
    SetRFlags(flags);
  }
  Free(cells_buf);
  Free(task);
  "CELLSOFF %X %X %X\n",cells_disabled[0],cells_disabled[1],cells_disabled[2];
  "CELLSDATA %X %X %X\n",cells_data,cells_times,fp_set_std_palette;
}
