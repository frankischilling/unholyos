// Load Terry A. Davis's Sup1CodeScraps/FileSysISO3.HC in the current task.
#ifndef ISO3DrvInit
U0 ISO3Include(U8 *file)
{
  static U8 *names[8]={"import","ClassRep","ISOInit","LstEntryMatch","LEF_EXACT",
                       "ISO1T_SUPPLEMENTARY_DESC","ISO1T_TERMINATOR","FSt_ISO13346"};
  static U8 *values[8]={"extern","ISO3ClassRep","SupplementalISOInit","LstMatch","LMF_EXACT",
                        "ISOT_SUPPLEMENTARY_DESC","ISOT_TERMINATOR","FSt_UNKNOWN"};
  CHashDefineStr *aliases[8];
  I64 noreg i=0;
  try {
    for (;i<8;i++)
      aliases[i]=DefineLoad(names[i],values[i]);
    ExeFile2(file);
  } catch {
    while (i)
      HashRemDel(aliases[--i],Fs->hash_table);
  }
  while (i)
    HashRemDel(aliases[--i],Fs->hash_table);
}

#ifdef ISO3_SOURCE
ISO3Include(ISO3_SOURCE);
#else
ISO3Include("::/Home/Supplemental/Sup1CodeScraps/FileSysISO3.HC.Z");
#endif

// The scanner declares this extern with the class name first.
U0 ISO3ClassRep(U8 *class_name,U8 *d,I64 max_depth=2,Bool fun=FALSE,I64 offset=0)
{
  ClassRep(d,class_name,max_depth,fun,offset);
}
#endif
