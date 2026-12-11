#include "../DolDoc/DolDoc.hpp"

bool MakeGodHelp()
{
  return DocHelpRegister("God","::/Doc/God.DD.Z",
                         "/Adam/God/MakeGod.cpp",__LINE__);
}
