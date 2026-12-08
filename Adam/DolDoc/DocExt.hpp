#pragma once

#include "../../Kernel/KernelB.hpp"

struct CDocReadContext;

// Forward declarations from Adam/DolDoc/DocExt.HC.
extern "C" uint64_t DocEdCpp(CDoc *doc,int64_t dof_flags);
extern "C" int64_t DocEntryRunCpp(CDoc *doc,CDocEntryBase *entry,uint8_t exited,
                                  int64_t *has_action);
extern "C" void DocFormBwdCpp(CDoc *doc,uint64_t giveup);
extern "C" bool DocGoToLineCpp(CDoc *doc,int64_t line_num);
extern "C" void DocLoadCpp(CDoc *doc,const uint8_t *src,int64_t size);
extern "C" void DocPrintAtomicCpp(CDoc *doc,const char *fmt,int64_t argc,
                                   const uint64_t *argv);
extern "C" void DocPrintPartialCpp(CDoc *doc,const char *fmt,int64_t argc,
                                    const uint64_t *argv);
CDocEntryBase *DocPutS(CDoc &doc,const char *src,size_t size,
                       const CDocReadContext *context=nullptr);
extern "C" uint8_t *DocSaveCpp(CDoc *doc,size_t *size);
extern "C" int64_t EdLeftClickLinkCpp(CDoc *doc,CDocEntryBase *entry);
extern "C" int64_t PopUpPickLstCpp(const char *list);
extern "C" int64_t TermRightClickLinkCpp(CDoc *doc,CDocEntryBase *entry);
