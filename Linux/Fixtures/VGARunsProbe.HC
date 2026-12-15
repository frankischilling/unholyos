// Check the VGA read maps after Terry A. Davis's GrUpdateVGAGraphics.
Bool VGARunsRead(U8 *src,U8 *image,U8 *plane)
{
  I64 p,i;
  if (InU8(0x3C4)!=2 || InU8(0x3C5)!=8 || MemCmp(src,image,4*38400))
    return FALSE;
  for (p=0;p<4;p++) {
    OutU8(0x3CE,4);
    OutU8(0x3CF,p);
    MemCpy(plane,text.vga_alias,38400);
    for (i=0;i<38400;i++)
      if (plane[i]!=rev_bits_table[src[p*38400+i]])
        return FALSE;
  }
  return TRUE;
}

U0 VGARunsProbe()
{
  I64 i,p,index,map,seq,mask,checks=0,zoom=gr.scrn_zoom;
  U8 *source=gr.dc1->body,*cache=gr.scrn_image->body,*table=rev_bits_table;
  U8 *src=MAlloc(4*38400),*image=MAlloc(4*38400),*plane=MAlloc(38400);
  U8 custom[256];

  for (i=0;i<256;i++)
    custom[i]=(i*73)^0xB6;
  for (i=0;i<4*38400;i++)
    src[i]=i^(i>>8);
  MemCpy(image,src,4*38400);
  CLI
  index=InU8(0x3CE);
  OutU8(0x3CE,4);
  map=InU8(0x3CF);
  seq=InU8(0x3C4);
  OutU8(0x3C4,2);
  mask=InU8(0x3C5);
  gr.scrn_zoom=1;
  gr.dc1->body=src;
  gr.scrn_image->body=image;
  rev_bits_table=custom;
  VGAFlush;
  GrUpdateVGAGraphics;
  if (VGARunsRead(src,image,plane))
    checks|=1;

  // Leave gaps between 66-word runs, crossing 32-row band boundaries.
  for (p=0;p<4;p++)
    for (i=0;i<38400;i++)
      if ((i/8+p)%67)
        src[p*38400+i]^=0x55;
  GrUpdateVGAGraphics;
  if (VGARunsRead(src,image,plane))
    checks|=2;

  // The first word looks up byte 8 before the next cache store changes it.
  rev_bits_table=image;
  image[8]=0x93;
  src[0]=8;
  image[0]=0;
  src[8]=0xA2;
  GrUpdateVGAGraphics;
  OutU8(0x3CE,4);
  OutU8(0x3CF,0);
  if (text.vga_alias[0]==0x93 && image[8]==0xA2)
    checks|=4;
  rev_bits_table=table;
  gr.scrn_image->body=cache;
  gr.dc1->body=source;
  gr.scrn_zoom=zoom;
  OutU8(0x3CF,map);
  OutU8(0x3CE,index);
  OutU8(0x3C4,2);
  OutU8(0x3C5,mask);
  OutU8(0x3C4,seq);
  VGAFlush;
  STI
  Free(plane);
  Free(image);
  Free(src);
  "VGA runs %X DONE\n",checks;
}

VGARunsProbe;
