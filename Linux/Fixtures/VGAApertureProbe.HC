U0 VGAApertureProbe()
{
  U64 words[4];
  U8 *source=gr.dc1->body,*cache=gr.scrn_image->body;
  I64 width=gr.zoomed_dc->width_internal,height=gr.zoomed_dc->height;
  I64 zoom=gr.scrn_zoom,index,seq,map,mask,p,m,expected,checks=0;

  words[0]=0xA3;
  words[1]=0x96;
  words[2]=0xF1;
  words[3]=0x82;
  CLI
  index=InU8(0x3CE);
  seq=InU8(0x3C4);
  OutU8(0x3CE,4);
  map=InU8(0x3CF);
  OutU8(0x3CF,0);
  OutU8(0x3C4,2);
  mask=InU8(0x3C5);
  OutU8(0x3C5,15);
  MemSet(text.vga_alias,0,32);
  gr.dc1->body=words;
  gr.scrn_image->body=0xA0000;
  gr.zoomed_dc->width_internal=64;
  gr.zoomed_dc->height=1;
  gr.scrn_zoom=1;
  LBtr(&sys_semas[SEMA_FLUSH_VGA_IMAGE],0);
  GrUpdateVGAGraphics;
  for (p=0;p<4;p++) {
    OutU8(0x3CF,p);
    for (m=1;m<4;m++) {
      expected=0;
      if (m==p)
        expected=words[m];
      if (text.vga_alias[m*8]!=expected)
        break;
    }
    if (m==4 && text.vga_alias[0]==rev_bits_table[words[p]])
      checks|=1<<p;
  }
  gr.scrn_zoom=zoom;
  gr.zoomed_dc->height=height;
  gr.zoomed_dc->width_internal=width;
  gr.scrn_image->body=cache;
  gr.dc1->body=source;
  OutU8(0x3CF,map);
  OutU8(0x3CE,index);
  OutU8(0x3C5,mask);
  OutU8(0x3C4,seq);
  VGAFlush;
  STI
  "VGA aperture %X DONE\n",checks;
}

VGAApertureProbe;
