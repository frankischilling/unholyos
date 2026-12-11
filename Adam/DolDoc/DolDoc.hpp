#pragma once

#include "DocExt.hpp"

constexpr uint64_t DOCG_PLAIN = DOCF_PLAIN_TEXT | DOCF_PLAIN_TEXT_TABS;
constexpr uint8_t BDS_CONST = 0, BDS_CUR_DRV = 1, BDS_ED_FILENAME_DRV = 2;
constexpr int64_t DOC_SCROLL_SPEED = 8;
constexpr uint64_t DOCEG_DONT_EDIT = DOCEF_DEFINE | DOCEF_HTML_LINK |
    DOCEF_AUX_STR | DOCEF_BIN_PTR_LINK | DOCEF_SCROLLING_X | DOCEF_TAG_CB;
constexpr uint64_t DOCG_PLAIN_ENTRY =
    DOCEF_TAG | DOCG_BL_IV_UL | DOCEF_HIGHLIGHT | DOCEF_WORD_WRAP |
    DOCEF_SKIP | DOCEF_FILTER_SKIP;

inline bool IsEditableText(const CDocEntryBase &entry)
{
  return entry.Type()==DOCT_TEXT && entry.tag &&
         !(entry.de_flags&DOCEG_DONT_EDIT);
}

enum : uint8_t
{
  DOCSS_NORMAL, DOCSS_SINGLE_QUOTE, DOCSS_DBL_QUOTE, DOCSS_COMMENT,
  DOCSS_CPP_Z_COMMENT,
};

struct CEdLineGoTo
{
  int64_t line;
};

static_assert(sizeof(CEdLineGoTo) == 8);

struct CDocReadContext
{
  const char *name;
  const CDocReadContext *parent;
};

class CDocLock
{
public:
  explicit CDocLock(CDoc &doc);
  CDocLock(CDoc &doc, bool screen, bool &ready);
  ~CDocLock();
  CDocLock(const CDocLock &) = delete;
  CDocLock &operator=(const CDocLock &) = delete;

private:
  CDoc *locked;
};

struct [[gnu::packed]] CDolDocGlbls
{
  CHashTable *hash;
  uint64_t dft_de_flags[DOCT_TYPES_NUM],
           type_flags_nontag_invis[(DOCT_TYPES_NUM+63)/64],
           type_flags_form[(DOCT_TYPES_NUM+63)/64],
           type_flags_data[(DOCT_TYPES_NUM+63)/64],
           type_flags_chk_dup[(DOCT_TYPES_NUM+63)/64],
           clean_scan_codes[4];
  uint32_t dft_type_flags[DOCT_TYPES_NUM];
};

static_assert(sizeof(CDolDocGlbls)==588 &&
              offsetof(CDolDocGlbls,type_flags_chk_dup)==376 &&
              offsetof(CDolDocGlbls,dft_type_flags)==416);
extern "C" CDolDocGlbls doldoc;
inline bool DocDataEntry(const CDocEntryBase &entry)
{
  const auto type=entry.Type();
  return type<DOCT_TYPES_NUM && ((doldoc.type_flags_data[0]>>type)&1);
}
bool DocInit();
void DocInitDefaults();
bool DolDocHelpInit();
bool DocHelpRegister(const char *index,const char *file,const char *source,
                     uint64_t line);
