class CLocationBase { U8 head; };
class CLocation:CLocationBase
{
  ;$$=($$+7)&-8;
  U8 section[4];
  $$=20;
  union {
    U16 word;
    $$=$$+4;
    U8 extra[3];
    $$=$$-4;
    U0 alias;
  };
  U16 tail;
  $$=32;
};

class CLocationSigned
{
  $$=-16;
  U8 first;
  U0 mark;
  U8 gap[8];
  $$=-2;
  U16 word;
  $$=2;
  U32 code;
};

class CLocationRewind
{
  U32 first;
  $$=1;
  U16 overlay;
};

class CLocationPadBase { U8 reserved; };
class CLocationPad:CLocationPadBase
{
  U8 pad,tag,reserved,_anon_;
  U16 pad,reserved,_anon_;
  U8 tail;
};

I64 LocationRepeatArgs(I64 pad,I64 pad)
{
  I64 reserved=2,reserved=3;
  return pad+reserved;
}

U0 ClassLocationProbe()
{
  U8 data[22];
  CLocationSigned *p=data+16;
  CHashClass *cls=HashFind("CLocationSigned",Fs->hash_table,HTT_CLASS);
  I64 checks=0;
  if (sizeof(CLocation)==32 && offset(CLocation.section)==8 &&
        offset(CLocation.word)==20 && offset(CLocation.extra)==24 &&
        offset(CLocation.alias)==20 && offset(CLocation.tail)==27)
    checks|=1;
  if (sizeof(CLocationSigned)==22 && cls->neg_offset==16 &&
        offset(CLocationSigned.first)==-16 && offset(CLocationSigned.mark)==-15 &&
        offset(CLocationSigned.word)==-2 && offset(CLocationSigned.code)==2)
    checks|=2;
  p->first=0xA5;
  p->word=0xA55A;
  p->code=0x12345678;
  if (data[0]==0xA5 && data[14]==0x5A && data[15]==0xA5 &&
        data[18]==0x78 && data[21]==0x12 && (&p->mark)(I64)==(&data[1])(I64))
    checks|=4;
  if (sizeof(CLocationRewind)==3 && offset(CLocationRewind.first)==0 &&
        offset(CLocationRewind.overlay)==1)
    checks|=8;
  if (sizeof(CLocationPad)==12 && offset(CLocationPad.pad)==1 &&
        offset(CLocationPad.reserved)==3 && offset(CLocationPad._anon_)==4 &&
        offset(CLocationPad.tail)==11 && LocationRepeatArgs(5,9)==8)
    checks|=16;
  "Class location %X DONE\n",checks;
}
ClassLocationProbe;
