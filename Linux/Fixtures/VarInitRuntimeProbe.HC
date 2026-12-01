I64 vi_order=0;

I64 VarInitNext(U8 *text)
{
  I64 n=*text-'0';
  vi_order=vi_order*10+n;
  return n;
}

U8 *VarInitText(U8 *text)
{
  return text;
}

I64 vi_first=VarInitNext("1");
class CVarInitRuntime
{
  U8 tag;
  I16 narrow;
  F64 wide;
};
CVarInitRuntime vi_row={8,VarInitNext("2"),VarInitNext("3")};
U8 vi_array[2]={VarInitNext("4"),vi_first+4};
U8 *vi_text=VarInitText("live");

I64 VarInitStatic()
{
  static I64 next=VarInitNext("5");
  return next++;
}

U0 VarInitRuntimeCheck()
{
  I64 checks=0,a,b;
  if (vi_first==1) checks|=1;
  if (vi_row.tag==8 && vi_row.narrow==2 && vi_row.wide==3.0) checks|=2;
  if (vi_array[0]==4 && vi_array[1]==5) checks|=4;
  if (vi_text[0]=='l' && vi_text[3]=='e' && !vi_text[4]) checks|=8;
  if (vi_order==12345) checks|=16;
  a=VarInitStatic;
  b=VarInitStatic;
  if (a==5 && b==6 && vi_order==12345) checks|=32;
  "Runtime initializers %X DONE\n",checks;
}
VarInitRuntimeCheck;
