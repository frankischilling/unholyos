// DCSave and DCLoad in Terry A. Davis's Adam/Gr/GrDC.HC write the size last.
U0 DCStorageProbe()
{
  CDC *dc=DCNew(13,8),*copy;
  CHeapCtrl *save=Fs->data_heap,*temp=HeapCtrlInit(,Fs,save->bp),*empty;
  CBlkPool *bp=CAlloc(sizeof(CBlkPool));
  CArcCompress *arc;
  I64 i,size,bytes,bits=0,stamp=0x123456789ABCDEF,body_size,
      palette_size=COLORS_NUM*sizeof(CBGR48),expected;
  U8 *raw,*packed,*p;
  Bool single=SingleUser(TRUE),was_raw=Raw(TRUE);
  empty=HeapCtrlInit(,Fs,bp);
  MemSet(dc->body,BLUE,128);
  dc->palette[RED]=0x123456789ABC;
  raw=DCSave(dc,,0);
  packed=DCSave(dc);
  arc=packed+offset(CDC.end)+palette_size;
  for (i=0;i<9;i++) {
    size=stamp;
    if (i>=7) expected='Compress'; else expected='OutMem';
    try {
      if (i<7) Fs->data_heap=empty;
      switch (i) {
        case 0: Free(DCSave(dc,&size,0)); break;
        case 1: Free(DCSave(dc,&size)); break;
        case 2: DCDel(DCLoad(raw,&size)); break;
        case 3: DCDel(DCLoad(packed,&size)); break;
        case 4: DCDel(DCLoad(raw,&size,Fs)); break;
        case 5: DCDel(DCLoad(packed,&size,Fs)); break;
        case 6: DCDel(DCLoad(packed,&size,temp)); break;
        case 7:
          arc->compression_type=0;
          DCDel(DCLoad(packed,&size,temp));
          break;
        case 8:
          arc->compression_type=CT_7_BIT;
          arc->expanded_size=mem_mapped_space+1;
          DCDel(DCLoad(packed,&size,temp));
          break;
      }
      Fs->data_heap=save;
    } catch {
      Fs->data_heap=save;
      if (size==stamp && !empty->used_u8s && Fs->except_ch==expected)
        bits|=1<<i;
      Fs->catch_except=TRUE;
    }
  }
  Free(packed);
  Free(raw);
  // Alias the size output to the timestamp in each input header.
  for (i=0;i<2;i++) {
    dc->cdt=stamp;
    p=DCSave(dc,&dc->cdt,i*DCSF_COMPRESSED);
    bytes=dc->cdt;
    arc=p+offset(CDC.end)+palette_size;
    if (i) body_size=arc->compressed_size; else body_size=128;
    if (p(CDC *)->cdt==stamp && bytes==offset(CDC.end)+palette_size+body_size)
      bits|=1<<(9+i);
    copy=DCLoad(p,p,temp);
    if (copy && copy->cdt==stamp && p(CDC *)->cdt==bytes &&
        MHeapCtrl(copy)==temp && MHeapCtrl(copy->body)==temp &&
        MHeapCtrl(copy->r)==temp && !MemCmp(copy->body,dc->body,128) &&
        !MemCmp(copy->palette,dc->palette,palette_size) &&
        (!i || !copy->body[128]))
      bits|=1<<(11+i);
    DCDel(copy);
    Free(p);
  }
  HeapCtrlDel(temp);
  HeapCtrlDel(empty);
  Free(bp);
  DCDel(dc);
  Raw(was_raw);
  SingleUser(single);
  "DC storage %X DONE\n",bits;
}

DCStorageProbe;
