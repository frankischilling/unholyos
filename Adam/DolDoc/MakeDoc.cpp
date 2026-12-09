#include "DolDoc.hpp"
#include "../../Kernel/KExts.hpp"

extern "C" void KDDocPutKeyHC(), KDDocPutSHC();
extern "C" void DocPutHC();
extern "C" {
CDolDocGlbls doldoc;
}

bool MakeDoc()
{
  if (!DocImportsBind(CurrentTask()->hash_table) || !DocInit() ||
      !KeyDevAddCpp(reinterpret_cast<uintptr_t>(KDDocPutKeyHC),
                    reinterpret_cast<uintptr_t>(KDDocPutSHC), 0x80000000, true))
    return false;
  fp_getstr2 = doc_imports.DocGetStr2;
  fp_doc_put = reinterpret_cast<uintptr_t>(DocPutHC);
  return true;
}
