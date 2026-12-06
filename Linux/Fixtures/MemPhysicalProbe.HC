I64 MemPhysicalScaleProbe()
{
  I64 used,limit,checks=0,default_cache,flags,result;
  CBlkPool *saved;
  if (sys_data_bp)
    used=sys_data_bp->alloced_u8s;
  else
    used=sys_code_bp->alloced_u8s;
  limit=used*4;
  if (used>0 && Scale2Mem(80,176,limit)==104)
    checks|=1;
  if (Scale2Mem(180,84,limit)==156)
    checks|=2;
  if (Scale2Mem(-90,30,limit)==-60 && Scale2Mem(0,-5,limit)==-1)
    checks|=4;
  if (Scale2Mem(16,57,used)==57 && Scale2Mem(16,57,used-1)==57)
    checks|=8;
  if (Scale2Mem(16,57,0)==57 && Scale2Mem(16,57,-1)==57)
    checks|=16;
  if (used>=2*1024*1024*1024)
    default_cache=0x40000;
  else
    default_cache=2048+(0x40000-2048)*used/(2*1024*1024*1024);
  if (Scale2Mem(2048,0x40000)==default_cache)
    checks|=32;
  flags=GetRFlags;
  CLI
  saved=sys_data_bp;
  sys_data_bp=NULL;
  result=Scale2Mem(0,12,sys_code_bp->alloced_u8s*4);
  sys_data_bp=saved;
  SetRFlags(flags);
  if (result==3)
    checks|=64;
  if (!(used&1) && !Scale2Mem(0,0x7FFFFFFFFFFFFFFF,used*2))
    checks|=128;
  return checks;
}

I64 MemPhysical32Probe()
{
  I64 flags=GetRFlags,checks=0;
  CMemRange *head=&dev.mem32_head,*saved_next,*saved_last,*seed,*left,*mid,*right,*p,*next;
  U8 *base;
  seed=AMAlloc(sizeof(CMemRange));
  CLI
  saved_next=head->next;
  saved_last=head->last;
  seed->base=0xE0001000;
  seed->size=0x9000;
  seed->type=MRT_UNUSED;
  seed->flags=0;
  seed->next=head;
  seed->last=head;
  head->next=seed;
  head->last=seed;

  if (!Mem32DevAlloc(0xA000,1))
    checks|=1;
  base=Mem32DevAlloc(0x2000,0x4000);
  left=head->next;
  mid=left->next;
  right=mid->next;
  if (base==0xE0004000 && mid->base==base && mid->size==0x2000 &&
      mid->type==MRT_DEV && !mid->flags && right==head->last &&
      mid->last==left && right->last==mid && right->next==head &&
      left->base==0xE0001000 && left->size==0x3000 && left->type==MRT_UNUSED &&
      right->base==0xE0006000 && right->size==0x4000 && right->type==MRT_UNUSED)
    checks|=2;
  if (mid!=head && mid->base==base) {
    mid->flags=0x80;
    Mem32DevFree(NULL);
    Mem32DevFree(base+1);
    if (mid->type==MRT_DEV)
      checks|=4;
    Mem32DevFree(base);
    if (mid->type==MRT_UNUSED && mid->flags==0x80 &&
        left->next==mid && right->last==mid)
      checks|=8;
    if (Mem32DevAlloc(0x2000,0x4000)==base && left->next->type==MRT_DEV &&
        !left->next->flags && left->next->next==right)
      checks|=16;
  }
  if (!Bt(&sys_semas[SEMA_DEV_MEM],0))
    checks|=32;
  p=head->next;
  head->next=saved_next;
  head->last=saved_last;
  while (p!=head) {
    next=p->next;
    Free(p);
    p=next;
  }
  SetRFlags(flags);
  return checks;
}

I64 MemPhysical64Probe()
{
  I64 flags=GetRFlags,checks=0,gig=1<<30,step=mem_page_size,n,i,zero=0,one=1;
  I64 *pages;
  U8 *top,*start,*a,*b;
  top=dev.mem64_ptr;
  start=top-2*gig;
  n=(2*gig)/step;
  pages=AMAlloc(n*sizeof(I64));
  CLI
  for (i=0;i<n;i++)
    pages[i]=*MemPageTable(start+i*step);

  if (Mem64DevAlloc(&zero)==top && dev.mem64_ptr==top && !zero)
    checks|=1;
  a=Mem64DevAlloc(&one);
  b=Mem64DevAlloc(&one);
  if (a==top-gig && b==start && dev.mem64_ptr==b && one==1)
    checks|=2;
  for (i=0;i<n;i++)
    if (*MemPageTable(start+i*step)!=(pages[i]&~0x18|0x11))
      break;
  if (i==n)
    checks|=4;
  Mem64DevFree(NULL,1);
  Mem64DevFree(a,1);
  if (dev.mem64_ptr==b)
    checks|=8;
  Mem64DevFree(b,1);
  if (dev.mem64_ptr==a) {
    Mem64DevFree(a,1);
    if (dev.mem64_ptr==top && *MemPageTable(start)==(pages[0]&~0x18|0x11))
      checks|=16;
  }
  if (!Bt(&sys_semas[SEMA_DEV_MEM],0))
    checks|=32;
  for (i=0;i<n;i++)
    *MemPageTable(start+i*step)=pages[i];
  dev.mem64_ptr=top;
  SetRFlags(flags);
  Free(pages);
  return checks;
}

U0 MemPhysicalProbe()
{
  I64 scale=MemPhysicalScaleProbe(),mem32=MemPhysical32Probe(),mem64=MemPhysical64Probe();
  "Physical memory %X %X %X DONE\n",scale,mem32,mem64;
}
MemPhysicalProbe;
