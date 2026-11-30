class CVarInitStringRow
{
  U8 op;
  Bool fpop,pad[3];
  U8 *name;
};

CVarInitStringRow var_init_rows[2]={
  {7,TRUE,0,1,2,"END"},
  {9,FALSE,3,4,5,"NEXT"},
};
I8 *var_init_signed="I8";
U8 *var_init_list[2]={"", "a\0b"};

U0 VarInitStringCheck()
{
  static U8 *local_name="static";
  I64 checks=0;
  if (var_init_rows[0].op==7 && var_init_rows[0].fpop &&
      var_init_rows[0].pad[2]==2 && !StrCmp(var_init_rows[0].name,"END")) checks|=1;
  if (var_init_rows[1].op==9 && !var_init_rows[1].fpop &&
      var_init_rows[1].pad[0]==3 && !StrCmp(var_init_rows[1].name,"NEXT")) checks|=2;
  if (!StrCmp(var_init_signed,"I8")) checks|=4;
  if (!*var_init_list[0] && var_init_list[1][0]=='a' &&
      var_init_list[1][1]==0 && var_init_list[1][2]=='b' &&
      var_init_list[1][3]==0) checks|=8;
  if (!StrCmp(local_name,"static")) checks|=16;
  "String initializers %X DONE\n",checks;
}
VarInitStringCheck;
