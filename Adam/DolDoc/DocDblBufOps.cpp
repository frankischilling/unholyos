#include "DolDoc.hpp"

static void DocDblBufCopy(CDoc &dst,const CDoc &src)
{
  dst.max_entries=src.max_entries;
  MemCpy(dst.find_replace,src.find_replace,sizeof(CEdFindText));
  MemCpy(&dst.filename,&src.filename,sizeof(CEdFileName));
  dst.left_click_link=src.left_click_link;
  dst.right_click_link=src.right_click_link;
  dst.user_put_data=src.user_put_data;
  dst.user_put_key=src.user_put_key;
  dst.user_put_s=src.user_put_s;
  dst.desc=src.desc;
  dst.user_data=src.user_data;
}

extern "C" CDoc *DocDblBufStartCpp(CTask *task)
{
  CDoc *pdoc=DocPutCpp(task),*ddoc=DocDisplayCpp(task);
  if (!pdoc || !ddoc || pdoc!=ddoc)
    return nullptr;
  if (!task)
    task=CurrentTask();
  bool unlock_ddoc=DocLock(*ddoc);
  CDoc *res=DocNewCpp(nullptr,task);
  if (res) {
    res->win_task=ddoc->win_task;
    DocDblBufCopy(*res,*ddoc);
    res->parent_doc=ddoc->parent_doc;
    res->flags|=(ddoc->flags&DOCG_DBL_BUF_FLAGS)|DOCF_DONT_SHOW;
    task->put_doc=res;
  }
  if (unlock_ddoc)
    DocUnlock(*ddoc);
  return res;
}

extern "C" bool DocDblBufEndCpp(CTask *task)
{
  CDoc *pdoc=DocPutCpp(task),*ddoc=DocDisplayCpp(task);
  if (!pdoc || !ddoc || pdoc==ddoc)
    return false;
  if (!task)
    task=CurrentTask();
  ddoc->flags|=DOCF_DONT_SHOW;
  pdoc->flags&=~DOCF_DONT_SHOW;
  DocLock(*ddoc);
  task->display_doc=pdoc;
  DocUnlock(*ddoc);
  DocDelCpp(ddoc);
  return true;
}

extern "C" bool DocDblBufSwapCpp(CTask *task)
{
  CDoc *pdoc=DocPutCpp(task),*ddoc=DocDisplayCpp(task);
  if (!pdoc || !ddoc || pdoc==ddoc)
    return false;
  if (!task)
    task=CurrentTask();
  ddoc->flags|=DOCF_DONT_SHOW;
  pdoc->flags&=~DOCF_DONT_SHOW;
  DocLock(*ddoc);
  task->display_doc=pdoc;
  DocUnlock(*ddoc);
  DocRst(*ddoc,true);
  DocDblBufCopy(*ddoc,*pdoc);
  ddoc->flags=(pdoc->flags&DOCG_DBL_BUF_FLAGS)|(ddoc->flags&~DOCG_DBL_BUF_FLAGS);
  task->put_doc=ddoc;
  return true;
}
