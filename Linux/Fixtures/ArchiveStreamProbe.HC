U0 ArchiveStreamCase(I64 type,I64 mask)
{
  I64 n=12000,i,r=0x6254,bytes,bits=0,limit,digest=0;
  U8 *src=MAlloc(n),*enc=CAlloc(n*2),*out=CAlloc(n);
  CArcCtrl *c=ArcCtrlNew(FALSE,type);
  CArcCtrl *d;
  for (i=0;i<n-512;i++) {
    r=(r*1664525+1013904223)&0xFFFFFFFF;
    src[i]=(r>>24)&mask;
  }
  MemSet(src+n-512,'Q',512);
  if (!c->stk_base && !c->stk_ptr && c->min_table_entry==mask+1 &&
      c->next_entry==&c->compress[mask+1] &&
      c->free_idx==mask+2 && c->saved_basecode==0xFFFFFFFF)
    bits|=1;
  c->src_buf=src;
  c->dst_buf=enc;
  c->src_size=4096;
  c->dst_size=144;
  ArcCompressBuf(c);
  if (0<c->src_pos && c->src_pos<4096 && c->dst_pos<=144)
    bits|=2;
  c->dst_size=n*16;
  ArcCompressBuf(c);
  if (c->src_pos==4096)
    bits|=4;
  c->src_size=n;
  ArcCompressBuf(c);
  if (c->src_pos==n && c->next_bits_in_use==12)
    bits|=8;
  limit=c->dst_pos;
  c->dst_size=limit;
  if (!ArcFinishCompression(c) && c->dst_pos==limit)
    bits|=16;
  c->dst_size=n*16;
  if (ArcFinishCompression(c) && c->dst_pos==limit+c->next_bits_in_use)
    bits|=32;
  bytes=(c->dst_pos+7)>>3;
  for (i=0;i<bytes;i++)
    digest=(digest*131+enc[i])&0x7FFFFFFF;

  d=ArcCtrlNew(TRUE,type);
  if (d->stk_base && d->stk_ptr==d->stk_base)
    bits|=64;
  d->src_buf=enc;
  d->src_size=c->dst_pos/2;
  d->dst_buf=out;
  d->dst_size=n;
  ArcExpandBuf(d);
  if (0<d->dst_pos && d->dst_pos<n && !MemCmp(out,src,d->dst_pos))
    bits|=128;
  d->src_size=c->dst_pos;
  d->dst_size=n-7;
  ArcExpandBuf(d);
  if (d->dst_pos==n-7 && d->stk_ptr>d->stk_base)
    bits|=256;
  d->dst_size=n;
  ArcExpandBuf(d);
  if (d->dst_pos==n && !MemCmp(out,src,n) && d->stk_ptr==d->stk_base)
    bits|=512;
  "Archive stream %d %d %X %X\n",type,bytes,digest,bits;
  ArcCtrlDel(d);
  ArcCtrlDel(c);
  Free(out);
  Free(enc);
  Free(src);
}

U0 ArchiveStreamProbe()
{
  CArcCtrl *c=ArcCtrlNew(FALSE);
  "Archive layout %d %d %d %d %d %d\n",sizeof(CArcCtrl),sizeof(CArcEntry),
      offset(CArcCtrl.compress),offset(CArcCtrl.hash),offset(CArcEntry.pad),
      c->min_bits;
  ArcCtrlDel(c);
  ArchiveStreamCase(CT_7_BIT,0x7F);
  ArchiveStreamCase(CT_8_BIT,0xFF);
  "Archive stream done\n";
}

ArchiveStreamProbe;
