// Based on Terry A. Davis's Compiler/CExcept.HC, LexLib.HC, and PrsExp.HC.
U8 *parser_warning_source=
  "#exe {Option(OPTf_WARN_PAREN,OFF);Option(OPTf_WARN_DUP_TYPES,OFF);};\n"
  "I64i PWOff(I64i a){I64i b=a;I64i c=(1);return b+c;}\n"
  "#exe {Option(OPTf_WARN_PAREN,ON);Option(OPTf_WARN_DUP_TYPES,ON);};\n"
  "I64i PWType(I64i r){I64i a=1,b=2;static I64i k=3;I64i *p=&r;return a+b+k+*p;}\n"
  "I64i PWAtom(){return (21)*2;}\n"
  "I64i PWLeft(){return (3*7)+21;}\n"
  "I64i PWRight(){return 21+(9+12);}\n"
  "I64i PWNeeds(){return (3+4)*6;}\n"
  "I64i PWMinus(){return 49-(4+3);}\n"
  "I64i PWPrefix(){return -(1)+43;}\n"
  "I64i PWCast(){return (42)(I64i);}\n"
  "#define PW_GROUP (3*7)\n"
  "I64i PWMacro(){return 21+PW_GROUP;}\n"
  "I64i pw_value=(2);\n"
  "#exe {Option(OPTf_WARN_PAREN,OFF);Option(OPTf_WARN_DUP_TYPES,OFF);};\n"
  "I64i PWRead(){\n"
  "  if (PWOff(2)==3 && PWType(4)==10 && PWAtom==42 && PWLeft==42 &&\n"
  "      PWRight==42 && PWNeeds==42 && PWMinus==42 && PWPrefix==42 &&\n"
  "      PWCast==42 && PWMacro==42 && pw_value==2) return 42;\n"
  "  return 0;\n"
  "}\n";
if (FileWrite("Warn.PRJ",parser_warning_source,StrLen(parser_warning_source)))
  "WW %X\n",1;
