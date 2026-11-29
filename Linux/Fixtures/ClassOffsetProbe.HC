class COffsetBase { U16 tag; };
class COffsetDerived:COffsetBase
{
  U8 first[5-$$],second[9-$$];
  union {
    U8 short_part[11-$$];
    U8 long_part[15-$$];
  };
  U8 tail[18-$$];
#assert $$==18
};

class COffsetWallData
{
  I64 alloced_u8s,used_u8s;
  U8 caller_stk[STR_LEN-$$];
};

"Class offsets %d %d %d %d %d %d %d\n",sizeof(COffsetDerived),
      offset(COffsetDerived.first),offset(COffsetDerived.second),
      offset(COffsetDerived.short_part),offset(COffsetDerived.long_part),
      offset(COffsetDerived.tail),sizeof(COffsetWallData);
"Class offsets done\n";
