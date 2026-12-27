// PrsExp.HC catches 'Compiler' at each nested call. CmpBuf must return
// the final error count and leave the calling function's compiler intact.
#ifaot
import CAOT *CmpBuf(U8 *buf,U8 *map_name=NULL,I64 *errors=NULL,I64 *warnings=NULL,U8 drv=0);
#else
extern CAOT *CmpBuf(U8 *buf,U8 *map_name=NULL,I64 *errors=NULL,I64 *warnings=NULL,U8 drv=0);
#endif

I64 PrAbort(U8 *s,I64 errors=2)
{
  I64 err=-1,warn=-1,bits=0;
  CCmpCtrl *cc=Fs->last_cc;
  CExcept *first=Fs->next_except,*last=Fs->last_except;
  I64 data=Fs->data_heap->used_u8s,code=Fs->code_heap->used_u8s;
  if (!CmpBuf(s,,&err,&warn) && err==errors && !warn) bits|=1;
  if (cc==Fs->last_cc && first==Fs->next_except && last==Fs->last_except) bits|=2;
  if (data==Fs->data_heap->used_u8s) bits|=4;
  if (code==Fs->code_heap->used_u8s) bits|=8;
  return bits;
}

U0 PrsAbortProbe()
{
  Bool old=Silent(TRUE);
  I64 bits=PrAbort("public I64i Broken(){return (123 443);}");
  bits|=PrAbort("public I64i Broken(){return (123+);}")<<4;
  bits|=PrAbort("public I64i Broken(){return 1/;}")<<8;
  bits|=PrAbort("public I64i Broken(){return 1; BAD;}",1)<<12;
  bits|=PrAbort("import I64i Trial(I64i n,...);"
    "public I64i Broken(){return Trial(1,2,);}")<<16;
  bits|=PrAbort("import I64i Trial(I64i n,I64i m);"
    "public I64i Broken(){return Trial(1,Trial(4,Trial(3)));}")<<20;
  bits|=PrAbort("import I64i Trial(I64i n,I64i m);"
    "public I64i Broken(){return Trial(1,4,2);}")<<24;
  bits|=PrAbort("import I64i Trial(I64i n,I64i m);"
    "public I64i Broken(){I64i j;for(j=0;j<3;j++)Trial(2);return 0;}")<<28;
  Silent(old);
  "Parse abort %X DONE\n",bits;
}

PrsAbortProbe;
