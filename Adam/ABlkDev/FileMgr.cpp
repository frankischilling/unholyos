#include "FileMgr.hpp"
#include "../DolDoc/DolDoc.hpp"

extern "C" CDirEntry *FMFilesFind(const char *mask, uint64_t flags);
extern "C" void FMDirTreeDel(CDirEntry *head);
extern "C" void FMDocTop(CDoc *doc);
extern "C" void FMDocPutKey(CDoc *doc, int64_t ch, int64_t sc);
extern "C" CTaskSettings *FMSettingsPush(CTask *task, int64_t flags);
extern "C" void FMSettingsPop(CTask *task, int64_t flags);
extern "C" CMenu *FMMenuFilePush(const char *name);
extern "C" void FMMenuPop();
extern "C" void FMWinZBufUpdate();
extern "C" void FMEd(const char *name, int64_t flags);
extern "C" void FMPlain(const char *name, int64_t flags);
extern "C" void FMAdamFile(const char *name, bool warn_ext);
extern "C" void FMPopUpFile(const char *name, bool warn_ext, CTask *parent,
                              CTask **popup);
extern "C" uint64_t FMCd(const char *name, uint8_t make_dirs);
extern "C" int64_t GetMsgCpp(int64_t *arg1, int64_t *arg2, uint64_t mask,
                              CTask *task);

static void DirFileDoc(CDoc &doc, CDirEntry *entry)
{
  for (; entry; entry = entry->next) {
    const uint64_t args[]{reinterpret_cast<uintptr_t>(entry->name),
                          reinterpret_cast<uintptr_t>(entry)};
    const bool dir = entry->attr & RS_ATTR_DIR;
    entry->user_data = reinterpret_cast<intptr_t>(
        DocPrintCpp(&doc, dir ? "$TR,\"%s\",U=0x%X$" : "$MU,\"%s\",U=0x%X$",
                    2, args));
    if (dir) {
      DocPrintCpp(&doc, "\n$ID,+2$", 0, nullptr);
      DirFileDoc(doc, entry->sub);
      DocPrintCpp(&doc, "$ID,-2$", 0, nullptr);
    } else {
      DocPrintCpp(&doc, "\n", 0, nullptr);
    }
  }
}

static CDirEntry *Cd2DirEntry(CDirEntry *entry, const char *abs_name)
{
  const auto size = StrLen(abs_name);
  for (; entry; entry = entry->next) {
    const auto length = StrLen(entry->full_name);
    if (length > size || StrNCmpCpp(entry->full_name, abs_name, length) ||
        (length && entry->full_name[length - 1] != '/' &&
         abs_name[length] && abs_name[length] != '/'))
      continue;
    if (length == size)
      return entry;
    return Cd2DirEntry(entry->sub, abs_name);
  }
  return nullptr;
}

static void FMRebuildDocDrv(uint8_t drv_let, CDoc &doc, CDirEntry *&head, bool init)
{
  auto *heap = CurrentTask()->data_heap;
  auto *entry = reinterpret_cast<CDirEntry *>(CAlloc(sizeof(CDirEntry), heap));
  if (!entry)
    return;
  const char name[]{char(drv_let), ':', '/', 0};
  entry->full_name = StrNew(name, heap);
  if (!entry->full_name) {
    Free(entry);
    return;
  }
  entry->attr = RS_ATTR_DIR;
  entry->next = head;
  head = entry;
  const uint64_t args[]{reinterpret_cast<uintptr_t>(entry->full_name),
                        reinterpret_cast<uintptr_t>(entry)};
  entry->user_data = reinterpret_cast<intptr_t>(
      DocPrintCpp(&doc, "$TR,\"%s\",U=0x%X$", 2, args));
  DocPrintCpp(&doc, "\n$ID,+2$", 0, nullptr);
  if (init) {
    const char mask[]{char(drv_let), ':', '/', '*', 0};
    entry->sub = FMFilesFind(mask, FUF_RECURSE);
    DirFileDoc(doc, entry->sub);
    for (auto *child = entry->sub; child; child = child->next)
      child->parent = entry;
  }
  DocPrintCpp(&doc, "$ID,-2$", 0, nullptr);
}