bool DocCleanScanCode(uint8_t sc);
bool DocCanLock(const CDoc &doc);
bool DocLock(CDoc &doc);
bool DocTryLock(CDoc &doc);
bool DocUnlock(CDoc &doc);
CDoc *DocPut();
extern "C" CDoc *DocPutCpp(CTask *task);
extern "C" CDoc *DocDisplayCpp(CTask *task);
extern "C" CDoc *DocBorderCpp(CTask *task);
extern "C" CDoc *DocBorderNewCpp(CDoc *pdoc);
extern "C" void DocTermNewCpp();
void DocBorderTitle(CDoc &doc,CTask &task,int64_t scroll_len,bool hold);
void DocBorderStatus(CDoc &border,CDoc &doc,void (*callback)(),const char *tag);
extern "C" {
void EdOverStrikeCBHC(),EdAutoSaveCBHC(),EdFilterCBHC();
void EdDollarCBHC(),EdMoreCBHC(),EdDollarTypeCBHC();
}
extern "C" CDoc *DocNewCpp(const char *filename, CTask *task);
void DocUndoDel(CDocUndo *undo);
void DocUndoCntSet(CDoc &doc);
bool DocCaptureUndo(CDoc &doc, bool force = false);
void DocUndoRestore(CDoc &doc);
void DocRst(CDoc &doc, bool is_old);
void DocFlagsToggle(CDoc &doc, uint64_t tog_flags);
extern "C" void DocDelCpp(CDoc *doc);
extern "C" size_t DocSizeCpp(CDoc *doc);
extern "C" size_t DocEntrySizeCpp(CDoc *doc, CDocEntryBase *entry);
extern "C" CDoc *DocReadCpp(const char *name, int64_t flags);
CDoc *DocRead(const char *name, int64_t flags, const CDocReadContext *parent,
              CTask *task = nullptr);
extern "C" uint64_t DocWriteCpp(CDoc *doc, uint8_t prompt);
bool DocInsDoc(CDoc &doc, CDoc &source);
extern "C" void DocInsDocCpp(CDoc *doc, CDoc *source);
extern "C" uint64_t DocTypeCpp(CDoc *doc, const char *name,
                               int64_t trailing_new_lines);
extern "C" uint64_t TypeCpp(const char *name, int64_t trailing_new_lines);
extern "C" char *Doc2PlainTextCpp(CDoc *doc, CDocEntryBase *entry);
CDocEntryBase *DocEntryNewBase(CDoc &doc, uint32_t type, uint64_t flags = 0);
CDocEntryBase *DocEntryNewTag(CDoc &doc,const CDocEntryBase &entry,const char *tag);
CDocEntryBase *DocEntryCopy(CDoc &doc, const CDocEntryBase &entry);
void DocEntryDel(CDoc &doc, CDocEntryBase &entry);
void DocEntryError(CDocEntry &entry);

struct CDocHexResult
{
  uint64_t distance;
  uint32_t col, rows;
};
static_assert(sizeof(CDocHexResult)==16 && offsetof(CDocHexResult,col)==8);

extern "C" CDocHexResult DocRecalcHexCpp(CDoc *doc, CDocEntry *entry,
                                        int32_t x, int32_t y, uint32_t attr,
                                        bool draw, bool find);
extern "C" void DocHexXYCpp(CDoc *doc);
extern "C" void EdHexInsCpp(CDoc *doc, uint8_t ch);
bool DocInsEntry(CDoc &doc, CDocEntryBase &entry);
void DocEntryInsert(CDocEntryBase &entry, CDocEntryBase &before);
void DocRemSoftNewLines(CDoc &doc, CDocEntryBase *start = nullptr);
CDocEntryBase *DocSplitTag(CDoc &doc, CDocEntryBase &entry, int64_t col,
                           uint32_t type);
bool ClipBoardInit();
extern "C" void ClipDelCpp();
extern "C" void ClipCopyCpp(CDoc *doc);
extern "C" void ClipCutCpp(CDoc *doc);
extern "C" void ClipPasteCpp(CDoc *doc);
extern "C" void DocCutCpp(CDoc *doc, CDocEntryBase *start, CDocEntryBase *end);
extern "C" CDoc *DocCopyCpp(CDoc *doc, CDocEntryBase *start, CDocEntryBase *end);
extern "C" uint64_t DocTreeFindCpp(CDoc *doc, const char *path,
                                    CDocEntryBase **tree, CDocEntryBase **start,
                                    CDocEntryBase **end);
extern "C" uint64_t DocTreeMakeCpp(CDoc *doc, const char *path);
extern "C" uint64_t DocTreeWriteCpp(CDoc *doc, const char *path, uint8_t write,
                                     const char *fmt, int64_t argc,
                                     const uint64_t *argv);
extern "C" uint64_t DocTreeAppendCpp(CDoc *doc, const char *path, uint8_t write,
                                      const char *fmt, int64_t argc,
                                      const uint64_t *argv);
