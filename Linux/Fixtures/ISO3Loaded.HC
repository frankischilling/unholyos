// The task must get all its previous names back, even after an exception.
U0 ISO3Loaded()
{
  U8 *str="throw('IsoFail');";
  I64 bits=0,saved=ISO3Names(FALSE);
  if (HashFind("ClassRep",Fs->hash_table,HTT_DEFINE_STR)==iso3_report)
    bits|=1;
  if (HashFind("ISO3DrvInit",Fs->hash_table,HTT_FUN) &&
      HashFind("ISO3DrvInitDrv",Fs->hash_table,HTT_FUN) &&
      HashFind("SupplementalISOInit",Fs->hash_table,HTT_FUN))
    bits|=2;
  if (FileWrite("B:/IsoFail.HC",str,StrLen(str)))
    try
      ISO3Include("B:/IsoFail.HC");
    catch {
      if (Fs->except_ch=='IsoFail') bits|=4;
      Fs->catch_except=TRUE;
    }
  I64 restored=ISO3Names(FALSE);
  HashRemDel(iso3_report,Fs->hash_table);
  if (!HashFind("ClassRep",Fs->hash_table,HTT_DEFINE_STR))
    bits|=8;
  "ISO3 names %X %X %X DONE\n",saved,restored,bits;
}
ISO3Loaded;
