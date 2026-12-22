// Compile a broken inline block after an earlier block has allocated code.
#ifaot
import CAOT *CmpBuf(U8 *buf,U8 *map_name=NULL,I64 *errors=NULL,I64 *warnings=NULL,U8 drv=0);
#else
extern CAOT *CmpBuf(U8 *buf,U8 *map_name=NULL,I64 *errors=NULL,I64 *warnings=NULL,U8 drv=0);
#endif

I64 AsmAbortCase(U8 *src)
{
  I64 err=-1,warn=-1,mask=0;
  CCmpCtrl *cc=Fs->last_cc;
  I64 data=Fs->data_heap->used_u8s,code=Fs->code_heap->used_u8s;
  CAOT *a=CmpBuf(src,,&err,&warn);
  if (!a && err==1 && !warn) mask|=1;
  if (cc==Fs->last_cc) mask|=2;
  if (data==Fs->data_heap->used_u8s) mask|=4;
  if (code==Fs->code_heap->used_u8s) mask|=8;
  if (mask!=15) {
    Silent(FALSE);
    "Abort %X %d %d %d\n",mask,err,Fs->data_heap->used_u8s-data,Fs->code_heap->used_u8s-code;
    Silent(TRUE);
  }
  return mask;
}

U0 AsmAbortProbe()
{
  Bool old=Silent(TRUE);
  CAOT *a;
  CAOTImportExport *ie;
  I64 err,warn;
  I64 mask=AsmAbortCase("I64i Broken(){asm { NOP 42 } return 1;}");
  mask|=AsmAbortCase("I64i Broken(){asm { DU8 65539 DUP(3); } asm { NOP 42 } return 1;}")<<4;
  mask|=AsmAbortCase("I64i Broken(){asm { @@again: JMP @@missing NOP 42 } return 1;}")<<8;
  mask|=AsmAbortCase("I64i Broken(){asm { Anchor:: DU64 Anchor; } asm { ALIGN 8,0 } return 1;}")<<12;
  mask|=AsmAbortCase("I64i Broken(){asm { NoColon 42 } return 1;}")<<16;
  mask|=AsmAbortCase("asm { @@bad:: NOP }")<<20;
  mask|=AsmAbortCase("asm { ALIGN Missing,0 }")<<24;
  mask|=AsmAbortCase("asm { DU8 Missing DUP 3; }")<<28;
  a=CmpBuf("I64i Broken(){asm { NOP } return 42;}",,&err,&warn);
  if (a) {
    ie=a->next_ie;
    if (!err && !warn && ie!=&a->next_ie && ie->type==IET_REL32_EXPORT &&
        !StrCmp(ie->str,"Broken") && Call(a->buf+ie->rip)==42)
      mask|=1<<32;
    while ((ie=a->next_ie)!=&a->next_ie) {
      QueRem(ie);
      Free(ie->str);
      Free(ie->src_link);
      Free(ie);
    }
    LinkedLstDel(a->abss);
    Free(a->buf);
    QueDel(a);
    Free(a);
  }
  Silent(old);
  "Asm abort %X DONE\n",mask;
}

AsmAbortProbe;
