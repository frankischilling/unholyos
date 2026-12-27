// The packer must see records declared by the task after the module loads.
class CBootLeaf
{
  U8 guard[7];
  U32 words[2][3];
};

class CBootBase
{
  U16 tag;
  CBootLeaf part[3];
};

class CBootRecord:CBootBase
{
  U8 pad[5];
  U64 tail;
  U8 *file;
};

class CBootLongRecord
{
  U8 long_member_after_the_header[70001];
  I64 last;
};

CBootRecord boot_records[2];

I64 LayoutValue(I64 x)
{
  return x+7;
}

#define LAYOUT_SUM 2+3
#define LAYOUT_MUL 4*LAYOUT_SUM
#define LAYOUT_NODE CBootRecord.part
#define LAYOUT_SUB words
#define LAYOUT_SIZE sizeof(LAYOUT_NODE.LAYOUT_SUB)
#define LAYOUT_GUARD offset(LAYOUT_NODE.LAYOUT_SUB)
#define LAYOUT_OFFSET LAYOUT_NODE.LAYOUT_SUB
#define LAYOUT_LEFT (512+
#define LAYOUT_PLUS +
#define LAYOUT_EMPTY
#define LAYOUT_TYPE U64
#define LAYOUT_WORD 'L'
#define LAYOUT_LIMIT 0x30000000
#define LAYOUT_LARGE ToBool(BIOSTotalMem>LAYOUT_LIMIT)
#define LAYOUT_CACHE Scale2Mem(8192,16384,1)
#define LAYOUT_PORT (0x177-ATAR0_STAT)

I64 BootLayouts()
{
  I64 bits=0;
  if (sizeof(CBootLeaf)==31 && sizeof(CBootLeaf.words)==24) bits|=1;
  if (sizeof(CBootRecord)==116 && sizeof(CBootRecord.part)==93) bits|=2;
  if (CBootRecord.part.words==9 && offset(CBootRecord.tail)==100) bits|=4;
  if (sizeof(CBootRecord.part.words)==24 && sizeof(CBootRecord.file)==8) bits|=8;
  if (sizeof(boot_records)==232 && sizeof(boot_records.part.words)==24) bits|=16;
  if (offset(boot_records.part.words)==9 && offset(boot_records.file)==108) bits|=32;
  if (sizeof(CBootRecord **)==8 && sizeof(CTask.hash_table)==8) bits|=64;
  if (sizeof(LayoutValue)>0 && offset(CTask.hash_table)==0x3D0) bits|=128;
  if (sizeof(CBootLongRecord.long_member_after_the_header)==70001 &&
      CBootLongRecord.last==70001) bits|=256;
  if (LAYOUT_MUL==11 && LAYOUT_SIZE*LAYOUT_MUL==195) bits|=512;
  if (LAYOUT_GUARD==9 && LAYOUT_OFFSET==9) bits|=1024;
  if (LAYOUT_LEFT 9)==521 && 512 LAYOUT_PLUS LAYOUT_EMPTY 9==521) bits|=2048;
  if (sizeof(LAYOUT_TYPE)==8 && LAYOUT_WORD=='L' && (-2)(LAYOUT_TYPE)>>62==3) bits|=4096;
  return bits;
}

"Boot layouts %X DONE\n",BootLayouts;
