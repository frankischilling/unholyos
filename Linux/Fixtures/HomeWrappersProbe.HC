hs_boot_order=hs_boot_order*10+2;
U8 *hs_wrapper_cwd=StrNew(Fs->cur_dir);

I64 HSWrapper(I64 value)
{
  return value+2;
}
