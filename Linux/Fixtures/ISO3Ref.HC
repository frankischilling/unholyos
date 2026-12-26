// The V5.03 boot project lacks this volume descriptor.
#ifndef ISO1_NATIVE
class CISO1PriDesc
{
  U8 type,id[5],version,pad[73];
  CPalindromeU32 vol_space_size;
  U8 pad[32];
  CPalindromeU16 vol_set_size,vol_seq_num,log_block_size;
  CPalindromeU32 path_table_size;
  U32 type_l_path_table,opt_type_l_path_table,type_m_path_table,opt_type_m_path_table;
  CISO1DirEntry root_dir_record;
  U8 pad[128],publisher_id[128],pad[435],file_structure_version,pad[1166];
};
#endif

// Observe the arguments that reach the current ClassRep after the
// scanner calls its older, class-name-first entry.
I64 iso3_seen=0;
U0 ISO3Report(U8 *d,U8 *class_name,I64 max_depth,Bool fun,I64 offset)
{
  U16 *id=d;
  if (max_depth==3 && !fun && !offset) {
    if (*id==5 && !StrCmp(class_name,"CISO3Drv")) iso3_seen|=1;
    if (*id==256 && !StrCmp(class_name,"CISO3FileSetDesc")) iso3_seen|=2;
    if (*id==261 && !StrCmp(class_name,"CISO3File")) iso3_seen|=4;
    if (*id==266 && !StrCmp(class_name,"CISO3FileExt")) iso3_seen|=8;
    if (*id==257 && !StrCmp(class_name,"CISO3FileIdDesc")) iso3_seen|=16;
  }
  ClassRep(d,class_name,max_depth,fun,offset);
}

CHashDefineStr *iso3_report=DefineLoad("ClassRep","ISO3Report");
I64 ISO3Names(Bool save)
{
  static U8 *names[8]={"import","ClassRep","ISOInit","LstEntryMatch","LEF_EXACT",
                       "ISO1T_SUPPLEMENTARY_DESC","ISO1T_TERMINATOR","FSt_ISO13346"};
  static CHash *before[8];
  CHash *entry;
  I64 i,bits=0;
  for (i=0;i<8;i++) {
    entry=HashFind(names[i],Fs->hash_table,HTG_TYPE_MASK);
    if (save)
      before[i]=entry;
    else if (entry==before[i])
      bits|=1<<i;
  }
  return bits;
}
ISO3Names(TRUE);
