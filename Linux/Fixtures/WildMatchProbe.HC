U0 WildProbeText(U8 *dst,I64 index)
{
  U8 *alphabet="ab*?";
  while (index) {
    index--;
    *dst++=alphabet[index&3];
    index>>=2;
  }
  *dst=0;
}

U0 WildMatchProbe()
{
  I64 checks=0,i,j,matches=0;
  U64 hash=14695981039346656037;
  U8 test_str[5],wild_str[5];
  Bool matched,(*match)(U8 *test_str,U8 *wild_str);
  match=&WildMatch;

  if (WildMatch("","") && WildMatch("","*x") && !WildMatch("","?"))
    checks|=1;
  if (WildMatch("Ab","A?") && !WildMatch("a","A"))
    checks|=2;
  if (WildMatch("xab","*ab") && WildMatch("abacab","*acab"))
    checks|=4;
  if (!WildMatch("A","*?") && WildMatch("?","*?") && WildMatch("a?","*?"))
    checks|=8;
  if (!WildMatch("Ab","**") && WildMatch("x*","**"))
    checks|=16;
  if (!WildMatch("xx","*xx?") && !WildMatch("xx","y*"))
    checks|=32;
  if (WildMatch("a;b","a;b") && !WildMatch("a;b","a") &&
      WildMatch("x\x80","*\x80"))
    checks|=64;
  if (FilesFindMatch("T:/Demo/Boat.HC","*.HC") &&
      FilesFindMatch("T:/Demo/Boat.HC","*/Boat.HC;!*/Dock.HC") &&
      !FilesFindMatch("T:/Demo/Boat.HC","*.HC;!*/Boat.HC"))
    checks|=128;
  if (!FilesFindMatch("Boat.HC",";*.HC") &&
      FilesFindMatch("Boat.HC","*.HC;;!Boat.HC") &&
      !FilesFindMatch("Boat.HC",";;"))
    checks|=256;
  if (FilesFindMatch("Boat.HC","*",FUF_JUST_SRC) &&
      !FilesFindMatch("Boat.BIN","*",FUF_JUST_SRC))
    checks|=512;

  for (i=0;i<341;i++) {
    WildProbeText(test_str,i);
    for (j=0;j<341;j++) {
      WildProbeText(wild_str,j);
      matched=(*match)(test_str,wild_str);
      matches+=matched;
      hash=(hash^matched)*1099511628211;
    }
  }
  "Wild pairs %d %X\n",matches,hash;
  "Wild match %X DONE\n",checks;
}

WildMatchProbe;
