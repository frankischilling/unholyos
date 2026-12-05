#include "FileMgr.hpp"
#include "../../Kernel/BlkDev/DskCDDVDImage.hpp"
#include "../DolDoc/DocPutKey.hpp"
#include "../Gr/GrGlbls.hpp"
#include "../Menu.hpp"

extern "C" CDirEntry *FMFilesFind(const char *mask, uint64_t flags);
extern "C" void FMDirTreeDel(CDirEntry *head);
extern "C" void FMDocTop(CDoc *doc);
extern "C" void FMDocPutKey(CDoc *doc, int64_t ch, int64_t sc);
extern "C" CTaskSettings *FMSettingsPush(CTask *task, int64_t flags);
extern "C" void FMSettingsPop(CTask *task, int64_t flags);
extern "C" CMenu *FMMenuFilePush(const char *name);
extern "C" void FMMenuPop();
extern "C" void FMWinZBufUpdate();
extern "C" void FMRefresh(int64_t count, uint8_t force);
extern "C" void FMEd(const char *name, int64_t flags);
extern "C" void FMPlain(const char *name, int64_t flags);
extern "C" void FMAdamFile(const char *name, bool warn_ext);
extern "C" void FMPopUpFile(const char *name, bool warn_ext, CTask *parent,
                              CTask **popup);
extern "C" uint64_t FMCd(const char *name, uint8_t make_dirs);
extern "C" uint64_t FMDocForm(uint8_t *data, const char *class_name,
                                 int64_t dof_flags, const char *header,
                                 const char *footer);
extern "C" uint64_t FMSilent(uint8_t val);
extern "C" uint64_t FMMove(const char *src, const char *dst);
extern "C" uint64_t FMCopyFile(const char *src, const char *dst);
extern "C" int64_t FMCopyTree(const char *src, const char *dst, uint8_t no_mask);
extern "C" int64_t FMDelTree(const char *name, const char *flags);
extern "C" uint64_t FMDel(const char *name, uint8_t mask, uint8_t dir, uint8_t print);
extern "C" uint64_t FMDirMk(const char *name, int64_t entry_cnt);
extern "C" uint64_t FMPopUpCancelOk(const char *header, const char *footer);
extern "C" void FMMsg(int64_t code, int64_t ch, int64_t sc, int64_t flags);
extern "C" void FMDskChg(uint8_t drv_let);
extern "C" uint8_t FMMountFile(const char *name);
extern "C" CBlkDev *FMLet2BlkDev(uint8_t drv_let, uint8_t except);
extern "C" void FMUnmountDrive(uint8_t drv_let);
extern "C" void FMFmt(uint8_t drv_let, uint8_t quick, uint8_t confirm, int64_t type);
extern "C" int64_t FMRedSeaISO(const char *name, const char *dir, const char *stage2);
extern "C" int64_t FMGrPutChar(CDC *dc, int64_t x, int64_t y, int64_t ch);
extern "C" int64_t FMWinToTop(CTask *task, uint8_t update_z_buf);
extern "C" int64_t FMFlushMsgs(CTask *task);
extern "C" void FMFinalScrnUpdateHC();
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

struct CFMUncollapsedLst
{
  CFMUncollapsedLst *next;
  const char *name;
};

static CDirEntry *FMEntry(CDocEntryBase &entry)
{
  if (entry.Type() == DOCT_TREE || entry.Type() == DOCT_MENU_VAL)
    return reinterpret_cast<CDirEntry *>(entry.user_data);
  return nullptr;
}

static CFMUncollapsedLst *FMCollectUncollapsedLst(CDoc &doc)
{
  CFMUncollapsedLst *res = nullptr;
  for (auto *entry = doc.head.next; entry != &doc.head; entry = entry->next) {
    if (entry->Type() != DOCT_TREE || (entry->de_flags & DOCEF_CHECKED_COLLAPSED))
      continue;
    if (auto *dir = FMEntry(*entry)) {
      auto *node = reinterpret_cast<CFMUncollapsedLst *>(
          MAlloc(sizeof(CFMUncollapsedLst), CurrentTask()->data_heap));
      if (!node)
        break;
      node->name = dir->full_name;
      node->next = res;
      res = node;
    }
  }
  return res;
}

