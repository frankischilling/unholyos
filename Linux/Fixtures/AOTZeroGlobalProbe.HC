class CAOTZeroRecord
{
  U8 bytes[44];
  U32 count;
};

CAOTZeroRecord aot_zero_record;
U64 aot_zero_scalar;
U8 aot_zero_array[11];

U0 AOTZeroGlobalCheck()
{
  I64 i,checks=0,record=0,array=0;
  U8 *bytes=&aot_zero_record;
  for (i=0;i<sizeof(CAOTZeroRecord);i++)
    record|=bytes[i];
  for (i=0;i<sizeof(aot_zero_array);i++)
    array|=aot_zero_array[i];
  if (!record) checks|=1;
  if (!aot_zero_scalar) checks|=2;
  if (!array) checks|=4;
  "AOT zero globals %X DONE\n",checks;
}

AOTZeroGlobalCheck;
