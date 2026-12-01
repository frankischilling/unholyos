#include "DolDoc.hpp"

static int64_t PopUpSpriteType()
{
  auto *doc = DocNewCpp(nullptr, nullptr);
  if (!doc)
    return DOCM_CANCEL;
  DocPrintCpp(doc, "$PURPLE$$TX+CX,\"Graphic Sprite Resource Menu\"$\n"
                   "$LK+PU+CX,\"Click for Help\",A=\"FI:::/Doc/Resource.DD.Z\"$\n\n"
                   "$LTBLUE$$MU,\"Make Sprite\",LE=0$$FG$\t Start by making a sprite.\n"
                   "$LTBLUE$$MU,\"Ptr to Sprite\",LE=1$$FG$\t Insert pointer into src code.\n"
                   "$LTBLUE$$MU,\"Duplicate Sprite\",LE=2$$FG$ Make dup image for in a doc.\n"
                   "$LTBLUE$$MU,\"Sprite Size\",LE=3$$FG$\t Insert size of a sprite into src code.\n"
                   "$LTBLUE$$MU,\"Sprite Macro\",LE=4$$FG$\t Create icon with auto-text payload.\n"
                   "$LTBLUE$$MU,\"Sprite Menu Item\",LE=5$$FG$ Create icon with numeric payload.\n"
                   "$LTBLUE$$MU,\"Sprite Link\",LE=6$$FG$\t Create icon with link payload.\n\n"
                   "$LTBLUE$$MU,\"Abort\",LE=DOCM_CANCEL$\n\n", 0, nullptr);
  const auto res = PopUpMenuCpp(doc, 0);
  DocDelCpp(doc);
  return res;
}

extern "C" char *EdSpriteCpp(int64_t bin_num)
{
  const uint64_t arg = bin_num;
  if (PopUpSpriteType() == 0)
    return MStrPrintCpp("$SP,\"<%d>\",BI=%%d$", 1, &arg);
  return nullptr;
}
