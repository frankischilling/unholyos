// Terry A. Davis's FileSysISO3.HC uses names from an older header.
// Keep its scanner separate from the kernel's ISOInit.
U0 ISO3Show(U8 *d,U8 *name,I64 depth,Bool fun,I64 off)
{
  ClassRep(d,name,depth,fun,off);
}
// The terminal uses extern for the project's AOT import.
#define import extern
#define ClassRep ISO3ClassRep
#define ISOInit SupplementalISOInit
#define LstEntryMatch LstMatch
#define LEF_EXACT LMF_EXACT
#define ISO1T_SUPPLEMENTARY_DESC ISOT_SUPPLEMENTARY_DESC
#define ISO1T_TERMINATOR ISOT_TERMINATOR
#define FSt_ISO13346 FSt_UNKNOWN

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
