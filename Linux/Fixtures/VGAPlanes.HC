I64 VGAPlanePixel(I64 step,I64 row,I64 x)
{
  switch (step) {
    case 0: return 0;
    case 1:
      if ((x+row)&1)
        return row+1;
      return 0;
    default: return (x^(x>>3)^row)&15;
  }
}

Bool VGAPlanesCheck(I64 step)
{
  I64 p,row,b,k,expected,addr,bits;
  Bool okay=TRUE;
  U8 *cache=gr.scrn_image->body;
  I64 index=InU8(0x3CE),old_map;
  OutU8(0x3CE,4);
  old_map=InU8(0x3CF);
  for (p=0;p<4;p++) {
    OutU8(0x3CE,4);
    OutU8(0x3CF,p);
    for (row=0;row<15;row++)
      for (b=0;b<8;b++) {
        bits=0;
        for (k=0;k<8;k++)
          if (VGAPlanePixel(step,row,b*8+k)&(1<<p))
            bits|=1<<k;
        addr=(24+row)*80+16+b;
        expected=rev_bits_table[bits];
        if (text.vga_alias[addr]!=expected || cache[p*38400+addr]!=bits)
          okay=FALSE;
      }
  }
  OutU8(0x3CE,4);
  OutU8(0x3CF,old_map);
  OutU8(0x3CE,index);
  return okay;
}

U0 VGAPlanesProbe()
{
  CDC *dc=gr.dc;
  U8 save[15][64],*dst;
  I64 row,x,step,checks=0;
  for (row=0;row<15;row++)
    MemCpy(save[row],dc->body+(24+row)*dc->width_internal+128,64);
  for (step=0;step<4;step++) {
    for (row=0;row<15;row++) {
      dst=dc->body+(24+row)*dc->width_internal+128;
      for (x=0;x<64;x++)
        dst[x]=VGAPlanePixel(step,row,x);
    }
    if (!step || step==3)
      VGAFlush;
    Refresh(2,TRUE);
    if (VGAPlanesCheck(step))
      checks|=1<<step;
  }
  for (row=0;row<15;row++)
    MemCpy(dc->body+(24+row)*dc->width_internal+128,save[row],64);
  "VGA planes %X\n",checks;
}
VGAPlanesProbe;