static CDoc *FMRebuildDoc(CDirEntry *&head, int64_t mode)
{
  auto *doc = DocNewCpp(nullptr, nullptr);
  if (!doc)
    return nullptr;
  doc->desc = 0x6E614D656C6946; // FileMan
  doc->parent_doc = DocPut();
  doc->flags |= DOCF_FORM;
  if (mode == FM_NORMAL)
    DocPrintCpp(doc, "$PURPLE$File Manager\n\n"
                     "$LK,\"Click for Help\",A=\"FI:::/Doc/FileMgr.DD\"$\n\n",
                0, nullptr);
  else {
    DocPrintCpp(doc, mode == FM_PICK_FILE
                         ? "$PURPLE$Pick file and press <ESC>\n\n"
                         : "$PURPLE$Pick directory and press <ESC>\n\n",
                0, nullptr);
    doc->flags |= DOCF_SIZE_MIN;
  }
  DocPrintCpp(doc, "$LTBLUE$", 0, nullptr);
  for (size_t i = 0; blkdev.drvs && i < DRVS_NUM; i++) {
    auto &dv = blkdev.drvs[i];
    if (!dv.bd || !dv.drv_let)
      continue;
    if (dv.bd->type == BDT_ATAPI)
      FMRebuildDocDrv(dv.drv_let, *doc, head, dv.bd->flags & BDF_INITIALIZED);
    else if (dv.fs_type == FSt_REDSEA || dv.fs_type == FSt_FAT32)
      FMRebuildDocDrv(dv.drv_let, *doc, head, true);
  }
  FMDocTop(doc);
  if (sys_clip_doc)
    DocRst(*sys_clip_doc, true);
  return doc;
}

extern "C" char *FileMgrCpp(int64_t mode, CTask *mem_task)
{
  auto *task = CurrentTask();
  auto *old_put = task->put_doc, *old_display = task->display_doc;
  auto *old_cur_dir = DirCurCpp(nullptr, nullptr);
  auto *heap = MemTaskHeap(mem_task);
  auto *settings = FMSettingsPush(nullptr, 0);
  auto *menu = FMMenuFilePush("::/Doc/FileMgrPullDown.DD");
  CDirEntry *head = nullptr;
  auto *doc = FMRebuildDoc(head, mode);
  char *res = nullptr;
  if (doc) {
    if (old_cur_dir) {
      if (auto *cur = Cd2DirEntry(head, old_cur_dir)) {
        if (cur->user_data) {
          doc->cur_entry = reinterpret_cast<CDocEntryBase *>(cur->user_data);
          doc->cur_col = doc->cur_entry->min_col;
        }
        for (; cur; cur = cur->parent)
          if (cur->attr & RS_ATTR_DIR && cur->user_data)
            reinterpret_cast<CDocEntryBase *>(cur->user_data)->de_flags &=
                ~DOCEF_CHECKED_COLLAPSED;
      }
    }
    DocCenterCpp(doc, RECALCt_NORMAL);
    task->put_doc = task->display_doc = doc;
    FMWinZBufUpdate();
    for (;;) {
      int64_t arg1, arg2;
      const auto msg = GetMsgCpp(&arg1, &arg2,
          (1ll << MSG_KEY_DOWN) | (1ll << MSG_MS_L_UP), task);
      if (task != sys_focus_task)
        continue;
      const bool unlock = DocLock(*doc);
      auto *cur = doc->cur_entry;
      const auto type = cur->Type();
      auto *entry = type == DOCT_TREE || type == DOCT_MENU_VAL
                        ? reinterpret_cast<CDirEntry *>(cur->user_data) : nullptr;
      if (msg == MSG_KEY_DOWN && (arg1 == CH_ESC || arg1 == CH_SHIFT_ESC)) {
        if (arg1 == CH_ESC && entry) {
          if (mode == FM_PICK_FILE && type == DOCT_MENU_VAL)
            res = StrNew(entry->full_name, heap);
          else if (mode == FM_PICK_DIR) {
            if (type == DOCT_MENU_VAL)
              entry = entry->parent;
            if (entry)
              res = StrNew(entry->full_name, heap);
          }
        }
        if (unlock)
          DocUnlock(*doc);
        break;
      }
      if (unlock)
        DocUnlock(*doc);
      if (entry && type == DOCT_MENU_VAL &&
          (msg == MSG_MS_L_UP || arg1 == ' ')) {
        FMEd(entry->full_name, 0);
      } else if (entry && type == DOCT_MENU_VAL && arg1 == CH_SHIFT_SPACE) {
        FMPlain(entry->full_name, 0);
      } else if (entry && type == DOCT_MENU_VAL && uint8_t(arg2) == SC_F5) {
        if (arg2 & SCF_SHIFT)
          FMAdamFile(entry->full_name, true);
        else
          FMPopUpFile(entry->full_name, true, nullptr, nullptr);
      } else if (msg == MSG_KEY_DOWN) {
        FMDocPutKey(doc, arg1, arg2);
      }
    }
    task->put_doc = old_put;
    task->display_doc = old_display;
  }
  if (settings)
    FMSettingsPop(nullptr, 0);
  if (doc)
    DocDelCpp(doc);
  if (head)
    FMDirTreeDel(head);
  if (old_cur_dir)
    FMCd(old_cur_dir, false);
  Free(old_cur_dir);
  if (menu)
    FMMenuPop();
  return mode != FM_NORMAL && !res ? StrNew("", heap) : res;
}
