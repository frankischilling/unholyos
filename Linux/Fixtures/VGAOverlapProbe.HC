I64 vga_overlap_phase,vga_overlap_bits;
U8 *vga_overlap_buffer,*vga_overlap_src,*vga_overlap_cache;
U0 (*vga_overlap_final)(CDC *dc);

U0 VGAOverlapDraw(CDC *dc)
{
  // Start the pattern at a boundary between 32-row write bands.
  I64 plane_bytes=38400,pos=7*32*80,plane,index,map;
  MemSet(dc->body,BLACK,dc->width_internal*dc->height);
  switch (vga_overlap_phase++) {
    case 0:
      VGAFlush;
      break;
    case 1:
      vga_overlap_buffer[pos]=0xA3;
      gr.dc1->body=vga_overlap_buffer;
      gr.scrn_image->body=vga_overlap_buffer+plane_bytes-8;
      break;
    case 2:
      index=InU8(0x3CE);
      OutU8(0x3CE,4);
      map=InU8(0x3CF);
      for (plane=0;plane<4;plane++) {
        OutU8(0x3CF,plane);
        // Each plane's cache write feeds the next plane one word earlier.
        if (text.vga_alias[pos-plane*8]==0xC5)
          vga_overlap_bits|=1<<plane;
      }
      OutU8(0x3CF,map);
      OutU8(0x3CE,index);
      gr.dc1->body=vga_overlap_src;
      gr.scrn_image->body=vga_overlap_cache;
      gr.fp_final_scrn_update=vga_overlap_final;
      VGAFlush;
      break;
  }
}

U0 VGAOverlapProbe()
{
  vga_overlap_phase=0;
  vga_overlap_bits=0;
  vga_overlap_buffer=CAlloc(5*38400);
  vga_overlap_src=gr.dc1->body;
  vga_overlap_cache=gr.scrn_image->body;
  vga_overlap_final=gr.fp_final_scrn_update;
  gr.fp_final_scrn_update=&VGAOverlapDraw;
  Refresh(4,TRUE);
  Free(vga_overlap_buffer);
  "VGA overlap %X DONE\n",vga_overlap_bits;
}

VGAOverlapProbe;
