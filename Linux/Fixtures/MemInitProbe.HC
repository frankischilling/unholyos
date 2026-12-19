// Check Terry A. Davis's memory setup with a private device range list.
U0 MemInitProbe()
{
  I64 (*total)(),flags,stack=GetRSP,bits=0,low,usable=0;
  U0 (*init)();
  Bool (*ins)(CMemRange *);
  CHashExport *e01=HashFind("MEM_E801",Fs->hash_table,HTT_EXPORT_SYS_SYM);
  CHashExport *e20=HashFind("MEM_E820",Fs->hash_table,HTT_EXPORT_SYS_SYM);
  U16 *m01;
  CMemE820 *m20;
  CMemRange *head=&dev.mem32_head,*first,*last,*p,*next,*left,*right;
  CMemRange range,overlap;
  if (!e01 || !e20) return;
  m01=e01->val;
  m20=e20->val;
  total=&BIOSTotalMem;
  init=&Mem32DevInit;
  ins=&Mem32DevIns;
  low=0x100000+(m01[0]<<10)+(m01[1]<<16);
  while (m20->type) {
    if (m20->type==1) usable+=m20->len;
    m20++;
  }
  if (usable>low) low=usable;
  if ((*total)()==low) bits|=1;
  flags=GetRFlags;
  CLI
  first=head->next;
  last=head->last;
  (*init)();
  p=head->next;
  if (p!=head && p->base==0xE0000000 && p->last==head &&
      head->last->base+head->last->size==0xF0000000) bits|=2;
  while (p!=head) {
    next=p->next;
    Free(p);
    p=next;
  }
  p=ACAlloc(sizeof(CMemRange));
  p->base=0xE0000000;
  p->size=0x8000;
  p->next=p->last=head;
  head->next=head->last=p;
  range.base=p->base+0x2000;
  range.size=0x1000;
  range.type=MRT_DEV;
  range.flags=0x42;
  if ((*ins)(&range)) {
    left=range.last;
    right=range.next;
    if (left==head->next && left->size==0x2000 && left->next==&range &&
        !left->type && !left->flags && range.flags==0x42) bits|=4;
    if (right==p && right->last==&range && right->next==head &&
        right->base==0xE0003000 && right->size==0x5000) bits|=8;
    overlap.base=range.base+1;
    overlap.size=2;
    overlap.type=MRT_DEV;
    overlap.flags=0;
    if (!(*ins)(&overlap) && range.next==right && range.last==left) bits|=16;
    overlap.base=right->base;
    overlap.size=right->size;
    if ((*ins)(&overlap) && head->last==&overlap && overlap.last==&range &&
        overlap.next==head && range.next==&overlap) bits|=32;
  }
  p=head->next;
  head->next=first;
  head->last=last;
  while (p!=head) {
    next=p->next;
    if (p!=&range && p!=&overlap) Free(p);
    p=next;
  }
  SetRFlags(flags);
  if (GetRSP==stack && head->next==first && head->last==last) bits|=64;
  "Memory init %X DONE\n",bits;
}

MemInitProbe;
