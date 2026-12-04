Bool AdamHexCells(CDoc *doc,CDocEntry *entry,I64 row,I64 col,U8 *expected)
{
  I64 flags=GetRFlags,x=entry->x+col+Fs->win_left-doc->line_start_col,
      y=entry->y+row+Fs->win_top-doc->top_line_num;
  U32 *cell=gr.text_base+y*TEXT_COLS+x;
  Bool okay=TRUE;
  CLI
  DocRecalc(doc,RECALCt_TO_SCRN);
  while (*expected && okay)
    if ((*cell++&0xFF)!=*expected++) okay=FALSE;
  SetRFlags(flags);
  return okay;
}

I64 AdamHexDisplay()
{
  CDoc *saved=Fs->put_doc,*doc=DocNew;
  CDocEntry *entry,*absolute,*dft;
  U8 bytes[128],*address;
  I64 res=0;

  MemSet(bytes,0,sizeof(bytes));
  bytes[0]='A';
  bytes[1]=2;
  bytes[2]=0x49;
  bytes[16]='~';
  doc->win_task=Fs;
  Fs->put_doc=doc;
  DocD(bytes,17);
  entry=doc->head.next;
  if (entry->type_u8==DOCT_HEX_ED && entry->data==bytes &&
      entry->len==17 && entry->hex_ed_width==16 && entry->max_col==51 &&
      entry->de_flags&DOCEF_ZERO_BASED && doc->cur_entry==entry->next) res|=1;

  if (AdamHexCells(doc,entry,0,0,"00000000 41") &&
      AdamHexCells(doc,entry,1,0,"00000010 7E") &&
      AdamHexCells(doc,entry,0,57,"A.I")) res|=2;

  doc->x=entry->x+16;
  doc->y=entry->y;
  DocRecalc(doc,RECALCt_FIND_CURSOR);
  if (doc->cur_entry==entry && doc->cur_col==5 && doc->x==entry->x+16) {
    DocPutKey(doc,'/');
    if (bytes[2]==0xFF && doc->cur_col==6) res|=64;
    bytes[2]=0x49;
    doc->cur_col=5;
    DocPutKey(doc,'B');
    if (bytes[2]==0x4B && doc->cur_col==6) res|=4;
  }
  doc->x=entry->x+57;
  doc->y=entry->y;
  DocRecalc(doc,RECALCt_FIND_CURSOR);
  if (doc->cur_entry==entry && doc->cur_col==32 && doc->x==entry->x+57) {
    DocPutKey(doc,'Z');
    if (bytes[0]=='Z' && AdamHexCells(doc,entry,0,9,"5A")) res|=8;
  }

  doc->cur_entry=&doc->head;
  doc->cur_col=0;
  DocDm(bytes,16);
  absolute=entry->next;
  address=MStrPrint("%08tX",bytes);
  if (absolute->type_u8==DOCT_HEX_ED && absolute->data==bytes &&
      !(absolute->de_flags&DOCEF_ZERO_BASED) &&
      AdamHexCells(doc,absolute,0,0,address)) res|=16;
  Free(address);
  DocD(bytes);
  dft=absolute->next;
  if (dft->type_u8==DOCT_HEX_ED && dft->len==128 &&
      dft->de_flags&DOCEF_ZERO_BASED) res|=32;
  Fs->put_doc=saved;
  DocDel(doc);
  return res;
}

I64 AdamHexClip()
{
  CDoc *saved=Fs->put_doc,*doc=DocNew;
  CDocEntry *entry;
  I64 flags=GetRFlags,old_right=Fs->win_right,old_scroll=Fs->scroll_x,
      old_display=Fs->display_flags,res=0,x,y;
  U8 bytes[2];
  U32 *cell;

  WinHorz(1,78);
  bytes[0]='A';
  bytes[1]=2;
  doc->win_task=Fs;
  Fs->put_doc=doc;
  DocD(bytes,2);
  entry=doc->head.next;
  x=entry->x+Fs->win_left-doc->line_start_col;
  y=entry->y+Fs->win_top-doc->top_line_num;
  cell=gr.text_base+y*TEXT_COLS+x;

  CLI
  Fs->scroll_x=-8;
  Fs->win_right=x+10;
  Btr(&Fs->display_flags,DISPLAYf_NO_BORDER);
  cell[-1]='~';
  cell[10]='~';
  cell[11]='~';
  DocRecalc(doc,RECALCt_TO_SCRN);
  if ((cell[-1]&0xFF)=='~' && (cell[8]&0xFF)=='4' &&
      (cell[9]&0xFF)=='1' && (cell[10]&0xFF)=='~' &&
      (cell[11]&0xFF)=='~') res|=1;
  Bts(&entry->de_flags,DOCEf_BORDER_PLOT);
  DocRecalc(doc,RECALCt_TO_SCRN);
  if (entry->de_flags&DOCEF_BORDER_PLOT &&
      (cell[-1]&0xFF)=='0' && (cell[10]&0xFF)=='~' &&
      (cell[11]&0xFF)=='0') res|=2;
  Fs->display_flags=old_display;
  Fs->scroll_x=old_scroll;
  Fs->win_right=old_right;
  SetRFlags(flags);

  Fs->put_doc=saved;
  WinMax;
  DocDel(doc);
  return res;
}

I64 AdamHexBinaries()
{
  CDoc *doc=DocNew;
  CDocBin *bin=CAlloc(sizeof(CDocBin));
  I64 res=0;
  bin->tag=StrNew("binary resource");
  bin->data=MAlloc(8);
  bin->size=8;
  bin->use_cnt=2;
  QueIns(bin,&doc->bin_head);
  DocBinDel(doc,bin);
  if (doc->bin_head.next==bin && doc->bin_head.last==bin && bin->use_cnt==1)
    res|=1;
  DocBinDel(doc,bin);
  if (doc->bin_head.next==&doc->bin_head && doc->bin_head.last==&doc->bin_head)
    res|=2;
  DocDel(doc);
  return res;
}

I64 AdamHexDump()
{
  CDoc *saved=Fs->put_doc,*src=DocNew,*out=DocNew;
  CDocEntry *line;
  U8 *body;
  I64 res=0;
  out->flags|=DOCF_NO_CURSOR;
  DocPrint(src,"first\nsecond");
  Fs->put_doc=out;
  DocDump(src);
  body=DocSave(out);
  if (body && !StrCmp(body,"first\nsecond")) res|=1;
  Free(body);
  DocClear(out);
  line=DocPutLine(NULL,src->head.next);
  body=DocSave(out);
  if (line && line->tag && !StrCmp(line->tag,"second") && body &&
      !StrCmp(body,"first\n")) res|=2;
  Fs->put_doc=saved;
  Free(body);
  DocDel(out);
  DocDel(src);
  return res;
}

U0 AdamDocHexProbe()
{
  I64 view,bins,dump,clip;
  WinMax;
  view=AdamHexDisplay;
  bins=AdamHexBinaries;
  dump=AdamHexDump;
  clip=AdamHexClip;
  "Adam hex %X %X %X %X DONE\n",view,bins,dump,clip;
}

AdamDocHexProbe;
