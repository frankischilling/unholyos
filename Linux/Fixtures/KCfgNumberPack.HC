// KCfgLayoutPack.HC writes the same RAM-drive document for each attempt.
I64 NumbersPack()
{
  U8 *image="B:/Numbers.BIN.C",*copy="B:/Previous.BIN.C";
  CCmpCtrl *cc=Fs->last_cc;
  CExcept *first=Fs->next_except,*last=Fs->last_except;
  I64 i,bits=0,data,code;
  Bool old=Silent(TRUE);
  if (!LayoutImage(image,"ToI64(512.0(F64i))(I64i)","ToI64(2048.0)(U16i)(U32)") &&
      !LayoutImage(image,"REAL_CACHE","REAL_DISK") &&
      !LayoutImage(copy,"REAL_CACHE","REAL_DISK") &&
      KernelBytesMatch(image,copy))
    bits|=1;
  if (LayoutImage(image,"1.0;","REAL_DISK")==10 &&
      LayoutImage(image,"REAL_CACHE","2.0+LAYOUT_LOOP")==10) bits|=2;
  if (LayoutImage(image,"REAL_CACHE","ToI64(Sqrt(4.0))x")==10 &&
      LayoutImage(image,"LayoutValue(2.0)","REAL_PAGES")==10) bits|=4;
  if (LayoutImage(image,"2.0","Sqrt(3.0,4.0)")==10 &&
      LayoutImage(image,"Pow(2.0)","REAL_DISK")==10) bits|=8;
  if (KernelBytesMatch(image,copy)) bits|=16;
  data=Fs->data_heap->used_u8s;
  code=Fs->code_heap->used_u8s;
  for (i=0;i<4;i++) {
    if (LayoutImage(image,"ToI64(Pow(2.0,8.0)*2.0)","REAL_PAGES") ||
        LayoutImage(image,"REAL_CACHE","Pow(2.0)")!=10 ||
        LayoutImage(image,"Max(2.0,Min(4.0,3.0,2.0))","REAL_DISK")!=10)
      break;
  }
  if (i==4 && Fs->last_cc==cc && Fs->next_except==first && Fs->last_except==last &&
      !HashFind("KCfgSize",Fs->hash_table,HTT_FUN))
    bits|=32;
  if (data==Fs->data_heap->used_u8s) bits|=64;
  if (code==Fs->code_heap->used_u8s) bits|=128;
  Silent(old);
  if (bits!=255)
    "Pack usage %X %d %d %d\n",bits,i,Fs->data_heap->used_u8s-data,Fs->code_heap->used_u8s-code;
  Del(image,,,FALSE);
  Del(copy,,,FALSE);
  return bits;
}

"Packed numbers %X DONE\n",NumbersPack;