extern "C" uint64_t DocTreeExeCpp(CDoc *doc, const char *path);
bool DocRecalc(CDoc &doc, uint64_t recalc_flags = RECALCt_NORMAL);
uint32_t *DocHighlight(CDocEntryBase &doc_e, char *src, size_t len,
                       uint32_t attr);
extern "C" void DocUpdateTaskDocs(CTask *task);
extern char captured_macro_name[STR_LEN];
extern int64_t sys_macro_repeat_n;
extern "C" void SysMacroStripKeyCpp(CJob *macro_head, int64_t arg1, int64_t arg2);
extern "C" void PlaySysMacroCpp(uint64_t n);
extern "C" void EdMacroUtilCpp();
extern "C" void DocPutKeyCpp(CDoc *doc, int64_t ch, int64_t sc);
extern "C" int64_t DocGetKeyCpp(int64_t *sc);
extern "C" char *DocScanLineCpp(CDoc *doc, CDocEntryBase *entry,
                                int64_t *cur_col, CDocEntryBase **end);
extern "C" int64_t EdCurU8Cpp(CDoc *doc);
void EdCursorLeft(CDoc &doc, int64_t sc);
void EdCursorRight(CDoc &doc, int64_t sc);
void EdLineUp(CDoc &doc,int64_t sc);
void EdLineDown(CDoc &doc, int64_t sc);
void EdCharDel(CDoc &doc);
void EdLineDel(CDoc &doc);
bool EdCharIns(CDoc &doc, int64_t ch, int64_t sc);
extern "C" void DocBottomCpp(CDoc *doc);
extern "C" void DocCenterCpp(CDoc *doc, int64_t recalc_flags);
extern "C" void DocCollapseCpp(uint8_t collapse, CDoc *doc);
extern "C" void EdFindNextCpp(CDoc *doc);
extern "C" bool EdFindPairedCpp(CDoc *doc, uint8_t plus, uint8_t minus,
                               bool fwd, bool abort_on_dbl_colon);
extern "C" bool EdGoToFunCpp(CDoc *doc, bool fwd, bool abort_on_dbl_colon);
extern "C" void EdSelAllCpp(CDoc *doc, bool sel);
extern "C" void EdSelFunCpp(CDoc *doc, bool abort_on_dbl_colon);
extern "C" int64_t EdReplaceCpp(CDoc *doc, const char *find, const char *replace,
                                bool sel, bool match_case, bool whole_labels);
extern "C" void EdRenumAsmCpp(CDoc *doc);
extern "C" void DocSpriteResourceCpp(CDoc *doc);
extern "C" void EdCodeTools2Cpp(CDoc *doc, int64_t tool_action, bool beep);
extern "C" void EdCodeToolsCpp(CDoc *doc);
extern "C" void EdInsWidgetWizCpp(CDoc *doc);
extern "C" void TemplateCtrlSliderCpp(CDoc *doc);
int64_t EdFindReplace(CDoc &doc);
void EdGoToLine(CDoc &doc);
extern "C" bool DocFindCpp(CDoc *doc, int64_t start_line_num, const char *needle,
                           int64_t match);
extern "C" bool DocAnchorFindCpp(CDoc *doc, const char *needle);
void DocDelToEntry(CDoc &doc, CDocEntryBase *clear_entry, bool clear_holds);
bool DocDelToNum(CDoc &doc, int64_t count);
void DocBorderLstDraw(const CDoc &doc);
extern "C" void DocDump(CDoc *doc, int64_t us_delay);
extern "C" CDocEntryBase *DocPrintCpp(CDoc *doc, const char *fmt, int64_t argc,
                                      const uint64_t *argv);
