// These calls use the loader's HolyC adapters after the edited file ran.
I64 EditedPickers()
{
  I64 bits=0,r[16];
  if (edit_color && edit_color("A",TRUE,FALSE)==75 &&
      edit_color("A",FALSE,TRUE)==165) bits|=1;
  if (edit_lighting && edit_lighting("B")==266) bits|=2;
  r[3]=0;
  if (edit_transform && edit_transform(r) && r[3]==55) bits|=4;
  if (edit_dither && edit_dither("C")==367) bits|=8;
  return bits;
}

"Edited pickers %X DONE\n",EditedPickers;
