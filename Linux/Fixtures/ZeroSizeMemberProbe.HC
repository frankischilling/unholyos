class CZeroSizeMember
{
  U8 prefix;
  U0 first mark 31,alias;
  U32 value;
  union {
    I0 arm[2];
    U16 low;
    U8 bytes[3];
  };
  U0 limit;
  U16 footer;
};

class CZeroSizeInit
{
  U8 tag;
  U0 marker;
  U16 word;
  I0 end;
};

CZeroSizeInit zero_size_init={0x7A,0x1122,0xBEEF,0x3344};

U0 ZeroSizeMemberProbe()
{
  CZeroSizeMember record;
  CHashClass *cls=HashFind("CZeroSizeMember",Fs->hash_table,HTT_CLASS);
  CMemberLst *first=MemberFind("first",cls),*arm=MemberFind("arm",cls);
  I64 checks=0;
  if (sizeof(CZeroSizeMember)==10 && offset(CZeroSizeMember.first)==1 &&
        offset(CZeroSizeMember.alias)==1 && offset(CZeroSizeMember.value)==1 &&
        offset(CZeroSizeMember.arm)==5 && offset(CZeroSizeMember.low)==5 &&
        offset(CZeroSizeMember.limit)==8 && offset(CZeroSizeMember.footer)==8)
    checks|=1;
  if (sizeof(CZeroSizeMember.first)==0 && sizeof(CZeroSizeMember.arm)==0 &&
        &record.first==&record.value && &record.limit==&record.footer)
    checks|=2;
  if (first->size==0 && first->meta && first->meta->user_data==31 &&
        arm->size==0 && arm->dim.total_cnt==2 && arm->dim.next->cnt==2)
    checks|=4;
  if (sizeof(CZeroSizeInit)==3 && zero_size_init.tag==0x7A &&
        zero_size_init.word==0xBEEF &&
        (&zero_size_init.end)(I64)==(&zero_size_init)(I64)+3)
    checks|=8;
  "Zero-size members %X DONE\n",checks;
}
ZeroSizeMemberProbe;
