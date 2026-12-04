#include "Find.hpp"
#include "../../DolDoc/DolDoc.hpp"

extern "C" uint64_t WizDocForm(uint8_t *data,const char *name,int64_t flags,
                               const char *header,const char *footer);
extern "C" char *PopUpPickDirCpp(const char *dir);
extern "C" int64_t PopUpCpp(const char *src,CTask *parent,CTask **popup);

extern "C" int64_t FindWizCpp()
{
  CFind g;
  MemSet(&g,0,sizeof(g));
  g.recurse=true;
  MemCpy(g.filemask,FILEMASK_TXT,sizeof(FILEMASK_TXT));
  auto *doc=DocPut();
  if (doc && doc->find_replace) {
    const bool unlock=DocLock(*doc);
    const auto &find=*doc->find_replace;
    MemCpy(g.find_text,find.find_text,sizeof(g.find_text));
    MemCpy(g.replace_text,find.replace_text,sizeof(g.replace_text));
    g.replace=find.replace;
    g.match_case=find.match_case;
    g.whole_labels=find.whole_labels;
    if (unlock)
      DocUnlock(*doc);
  }
  if (!WizDocForm(reinterpret_cast<uint8_t *>(&g),"CFind",0,
                  "$PURPLE$$TX+CX,\"Find\"$\n$FG$",nullptr))
    return 0;
  if (doc && doc->find_replace) {
    const bool unlock=DocLock(*doc);
    auto &find=*doc->find_replace;
    MemCpy(find.find_text,g.find_text,sizeof(find.find_text));
    MemCpy(find.replace_text,g.replace_text,sizeof(find.replace_text));
    find.replace=g.replace;
    find.match_case=g.match_case;
    find.whole_labels=g.whole_labels;
    if (unlock)
      DocUnlock(*doc);
  }
  auto *dir=PopUpPickDirCpp(nullptr);
  int64_t res=0;
  if (dir && *dir) {
    char flags[7],*p=flags;
    if (g.match_case) {
      *p++='-';
      *p++='i';
    }
    if (!g.recurse) {
      *p++='-';
      *p++='r';
    }
    if (g.whole_labels) {
      *p++='+';
      *p++='l';
    }
    *p=0;
    const uint64_t args[]{reinterpret_cast<uintptr_t>(dir),
      reinterpret_cast<uintptr_t>(g.find_text),reinterpret_cast<uintptr_t>(g.filemask),
      reinterpret_cast<uintptr_t>(flags),reinterpret_cast<uintptr_t>(g.replace_text)};
    auto *src=g.replace?MStrPrintCpp("\"$$WW+H,1$$\";Cd(\"%Q\");"
        "Find(\"%Q\",\"%Q\",\"%Q\",\"%Q\");UserTaskCont;",5,args):
      MStrPrintCpp("\"$$WW+H,1$$\";Cd(\"%Q\");"
        "Find(\"%Q\",\"%Q\",\"%Q\");UserTaskCont;",4,args);
    if (src) {
      res=PopUpCpp(src,nullptr,nullptr);
      Free(src);
    }
  }
  Free(dir);
  return res;
}
