// Locked memory updates in Terry A. Davis's Compiler/BackA.HC and BackB.HC.
_intern 0x6F I64i LockAcc();
I64i lock_total;
U16i lock_short;

I64i LockTick()
{
  asm { MOV EAX,67 }
  lock lock_total++;
  return LockAcc;
}

I64i LockCarry(U8i reg R12 *p)
{
  asm {
    MOV EAX,65
    STC
  }
  lock --p[0];
  asm { SETC AH }
  return LockAcc;
}

I64i LockWord()
{
  asm { MOV EAX,68 }
  lock lock_short+=0x234;
  return LockAcc;
}

I64i LockFrame(I64i noreg n)
{
  asm { MOV EAX,69 }
  lock n-=3;
  return LockAcc+n;
}

I64i LockTotal(I64i reg R12 n)
{
  asm { MOV EAX,70 }
  lock lock_total+=n;
  return LockAcc;
}

I64i LockBits(I64i reg RDI *p)
{
  asm { MOV EAX,71 }
  lock {
    *p|=1<<42;
    *p&=~(1<<17);
    *p^=1<<33;
  }
  return LockAcc;
}

I64i LockOffset(I64i reg RSI *p,I64i reg RDI i)
{
  asm { MOV EAX,72 }
  lock p[i]++;
  return LockAcc;
}

I64i LockStride(I64i noreg *p)
{
  asm { MOV EAX,73 }
  lock p++;
  return LockAcc+*p;
}

I64i LockResult(I64i reg RDI *p)
{
  I64i i,j;
  lock i=(*p)++;
  lock j=--p[0];
  return i*10+j;
}

I64i LockZero()
{
  asm { MOV EAX,74 }
  lock lock_total+=0;
  return LockAcc;
}

I64i LockBranch()
{
  asm { MOV EAX,75 }
  lock if (--lock_total) return LockAcc;
  return LockAcc+1;
}

I64i LockRead()
{
  I64i reg RSI r;
  asm { STC }
  lock r=lock_short+=1;
  asm { SETC AL }
  return (LockAcc&255)+r;
}

public I64i LockCheck()
{
  I64i noreg v[2];
  U8i noreg b=2;
  I64i res=0;
  lock_total=9;
  if (LockTick==67 && lock_total==10) res|=1;
  if (LockCarry(&b)==0x141 && b==1) res|=2;
  lock_short=0xFF00;
  if (LockWord==68 && lock_short==0x134) res|=4;
  if (LockFrame(12)==78) res|=8;
  if (LockTotal(11)==70 && lock_total==21) res|=16;
  v[0]=1<<17;
  if (LockBits(v)==71 && v[0]==((1<<42)|(1<<33))) res|=32;
  v[1]=8;
  if (LockOffset(v,1)==72 && v[1]==9) res|=64;
  if (LockStride(v)==82) res|=128;
  if (LockResult(v+1)==99 && v[1]==9) res|=256;
  lock_total=2;
  if (LockZero==74 && lock_total==2) res|=512;
  if (LockBranch==75 && LockBranch==76 && !lock_total) res|=1024;
  lock_short=1;
  if (LockRead==3 && lock_short==2) res|=2048;
  return res;
}

#ifjit
U0 LockedStoreProbe()
{
  I64 result=LockCheck,loaded=0;
  U8 *source="::/LockedStoreProbe.HC",*module="B:/LockStore.BIN.Z";
  CHash *entry;
  if (!FileFind(source)) source="B:/LockedStoreProbe.HC";
  if (!Cmp(source,,module) && Load(module,LDF_SILENT) &&
      (entry=HashFind("LockCheck",Fs->hash_table,HTT_EXPORT_SYS_SYM)))
    loaded=Call(HashVal(entry));
  "Locked stores %X %X DONE\n",result,loaded;
}
LockedStoreProbe;
#endif
