// Exercise Terry A. Davis's cursor and placeholder in Adam/AMouse.HC.
U8 *grab_mouse_pixels;

U0 GrabMouseCanvas(CDC *dc,I64 frame)
{
  MemCpy(grab_mouse_pixels+frame*32*32,dc->body,32*32);
}

U0 GrabMouseProbe()
{
  CDC *dc=DCNew(32,32),*saved=gr.dc2;
  CDoc *doc=DocNew;
  CDocEntry *entry;
  I64 checks=0;
  grab_mouse_pixels=MAlloc(4*32*32);

  DCFill(dc,BLUE);
  dc->flags|=DCF_TRANSFORMATION|DCF_SYMMETRY;
  dc->color=RED;
  DrawGrabMs(dc,7,5,FALSE);
  if (!(dc->flags&(DCF_TRANSFORMATION|DCF_SYMMETRY)) && dc->color==ROP_EQU)
    checks|=1;
  GrabMouseCanvas(dc,0);
  DCFill(dc,BLUE);
  (*gr.fp_draw_grab_ms)(dc,7,5,TRUE);
  GrabMouseCanvas(dc,1);
  if (MemCmp(grab_mouse_pixels,grab_mouse_pixels+32*32,32*32))
    checks|=2;

  DocPrint(doc,"\n\n  ");
  entry=DocSprite(doc,gr.empty_sprite);
  PUSHFD
  CLI
  gr.dc2=dc;
  DCFill(dc,BLUE);
  doc->flags|=DOCF_DO_FULL_REFRESH;
  DocRecalc(doc,RECALCt_TO_SCRN);
  GrabMouseCanvas(dc,2);
  *entry->bin_data->data=0x7F;
  DCFill(dc,BLUE);
  doc->flags|=DOCF_DO_FULL_REFRESH;
  DocRecalc(doc,RECALCt_TO_SCRN);
  GrabMouseCanvas(dc,3);
  gr.dc2=saved;
  POPFD
  if (!MemCmp(grab_mouse_pixels+2*32*32,grab_mouse_pixels+3*32*32,32*32))
    checks|=4;

  DocDel(doc);
  DCDel(dc);
  "GRABMS %X %d\n",checks,SpriteSize(gr.empty_sprite);
  "GRABPIX %X %X %X\n",grab_mouse_pixels,grab_mouse_pixels,grab_mouse_pixels;
}

GrabMouseProbe;
