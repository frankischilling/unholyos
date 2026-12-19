// Key device list ownership and dispatch in Terry A. Davis's Kernel/KeyDev.HC.
I64 kd_first=0,kd_second=0,kd_hits=0;
Bool KDTrace(I64 ch,I64)
{
  kd_first=kd_first*256+ch;
  return ch=='b';
}

Bool KDStop(I64 ch,I64)
{
  kd_second=kd_second*256+ch;
  return TRUE;
}

Bool KDString(U8 *)
{
  kd_hits++;
  return TRUE;
}

// The original dispatcher tests RAX even though the hook type is Bool.
I64 KDWideKey(I64,I64)
{
  return 256;
}

I64 KDWideString(U8 *)
{
  return 256;
}

CKeyDevEntry *kd_insert=NULL;

Bool KDInsert(I64 ch,I64)
{
  if (ch=='x')
    kd_insert=KeyDevAdd(&KDTrace,&KDString,0x1300);
  return FALSE;
}

U0 KDListProbe()
{
  I64 bits=0;
  CKeyDevEntry head,*a,*b,*c,*tmp;
  QueInit(&head);
  tmp=CAlloc(sizeof(CKeyDevEntry));
  QueIns(tmp,&head);
  KeyDevRem(tmp);
  if (head.next==&head && head.last==&head)
    bits|=1;
  else {
    QueRem(tmp);
    Free(tmp);
  }
  b=KeyDevAdd(&KDStop,NULL,0x1300,TRUE);
  a=KeyDevAdd(&KDTrace,NULL,0x1200);
  c=KeyDevAdd(&KDStop,NULL,0x1400);
  if (a->next==b && b->last==a && b->next==c && c->last==b)
    bits|=2;
  PutS("abc");
  if (kd_first=='cba' && !kd_second)
    bits|=4;
  PutKey('q',SCF_KEY_DESC);
  if (kd_first=='cba' && kd_second=='q')
    bits|=8;
  b=KeyDevAdd(&KDStop,&KDString,0x1300);
  PutS("d");
  if (a->next==b && c->last==b && !b->flags && kd_hits==1 && kd_second=='q')
    bits|=16;
  KeyDevRem(b);
  if (a->next==c && c->last==a)
    bits|=32;
  a=KeyDevAdd(&KDInsert,NULL,0x1200);
  kd_first=0;
  PutKey('x');
  if (kd_insert && a->next==kd_insert && kd_first=='x' && kd_second=='xq')
    bits|=64;
  if (kd_insert)
    KeyDevRem(kd_insert);
  kd_insert=NULL;
  PutS("x");
  if (kd_insert && a->next==kd_insert && kd_hits==2 && kd_second=='xq')
    bits|=128;
  if (kd_insert)
    KeyDevRem(kd_insert);
  a=KeyDevAdd(&KDWideKey,NULL,0x1200);
  kd_second=0;
  PutKey('w');
  PutS("y");
  if (!kd_second)
    bits|=512;
  a=KeyDevAdd(&KDWideKey,&KDWideString,0x1200);
  kd_second=0;
  PutS("z");
  if (!kd_second)
    bits|=1024;
  KeyDevRem(a);
  KeyDevRem(c);
  if (KBD_PORT==0x60 && KBD_CTRL==0x64 && KDF_HAS_DESCS==1 &&
      sizeof(CKbdStateGlbls)==130 && sizeof(CMsHardStateGlbls)==131 &&
      sizeof(CMsStateGlbls)==168 && sizeof(CGridGlbls)==80 &&
      sizeof(CKeyDevEntry)==48 && sizeof(CKeyDevGlbls)==240)
    bits|=256;
  "Hook list %X DONE\n",bits;
}
KDListProbe;
