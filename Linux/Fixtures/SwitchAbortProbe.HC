// Check compiler ownership across switches interrupted by a HolyC throw.
#ifaot
import CAOT *CmpBuf(U8 *buf,U8 *map_name=NULL,I64 *errors=NULL,I64 *warnings=NULL,U8 drv=0);
#else
extern CAOT *CmpBuf(U8 *buf,U8 *map_name=NULL,I64 *errors=NULL,I64 *warnings=NULL,U8 drv=0);
#endif

I64 SwitchAbortCase(U8 *src)
{
  CCmpCtrl *cc=Fs->last_cc;
  I64 err=-1,warn=-1,mask=0;
  I64 data=Fs->data_heap->used_u8s,code=Fs->code_heap->used_u8s;
  CAOT *a=CmpBuf(src,,&err,&warn);
  if (!a && err==1 && !warn) mask|=1;
  if (cc==Fs->last_cc) mask|=2;
  if (data==Fs->data_heap->used_u8s) mask|=4;
  if (code==Fs->code_heap->used_u8s) mask|=8;
  if (mask!=15) {
    Silent(FALSE);
    "Switch leak %X %d %d %d %s\n",mask,err,Fs->data_heap->used_u8s-data,
        Fs->code_heap->used_u8s-code,src;
    Silent(TRUE);
  }
  return mask;
}

U0 SwitchAbortProbe()
{
  Bool old=Silent(TRUE);
  I64 mask=SwitchAbortCase("switch(1){case 1: break; case 1: break;}");
  mask|=SwitchAbortCase("switch(1){case 1: break; case 3}")<<4;
  mask|=SwitchAbortCase("switch(1){start: start: case 1: break;}")<<8;
  mask|=SwitchAbortCase("switch(1){case 1: switch(2){case 2...6: break;")<<12;
  mask|=SwitchAbortCase("U0 Prior(){asm { NOP }} U0 Bad(){asm { DU8 512 DUP(3); } "
                        "switch(1){case 1: break; case 1: break;}}")<<16;
  mask|=SwitchAbortCase("U0 Bad(){switch(1){case 1: break;} switch(1){case 1: break; case 3}}")<<20;
  mask|=SwitchAbortCase("U0 Bad(){switch(1){start: start: case 1: break;}}")<<24;
  mask|=SwitchAbortCase("U0 Bad(){switch(1){case 1: switch(2){case 2...6: break;")<<28;
  Silent(old);
  "Switch abort %X DONE\n",mask;
}

SwitchAbortProbe;