void DocPrintPartialData(CDoc &doc, const char *text);
CHashDefineStr *DocDataList(const CDoc &doc,const CDocEntry &entry);
void DocDataFmt(CDoc &doc, CDocEntry &entry, int64_t d = DOCM_CANCEL);
bool DocDataScan(CDoc &doc, CDocEntry &entry);
extern const uint64_t doc_form_type_flags;
bool DocFormEntry(const CDocEntryBase &entry);
void DocFormFwd(CDoc &doc, bool giveup = false);
void DocFormBwd(CDoc &doc, bool giveup = false);
bool DocFormKey(CDoc &doc, int64_t ch, int64_t sc);
extern "C" bool EdCpp(const char *link_st, int64_t edf_dof_flags);
extern "C" bool PlainCpp(const char *filename, int64_t edf_dof_flags);
extern "C" int64_t PopUpEdCpp(const char *filename, CTask *parent, CTask **popup);
extern "C" char *DocEntryLinkCpp(CDoc *doc, CDocEntryBase *entry);
enum : int64_t
{
  LK_FILE, LK_FILE_ANCHOR, LK_FILE_FIND, LK_FILE_LINE, LK_MAN_PAGE,
  LK_PLAIN, LK_PLAIN_FIND, LK_PLAIN_LINE, LK_BIBLE_FIND, LK_DEF,
  LK_HELP_INDEX, LK_ADDR, LK_DOC, LK_DOC_ANCHOR, LK_DOC_FIND, LK_DOC_LINE,
  LK_PLACE_ANCHOR,
};
constexpr int64_t DFT_ADDR_LINK_BIN_SIZE = 64;
extern "C" int64_t EdLinkCvtCpp(const char *link_st, char **filename,
                               char **needle, int64_t *num, int64_t flags);
extern "C" char *DocLinkFileCpp(const char *link_st, CTask *mem_task);
bool DocNativeSource(const char *filename);
bool DocFileEd(int64_t type, const char *filename, const char *needle,
               int64_t *num, int64_t flags);
extern "C" int64_t PopUpMenuCpp(CDoc *doc, int64_t dof_flags);
extern "C" int64_t PopUpPickDefineSubCpp(const char *name);
extern "C" bool PopUpOkCpp(const char *header, const char *footer);
extern "C" bool PopUpCancelOkCpp(const char *header, const char *footer);
extern "C" int64_t AdamFileCpp(const char *filename, uint8_t warn_ext);
extern "C" int64_t PopUpFileCpp(const char *filename, uint8_t warn_ext,
                                CTask *parent, CTask **popup);
extern "C" uint64_t ViewCpp();
extern "C" uint64_t PopUpFormCpp(uint8_t *d, const char *class_name,
                                 int64_t dof_flags, const char *header,
                                 const char *footer);
extern "C" uint64_t DocFormCpp(uint8_t *d, const char *class_name,
                                int64_t dof_flags, const char *header,
                                const char *footer);
uint64_t DocFileNameForm(CEdFileName &filename);
extern "C" void DocFormFwdCpp(CDoc *doc, uint64_t giveup);
extern "C" void DocDataFmtCpp(CDoc *doc, CDocEntry *entry, int64_t d);
extern "C" void DocDataScanCpp(CDoc *doc, CDocEntry *entry);
extern "C" int64_t DocMaxCpp(int64_t entries);
CDocEntry *PrsDollarCmd(CDoc &doc, const char *text, const char *end,
                        const CDocReadContext *context);
CDocBin *DocBinCopy(CDoc &doc, const CDocBin &source, const char *tag);
bool DocBinPtrRst(CDoc &doc, CDocEntry &entry, const CDocReadContext *context);
void DocBinsValidate(CDoc &doc);
extern "C" void DocBinDel(CDoc *doc, CDocBin *bin);
void DocBinFree(CDocBin &bin);
CDocBin *DocBinFindNum(CDoc &doc, uint32_t num);

class CDocOut
{
public:
  explicit CDocOut(uint8_t *dst = nullptr) : dst(dst)
  {
  }
  void Put(const void *bytes, size_t size);
  void Put(const char *text);
  void Put(char ch);
  void Number(int64_t value, bool hex = false);
  void Quote(const char *text);
  size_t len = 0;

private:
  uint8_t *dst;
};

void Doc2PlainText(CDocOut &out, const CDoc &doc, const CDocEntryBase &entry);
uint8_t *DocSave(CDoc &doc, size_t *size);
