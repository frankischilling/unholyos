U0 VGAUncachedOverlapDraw(CDC *dc)
{
  VGAOverlapDraw(dc);
  if (vga_overlap_phase==2)
    gr.scrn_image->body+=dev.uncached_alias(I64);
}

U0 VGAUncachedOverlapProbe()
{
  vga_overlap_phase=0;
  vga_overlap_bits=0;
  vga_overlap_buffer=CAlloc(5*38400);
  if (vga_overlap_buffer(U64)<0x100000000) {
    vga_overlap_src=gr.dc1->body;
    vga_overlap_cache=gr.scrn_image->body;
    vga_overlap_final=gr.fp_final_scrn_update;
    gr.fp_final_scrn_update=&VGAUncachedOverlapDraw;
    Refresh(4,TRUE);
  }
  Free(vga_overlap_buffer);
  "VGA uncached overlap %X DONE\n",vga_overlap_bits;
}

VGAUncachedOverlapProbe;