static void FMMarkUncollapsed(CDoc &doc, CFMUncollapsedLst *list,
                               const char *cur_entry, const char *next_entry)
{
  for (auto *entry = doc.head.next; entry != &doc.head; entry = entry->next) {
    auto *dir = FMEntry(*entry);
    if (!dir)
      continue;
    const auto length = StrLen(dir->full_name);
    if (entry->Type() == DOCT_TREE)
      for (auto *node = list; node; node = node->next)
        if (StrLen(node->name) == length &&
            !StrNCmpCpp(node->name, dir->full_name, length)) {
          entry->de_flags &= ~DOCEF_CHECKED_COLLAPSED;
          break;
        }
    if (cur_entry) {
      const char *match = cur_entry;
      if (StrNCmpCpp(cur_entry, dir->full_name, length))
        match = next_entry;
      if (match && !StrNCmpCpp(match, dir->full_name, length)) {
        doc.cur_entry = entry;
        doc.cur_col = entry->min_col;
        if (StrLen(match) == length)
          cur_entry = nullptr;
      }
    }
  }
}

static void FMDelUncollapsedLst(CFMUncollapsedLst *list)
{
  while (list) {
    auto *next = list->next;
    Free(list);
    list = next;
  }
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

static CDoc *FMRebuildDoc(CDirEntry *&head, int64_t mode, CDoc *parent_doc)
{
  auto *doc = DocNewCpp(nullptr, nullptr);
  if (!doc)
    return nullptr;
  doc->desc = 0x6E614D656C6946; // FileMan
  doc->parent_doc = parent_doc;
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

constexpr int64_t DEF2_PROCESSED = 1;

static void FMRebuildDoc(CDoc *&doc, CDirEntry *&head, int64_t mode)
{
  const bool unlock = DocLock(*doc);
  auto *cur = doc->cur_entry;
  auto *entry = FMEntry(*cur);
  const char *next_name = nullptr;
  if (cur != &doc->head)
    for (auto *next = cur->next; next != &doc->head; next = next->next) {
      auto *candidate = FMEntry(*next);
      if (!candidate)
        continue;
      auto *parent = candidate->parent;
      while (parent && parent != entry)
        parent = parent->parent;
      if (!parent) {
        next_name = candidate->full_name;
        break;
      }
    }
  auto *list = FMCollectUncollapsedLst(*doc);
  CDirEntry *new_head = nullptr;
  auto *next_doc = FMRebuildDoc(new_head, mode, doc->parent_doc);
  if (next_doc)
    FMMarkUncollapsed(*next_doc, list, entry ? entry->full_name : nullptr, next_name);
  FMDelUncollapsedLst(list);
  if (unlock)
    DocUnlock(*doc);
  if (!next_doc)
    return;

  DocCenterCpp(next_doc, RECALCt_NORMAL);
  auto *task = CurrentTask();
  task->put_doc = task->display_doc = nullptr;
  FMRefresh(1, false);
  DocDelCpp(doc);
  FMDirTreeDel(head);
  doc = next_doc;
  head = new_head;
  task->put_doc = task->display_doc = doc;
  FMWinZBufUpdate();
}

static void FMRename(CDirEntry &entry, uint8_t type)
{
  auto *parent = entry.parent;
  if (!parent || !FMCd(parent->full_name, false))
    return;
  CEdFileName fn;
  MemSet(&fn, 0, sizeof(fn));
  const auto length = StrLen(entry.name);
  if (length >= sizeof(fn.name))
    return;
  MemCpy(fn.name, entry.name, length + 1);
  if (!FMDocForm(reinterpret_cast<uint8_t *>(&fn), "CEdFileName", 0,
                 nullptr, nullptr))
    return;
  if (type == DOCT_MENU_VAL) {
    FMSilent(true);
    FMMove(entry.name, fn.name);
    FMSilent(false);
  } else if (StrLen(fn.name) != length || StrNCmpCpp(entry.name, fn.name, length)) {
    FMSilent(true);
    if (FMCopyTree(entry.name, fn.name, true))
      FMDelTree(entry.name, nullptr);
    FMSilent(false);
  }
}

static void FMMkDir(CDirEntry &entry, uint8_t type)
{
  auto *parent = type == DOCT_TREE ? &entry : entry.parent;
  if (!parent || !FMCd(parent->full_name, false))
    return;
  CEdFileName fn;
  MemSet(&fn, 0, sizeof(fn));
  if (FMDocForm(reinterpret_cast<uint8_t *>(&fn), "CEdFileName", 0,
                nullptr, nullptr)) {
    FMSilent(true);
    FMDirMk(fn.name, 0);
    FMSilent(false);
  }
}

static void FMDelete(CDirEntry &entry, uint8_t type)
{
  const uint64_t arg = reinterpret_cast<uintptr_t>(entry.full_name);
  FMSilent(true);
  auto *text = MStrPrintCpp("Delete: %s", 1, &arg);
  if (text && FMPopUpCancelOk(text, nullptr)) {
    if (type == DOCT_TREE)
      FMDelTree(entry.full_name, nullptr);
    else
      FMDel(entry.full_name, false, false, true);
  }
  Free(text);
  FMSilent(false);
}

static uint8_t FMRootLet(CDirEntry &entry)
{
  auto *root = &entry;
  while (root->parent)
    root = root->parent;
  return *root->full_name;
}

static void FMChgDsk(CDirEntry &entry, uint8_t)
{
  FMSilent(true);
  FMDskChg(FMRootLet(entry));
  FMSilent(false);
}

static void FMMountISO(CDirEntry &entry, uint8_t type)
{
  if (type == DOCT_MENU_VAL)
    FMMountFile(entry.full_name);
}

static void FMUnmount(CDirEntry &entry, uint8_t)
{
  const auto drv_let = FMRootLet(entry);
  if (FMLet2BlkDev(drv_let, true) != FMLet2BlkDev(':', true))
    FMUnmountDrive(drv_let);
}

static void FMFmtDrv(CDirEntry &entry, uint8_t)
{
  const uint64_t drv_let = FMRootLet(entry);
  auto *header = MStrPrintCpp("Format Drive '%c'?\nAre You Sure?\n", 1, &drv_let);
  if (header && FMPopUpCancelOk(header, nullptr)) {
    FMSilent(true);
    FMFmt(drv_let, true, false, FSt_FAT32);
    FMSilent(false);
  }
  Free(header);
}

static void FMMakeISO(CDirEntry &entry, uint8_t type)
{
  auto *dir = type == DOCT_MENU_VAL ? entry.parent : &entry;
  if (dir && *dir->full_name) {
    FMSilent(true);
    FMRedSeaISO(nullptr, dir->full_name, nullptr);
    FMSilent(false);
  }
}

static void FMBurnISO(CDirEntry &entry, uint8_t)
{
  FMSilent(true);
  auto error = DVDImageWrite(FMRootLet(entry), nullptr, MT_DVD);
  FMSilent(false);
  if (error)
    RaiseHolyC(error);
}

static void FMCopy(CDirEntry &entry, uint8_t type)
{
  auto *dst = type == DOCT_MENU_VAL ? entry.parent : &entry;
  auto *clip = sys_clip_doc;
  if (!dst || !clip)
    return;
  const bool unlock = DocLock(*clip);
  for (auto *item = clip->head.next; item != &clip->head; item = item->next) {
    auto *src = FMEntry(*item);
    if (!src)
      continue;
    src->user_data2 |= DEF2_PROCESSED;
    if (src->parent && (src->parent->user_data2 & DEF2_PROCESSED))
      continue;
    FMSilent(true);
    if (item->Type() == DOCT_MENU_VAL) {
      FMCopyFile(src->full_name, dst->full_name);
    } else {
      const uint64_t args[]{reinterpret_cast<uintptr_t>(dst->full_name),
                            reinterpret_cast<uintptr_t>(src->name)};
      auto *name = MStrPrintCpp(*dst->name ? "%s/%s" : "%s%s", 2, args);
      if (name)
        FMCopyTree(src->full_name, name, true);
      Free(name);
    }
    FMSilent(false);
  }
  if (unlock)
    DocUnlock(*clip);
}

static int64_t PopUpFMRight(const char *header = nullptr, const char *footer = nullptr)
{
  auto *doc = DocNewCpp(nullptr, nullptr);
  if (!doc)
    return DOCM_CANCEL;
  if (header) {
    const uint64_t arg = reinterpret_cast<uintptr_t>(header);
    DocPrintCpp(doc, "%s", 1, &arg);
  }
  DocPrintCpp(doc,
      "$CM+LX,1,1 $$BT,\"INCLUDE                 \",LE=0$"
      "$CM+LX,29,0$$BT,\"ADAM INCLUDE            \",LE=1$"
      "$CM+LX,1,3 $$BT,\"DELETE                  \",LE=2$"
      "$CM+LX,29,0$$BT,\"RENAME                  \",LE=3$"
      "$CM+LX,1,3 $$BT,\"MAKE DIRECTORY          \",LE=4$"
      "$CM+LX,29,0$$BT,\"PLAIN-TEXT EDIT         \",LE=5$"
      "$CM+LX,1,3 $$BT,\"PASTE CLIP FILES        \",LE=6$"
      "$CM+LX,29,0$$BT,\"CHANGE DISK(MOUNT IT)   \",LE=7$"
      "$CM+LX,1,3 $$BT,\"FORMAT                  \",LE=8$"
      "$CM+LX,1,3 $$BT,\"MOUNT ISO.C FILE        \",LE=9$"
      "$CM+LX,29,0$$BT,\"UNMOUNT                 \",LE=10$"
      "$CM+LX,1,3 $$BT,\"MAKE ISO.C (CD/DVD) FILE\",LE=11$"
      "$CM+LX,29,0$$BT,\"BURN ISO (CD/DVD) FILE  \",LE=12$"
      "$CM+LX,1,3 $$BT,\"HELP                    \",LE=13$"
      "$CM+LX,29,0$$BT,\"CANCEL                  \",LE=-1$\n", 0, nullptr);
  if (footer) {
    const uint64_t arg = reinterpret_cast<uintptr_t>(footer);
    DocPrintCpp(doc, "%s", 1, &arg);
  }
  const auto res = PopUpMenuCpp(doc, 0);
  DocDelCpp(doc);
  return res;
}

static void FMRightClick()
{
  constexpr struct { int64_t ch, sc; } keys[]{
      {0, 0x3F0000003F}, {0, 0x23F0000023F}, {CH_CTRLY, 0}, {'r', 0},
      {'d', 0}, {CH_SHIFT_SPACE, 0}, {0, SC_INS | SCF_SHIFT}, {'c', 0},
      {'f', 0}, {'i', 0}, {'u', 0}, {'m', 0}, {'B', 0}, {CH_CTRLM, 0x43200000432},
  };
  const auto index = PopUpFMRight();
  if (index >= 0 && uint64_t(index) < sizeof(keys) / sizeof(*keys))
    FMMsg(MSG_KEY_DOWN, keys[index].ch, keys[index].sc, 0);
}

static bool FMFileAction(CDirEntry *entry, uint8_t type, int64_t ch)
{
  using Action = void (*)(CDirEntry &, uint8_t);
  constexpr struct { int64_t ch; Action fn; } actions[]{
      {CH_CTRLV, FMCopy}, {'r', FMRename}, {'d', FMMkDir}, {CH_CTRLY, FMDelete},
      {'c', FMChgDsk}, {'i', FMMountISO}, {'u', FMUnmount},
      {'m', FMMakeISO}, {'B', FMBurnISO}, {'f', FMFmtDrv},
  };
  for (const auto &action : actions)
    if (action.ch == ch) {
      if (entry)
        action.fn(*entry, type);
      return true;
    }
  return false;
}

static CTask *fm_ms_task;
static char fm_ms_str[128];
static uintptr_t fp_old_final_scrn_update;

extern "C" void FMFinalScrnUpdateCpp(CDC *dc)
{
  if (fm_ms_task && sys_focus_task == fm_ms_task) {
    dc->color = {{LTRED, 0}, {}};
    const auto x = ms.pos.x, y = ms.pos.y;
    for (size_t i = 0; fm_ms_str[i]; i++)
      FMGrPutChar(dc, x + i * FONT_WIDTH, y, uint8_t(fm_ms_str[i]));
  }
  if (auto old = fp_old_final_scrn_update)
    CallHolyC1Checked(old, reinterpret_cast<uintptr_t>(dc));
}

static void FMDragStart(CTask *task, const CDocEntryBase &entry)
{
  if (fm_ms_task || !entry.tag)
    return;
  auto count = StrLen(entry.tag);
  if (count >= sizeof(fm_ms_str))
    count = sizeof(fm_ms_str) - 1;
  MemCpy(fm_ms_str, entry.tag, count);
  fm_ms_str[count] = 0;
  fp_old_final_scrn_update = gr.fp_final_scrn_update;
  fm_ms_task = task;
  gr.fp_final_scrn_update = reinterpret_cast<uintptr_t>(FMFinalScrnUpdateHC);
}

static void FMDragStop(CTask *task)
{
  if (fm_ms_task == task) {
    if (gr.fp_final_scrn_update == reinterpret_cast<uintptr_t>(FMFinalScrnUpdateHC))
      gr.fp_final_scrn_update = fp_old_final_scrn_update;
    fm_ms_task = nullptr;
  }
}

static CDocEntryBase *FMMouseEntry(CDoc &doc, CTask &task, int64_t x, int64_t y)
{
  const auto px = x + task.pix_left + task.scroll_x;
  const auto py = y + task.pix_top + task.scroll_y;
  if (px < task.pix_left || px > task.pix_right || py < task.pix_top ||
      py > task.pix_bottom || (doc.flags & DOCF_DONT_SHOW))
    return nullptr;
  const bool unlock = DocLock(doc);
  const auto col = doc.line_start_col, row = doc.top_line_num;
  DocRecalc(doc, RECALCF_HAS_CURSOR);
  doc.x = x / FONT_WIDTH + col;
  doc.y = y / FONT_HEIGHT + row;
  const auto okay = DocRecalc(doc, RECALCt_FIND_CURSOR);
  task.scroll_x = task.scroll_y = task.scroll_z = 0;
  if (unlock)
    DocUnlock(doc);
  FMWinToTop(&task, true);
  return okay ? doc.cur_entry : nullptr;
}

static int64_t FMTreeCount(CDirEntry *entry)
{
  int64_t count = 0;
  for (; entry; entry = entry->next)
    count += 1 + FMTreeCount(entry->sub);
  return count;
}

static bool FMDrop(CDocEntryBase &source, CDocEntryBase &target)
{
  auto *src = FMEntry(source);
  auto *dst = FMEntry(target);
  if (!src || !dst)
    return false;
  if (&source == &target) {
    if (source.Type() == DOCT_MENU_VAL)
      FMEd(src->full_name, 0);
    return false;
  }
  if (target.Type() == DOCT_MENU_VAL)
    dst = dst->parent;
  if (!dst || !src->parent || dst == src->parent)
    return false;
  for (auto *dir = dst; dir; dir = dir->parent)
    if (dir == src)
      return false;
  if (source.Type() == DOCT_MENU_VAL) {
    FMSilent(true);
    FMMove(src->full_name, dst->full_name);
    FMSilent(false);
  } else {
    const uint64_t args[]{reinterpret_cast<uintptr_t>(dst->full_name),
                          reinterpret_cast<uintptr_t>(src->name)};
    auto *name = MStrPrintCpp(*dst->name ? "%s/%s" : "%s%s", 2, args);
    if (!name)
      return false;
    FMSilent(true);
    if (FMCopyTree(src->full_name, name, true) == 1 + FMTreeCount(src->sub))
      FMDelTree(src->full_name, nullptr);
    FMSilent(false);
    Free(name);
  }
  return true;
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
  auto *doc = FMRebuildDoc(head, mode, DocPut());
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
    CDocEntryBase *drag_source = nullptr;
    for (;;) {
      int64_t arg1, arg2;
      const auto msg = GetMsgCpp(&arg1, &arg2,
          (1ll << MSG_KEY_DOWN) | (1ll << MSG_MS_L_DOWN) | (1ll << MSG_MS_L_UP) |
          (1ll << MSG_MS_R_UP), task);
      if (task != sys_focus_task) {
        FMDragStop(task);
        drag_source = nullptr;
        continue;
      }
      if (msg == MSG_MS_L_DOWN) {
        drag_source = FMMouseEntry(*doc, *task, arg1, arg2);
        if (drag_source)
          FMDragStart(task, *drag_source);
        continue;
      }
      const bool unlock = DocLock(*doc);
      auto *cur = doc->cur_entry;
      const auto type = cur->Type();
      auto *entry = FMEntry(*cur);
      auto *source = drag_source;
      drag_source = nullptr;
      FMDragStop(task);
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
      if (msg == MSG_MS_L_UP) {
        if (source) {
          if (auto *target = FMMouseEntry(*doc, *task, arg1, arg2)) {
            const bool changed = source != target;
            if (FMDrop(*source, *target))
              FMRebuildDoc(doc, head, mode);
            if (changed)
              FMFlushMsgs(task);
          }
        }
        continue;
      }
      if (msg == MSG_MS_R_UP || (msg == MSG_KEY_DOWN && arg1 == '\n' && !(arg2 & SCF_ALT))) {
        FMRightClick();
        continue;
      }
      if (msg == MSG_KEY_DOWN && uint8_t(arg2) == SC_DELETE &&
          !(arg2 & (SCF_SHIFT | SCF_CTRL)))
        arg1 = CH_CTRLY;
      if (msg == MSG_KEY_DOWN && (arg2 & 0x7F) == SC_INS &&
          (arg2 & (SCF_SHIFT | SCF_CTRL)) == SCF_SHIFT)
        arg1 = CH_CTRLV;
      if (msg == MSG_KEY_DOWN && !(arg2 & SCF_ALT) && FMFileAction(entry, type, arg1)) {
        FMRebuildDoc(doc, head, mode);
      } else if (entry && type == DOCT_MENU_VAL && arg1 == ' ') {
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
