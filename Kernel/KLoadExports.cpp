#include "../Adam/ABlkDev/ADskB.hpp"
#include "../Adam/AHash.hpp"
#include "../Adam/AutoComplete/AutoComplete.hpp"
#include "../Adam/DolDoc/DolDoc.hpp"
#include "../Adam/God/GodBible.hpp"
#include "../Adam/God/GodExt.hpp"
#include "../Adam/Gr/Gr.hpp"
#include "../Adam/Gr/GrExt.hpp"
#include "../Adam/Gr/SpriteEd.hpp"
#include "../Adam/Gr/GrGlbls.hpp"
#include "../Adam/Menu.hpp"
#include "../Adam/Opt/Boot/BootHDIns.hpp"
#include "../Adam/Opt/Boot/BootMHDIns.hpp"
#include "../Adam/Opt/Boot/DskISORedSea.hpp"
#include "../Adam/Opt/Utils/Find.hpp"
#include "../Compiler/CompilerA.hpp"
#include "KExts.hpp"
#include "KernelB.hpp"
#include "../Adam/AMathODE.hpp"

static_assert(offsetof(CTask, hash_table) == 0x3D0 &&
              offsetof(CHash, type) == 16 && offsetof(CHashExport, val) == 64 &&
              HTT_EXPORT_SYS_SYM == 1 && HTT_FUN == 0x40);
static_assert(sizeof(CD3) == 24 && offsetof(CD3, x) == 0 &&
              offsetof(CD3, y) == 8 && offsetof(CD3, z) == 16);

extern "C" {
extern uint8_t SYS_STAFF_MODE_FLAG, SYS_HEAP_DBG_FLAG;
extern const uint8_t SYS_KERNEL_END[];
extern uint64_t mp_cnt_initial, mp_cnt_lock;
extern uint8_t COREAP_16BIT_INIT[], COREAP_16BIT_INIT_END[];
extern uint8_t SYS_RAM_REBOOT[], SYS_RAM_REBOOT_END[];
void SysSymImportsResolveCpp(const char *name, int64_t flags);
uint64_t RandU32Cpp();
void ACDictGenHC();
char *DirFileCpp(const char *dirname, const char *name, const char *extension);
char *FileNameAbsCpp(const char *name, uint64_t flags);
CJob *TaskExeCpp(CTask *srv, CTask *master, const char *src, int64_t flags);
uint64_t JobResScanCpp(CJob *job, int64_t *res);
int64_t PopUpCpp(const char *src, CTask *parent, CTask **popup);
int64_t GetMsgCpp(int64_t *arg1, int64_t *arg2, uint64_t mask, CTask *task);
int64_t GetI64Cpp(const char *msg, int64_t dft, int64_t lo, int64_t hi);
void RegOneTimePopUpCpp(int64_t flag_num, const char *msg);
void AdamErrCpp(const char *fmt, int64_t argc, const uint64_t *argv);
void FixSetCpp(const char *filename, int64_t line);
char *ExtChgCpp(const char *name, const char *ext);
uint64_t F64PowerBits(uint64_t base, uint64_t exponent);
void SYS_POW();
void _SIGN(),_ROUND(),_TRUNC(),_FLOOR(),_CEIL(),_POW(),_POW10(),_EXP();
void _D3_NORM(),_D3_NORM_SQR(),_D3_DIST(),_D3_DIST_SQR(),_D3_CROSS(),_D3_DOT();
void _D3_ADD(),_D3_SUB(),_D3_MUL(),_D3_DIV(),_D3_ZERO(),_D3_COPY(),_D3_EQU();
void _D3_ADD_EQU(),_D3_SUB_EQU(),_D3_MUL_EQU(),_D3_DIV_EQU(),_D3_UNIT();
void _LOG10(),_LOG2(),_LN(),_FLDCW(),_FSTCW(),_FSTSW(),_FCLEX();
uint64_t I64MulF64Bits(int64_t value, uint64_t scale);
void PrintCpp(const char *fmt, int64_t argc, const uint64_t *argv);
CTaskSettings *SettingsPushCpp(CTask *task,int64_t flags);
void SettingsPopCpp(CTask *task,int64_t flags);
void PrintErrCpp(const char *fmt, int64_t argc, const uint64_t *argv,
                 const uintptr_t *frame);
void _BEQU(), _LBEQU(), _CALL(), _CLAMP_I64();
void IntEntryGetHC(), IntEntrySetHC(), MPIntHC(), MPIntAllHC(), MPNMIntHC(), MPHaltHC();
void TSSBusyHC();
void _CALL_IND(), _CALLEXTNUM(), _CALLEXTSTR(), _FAR_CALL32();
void PCIReadU8HC(),PCIReadU16HC(),PCIReadU32HC();
void PCIWriteU8HC(),PCIWriteU16HC(),PCIWriteU32HC(),PCIClassFindHC();
void _REP_IN_U32(), _REP_IN_U16(), _REP_IN_U8();
void _REP_OUT_U32(), _REP_OUT_U16(), _REP_OUT_U8(), _CLAMP_U64();
void _CPUID(), _SET_MSR(), _SYS_HLT();
void _XCHG_I64(), _XCHG_U32(), _XCHG_U16(), _XCHG_U8();
void _LXCHG_I64(), _LXCHG_U32(), _LXCHG_U16(), _LXCHG_U8();
void _BIT_FIELD_EXT_U32(), _BIT_FIELD_OR_U32();
void _MEMCPY(), _MEMSET(), _MEMSET_U16(), _MEMSET_U32(), _MEMSET_I64(), _MEMCMP();
void _MALLOC(), _FREE(), _MHEAP_CTRL(), _MSIZE(), _MSIZE2();
void CAllocHC(), MAllocIdentHC(), StrNewHC(), AStrNewHC();
void AMAllocHC(), AMAllocIdentHC(), MAllocAlignedHC(), CAllocAlignedHC();
void Mem32DevAllocHC(), Mem32DevFreeHC(), Mem64DevAllocHC(), Mem64DevFreeHC();
void MemPageTableHC(), Scale2MemHC();
void BlkPoolAddHC(), BlkPoolInitHC(), MemPagAllocHC(), MemPagFreeHC();
void HeapCtrlInitHC(), HeapCtrlDelHC();
void ACAllocHC(), TaskDerivedValsUpdateHC(), WinDerivedValsUpdateHC();
void WinInsideHC();
void _STRCMP(), _STRCPY(), _STRIMATCH(), StrOccHC(), LstSubHC();
void TO_UPPER(), _STRICMP(), _STRNCMP(), _STRNICMP();
void _STRMATCH(), Spaces2TabsHC(), StrUtilHC(), StrFirstOccHC(), StrFirstRemHC();
void StrLastOccHC(), StrLastRemHC(), StrFindHC(), Tabs2SpacesHC(), ScaleIndentHC();
void MStrUtilHC(), WildMatchHC();
void _HASH_ADD(), _HASH_ADD_AFTER(), _HASH_FIND(), _HASH_SINGLE_TABLE_FIND();
void SYS_HASH_STR(), SYS_HASH_SINGLE_TABLE_FIND1(), SYS_HASH_SINGLE_TABLE_FIND();
void SYS_HASH_FIND1(), SYS_HASH_FIND(), SYS_HASH_BUCKET_FIND();
void _HASH_STR(), _HASH_BUCKET_FIND();
void HashTableNewHC(), HashTypeNumHC(), CeilU64HC(), Pow10I64HC();
void HashEntrySizeHC();
void HashGenericAddHC(), FramePtrHC(), FramePtrAddHC(), FramePtrSetHC(), FramePtrDelHC();
void HashLstAddHC(), HashDefineLstAddHC();
void ClampHC(), MinHC(), MaxHC(), FloorU64HC(), RoundI64HC(), FloorI64HC(), CeilI64HC();
void LinkedLstDelHC(), LinkedLstCopyHC(), LinkedLstCntHC(), LinkedLstSizeHC();
void QueDelHC(), QueCopyHC(), QueCntHC(), QueSizeHC();
void QueVectU8NewHC(), QueVectU8PutHC(), QueVectU8GetHC(), QueVectU8DelHC();
CQueVectU8 *QueVectU8NewCpp(int64_t min_idx);
void QueVectU8PutCpp(CQueVectU8 *v, int64_t idx, uint8_t ch);
int64_t QueVectU8GetCpp(CQueVectU8 *v, int64_t idx);
void QueVectU8DelCpp(CQueVectU8 *v);
void FifoU8NewHC(), FifoU8DelHC(), FifoU8InsHC(), FifoU8RemHC();
void FifoU8PeekHC(), FifoU8FlushHC(), FifoU8CntHC();
void FifoI64NewHC(), FifoI64DelHC(), FifoI64InsHC(), FifoI64RemHC();
void FifoI64PeekHC(), FifoI64FlushHC(), FifoI64CntHC();
void QSortHC(), QSortI64HC(), LstMatchHC();
void FileReadHC(), FileNameAbsHC(), DirNameAbsHC(), DirCurHC(), DirFileHC();
void RedSeaFileReadHC(), FAT32FileReadHC(), ISO1FileReadHC(), RedSeaFileWriteHC(), FAT32FileWriteHC();
void CdHC(), IsDirHC(), DirHC(), PutDirLinkHC(), FilesFindHC(), FileFindHC(),
    FilesFindMatchHC(), DirEntryDelHC(), DirEntryDel2HC(), DirTreeDelHC(), DirTreeDel2HC();
void DirContextNewHC(), DirContextDelHC(), Str2I64HC(), StrScanHC();
void Str2DateHC(), GetI64HC(), GetF64HC(), GetDateHC();
void Str2F64HC(), ChkPtrHC(), ClassRep2HC(), ClassRepHC(), ClassRepDHC(),
    FunRepHC(), UfHC();
void DHC(), DmHC(), DaHC();
void DocMaxHC(), DocDataFmtHC(), DocDataScanHC();
void DocFormHC(), DocEdHC(), DocFormFwdHC(), DocFormBwdHC(), ViewHC(),
    HomeSetHC(), ToUpperHC();
void ExtChgHC(), ExtDftHC();
void FileExtDotHC();
void FileExtRemHC();
void IsDotZHC();
void IsDotCHC();
void FileNameChkHC();
void ToggleZorNotZHC();
void FileNameTmpTxtHC();
void CFileNameToHC();
void Name2DirClusHC();
void Name2ParentDirClusHC();
void Cd2DirEntryHC();
void DirEntryCompareNameHC();
void DirEntryCompareClusHC();
void DirFilesSortHC();
void DirFilesFlattenHC();
void FilesFind2HC();
void DrvLockHC();
void DrvUnlockHC();
void DrvsReleaseHC();
void BlkDevLockHC();
void BlkDevUnlockHC();
void BlkDevInitHC();
void BlkDevsReleaseHC();
void DskCacheInitHC();
void DskCacheAddHC();
void DskCacheInvalidate2HC();
void RCacheHC();
void DrvMakeFreeSlotHC();
void DrvNextFreeLetHC();
void DrvChkHC();
void DrvFATBlkAllocHC();
void DrvEnableHC();
void DrvDelHC();
void DrvBlkDevDelHC();
void BlkDevDelHC();
void DskCacheInvalidateHC();
void DskChgHC();
void DrvFATBlkCleanHC();
void DrvFATBlkSetHC();
void Drv2LetHC();
void Let2LetHC();
void Let2BlkDevTypeHC();
void DrvIsWritableHC();
void DrvMapHC();
void DrvHC();
void DrvSerialNumHC();
void DrvModelNumHC();
void DrvTextAttrGetHC();
void DrvRepHC();
void BlkDevChkHC();
void Let2BlkDevHC();
void Mount2HC(),MountHC(),UnmountHC(),MountFileHC(),GetBaseUnitHC();
void RedSeaISOHC(),RedSeaISO9660HC();
void FileWriteHC(), BlkDevNextFreeSlotHC(), BlkDevAddHC(), Let2DrvHC();
void FSizeHC(), FOpenHC(), FCloseHC(), FBlkReadHC(), FBlkWriteHC();
void FileAttrHC(), CopySingleHC();
void DelHC(),CopyHC(),MoveHC(),CopyTreeHC(),DelTreeHC(),TouchHC(),DirMkHC(),ScanFlagsHC();
void DskChkHC(),DskPrtHC(),DrvViewHC(),DskViewHC(),DrvUnusedHC();
void ATARepHC(),ATARepFindHC(),ATAIDDrvsHC(),ATAMountHC(),MountIDEAutoHC();
void ATAPIStartStopHC(),ATAProbeHC();
void DirTreeSerializeHC(), DirTreeUnserializeHC(), SizeHC(), FileCntHC(),
    FFHC(), ZipHC(), UnzipHC();
void LineRep1HC(), LineRep2HC(), LineRepHC(), SizeRepHC();
void LinkChkHC();
void CompressBufHC(), ExpandBufHC();
void _ARC_ENTRY_GET(), ArcCompressBufHC(), ArcFinishCompressionHC(),
    ArcExpandBufHC(), ArcCtrlNewHC(), ArcCtrlDelHC();
void BlkReadHC(), BlkWriteHC(), BlkWriteZeroHC();
void ATAReadBlksHC(),ATAWriteBlksHC();
void ClusNumNextHC();
void Clus2BlkHC();
void ClusBlkReadHC();
void ClusReadHC();
void ClusBlkWriteHC();
void ClusWriteHC();
void ClusAllocHC();
void FAT32AllocClusHC();
void FAT32AllocContiguousClusHC();
void FAT32FreeClusHC();
void RedSeaAllocClusHC();
void RedSeaFreeClusHC();
void RedSeaFreeFreeLstHC(),RedSeaFreeLstBuildHC(),RedSeaValidateHC(),RedSeaFmtHC();
void FAT32DirNewHC();
void RedSeaDirNewHC();
void DirNewHC();
void FmtHC();
void AreYouSureHC();
void GetOutOfDollarHC();
void StrPrintFlagsHC();
void SysTryHC(), SysUntryHC(), ThrowHC(), PutExceptHC(), YorNHC();
void CallStkGrowHC(), ChkCodePtrHC(), ChkOnStkHC(), UnusedStkHC(), CallerHC(), TaskCallerHC();
uint8_t *TaskCallerCpp(CTask *,int64_t,uint8_t,const uintptr_t *);
void StkRepHC(), CallerRepHC();
void RawPrintHC(), RawDHC(), RawDmHC(), TaskRegAddrHC(), RawDrHC(), DrHC();
void BptFindHC(), BptSHC(), BptRHC(), BHC(), B2HC(), GHC(), G2HC(), SHC(),
    PanicHC(), DbgHC(), ExitHC(), HelpHC(), DocTopHC();
void BreakHC(), BreakLockHC(), BreakUnlockHC();
void StrPrintJoinHC(), StrPrintHC(), CatPrintHC(), MStrPrintHC(), PrintHC();
void PrintErrHC(), PrintWarnHC(), PutCharsHC(), IsRawHC(), DefineLstLoadHC();
void PutSHC(), PutHexHC(), StrPrintHexHC(), MPrintDateHC(), MPrintTimeHC();
void PUT_HEX_U64(), PUT_HEX_U32(), PUT_HEX_U16(), PUT_HEX_U8(), PUT_CHARS(),
    PUT_STR();
void DefineSubHC(), DefineMatchHC();
void DefineHC(), DefineLoadHC(), DefineCntHC(), DefinePrintHC();
void Color2StrHC(), Str2ColorU16HC(), Str2ColorU32HC();
void HashValHC(), HashDelHC(), HashTableDelHC(), HashSrcFileSetHC();
void HashPublicHC();
void HashTablePurgeHC(), KillHC();
void SpawnHC(), SpawnQueHC(), TaskValidateHC(), SuspendHC(), IsSuspendedHC();
void BirthWaitHC(), DeathWaitHC();
void TaskQueInsHC(), TaskQueRemHC(), SingleUserHC(), IsSingleUserHC(), RebootHC();
void TaskKillDyingHC();
void _TASK_CONTEXT_RESTORE(), _TASK_END_NOW();
void JobDelHC(),TaskRstAwaitingMsgHC(),TaskExeHC(),TaskTextHC();
void TaskMsgHC(),JobResScanHC(),JobResGetHC(),TaskWaitHC(),JobQueHC();
void PostMsgHC(),PostMsgWaitHC(),MsgHC(),JobsHndlrHC();
void SrvTaskContHC(),ScanMsgHC(),FlushMsgsHC(),GetMsgHC();
void InputFilterTaskHC();
void Char2ScanCodeHC(),ScanCode2CharHC(),KbdTypeMaticHC(),PutKeyHC();
void KbdMsEvtTimeHC(),KbdMsHndlrHC(),KbdMsgsQueHC();
void KeyDescSetHC(),KeyDevAddHC(),KeyDevRemHC(),CtrlAltCBSetHC();
void CtrlAltZHC(),Scrn2ClipHC(),CtrlAltSHC();
void GridInitHC(),MsUpdateHC(),MsSetHC();
void GrPaletteColorSetHC(),GrPaletteColorGetHC();
void GrPaletteGetHC(),GrPaletteSetHC(),PaletteSetStdHC();
void GrUpdateTaskODEsHC(),GrUpdateTaskWinHC(),GrUpdateTasksHC();
void GrFixZoomScaleHC(),GrZoomInScrnHC(),GrUpdateTextBGHC(),GrUpdateTextFGHC();
void DCBlotColor8HC(),GrUpdateTextModeTextHC(),GrUpdateVGAGraphicsHC(),GrUpdateScrnHC();
void GrScaleZoomHC(),DrawStdMsHC(),DrawWaitMsHC(),DrawGrabMsHC();
void SignI64HC(),RandI16HC(),RandU16HC(),RandI32HC();
void RandU32HC(),RandI64HC(),RandU64HC(),RandHC();
void SeedHC(),IsPixCovered0HC(),GrPlot0HC(),GrPeek0HC();
void GrBlotHC(),GrRectHC(),GrRectBHC(),GrClampHC();
void GrPlotHC(),GrPeekHC(),GrLineHC(),GrLineGuestHC(),ClipLineHC();
void GrFloodFillHC(),GrFloodFillGuestHC(),GrFloodFill3HC();
void GrFillCircleHC(),GrPlot3BHC(),GrPlot3HC(),GrLine3HC(),DCThickScaleHC();
void CircleHC(),EllipseHC(),GrCircleHC(),GrEllipseHC(),GrCircle3HC(),GrEllipse3HC(),ArgHC();
void LineHC();
void RegPolyHC();
void GrRegPolyHC();
void GrRegPoly3HC();
void Bezier2HC();
void BSpline2HC();
void Gr2BezierHC();
void Gr2Bezier3HC();
void Gr2BSplineHC();
void Gr2BSpline3HC();
void Bezier3HC();
void BSpline3HC();
void Gr3BezierHC();
void Gr3Bezier3HC();
void Gr3BSplineHC();
void Gr3BSpline3HC();
void D3I32DistHC();
void D3I32DistSqrHC();
void D3I32NormSqrHC();
void SpriteSizeHC(),Sprite3HC(),Sprite3BHC(),DocSpriteHC(),SpriteHC();
void Sprite3Mat4x4BHC(),Sprite3XBHC(),Sprite3YBHC(),Sprite3ZBHC();
void SpriteExtentsHC(),Sprite2DCHC();
void SpriteInterpolateHC();
void SpriteElemSizeHC(),SpriteElem2SummaryHC(),Sprite2CodeHC();
void DC2SpriteHC(),DCExtHC(),DCDiffHC(),DocGRHC();
void GrBlot3HC(),GrBlot3GuestHC(),DCSymmetry3SetHC(),DCReflectHC();
void GrBitMap4ToBitMap8HC();
void GrHLineHC(),GrVLineHC(),GrFillTri0HC(),GrFillPoly3HC(),GrRect3HC();
void Gr3MeshHC();
void GrBorderHC(),GrArrow3HC(),GrPutCharHC(),GrPrintHC(),PressAKeyHC();
void GrVPrintHC(),GrPutChar3HC(),GrPrint3HC(),GrVPrint3HC();
void GrTextBox3HC(),GrTextDiamond3HC();
void Mat4x4MulXYZHC(),DCTransformHC(),Mat4x4IdentEquHC(),Mat4x4IdentNewHC();
void Mat4x4NormSqr65536HC(),DCMat4x4SetHC(),DCLightingHC(),DCFillHC();
void DCClearHC(),DCRstHC(),DCExtentsInitHC(),DCAliasHC();
void DCNewHC(),DCDelHC(),DCSizeHC(),DCDepthBufRstHC();
void DCDepthBufAllocHC(),DCCopyHC(),DCMonoHC(),DCColorChgHC();
void DCSaveHC(),DCLoadHC(),GRWriteHC(),GRReadHC();
void DCScrnCaptureHC(),GRScrnCaptureReadHC(),GRScrnCaptureWriteHC();
void Mat4x4EquHC(),Mat4x4NewHC(),Mat4x4MulMat4x4EquHC(),Mat4x4MulMat4x4NewHC();
void Mat4x4RotXHC(),Mat4x4RotYHC(),Mat4x4RotZHC(),Mat4x4ScaleHC();
void Mat4x4TranslationEquHC(),Mat4x4TranslationAddHC(),DCSymmetrySetHC(),RefreshHC();
void ScanCharHC(),ScanKeyHC(),GetKeyHC(),GetCharHC();
void _HASH_REM_DEL(), SysSymImportsResolveHC(), LoadPass2HC(), LoadHC();
void DocNewHC(), DocRstHC(), DocDelHC(), DocLoadHC(), DocSizeHC(), DocSaveHC(),
    DocWriteHC();
void DocEntrySizeHC();
void DocReadHC(), DocTypeHC(), TypeHC();
void KeyMapHC(),TipOfDayHC();
void DocCutHC(), DocCopyHC(), DocTreeFindHC(), DocTreeFFindHC(), DocTreeMakeHC();
void DocInsDocHC(), ClipDelHC(), ClipCopyHC(), ClipCutHC(), ClipPasteHC(), EdLineUpHC(), EdLineDownHC();
void EdCurU8HC(), EdCursorLeftHC(), EdCursorRightHC(), EdFindNextHC(), EdSelAllHC();
void EdFindPairedHC(), EdGoToFunHC(), EdSelFunHC(), EdReplaceHC();
void SysMacroStripKeyHC(), SysMacro2StrHC(), PlaySysMacroHC(), EdInsCapturedMacroHC(),
    PopUpMacroMenuHC(), MacroTaskHC(), EdMacroUtilHC();
void DocTreeWriteHC(), DocTreeAppendHC(), DocTreeFWriteHC(), DocTreeFAppendHC();
void DocTreeWriteJoinHC(), DocTreeAppendJoinHC(), ExeDocHC(), DocTreeExeHC(),
    DocTreeFExeHC();
void GodBitsInsHC(), GodHexInsHC(), GodBitsHC();
void GodInitHC(), GodWordStrHC(), GodWordHC();
void GodSongStrHC(), GodSongHC();
void GodBiblePassageHC(), BibleLine2VerseHC(), BookLinesHC(), BibleVerseHC();
void BibleDocHC(), BibleViewHC();
void GodDoodleSpriteHC(), GodDoodleHC();
void WhoHC(), HashDepthRepHC(), DocHelpIdxHC(), PopUpHelpIndexHC(), MapFileLoadHC();
void FunSegFindHC(), SrcLineNumHC(), SrcFileNameHC(), SrcEdLinkHC();
void EHC(), ManHC(), EdLiteHC(), EdLiteFileLineHC(), ToFileLineHC(), FixHC();
void RegDftHC(), RegExeHC(), RegWriteHC(), RegCntHC(), RegAppendHC(), AdamHC();
uint64_t RegWriteCpp(const char *path,const char *fmt,int64_t argc,const uint64_t *argv);
void InsRegHC(), InsReregHC(), InsUnregHC();
void AOnceFlushHC(), OnceFlushHC(), AOnceHC(), OnceHC(), AOnceDrvHC(),
    OnceDrvHC(), OnceExeHC(), XTalkHC();
void XTalkWaitHC(), InStrHC(), InFileHC(), InHC(), XTalkStrHC(), XTalkStrWaitHC();
void InGetStrHC(), InPrintHC(), InGetKeyHC(), InGetCharHC(), InUntilKeyHC(),
     InUntilCharHC(), InViewHC(), InSetMsHC();
void DocMenuHC(), PopUpMenuHC(), PopUpFormHC(), PopUpHC(), PopUpPrintHC(),
    SrvCmdLineHC(), OneTimePopUpHC(), RegOneTimePopUpHC();
void DocPrintHC(), Doc2PlainTextHC(), DocBinsValidateHC();
void DocPutHC(), DocDisplayHC(), DocBorderHC(), DocRecalcHC(), DocPutKeyHC();
void DocLockHC(), DocUnlockHC(), DocEntryRunHC(), DocBottomHC(), DocClearHC(), NowHC();
void DocCursorHC(), DocHighlightHC(), DocHighlightCursorHC(), DocScrollHC();
void Struct2DateHC(), Date2StructHC(), YearStartDateHC(), DayOfWeekHC();
void NowDateTimeStructHC(), Bcd2BinHC();
void FirstDayOfMonHC(), LastDayOfMonHC(), FirstDayOfYearHC(), LastDayOfYearHC();
void DocBorderNewHC(), DocTermNewHC(), DocGetKeyHC(), DocScanLineHC(), GetStrHC(), GetSHC(),
     UserTaskContHC(), UserCmdLineHC(), UserHC(), ExeCmdLineHC();
void WinHorzHC(), WinVertHC(), TextCharHC(), TextLenStrHC(), TextLenAttrHC(),
    TextLenAttrStrHC(), TextPrintHC(), TextRectHC(), TextBorderHC(), WinZBufUpdateHC();
void WinRefocusHC(), WinToTopHC(), WinFocusHC(), WinTileHorzHC(), WinTileVertHC(), WinMaxHC();
void WinGridHC();
void WinScrollNullHC(), WinScrollRestoreHC();
void CtrlFindUniqueHC(), CtrlInsideHC(), WinScrollsInitHC();
void DrawCtrlsCpp(CTask *task);
CDoc *WinCursorPosSetCpp(CTask *task,int64_t msx,int64_t msy,bool set_cursor);
void CtrlBttnNewHC(), CtrlBttnDelHC();
void ViewAnglesNewHC(), ViewAnglesDelHC(), D3I32NormHC(), AutoCompleteHC(),
     ACInitHC();
void ACDWordsLoadHC(), ACDWordPtAtHC(), ACDDefGetHC(), ACDDefsGetHC(),
     ACDDefsPutHC(), ACDPopUpDefHC();
void MenuSubEntryFindHC();
void MenuEntryFindHC();
void MenuNewHC();
void MenuFileHC();
void MenuDelHC();
void MenuPushHC();
void MenuFilePushHC();
void MenuPopHC();
void Char2KeyNameHC(), ScanCode2KeyNameHC(), PopUp1HC(), PopUpOkHC();
void PopUp2HC(), PopUpCancelOkHC(), EdHC(), PopUpEdHC(), DocEntryLinkHC(), DocFileEdHC(),
     PlainHC(), DocLinkChkHC(), DocLinkFileHC(), AdamFileHC(), PopUpFileHC(),
     PopUpRunFileHC(),
     EdLinkCvtHC(), DocGoToLineHC(), DocFindHC(), DocAnchorFindHC(), DocCenterHC(),
     DocCollapseHC();
void WinBorderHC(), SettingsPushHC(), SettingsPopHC();
void HostChgDskHC();
void PopUpColorHC(), PopUpColorLightingHC(), PopUpTransformHC();
void DitherColor2HC(), PopUpColorDitherHC();
void PutFileLinkHC(), PutSrcLinkHC(), FixSetHC(), AdamErrHC(), AdamLogHC();
void RawHC(), RawPutCharHC(), VGAFlushHC(), DbgModeHC(), IsDbgModeHC();
void CPURepHC(), PCIRepHC(), MemBIOSRepHC(), MemPageRepHC();
void SysTimerReadHC(), tSHC(), TimeCalHC(), BlinkHC(), BusyHC(), SleepUntilHC(), SleepHC(), Ona2FreqHC(), Freq2OnaHC();
void EndianU16HC(), EndianU32HC(), EndianI64HC();
void PortNopHC(), BCntHC(), HPETHC(), SysDbgHC(), IsSysDbgHC();
void SndHC(), ScrnCastHC(), SndRstHC(), BeepHC(), MuteHC(), IsMuteHC();
void SilentHC(), IsSilentHC();
void GR2MVHC(), SndShiftHC(), AUWriteHC();
void SawHC(), FullSawHC(), CawHC(), FullCawHC(), TriHC(), FullTriHC();
void SndTaskEndCBHC(), tMHC(), BeatHC(), MusicSetOctaveHC(), MusicSetMeterHC();
void CurSongTaskHC(), SoundEffectEndTaskCBHC(), SoundEffectTaskHC();
void MusicSetNoteLenHC(), Note2OnaHC(), Ona2NoteHC(), Ona2OctaveHC();
void SndWaveCtrlNewHC(), SndWaveCtrlDelHC(), SndWaveAddBufHC();
void SndFileCreateHC();
void LowPass1HC(),ODENewHC(),ODEPauseHC(),ODEDelHC(),ODESizeHC(),ODERenumHC();
void MassFindHC(),SpringFindHC(),MassOrSpringFindHC(),MassFindNumHC();
void ODERstInactiveHC(),ODEsUpdateHC();
void ODECallDerivativeHC(),ODEOneStepHC(),ODERK4OneStepHC(),ODERK5OneStepHC();
void FindHC(),FileOccHC();
void CursorRemHC(),CollapseHC(),DocOptHC();
void SortHC(),WordsHC(),LongLinesHC(),SUHC(),S2THC();
void DiffHC(),ZipRepHC(),MergeHC(),NewFilesHC();
void BMP4ToHC(),BMPRLE4ToHC(),BMP24ToHC(),BMPWriteHC(),BMPReadHC();
void DocBMPHC(),BMPScrnCaptureHC(),GR2BMPLstHC();
void NoiseHC(), SweepHC();
void PlayHC(), MusicSettingsRstHC();
}

struct CKernelExport
{
  const char *name;
  uintptr_t value;
};

static_assert(sizeof(CKernelExport)==16 && offsetof(CKernelExport,value)==8);

// The linker keeps these descriptions for MakeBIN and the native source map.
[[gnu::used,gnu::section(".kernel_exports")]]
static const CKernelExport exports[] asm("kernel_exports") {
      {"SYS_KERNEL", reinterpret_cast<uintptr_t>(SYS_KERNEL)},
      {"SYS_KERNEL_END", reinterpret_cast<uintptr_t>(SYS_KERNEL_END)},
      {"SYS_COMPILE_TIME", reinterpret_cast<uintptr_t>(SYS_COMPILE_TIME)},
      {"SYS_CPU_STRUCTS", reinterpret_cast<uintptr_t>(&cpu_structs)},
      {"SYS_MP_CNT", reinterpret_cast<uintptr_t>(&mp_cnt)},
      {"SYS_MP_CNT_INITIAL", reinterpret_cast<uintptr_t>(&mp_cnt_initial)},
      {"SYS_MP_CNT_LOCK", reinterpret_cast<uintptr_t>(&mp_cnt_lock)},
      {"COREAP_16BIT_INIT", reinterpret_cast<uintptr_t>(COREAP_16BIT_INIT)},
      {"COREAP_16BIT_INIT_END", reinterpret_cast<uintptr_t>(COREAP_16BIT_INIT_END)},
      {"cpu_structs", reinterpret_cast<uintptr_t>(&cpu_structs)},
      {"mp_cnt", reinterpret_cast<uintptr_t>(&mp_cnt)},
      {"cnts", reinterpret_cast<uintptr_t>(&cnts)},
      {"local_time_offset", reinterpret_cast<uintptr_t>(&local_time_offset)},
      {"mon_start_days1", reinterpret_cast<uintptr_t>(mon_start_days1)},
      {"mon_start_days2", reinterpret_cast<uintptr_t>(mon_start_days2)},
      {"kbd", reinterpret_cast<uintptr_t>(&kbd)},
      {"keydev", reinterpret_cast<uintptr_t>(&keydev)},
      {"ac", reinterpret_cast<uintptr_t>(&ac)},
      {"acd", reinterpret_cast<uintptr_t>(&acd)},
      {"text", reinterpret_cast<uintptr_t>(&text)},
      {"ms", reinterpret_cast<uintptr_t>(&ms)},
      {"ms_last", reinterpret_cast<uintptr_t>(&ms_last)},
      {"ms_hard", reinterpret_cast<uintptr_t>(&ms_hard)},
      {"ms_grid", reinterpret_cast<uintptr_t>(&ms_grid)},
      {"gr", reinterpret_cast<uintptr_t>(&gr)},
      {"gr_point_offsets", reinterpret_cast<uintptr_t>(&gr_point_offsets)},
      {"sprite_elem_base_sizes",
       reinterpret_cast<uintptr_t>(sprite_elem_base_sizes)},
      {"sys_winmgr_task", reinterpret_cast<uintptr_t>(&sys_winmgr_task)},
      {"sys_focus_task", reinterpret_cast<uintptr_t>(&sys_focus_task)},
      {"SYS_FOCUS_TASK", reinterpret_cast<uintptr_t>(&sys_focus_task)},
      {"SYS_CTRL_ALT_FLAGS", reinterpret_cast<uintptr_t>(&sys_ctrl_alt_flags)},
      {"sys_task_being_scrn_updated",
       reinterpret_cast<uintptr_t>(&sys_task_being_scrn_updated)},
      {"winmgr", reinterpret_cast<uintptr_t>(&winmgr)},
      {"scrncast", reinterpret_cast<uintptr_t>(&scrncast)},
      {"music", reinterpret_cast<uintptr_t>(&music)},
      {"god", reinterpret_cast<uintptr_t>(&god)},
      {"MEM_BOOT_BASE", reinterpret_cast<uintptr_t>(&MEM_BOOT_BASE)},
      {"MEM_HEAP_BASE", reinterpret_cast<uintptr_t>(&MEM_HEAP_BASE)},
      {"MEM_HEAP_LIMIT", reinterpret_cast<uintptr_t>(&MEM_HEAP_LIMIT)},
      {"MEM_MAPPED_SPACE", reinterpret_cast<uintptr_t>(&MEM_MAPPED_SPACE)},
      {"MEM_PHYSICAL_SPACE", reinterpret_cast<uintptr_t>(&MEM_PHYSICAL_SPACE)},
      {"MEM_PAGE_SIZE", reinterpret_cast<uintptr_t>(&mem_page_size)},
      {"MEM_E801", reinterpret_cast<uintptr_t>(MEM_E801)},
      {"MEM_E820", reinterpret_cast<uintptr_t>(MEM_E820)},
      {"MEM_2MEG_NUM", reinterpret_cast<uintptr_t>(&MEM_2MEG_NUM)},
      {"MEM_1GIG_NUM", reinterpret_cast<uintptr_t>(&MEM_1GIG_NUM)},
      {"MEM_512GIG_NUM", reinterpret_cast<uintptr_t>(&MEM_512GIG_NUM)},
      {"MEM_PML2", reinterpret_cast<uintptr_t>(&MEM_PML2)},
      {"MEM_PML3", reinterpret_cast<uintptr_t>(&MEM_PML3)},
      {"MEM_PML4", reinterpret_cast<uintptr_t>(&MEM_PML4)},
      {"SYS_GDT", reinterpret_cast<uintptr_t>(&SYS_GDT)},
      {"SYS_CACHE_LINE_WIDTH", reinterpret_cast<uintptr_t>(&sys_cache_line_width)},
      {"SYS_BOOT_BLK", reinterpret_cast<uintptr_t>(&SYS_BOOT_BLK)},
      {"SYS_BOOT_PATCH_TABLE_BASE",
       reinterpret_cast<uintptr_t>(&SYS_BOOT_PATCH_TABLE_BASE)},
      {"SYS_BOOT_SRC", reinterpret_cast<uintptr_t>(&SYS_BOOT_SRC)},
      {"SYS_RAM_REBOOT", reinterpret_cast<uintptr_t>(SYS_RAM_REBOOT)},
      {"SYS_RAM_REBOOT_END", reinterpret_cast<uintptr_t>(SYS_RAM_REBOOT_END)},
      {"SYS_RUN_LEVEL", reinterpret_cast<uintptr_t>(&SYS_RUN_LEVEL)},
      {"sys_run_level", reinterpret_cast<uintptr_t>(&SYS_RUN_LEVEL)},
      {"SYS_MEM_INIT_FLAG", reinterpret_cast<uintptr_t>(&sys_mem_init_flag)},
      {"SYS_HEAP_DBG_FLAG", reinterpret_cast<uintptr_t>(&SYS_HEAP_DBG_FLAG)},
      {"SYS_STAFF_MODE_FLAG", reinterpret_cast<uintptr_t>(&SYS_STAFF_MODE_FLAG)},
      {"SYS_MEM_INIT_VAL", reinterpret_cast<uintptr_t>(&sys_mem_init_val)},
      {"SYS_HEAP_INIT_FLAG", reinterpret_cast<uintptr_t>(&sys_heap_init_flag)},
      {"SYS_HEAP_INIT_VAL", reinterpret_cast<uintptr_t>(&sys_heap_init_val)},
      {"SYS_VAR_INIT_FLAG", reinterpret_cast<uintptr_t>(&sys_var_init_flag)},
      {"SYS_VAR_INIT_VAL", reinterpret_cast<uintptr_t>(&sys_var_init_val)},
      {"adam_task", reinterpret_cast<uintptr_t>(&adam_task)},
      {"rev_bits_table", reinterpret_cast<uintptr_t>(&rev_bits_table)},
      {"set_bits_table", reinterpret_cast<uintptr_t>(&set_bits_table)},
      {"sys_os_version", reinterpret_cast<uintptr_t>(&sys_os_version)},
      {"SYS_PROGRESSES", reinterpret_cast<uintptr_t>(sys_progresses)},
      {"sys_progresses", reinterpret_cast<uintptr_t>(sys_progresses)},
#define PROGRESS_EXPORTS(num, i)                                               \
  {"SYS_PROGRESS" #num, reinterpret_cast<uintptr_t>(&sys_progresses[i].val)},  \
      {"SYS_PROGRESS" #num "_MAX",                                             \
       reinterpret_cast<uintptr_t>(&sys_progresses[i].max)},                   \
      {"SYS_PROGRESS" #num "_T0",                                              \
       reinterpret_cast<uintptr_t>(&sys_progresses[i].t0)},                    \
      {"SYS_PROGRESS" #num "_TF",                                              \
       reinterpret_cast<uintptr_t>(&sys_progresses[i].tf)},                    \
      {"SYS_PROGRESS" #num "_DESC",                                            \
       reinterpret_cast<uintptr_t>(sys_progresses[i].desc)},                   \
      {"progress" #num, reinterpret_cast<uintptr_t>(&sys_progresses[i].val)},  \
      {"progress" #num "_max",                                                 \
       reinterpret_cast<uintptr_t>(&sys_progresses[i].max)},                   \
      {"progress" #num "_t0",                                                  \
       reinterpret_cast<uintptr_t>(&sys_progresses[i].t0)},                    \
      {"progress" #num "_tf",                                                  \
       reinterpret_cast<uintptr_t>(&sys_progresses[i].tf)},                    \
      {"progress" #num "_desc",                                                \
       reinterpret_cast<uintptr_t>(sys_progresses[i].desc)}
      PROGRESS_EXPORTS(1, 0),
      PROGRESS_EXPORTS(2, 1),
      PROGRESS_EXPORTS(3, 2),
      PROGRESS_EXPORTS(4, 3),
#undef PROGRESS_EXPORTS
      {"sys_registry_doc", reinterpret_cast<uintptr_t>(&sys_registry_doc)},
      {"doldoc", reinterpret_cast<uintptr_t>(&doldoc)},
      {"sys_clip_doc", reinterpret_cast<uintptr_t>(&sys_clip_doc)},
      {"fp_getstr2", reinterpret_cast<uintptr_t>(&fp_getstr2)},
      {"fp_doc_put", reinterpret_cast<uintptr_t>(&fp_doc_put)},
      {"fp_update_ctrls", reinterpret_cast<uintptr_t>(&fp_update_ctrls)},
      {"fp_set_std_palette", reinterpret_cast<uintptr_t>(&fp_set_std_palette)},
      {"sys_macro_head", reinterpret_cast<uintptr_t>(&sys_macro_head)},
      {"sys_macro_task", reinterpret_cast<uintptr_t>(&sys_macro_task)},
      {"captured_macro_name", reinterpret_cast<uintptr_t>(captured_macro_name)},
      {"sys_macro_repeat_n", reinterpret_cast<uintptr_t>(&sys_macro_repeat_n)},
      {"sys_msg_flags", reinterpret_cast<uintptr_t>(sys_msg_flags)},
      {"registry_version", reinterpret_cast<uintptr_t>(&registry_version)},
      {"ins_reg", reinterpret_cast<uintptr_t>(&ins_reg)},
      {"blkdev", reinterpret_cast<uintptr_t>(&blkdev)},
      {"dev", reinterpret_cast<uintptr_t>(&dev)},
      {"SYS_CODE_BP", reinterpret_cast<uintptr_t>(&SYS_CODE_BP)},
      {"SYS_DATA_BP", reinterpret_cast<uintptr_t>(&SYS_DATA_BP)},
      {"sys_code_bp", reinterpret_cast<uintptr_t>(&SYS_CODE_BP)},
      {"sys_data_bp", reinterpret_cast<uintptr_t>(&SYS_DATA_BP)},
      {"blkdev_text_attr", reinterpret_cast<uintptr_t>(blkdev_text_attr)},
      {"drv_text_attr", reinterpret_cast<uintptr_t>(drv_text_attr)},
      {"dbg", reinterpret_cast<uintptr_t>(&dbg)},
      {"SYS_IDLE_PT", reinterpret_cast<uintptr_t>(SYS_IDLE_PT)},
      {"_RET", reinterpret_cast<uintptr_t>(_RET)},
      {"SYS_SEMAS", reinterpret_cast<uintptr_t>(SYS_SEMAS)},
      {"sys_semas", reinterpret_cast<uintptr_t>(SYS_SEMAS)},
      {"_BEQU", reinterpret_cast<uintptr_t>(_BEQU)},
      {"_BIT_FIELD_EXT_U32", reinterpret_cast<uintptr_t>(_BIT_FIELD_EXT_U32)},
      {"_BIT_FIELD_OR_U32", reinterpret_cast<uintptr_t>(_BIT_FIELD_OR_U32)},
      {"_LBEQU", reinterpret_cast<uintptr_t>(_LBEQU)},
      {"BEqu", reinterpret_cast<uintptr_t>(_BEQU)},
      {"BFieldExtU32", reinterpret_cast<uintptr_t>(_BIT_FIELD_EXT_U32)},
      {"BFieldOrU32", reinterpret_cast<uintptr_t>(_BIT_FIELD_OR_U32)},
      {"LBEqu", reinterpret_cast<uintptr_t>(_LBEQU)},
      {"_CALL", reinterpret_cast<uintptr_t>(_CALL)},
      {"_CALLEXTSTR", reinterpret_cast<uintptr_t>(_CALLEXTSTR)},
      {"_CALL_IND", reinterpret_cast<uintptr_t>(_CALL_IND)},
      {"SYS_EXTERN_TABLE", reinterpret_cast<uintptr_t>(&ext)},
      {"_CALLEXTNUM", reinterpret_cast<uintptr_t>(_CALLEXTNUM)},
      {"MPInt", reinterpret_cast<uintptr_t>(MPIntHC)},
      {"MPIntAll", reinterpret_cast<uintptr_t>(MPIntAllHC)},
      {"MPNMInt", reinterpret_cast<uintptr_t>(MPNMIntHC)},
      {"MPHalt", reinterpret_cast<uintptr_t>(MPHaltHC)},
      {"TSSBusy", reinterpret_cast<uintptr_t>(TSSBusyHC)},
      {"IntEntryGet", reinterpret_cast<uintptr_t>(IntEntryGetHC)},
      {"IntEntrySet", reinterpret_cast<uintptr_t>(IntEntrySetHC)},
      {"_FAR_CALL32", reinterpret_cast<uintptr_t>(_FAR_CALL32)},
      {"FarCall32", reinterpret_cast<uintptr_t>(_FAR_CALL32)},
      {"PCIReadU8", reinterpret_cast<uintptr_t>(PCIReadU8HC)},
      {"PCIReadU16", reinterpret_cast<uintptr_t>(PCIReadU16HC)},
      {"PCIReadU32", reinterpret_cast<uintptr_t>(PCIReadU32HC)},
      {"PCIWriteU8", reinterpret_cast<uintptr_t>(PCIWriteU8HC)},
      {"PCIWriteU16", reinterpret_cast<uintptr_t>(PCIWriteU16HC)},
      {"PCIWriteU32", reinterpret_cast<uintptr_t>(PCIWriteU32HC)},
      {"PCIClassFind", reinterpret_cast<uintptr_t>(PCIClassFindHC)},
      {"C32_EAX", reinterpret_cast<uintptr_t>(&C32_EAX)},
      {"C32_EBX", reinterpret_cast<uintptr_t>(&C32_EBX)},
      {"C32_ECX", reinterpret_cast<uintptr_t>(&C32_ECX)},
      {"C32_EDX", reinterpret_cast<uintptr_t>(&C32_EDX)},
      {"C32_ESI", reinterpret_cast<uintptr_t>(&C32_ESI)},
      {"C32_EDI", reinterpret_cast<uintptr_t>(&C32_EDI)},
      {"C32_EFLAGS", reinterpret_cast<uintptr_t>(&C32_EFLAGS)},
      {"SYS_PCI_SERVICES", reinterpret_cast<uintptr_t>(&SYS_PCI_SERVICES)},
      {"SYS_PCI_BUSES", reinterpret_cast<uintptr_t>(&SYS_PCI_BUSES)},
      {"SYS_PCIBIOS_SERVICE_DIR", reinterpret_cast<uintptr_t>(&SYS_PCIBIOS_SERVICE_DIR)},
      {"_REP_IN_U32", reinterpret_cast<uintptr_t>(_REP_IN_U32)},
      {"_REP_IN_U16", reinterpret_cast<uintptr_t>(_REP_IN_U16)},
      {"_REP_IN_U8", reinterpret_cast<uintptr_t>(_REP_IN_U8)},
      {"_REP_OUT_U32", reinterpret_cast<uintptr_t>(_REP_OUT_U32)},
      {"_REP_OUT_U16", reinterpret_cast<uintptr_t>(_REP_OUT_U16)},
      {"_REP_OUT_U8", reinterpret_cast<uintptr_t>(_REP_OUT_U8)},
      {"_CLAMP_U64", reinterpret_cast<uintptr_t>(_CLAMP_U64)},
      {"_CPUID", reinterpret_cast<uintptr_t>(_CPUID)},
      {"_SET_MSR", reinterpret_cast<uintptr_t>(_SET_MSR)},
      {"_SYS_HLT", reinterpret_cast<uintptr_t>(_SYS_HLT)},
      {"_XCHG_I64", reinterpret_cast<uintptr_t>(_XCHG_I64)},
      {"_XCHG_U32", reinterpret_cast<uintptr_t>(_XCHG_U32)},
      {"_XCHG_U16", reinterpret_cast<uintptr_t>(_XCHG_U16)},
      {"_XCHG_U8", reinterpret_cast<uintptr_t>(_XCHG_U8)},
      {"_LXCHG_I64", reinterpret_cast<uintptr_t>(_LXCHG_I64)},
      {"_LXCHG_U32", reinterpret_cast<uintptr_t>(_LXCHG_U32)},
      {"_LXCHG_U16", reinterpret_cast<uintptr_t>(_LXCHG_U16)},
      {"_LXCHG_U8", reinterpret_cast<uintptr_t>(_LXCHG_U8)},
      {"Call", reinterpret_cast<uintptr_t>(_CALL)},
      {"_CLAMP_I64", reinterpret_cast<uintptr_t>(_CLAMP_I64)},
      {"ClampI64", reinterpret_cast<uintptr_t>(_CLAMP_I64)},
      {"_MEMCPY", reinterpret_cast<uintptr_t>(_MEMCPY)},
      {"MemCpy", reinterpret_cast<uintptr_t>(_MEMCPY)},
      {"_MEMSET", reinterpret_cast<uintptr_t>(_MEMSET)},
      {"MemSet", reinterpret_cast<uintptr_t>(_MEMSET)},
      {"MemSetU8", reinterpret_cast<uintptr_t>(_MEMSET)},
      {"_MEMSET_U16", reinterpret_cast<uintptr_t>(_MEMSET_U16)},
      {"MemSetU16", reinterpret_cast<uintptr_t>(_MEMSET_U16)},
      {"_MEMSET_U32", reinterpret_cast<uintptr_t>(_MEMSET_U32)},
      {"MemSetU32", reinterpret_cast<uintptr_t>(_MEMSET_U32)},
      {"_MEMCMP", reinterpret_cast<uintptr_t>(_MEMCMP)},
      {"MemCmp", reinterpret_cast<uintptr_t>(_MEMCMP)},
      {"_MEMSET_I64", reinterpret_cast<uintptr_t>(_MEMSET_I64)},
      {"MemSetI64", reinterpret_cast<uintptr_t>(_MEMSET_I64)},
      {"_MALLOC", reinterpret_cast<uintptr_t>(_MALLOC)},
      {"MAlloc", reinterpret_cast<uintptr_t>(_MALLOC)},
      {"_FREE", reinterpret_cast<uintptr_t>(_FREE)},
      {"Free", reinterpret_cast<uintptr_t>(_FREE)},
      {"_MHEAP_CTRL", reinterpret_cast<uintptr_t>(_MHEAP_CTRL)},
      {"MHeapCtrl", reinterpret_cast<uintptr_t>(_MHEAP_CTRL)},
      {"_MSIZE", reinterpret_cast<uintptr_t>(_MSIZE)},
      {"MSize", reinterpret_cast<uintptr_t>(_MSIZE)},
      {"_MSIZE2", reinterpret_cast<uintptr_t>(_MSIZE2)},
      {"MSize2", reinterpret_cast<uintptr_t>(_MSIZE2)},
      {"CAlloc", reinterpret_cast<uintptr_t>(CAllocHC)},
      {"ACAlloc", reinterpret_cast<uintptr_t>(ACAllocHC)},
      {"AMAlloc", reinterpret_cast<uintptr_t>(AMAllocHC)},
      {"Mem32DevAlloc", reinterpret_cast<uintptr_t>(Mem32DevAllocHC)},
      {"Mem32DevFree", reinterpret_cast<uintptr_t>(Mem32DevFreeHC)},
      {"Mem64DevAlloc", reinterpret_cast<uintptr_t>(Mem64DevAllocHC)},
      {"Mem64DevFree", reinterpret_cast<uintptr_t>(Mem64DevFreeHC)},
      {"MemPageTable", reinterpret_cast<uintptr_t>(MemPageTableHC)},
      {"Scale2Mem", reinterpret_cast<uintptr_t>(Scale2MemHC)},
      {"BlkPoolAdd", reinterpret_cast<uintptr_t>(BlkPoolAddHC)},
      {"BlkPoolInit", reinterpret_cast<uintptr_t>(BlkPoolInitHC)},
      {"MemPagAlloc", reinterpret_cast<uintptr_t>(MemPagAllocHC)},
      {"MemPagFree", reinterpret_cast<uintptr_t>(MemPagFreeHC)},
      {"HeapCtrlInit", reinterpret_cast<uintptr_t>(HeapCtrlInitHC)},
      {"HeapCtrlDel", reinterpret_cast<uintptr_t>(HeapCtrlDelHC)},
      {"AMAllocIdent", reinterpret_cast<uintptr_t>(AMAllocIdentHC)},
      {"MAllocAligned", reinterpret_cast<uintptr_t>(MAllocAlignedHC)},
      {"CAllocAligned", reinterpret_cast<uintptr_t>(CAllocAlignedHC)},
      {"TaskDerivedValsUpdate", reinterpret_cast<uintptr_t>(TaskDerivedValsUpdateHC)},
      {"WinDerivedValsUpdate", reinterpret_cast<uintptr_t>(WinDerivedValsUpdateHC)},
      {"WinInside", reinterpret_cast<uintptr_t>(WinInsideHC)},
      {"MAllocIdent", reinterpret_cast<uintptr_t>(MAllocIdentHC)},
      {"StrNew", reinterpret_cast<uintptr_t>(StrNewHC)},
      {"AStrNew", reinterpret_cast<uintptr_t>(AStrNewHC)},
      {"_STRCMP", reinterpret_cast<uintptr_t>(_STRCMP)},
      {"StrCmp", reinterpret_cast<uintptr_t>(_STRCMP)},
      {"TO_UPPER", reinterpret_cast<uintptr_t>(TO_UPPER)},
      {"_STRICMP", reinterpret_cast<uintptr_t>(_STRICMP)},
      {"StrICmp", reinterpret_cast<uintptr_t>(_STRICMP)},
      {"_STRNCMP", reinterpret_cast<uintptr_t>(_STRNCMP)},
      {"StrNCmp", reinterpret_cast<uintptr_t>(_STRNCMP)},
      {"_STRNICMP", reinterpret_cast<uintptr_t>(_STRNICMP)},
      {"StrNICmp", reinterpret_cast<uintptr_t>(_STRNICMP)},
      {"_STRCPY", reinterpret_cast<uintptr_t>(_STRCPY)},
      {"StrCpy", reinterpret_cast<uintptr_t>(_STRCPY)},
      {"_STRIMATCH", reinterpret_cast<uintptr_t>(_STRIMATCH)},
      {"StrIMatch", reinterpret_cast<uintptr_t>(_STRIMATCH)},
      {"StrOcc", reinterpret_cast<uintptr_t>(StrOccHC)},
      {"LstSub", reinterpret_cast<uintptr_t>(LstSubHC)},
      {"_STRMATCH", reinterpret_cast<uintptr_t>(_STRMATCH)},
      {"StrMatch", reinterpret_cast<uintptr_t>(_STRMATCH)},
      {"Spaces2Tabs", reinterpret_cast<uintptr_t>(Spaces2TabsHC)},
      {"StrUtil", reinterpret_cast<uintptr_t>(StrUtilHC)},
      {"StrFirstOcc", reinterpret_cast<uintptr_t>(StrFirstOccHC)},
      {"StrFirstRem", reinterpret_cast<uintptr_t>(StrFirstRemHC)},
      {"StrLastOcc", reinterpret_cast<uintptr_t>(StrLastOccHC)},
      {"StrLastRem", reinterpret_cast<uintptr_t>(StrLastRemHC)},
      {"StrFind", reinterpret_cast<uintptr_t>(StrFindHC)},
      {"WildMatch", reinterpret_cast<uintptr_t>(WildMatchHC)},
      {"Tabs2Spaces", reinterpret_cast<uintptr_t>(Tabs2SpacesHC)},
      {"ScaleIndent", reinterpret_cast<uintptr_t>(ScaleIndentHC)},
      {"MStrUtil", reinterpret_cast<uintptr_t>(MStrUtilHC)},
      {"SYS_HASH_STR", reinterpret_cast<uintptr_t>(SYS_HASH_STR)},
      {"SYS_HASH_SINGLE_TABLE_FIND1", reinterpret_cast<uintptr_t>(SYS_HASH_SINGLE_TABLE_FIND1)},
      {"SYS_HASH_SINGLE_TABLE_FIND", reinterpret_cast<uintptr_t>(SYS_HASH_SINGLE_TABLE_FIND)},
      {"SYS_HASH_FIND1", reinterpret_cast<uintptr_t>(SYS_HASH_FIND1)},
      {"SYS_HASH_FIND", reinterpret_cast<uintptr_t>(SYS_HASH_FIND)},
      {"SYS_HASH_BUCKET_FIND", reinterpret_cast<uintptr_t>(SYS_HASH_BUCKET_FIND)},
      {"_HASH_ADD", reinterpret_cast<uintptr_t>(_HASH_ADD)},
      {"_HASH_ADD_AFTER", reinterpret_cast<uintptr_t>(_HASH_ADD_AFTER)},
      {"_HASH_FIND", reinterpret_cast<uintptr_t>(_HASH_FIND)},
      {"_HASH_STR", reinterpret_cast<uintptr_t>(_HASH_STR)},
      {"_HASH_BUCKET_FIND", reinterpret_cast<uintptr_t>(_HASH_BUCKET_FIND)},
      {"HashFind", reinterpret_cast<uintptr_t>(_HASH_FIND)},
      {"_HASH_SINGLE_TABLE_FIND",
       reinterpret_cast<uintptr_t>(_HASH_SINGLE_TABLE_FIND)},
      {"HashTableNew", reinterpret_cast<uintptr_t>(HashTableNewHC)},
      {"HashTypeNum", reinterpret_cast<uintptr_t>(HashTypeNumHC)},
      {"HashEntrySize", reinterpret_cast<uintptr_t>(HashEntrySizeHC)},
      {"HashVal", reinterpret_cast<uintptr_t>(HashValHC)},
      {"HashDel", reinterpret_cast<uintptr_t>(HashDelHC)},
      {"HashTableDel", reinterpret_cast<uintptr_t>(HashTableDelHC)},
      {"HashTablePurge", reinterpret_cast<uintptr_t>(HashTablePurgeHC)},
      {"HashStr", reinterpret_cast<uintptr_t>(_HASH_STR)},
      {"HashBucketFind", reinterpret_cast<uintptr_t>(_HASH_BUCKET_FIND)},
      {"HashAddAfter", reinterpret_cast<uintptr_t>(_HASH_ADD_AFTER)},
      {"HashAdd", reinterpret_cast<uintptr_t>(_HASH_ADD)},
      {"HashSingleTableFind", reinterpret_cast<uintptr_t>(_HASH_SINGLE_TABLE_FIND)},
      {"HashSrcFileSet", reinterpret_cast<uintptr_t>(HashSrcFileSetHC)},
      {"HashPublic", reinterpret_cast<uintptr_t>(HashPublicHC)},
      {"HashGenericAdd", reinterpret_cast<uintptr_t>(HashGenericAddHC)},
      {"HashLstAdd", reinterpret_cast<uintptr_t>(HashLstAddHC)},
      {"HashDefineLstAdd", reinterpret_cast<uintptr_t>(HashDefineLstAddHC)},
      {"FramePtr", reinterpret_cast<uintptr_t>(FramePtrHC)},
      {"FramePtrAdd", reinterpret_cast<uintptr_t>(FramePtrAddHC)},
      {"FramePtrSet", reinterpret_cast<uintptr_t>(FramePtrSetHC)},
      {"FramePtrDel", reinterpret_cast<uintptr_t>(FramePtrDelHC)},
      {"_HASH_REM_DEL", reinterpret_cast<uintptr_t>(_HASH_REM_DEL)},
      {"HashRemDel", reinterpret_cast<uintptr_t>(_HASH_REM_DEL)},
      {"SysSymImportsResolve",
       reinterpret_cast<uintptr_t>(SysSymImportsResolveHC)},
      {"LoadPass2", reinterpret_cast<uintptr_t>(LoadPass2HC)},
      {"Load", reinterpret_cast<uintptr_t>(LoadHC)},
      {"Clamp", reinterpret_cast<uintptr_t>(ClampHC)},
      {"Min", reinterpret_cast<uintptr_t>(MinHC)},
      {"Max", reinterpret_cast<uintptr_t>(MaxHC)},
      {"Pow10I64", reinterpret_cast<uintptr_t>(Pow10I64HC)},
      {"FloorU64", reinterpret_cast<uintptr_t>(FloorU64HC)},
      {"CeilU64", reinterpret_cast<uintptr_t>(CeilU64HC)},
      {"RoundI64", reinterpret_cast<uintptr_t>(RoundI64HC)},
      {"FloorI64", reinterpret_cast<uintptr_t>(FloorI64HC)},
      {"CeilI64", reinterpret_cast<uintptr_t>(CeilI64HC)},
      {"LinkedLstDel", reinterpret_cast<uintptr_t>(LinkedLstDelHC)},
      {"LinkedLstCopy", reinterpret_cast<uintptr_t>(LinkedLstCopyHC)},
      {"LinkedLstCnt", reinterpret_cast<uintptr_t>(LinkedLstCntHC)},
      {"LinkedLstSize", reinterpret_cast<uintptr_t>(LinkedLstSizeHC)},
      {"QueDel", reinterpret_cast<uintptr_t>(QueDelHC)},
      {"QueCopy", reinterpret_cast<uintptr_t>(QueCopyHC)},
      {"QueCnt", reinterpret_cast<uintptr_t>(QueCntHC)},
      {"QueSize", reinterpret_cast<uintptr_t>(QueSizeHC)},
      {"QueVectU8New", reinterpret_cast<uintptr_t>(QueVectU8NewHC)},
      {"QueVectU8Put", reinterpret_cast<uintptr_t>(QueVectU8PutHC)},
      {"QueVectU8Get", reinterpret_cast<uintptr_t>(QueVectU8GetHC)},
      {"QueVectU8Del", reinterpret_cast<uintptr_t>(QueVectU8DelHC)},
      {"FifoU8New", reinterpret_cast<uintptr_t>(FifoU8NewHC)},
      {"FifoU8Del", reinterpret_cast<uintptr_t>(FifoU8DelHC)},
      {"FifoU8Ins", reinterpret_cast<uintptr_t>(FifoU8InsHC)},
      {"FifoU8Rem", reinterpret_cast<uintptr_t>(FifoU8RemHC)},
      {"FifoU8Peek", reinterpret_cast<uintptr_t>(FifoU8PeekHC)},
      {"FifoU8Flush", reinterpret_cast<uintptr_t>(FifoU8FlushHC)},
      {"FifoU8Cnt", reinterpret_cast<uintptr_t>(FifoU8CntHC)},
      {"FifoI64New", reinterpret_cast<uintptr_t>(FifoI64NewHC)},
      {"FifoI64Del", reinterpret_cast<uintptr_t>(FifoI64DelHC)},
      {"FifoI64Ins", reinterpret_cast<uintptr_t>(FifoI64InsHC)},
      {"FifoI64Rem", reinterpret_cast<uintptr_t>(FifoI64RemHC)},
      {"FifoI64Peek", reinterpret_cast<uintptr_t>(FifoI64PeekHC)},
      {"FifoI64Flush", reinterpret_cast<uintptr_t>(FifoI64FlushHC)},
      {"FifoI64Cnt", reinterpret_cast<uintptr_t>(FifoI64CntHC)},
      {"QSort", reinterpret_cast<uintptr_t>(QSortHC)},
      {"QSortI64", reinterpret_cast<uintptr_t>(QSortI64HC)},
      {"LstMatch", reinterpret_cast<uintptr_t>(LstMatchHC)},
      {"FileRead", reinterpret_cast<uintptr_t>(FileReadHC)},
      {"RedSeaFileRead", reinterpret_cast<uintptr_t>(RedSeaFileReadHC)},
      {"FAT32FileRead", reinterpret_cast<uintptr_t>(FAT32FileReadHC)},
      {"ISO1FileRead", reinterpret_cast<uintptr_t>(ISO1FileReadHC)},
      {"RedSeaFileWrite", reinterpret_cast<uintptr_t>(RedSeaFileWriteHC)},
      {"FAT32FileWrite", reinterpret_cast<uintptr_t>(FAT32FileWriteHC)},
      {"FileNameAbs", reinterpret_cast<uintptr_t>(FileNameAbsHC)},
      {"DirNameAbs", reinterpret_cast<uintptr_t>(DirNameAbsHC)},
      {"DirCur", reinterpret_cast<uintptr_t>(DirCurHC)},
      {"DirFile", reinterpret_cast<uintptr_t>(DirFileHC)},
      {"ExtChg", reinterpret_cast<uintptr_t>(ExtChgHC)},
      {"ExtDft", reinterpret_cast<uintptr_t>(ExtDftHC)},
      {"FileExtDot", reinterpret_cast<uintptr_t>(FileExtDotHC)},
      {"FileExtRem", reinterpret_cast<uintptr_t>(FileExtRemHC)},
      {"IsDotZ", reinterpret_cast<uintptr_t>(IsDotZHC)},
      {"IsDotC", reinterpret_cast<uintptr_t>(IsDotCHC)},
      {"FileNameChk", reinterpret_cast<uintptr_t>(FileNameChkHC)},
      {"ToggleZorNotZ", reinterpret_cast<uintptr_t>(ToggleZorNotZHC)},
      {"FileNameTmpTxt", reinterpret_cast<uintptr_t>(FileNameTmpTxtHC)},
      {"CFileNameTo", reinterpret_cast<uintptr_t>(CFileNameToHC)},
      {"Name2DirClus", reinterpret_cast<uintptr_t>(Name2DirClusHC)},
      {"Name2ParentDirClus", reinterpret_cast<uintptr_t>(Name2ParentDirClusHC)},
      {"Cd2DirEntry", reinterpret_cast<uintptr_t>(Cd2DirEntryHC)},
      {"DirEntryCompareName", reinterpret_cast<uintptr_t>(DirEntryCompareNameHC)},
      {"DirEntryCompareClus", reinterpret_cast<uintptr_t>(DirEntryCompareClusHC)},
      {"DirFilesSort", reinterpret_cast<uintptr_t>(DirFilesSortHC)},
      {"DirFilesFlatten", reinterpret_cast<uintptr_t>(DirFilesFlattenHC)},
      {"FilesFind2", reinterpret_cast<uintptr_t>(FilesFind2HC)},
      {"DrvLock", reinterpret_cast<uintptr_t>(DrvLockHC)},
      {"DrvUnlock", reinterpret_cast<uintptr_t>(DrvUnlockHC)},
      {"DrvsRelease", reinterpret_cast<uintptr_t>(DrvsReleaseHC)},
      {"BlkDevLock", reinterpret_cast<uintptr_t>(BlkDevLockHC)},
      {"BlkDevUnlock", reinterpret_cast<uintptr_t>(BlkDevUnlockHC)},
      {"BlkDevInit", reinterpret_cast<uintptr_t>(BlkDevInitHC)},
      {"BlkDevsRelease", reinterpret_cast<uintptr_t>(BlkDevsReleaseHC)},
      {"DskCacheInit", reinterpret_cast<uintptr_t>(DskCacheInitHC)},
      {"DskCacheAdd", reinterpret_cast<uintptr_t>(DskCacheAddHC)},
      {"DskCacheInvalidate2", reinterpret_cast<uintptr_t>(DskCacheInvalidate2HC)},
      {"RCache", reinterpret_cast<uintptr_t>(RCacheHC)},
      {"DrvMakeFreeSlot", reinterpret_cast<uintptr_t>(DrvMakeFreeSlotHC)},
      {"DrvNextFreeLet", reinterpret_cast<uintptr_t>(DrvNextFreeLetHC)},
      {"DrvChk", reinterpret_cast<uintptr_t>(DrvChkHC)},
      {"DrvFATBlkAlloc", reinterpret_cast<uintptr_t>(DrvFATBlkAllocHC)},
      {"DrvEnable", reinterpret_cast<uintptr_t>(DrvEnableHC)},
      {"DrvDel", reinterpret_cast<uintptr_t>(DrvDelHC)},
      {"DrvBlkDevDel", reinterpret_cast<uintptr_t>(DrvBlkDevDelHC)},
      {"BlkDevDel", reinterpret_cast<uintptr_t>(BlkDevDelHC)},
      {"DskCacheInvalidate", reinterpret_cast<uintptr_t>(DskCacheInvalidateHC)},
      {"DskChg", reinterpret_cast<uintptr_t>(DskChgHC)},
      {"DrvFATBlkClean", reinterpret_cast<uintptr_t>(DrvFATBlkCleanHC)},
      {"DrvFATBlkSet", reinterpret_cast<uintptr_t>(DrvFATBlkSetHC)},
      {"Drv2Let", reinterpret_cast<uintptr_t>(Drv2LetHC)},
      {"Let2Let", reinterpret_cast<uintptr_t>(Let2LetHC)},
      {"Let2BlkDevType", reinterpret_cast<uintptr_t>(Let2BlkDevTypeHC)},
      {"DrvIsWritable", reinterpret_cast<uintptr_t>(DrvIsWritableHC)},
      {"DrvMap", reinterpret_cast<uintptr_t>(DrvMapHC)},
      {"Drv", reinterpret_cast<uintptr_t>(DrvHC)},
      {"DrvSerialNum", reinterpret_cast<uintptr_t>(DrvSerialNumHC)},
      {"DrvModelNum", reinterpret_cast<uintptr_t>(DrvModelNumHC)},
      {"DrvTextAttrGet", reinterpret_cast<uintptr_t>(DrvTextAttrGetHC)},
      {"DrvRep", reinterpret_cast<uintptr_t>(DrvRepHC)},
      {"BlkDevChk", reinterpret_cast<uintptr_t>(BlkDevChkHC)},
      {"Let2BlkDev", reinterpret_cast<uintptr_t>(Let2BlkDevHC)},
      {"Mount2", reinterpret_cast<uintptr_t>(Mount2HC)},
      {"Mount", reinterpret_cast<uintptr_t>(MountHC)},
      {"GetBaseUnit", reinterpret_cast<uintptr_t>(GetBaseUnitHC)},
      {"Unmount", reinterpret_cast<uintptr_t>(UnmountHC)},
      {"MountFile", reinterpret_cast<uintptr_t>(MountFileHC)},
      {"Cd", reinterpret_cast<uintptr_t>(CdHC)},
      {"IsDir", reinterpret_cast<uintptr_t>(IsDirHC)},
      {"Dir", reinterpret_cast<uintptr_t>(DirHC)},
      {"PutDirLink", reinterpret_cast<uintptr_t>(PutDirLinkHC)},
      {"FilesFind", reinterpret_cast<uintptr_t>(FilesFindHC)},
      {"FileFind", reinterpret_cast<uintptr_t>(FileFindHC)},
      {"FilesFindMatch", reinterpret_cast<uintptr_t>(FilesFindMatchHC)},
      {"DirEntryDel", reinterpret_cast<uintptr_t>(DirEntryDelHC)},
      {"DirEntryDel2", reinterpret_cast<uintptr_t>(DirEntryDel2HC)},
      {"DirTreeDel", reinterpret_cast<uintptr_t>(DirTreeDelHC)},
      {"DirTreeDel2", reinterpret_cast<uintptr_t>(DirTreeDel2HC)},
      {"DirContextNew", reinterpret_cast<uintptr_t>(DirContextNewHC)},
      {"DirContextDel", reinterpret_cast<uintptr_t>(DirContextDelHC)},
      {"Str2I64", reinterpret_cast<uintptr_t>(Str2I64HC)},
      {"Str2Date", reinterpret_cast<uintptr_t>(Str2DateHC)},
      {"Str2F64", reinterpret_cast<uintptr_t>(Str2F64HC)},
      {"StrScan", reinterpret_cast<uintptr_t>(StrScanHC)},
      {"ChkPtr", reinterpret_cast<uintptr_t>(ChkPtrHC)},
      {"ChkCodePtr", reinterpret_cast<uintptr_t>(ChkCodePtrHC)},
      {"ChkOnStk", reinterpret_cast<uintptr_t>(ChkOnStkHC)},
      {"CallStkGrow", reinterpret_cast<uintptr_t>(CallStkGrowHC)},
      {"UnusedStk", reinterpret_cast<uintptr_t>(UnusedStkHC)},
      {"TaskCaller", reinterpret_cast<uintptr_t>(TaskCallerHC)},
      {"StkRep", reinterpret_cast<uintptr_t>(StkRepHC)},
      {"CallerRep", reinterpret_cast<uintptr_t>(CallerRepHC)},
      {"D", reinterpret_cast<uintptr_t>(DHC)},
      {"Dm", reinterpret_cast<uintptr_t>(DmHC)},
      {"Da", reinterpret_cast<uintptr_t>(DaHC)},
      {"RawPrint", reinterpret_cast<uintptr_t>(RawPrintHC)},
      {"RawD", reinterpret_cast<uintptr_t>(RawDHC)},
      {"RawDm", reinterpret_cast<uintptr_t>(RawDmHC)},
      {"TaskRegAddr", reinterpret_cast<uintptr_t>(TaskRegAddrHC)},
      {"RawDr", reinterpret_cast<uintptr_t>(RawDrHC)},
      {"Dr", reinterpret_cast<uintptr_t>(DrHC)},
      {"BptFind", reinterpret_cast<uintptr_t>(BptFindHC)},
      {"BptS", reinterpret_cast<uintptr_t>(BptSHC)},
      {"BptR", reinterpret_cast<uintptr_t>(BptRHC)},
      {"B", reinterpret_cast<uintptr_t>(BHC)},
      {"B2", reinterpret_cast<uintptr_t>(B2HC)},
      {"G", reinterpret_cast<uintptr_t>(GHC)},
      {"G2", reinterpret_cast<uintptr_t>(G2HC)},
      {"S", reinterpret_cast<uintptr_t>(SHC)},
      {"Panic", reinterpret_cast<uintptr_t>(PanicHC)},
      {"Dbg", reinterpret_cast<uintptr_t>(DbgHC)},
      {"ClassRep2", reinterpret_cast<uintptr_t>(ClassRep2HC)},
      {"ClassRep", reinterpret_cast<uintptr_t>(ClassRepHC)},
      {"ClassRepD", reinterpret_cast<uintptr_t>(ClassRepDHC)},
      {"FunRep", reinterpret_cast<uintptr_t>(FunRepHC)},
      {"Uf", reinterpret_cast<uintptr_t>(UfHC)},
      {"DocMax", reinterpret_cast<uintptr_t>(DocMaxHC)},
      {"DocDataFmt", reinterpret_cast<uintptr_t>(DocDataFmtHC)},
      {"DocDataScan", reinterpret_cast<uintptr_t>(DocDataScanHC)},
      {"DocForm", reinterpret_cast<uintptr_t>(DocFormHC)},
      {"DocMenu", reinterpret_cast<uintptr_t>(DocMenuHC)},
      {"PopUpMenu", reinterpret_cast<uintptr_t>(PopUpMenuHC)},
      {"PopUpColor", reinterpret_cast<uintptr_t>(PopUpColorHC)},
      {"PopUpColorLighting", reinterpret_cast<uintptr_t>(PopUpColorLightingHC)},
      {"PopUpTransform", reinterpret_cast<uintptr_t>(PopUpTransformHC)},
      {"DitherColor2", reinterpret_cast<uintptr_t>(DitherColor2HC)},
      {"PopUpColorDither", reinterpret_cast<uintptr_t>(PopUpColorDitherHC)},
      {"PopUp1", reinterpret_cast<uintptr_t>(PopUp1HC)},
      {"PopUp2", reinterpret_cast<uintptr_t>(PopUp2HC)},
      {"PopUpOk", reinterpret_cast<uintptr_t>(PopUpOkHC)},
      {"PopUpCancelOk", reinterpret_cast<uintptr_t>(PopUpCancelOkHC)},
      {"PopUpForm", reinterpret_cast<uintptr_t>(PopUpFormHC)},
#include "../Adam/DolDoc/DocExports.inc"
      {"HomeSet", reinterpret_cast<uintptr_t>(HomeSetHC)},
      {"ToUpper", reinterpret_cast<uintptr_t>(ToUpperHC)},
      {"FileWrite", reinterpret_cast<uintptr_t>(FileWriteHC)},
      {"FSize", reinterpret_cast<uintptr_t>(FSizeHC)},
      {"FOpen", reinterpret_cast<uintptr_t>(FOpenHC)},
      {"FClose", reinterpret_cast<uintptr_t>(FCloseHC)},
      {"FBlkRead", reinterpret_cast<uintptr_t>(FBlkReadHC)},
      {"FBlkWrite", reinterpret_cast<uintptr_t>(FBlkWriteHC)},
      {"FileAttr", reinterpret_cast<uintptr_t>(FileAttrHC)},
      {"CopySingle", reinterpret_cast<uintptr_t>(CopySingleHC)},
      {"Del", reinterpret_cast<uintptr_t>(DelHC)},
      {"Copy", reinterpret_cast<uintptr_t>(CopyHC)},
      {"Move", reinterpret_cast<uintptr_t>(MoveHC)},
      {"DirTreeSerialize", reinterpret_cast<uintptr_t>(DirTreeSerializeHC)},
      {"DirTreeUnserialize", reinterpret_cast<uintptr_t>(DirTreeUnserializeHC)},
      {"Size", reinterpret_cast<uintptr_t>(SizeHC)},
      {"FileCnt", reinterpret_cast<uintptr_t>(FileCntHC)},
      {"LineRep1", reinterpret_cast<uintptr_t>(LineRep1HC)},
      {"LineRep2", reinterpret_cast<uintptr_t>(LineRep2HC)},
      {"LineRep", reinterpret_cast<uintptr_t>(LineRepHC)},
      {"LinkChk", reinterpret_cast<uintptr_t>(LinkChkHC)},
      {"Find", reinterpret_cast<uintptr_t>(FindHC)},
      {"FileOcc", reinterpret_cast<uintptr_t>(FileOccHC)},
      {"SizeRep", reinterpret_cast<uintptr_t>(SizeRepHC)},
      {"CompressBuf", reinterpret_cast<uintptr_t>(CompressBufHC)},
      {"ExpandBuf", reinterpret_cast<uintptr_t>(ExpandBufHC)},
      {"_ARC_ENTRY_GET", reinterpret_cast<uintptr_t>(_ARC_ENTRY_GET)},
      {"ArcCompressBuf", reinterpret_cast<uintptr_t>(ArcCompressBufHC)},
      {"ArcFinishCompression", reinterpret_cast<uintptr_t>(ArcFinishCompressionHC)},
      {"ArcExpandBuf", reinterpret_cast<uintptr_t>(ArcExpandBufHC)},
      {"ArcCtrlNew", reinterpret_cast<uintptr_t>(ArcCtrlNewHC)},
      {"ArcCtrlDel", reinterpret_cast<uintptr_t>(ArcCtrlDelHC)},
      {"FF", reinterpret_cast<uintptr_t>(FFHC)},
      {"Zip", reinterpret_cast<uintptr_t>(ZipHC)},
      {"Unzip", reinterpret_cast<uintptr_t>(UnzipHC)},
      {"CopyTree", reinterpret_cast<uintptr_t>(CopyTreeHC)},
      {"DelTree", reinterpret_cast<uintptr_t>(DelTreeHC)},
      {"Touch", reinterpret_cast<uintptr_t>(TouchHC)},
      {"DirMk", reinterpret_cast<uintptr_t>(DirMkHC)},
      {"DskChk", reinterpret_cast<uintptr_t>(DskChkHC)},
      {"DskPrt", reinterpret_cast<uintptr_t>(DskPrtHC)},
      {"ATARep", reinterpret_cast<uintptr_t>(ATARepHC)},
      {"ATARepFind", reinterpret_cast<uintptr_t>(ATARepFindHC)},
      {"ATAIDDrvs", reinterpret_cast<uintptr_t>(ATAIDDrvsHC)},
      {"ATAMount", reinterpret_cast<uintptr_t>(ATAMountHC)},
      {"ATAPIStartStop", reinterpret_cast<uintptr_t>(ATAPIStartStopHC)},
      {"ATAProbe", reinterpret_cast<uintptr_t>(ATAProbeHC)},
      {"MountIDEAuto", reinterpret_cast<uintptr_t>(MountIDEAutoHC)},
      {"DrvView", reinterpret_cast<uintptr_t>(DrvViewHC)},
      {"DskView", reinterpret_cast<uintptr_t>(DskViewHC)},
      {"DrvUnused", reinterpret_cast<uintptr_t>(DrvUnusedHC)},
      {"ScanFlags", reinterpret_cast<uintptr_t>(ScanFlagsHC)},
      {"RedSeaISO", reinterpret_cast<uintptr_t>(RedSeaISOHC)},
      {"RedSeaISO9660", reinterpret_cast<uintptr_t>(RedSeaISO9660HC)},
      {"BlkDevNextFreeSlot", reinterpret_cast<uintptr_t>(BlkDevNextFreeSlotHC)},
      {"BlkDevAdd", reinterpret_cast<uintptr_t>(BlkDevAddHC)},
      {"Let2Drv", reinterpret_cast<uintptr_t>(Let2DrvHC)},
      {"BlkRead", reinterpret_cast<uintptr_t>(BlkReadHC)},
      {"BlkWrite", reinterpret_cast<uintptr_t>(BlkWriteHC)},
      {"BlkWriteZero", reinterpret_cast<uintptr_t>(BlkWriteZeroHC)},
      {"ATAReadBlks", reinterpret_cast<uintptr_t>(ATAReadBlksHC)},
      {"ATAWriteBlks", reinterpret_cast<uintptr_t>(ATAWriteBlksHC)},
      {"ClusNumNext", reinterpret_cast<uintptr_t>(ClusNumNextHC)},
      {"Clus2Blk", reinterpret_cast<uintptr_t>(Clus2BlkHC)},
      {"ClusBlkRead", reinterpret_cast<uintptr_t>(ClusBlkReadHC)},
      {"ClusRead", reinterpret_cast<uintptr_t>(ClusReadHC)},
      {"ClusBlkWrite", reinterpret_cast<uintptr_t>(ClusBlkWriteHC)},
      {"ClusWrite", reinterpret_cast<uintptr_t>(ClusWriteHC)},
      {"ClusAlloc", reinterpret_cast<uintptr_t>(ClusAllocHC)},
      {"FAT32AllocClus", reinterpret_cast<uintptr_t>(FAT32AllocClusHC)},
      {"FAT32AllocContiguousClus", reinterpret_cast<uintptr_t>(FAT32AllocContiguousClusHC)},
      {"FAT32FreeClus", reinterpret_cast<uintptr_t>(FAT32FreeClusHC)},
      {"RedSeaAllocClus", reinterpret_cast<uintptr_t>(RedSeaAllocClusHC)},
      {"RedSeaFreeClus", reinterpret_cast<uintptr_t>(RedSeaFreeClusHC)},
      {"RedSeaFreeFreeLst", reinterpret_cast<uintptr_t>(RedSeaFreeFreeLstHC)},
      {"RedSeaFreeLstBuild", reinterpret_cast<uintptr_t>(RedSeaFreeLstBuildHC)},
      {"RedSeaValidate", reinterpret_cast<uintptr_t>(RedSeaValidateHC)},
      {"RedSeaFmt", reinterpret_cast<uintptr_t>(RedSeaFmtHC)},
      {"FAT32DirNew", reinterpret_cast<uintptr_t>(FAT32DirNewHC)},
      {"RedSeaDirNew", reinterpret_cast<uintptr_t>(RedSeaDirNewHC)},
      {"DirNew", reinterpret_cast<uintptr_t>(DirNewHC)},
      {"Fmt", reinterpret_cast<uintptr_t>(FmtHC)},
      {"SysTry", reinterpret_cast<uintptr_t>(SysTryHC)},
      {"SysUntry", reinterpret_cast<uintptr_t>(SysUntryHC)},
      {"throw", reinterpret_cast<uintptr_t>(ThrowHC)},
      {"Caller", reinterpret_cast<uintptr_t>(CallerHC)},
      {"PutExcept", reinterpret_cast<uintptr_t>(PutExceptHC)},
      {"Break", reinterpret_cast<uintptr_t>(BreakHC)},
      {"BreakLock", reinterpret_cast<uintptr_t>(BreakLockHC)},
      {"BreakUnlock", reinterpret_cast<uintptr_t>(BreakUnlockHC)},
      {"YorN", reinterpret_cast<uintptr_t>(YorNHC)},
      {"StrPrintFlags", reinterpret_cast<uintptr_t>(StrPrintFlagsHC)},
      {"GetOutOfDollar", reinterpret_cast<uintptr_t>(GetOutOfDollarHC)},
      {"AreYouSure", reinterpret_cast<uintptr_t>(AreYouSureHC)},
      {"Help", reinterpret_cast<uintptr_t>(HelpHC)},
      {"StrPrintJoin", reinterpret_cast<uintptr_t>(StrPrintJoinHC)},
      {"StrPrint", reinterpret_cast<uintptr_t>(StrPrintHC)},
      {"CatPrint", reinterpret_cast<uintptr_t>(CatPrintHC)},
      {"MStrPrint", reinterpret_cast<uintptr_t>(MStrPrintHC)},
      {"Print", reinterpret_cast<uintptr_t>(PrintHC)},
      {"PrintErr", reinterpret_cast<uintptr_t>(PrintErrHC)},
      {"PrintWarn", reinterpret_cast<uintptr_t>(PrintWarnHC)},
      {"PUT_HEX_U64", reinterpret_cast<uintptr_t>(PUT_HEX_U64)},
      {"PUT_HEX_U32", reinterpret_cast<uintptr_t>(PUT_HEX_U32)},
      {"PUT_HEX_U16", reinterpret_cast<uintptr_t>(PUT_HEX_U16)},
      {"PUT_HEX_U8", reinterpret_cast<uintptr_t>(PUT_HEX_U8)},
      {"PUT_CHARS", reinterpret_cast<uintptr_t>(PUT_CHARS)},
      {"PUT_STR", reinterpret_cast<uintptr_t>(PUT_STR)},
      {"PutHex", reinterpret_cast<uintptr_t>(PutHexHC)},
      {"StrPrintHex", reinterpret_cast<uintptr_t>(StrPrintHexHC)},
      {"PutChars", reinterpret_cast<uintptr_t>(PutCharsHC)},
      {"PutS", reinterpret_cast<uintptr_t>(PutSHC)},
      {"SysTimerRead", reinterpret_cast<uintptr_t>(SysTimerReadHC)},
      {"HPET", reinterpret_cast<uintptr_t>(HPETHC)},
      {"tS", reinterpret_cast<uintptr_t>(tSHC)},
      {"TimeCal", reinterpret_cast<uintptr_t>(TimeCalHC)},
      {"PortNop", reinterpret_cast<uintptr_t>(PortNopHC)},
      {"EndianU16", reinterpret_cast<uintptr_t>(EndianU16HC)},
      {"EndianU32", reinterpret_cast<uintptr_t>(EndianU32HC)},
      {"EndianI64", reinterpret_cast<uintptr_t>(EndianI64HC)},
      {"BCnt", reinterpret_cast<uintptr_t>(BCntHC)},
      {"Blink", reinterpret_cast<uintptr_t>(BlinkHC)},
      {"Busy", reinterpret_cast<uintptr_t>(BusyHC)},
      {"SleepUntil", reinterpret_cast<uintptr_t>(SleepUntilHC)},
      {"Sleep", reinterpret_cast<uintptr_t>(SleepHC)},
      {"Yield", reinterpret_cast<uintptr_t>(_YIELD)},
      {"Reboot", reinterpret_cast<uintptr_t>(RebootHC)},
      {"_YIELD", reinterpret_cast<uintptr_t>(_YIELD)},
      {"_TASK_CONTEXT_RESTORE", reinterpret_cast<uintptr_t>(_TASK_CONTEXT_RESTORE)},
      {"_TASK_END_NOW", reinterpret_cast<uintptr_t>(_TASK_END_NOW)},
      {"Spawn", reinterpret_cast<uintptr_t>(SpawnHC)},
      {"SpawnQue", reinterpret_cast<uintptr_t>(SpawnQueHC)},
      {"Exit", reinterpret_cast<uintptr_t>(ExitHC)},
      {"TaskValidate", reinterpret_cast<uintptr_t>(TaskValidateHC)},
      {"BirthWait", reinterpret_cast<uintptr_t>(BirthWaitHC)},
      {"DeathWait", reinterpret_cast<uintptr_t>(DeathWaitHC)},
      {"Kill", reinterpret_cast<uintptr_t>(KillHC)},
      {"Suspend", reinterpret_cast<uintptr_t>(SuspendHC)},
      {"IsSuspended", reinterpret_cast<uintptr_t>(IsSuspendedHC)},
      {"TaskQueIns", reinterpret_cast<uintptr_t>(TaskQueInsHC)},
      {"TaskQueRem", reinterpret_cast<uintptr_t>(TaskQueRemHC)},
      {"TaskKillDying", reinterpret_cast<uintptr_t>(TaskKillDyingHC)},
      {"SingleUser", reinterpret_cast<uintptr_t>(SingleUserHC)},
      {"IsSingleUser", reinterpret_cast<uintptr_t>(IsSingleUserHC)},
      {"ProgressBarsRst", reinterpret_cast<uintptr_t>(ProgressBarsRstHC)},
      {"JobDel", reinterpret_cast<uintptr_t>(JobDelHC)},
      {"TaskRstAwaitingMsg", reinterpret_cast<uintptr_t>(TaskRstAwaitingMsgHC)},
      {"TaskExe", reinterpret_cast<uintptr_t>(TaskExeHC)},
      {"TaskText", reinterpret_cast<uintptr_t>(TaskTextHC)},
      {"TaskMsg", reinterpret_cast<uintptr_t>(TaskMsgHC)},
      {"JobResScan", reinterpret_cast<uintptr_t>(JobResScanHC)},
      {"JobResGet", reinterpret_cast<uintptr_t>(JobResGetHC)},
      {"JobQue", reinterpret_cast<uintptr_t>(JobQueHC)},
      {"TaskWait", reinterpret_cast<uintptr_t>(TaskWaitHC)},
      {"PostMsg", reinterpret_cast<uintptr_t>(PostMsgHC)},
      {"PostMsgWait", reinterpret_cast<uintptr_t>(PostMsgWaitHC)},
      {"Msg", reinterpret_cast<uintptr_t>(MsgHC)},
      {"JobsHndlr", reinterpret_cast<uintptr_t>(JobsHndlrHC)},
      {"Adam", reinterpret_cast<uintptr_t>(AdamHC)},
      {"XTalk", reinterpret_cast<uintptr_t>(XTalkHC)},
      {"XTalkWait", reinterpret_cast<uintptr_t>(XTalkWaitHC)},
      {"InStr", reinterpret_cast<uintptr_t>(InStrHC)},
      {"InFile", reinterpret_cast<uintptr_t>(InFileHC)},
      {"InGetStr", reinterpret_cast<uintptr_t>(InGetStrHC)},
      {"InPrint", reinterpret_cast<uintptr_t>(InPrintHC)},
      {"InGetKey", reinterpret_cast<uintptr_t>(InGetKeyHC)},
      {"InGetChar", reinterpret_cast<uintptr_t>(InGetCharHC)},
      {"InUntilKey", reinterpret_cast<uintptr_t>(InUntilKeyHC)},
      {"InUntilChar", reinterpret_cast<uintptr_t>(InUntilCharHC)},
      {"InView", reinterpret_cast<uintptr_t>(InViewHC)},
      {"InSetMs", reinterpret_cast<uintptr_t>(InSetMsHC)},
      {"In", reinterpret_cast<uintptr_t>(InHC)},
      {"XTalkStr", reinterpret_cast<uintptr_t>(XTalkStrHC)},
      {"XTalkStrWait", reinterpret_cast<uintptr_t>(XTalkStrWaitHC)},
      {"SrvTaskCont", reinterpret_cast<uintptr_t>(SrvTaskContHC)},
      {"SrvCmdLine", reinterpret_cast<uintptr_t>(SrvCmdLineHC)},
      {"PopUp", reinterpret_cast<uintptr_t>(PopUpHC)},
      {"PopUpPrint", reinterpret_cast<uintptr_t>(PopUpPrintHC)},
      {"UserTaskCont", reinterpret_cast<uintptr_t>(UserTaskContHC)},
      {"UserCmdLine", reinterpret_cast<uintptr_t>(UserCmdLineHC)},
      {"ExeCmdLine", reinterpret_cast<uintptr_t>(ExeCmdLineHC)},
      {"User", reinterpret_cast<uintptr_t>(UserHC)},
      {"ScanMsg", reinterpret_cast<uintptr_t>(ScanMsgHC)},
      {"FlushMsgs", reinterpret_cast<uintptr_t>(FlushMsgsHC)},
      {"GetMsg", reinterpret_cast<uintptr_t>(GetMsgHC)},
      {"InputFilterTask", reinterpret_cast<uintptr_t>(InputFilterTaskHC)},
      {"Char2ScanCode", reinterpret_cast<uintptr_t>(Char2ScanCodeHC)},
      {"ScanCode2Char", reinterpret_cast<uintptr_t>(ScanCode2CharHC)},
      {"KbdTypeMatic", reinterpret_cast<uintptr_t>(KbdTypeMaticHC)},
      {"KbdMsEvtTime", reinterpret_cast<uintptr_t>(KbdMsEvtTimeHC)},
      {"KbdMsHndlr", reinterpret_cast<uintptr_t>(KbdMsHndlrHC)},
      {"KbdMsgsQue", reinterpret_cast<uintptr_t>(KbdMsgsQueHC)},
      {"GridInit", reinterpret_cast<uintptr_t>(GridInitHC)},
      {"MsUpdate", reinterpret_cast<uintptr_t>(MsUpdateHC)},
      {"MsSet", reinterpret_cast<uintptr_t>(MsSetHC)},
      {"GrPaletteColorSet", reinterpret_cast<uintptr_t>(GrPaletteColorSetHC)},
      {"GrPaletteColorGet", reinterpret_cast<uintptr_t>(GrPaletteColorGetHC)},
      {"GrPaletteGet", reinterpret_cast<uintptr_t>(GrPaletteGetHC)},
      {"GrPaletteSet", reinterpret_cast<uintptr_t>(GrPaletteSetHC)},
      {"GrUpdateTaskODEs", reinterpret_cast<uintptr_t>(GrUpdateTaskODEsHC)},
      {"GrUpdateTaskWin", reinterpret_cast<uintptr_t>(GrUpdateTaskWinHC)},
      {"GrUpdateTasks", reinterpret_cast<uintptr_t>(GrUpdateTasksHC)},
      {"GrFixZoomScale", reinterpret_cast<uintptr_t>(GrFixZoomScaleHC)},
      {"GrScaleZoom", reinterpret_cast<uintptr_t>(GrScaleZoomHC)},
      {"GrZoomInScrn", reinterpret_cast<uintptr_t>(GrZoomInScrnHC)},
      {"GrUpdateTextBG", reinterpret_cast<uintptr_t>(GrUpdateTextBGHC)},
      {"GrUpdateTextFG", reinterpret_cast<uintptr_t>(GrUpdateTextFGHC)},
      {"DCBlotColor8", reinterpret_cast<uintptr_t>(DCBlotColor8HC)},
      {"GrUpdateTextModeText", reinterpret_cast<uintptr_t>(GrUpdateTextModeTextHC)},
      {"GrUpdateVGAGraphics", reinterpret_cast<uintptr_t>(GrUpdateVGAGraphicsHC)},
      {"GrUpdateScrn", reinterpret_cast<uintptr_t>(GrUpdateScrnHC)},
      {"DrawStdMs", reinterpret_cast<uintptr_t>(DrawStdMsHC)},
      {"DrawWaitMs", reinterpret_cast<uintptr_t>(DrawWaitMsHC)},
      {"DrawGrabMs", reinterpret_cast<uintptr_t>(DrawGrabMsHC)},
      {"PaletteSetStd", reinterpret_cast<uintptr_t>(PaletteSetStdHC)},
      {"SYS_POW", reinterpret_cast<uintptr_t>(SYS_POW)},
      {"_SIGN", reinterpret_cast<uintptr_t>(_SIGN)},
      {"Sign", reinterpret_cast<uintptr_t>(_SIGN)},
      {"_ROUND", reinterpret_cast<uintptr_t>(_ROUND)},
      {"Round", reinterpret_cast<uintptr_t>(_ROUND)},
      {"_TRUNC", reinterpret_cast<uintptr_t>(_TRUNC)},
      {"Trunc", reinterpret_cast<uintptr_t>(_TRUNC)},
      {"_FLOOR", reinterpret_cast<uintptr_t>(_FLOOR)},
      {"Floor", reinterpret_cast<uintptr_t>(_FLOOR)},
      {"_CEIL", reinterpret_cast<uintptr_t>(_CEIL)},
      {"Ceil", reinterpret_cast<uintptr_t>(_CEIL)},
      {"_POW", reinterpret_cast<uintptr_t>(_POW)},
      {"Pow", reinterpret_cast<uintptr_t>(_POW)},
      {"_POW10", reinterpret_cast<uintptr_t>(_POW10)},
      {"Pow10", reinterpret_cast<uintptr_t>(_POW10)},
      {"_EXP", reinterpret_cast<uintptr_t>(_EXP)},
      {"Exp", reinterpret_cast<uintptr_t>(_EXP)},
      {"_LOG10", reinterpret_cast<uintptr_t>(_LOG10)},
      {"Log10", reinterpret_cast<uintptr_t>(_LOG10)},
      {"_LOG2", reinterpret_cast<uintptr_t>(_LOG2)},
      {"Log2", reinterpret_cast<uintptr_t>(_LOG2)},
      {"_LN", reinterpret_cast<uintptr_t>(_LN)},
      {"Ln", reinterpret_cast<uintptr_t>(_LN)},
      {"_FLDCW", reinterpret_cast<uintptr_t>(_FLDCW)},
      {"Fldcw", reinterpret_cast<uintptr_t>(_FLDCW)},
      {"_FSTCW", reinterpret_cast<uintptr_t>(_FSTCW)},
      {"Fstcw", reinterpret_cast<uintptr_t>(_FSTCW)},
      {"_FSTSW", reinterpret_cast<uintptr_t>(_FSTSW)},
      {"Fstsw", reinterpret_cast<uintptr_t>(_FSTSW)},
      {"_FCLEX", reinterpret_cast<uintptr_t>(_FCLEX)},
      {"Fclex", reinterpret_cast<uintptr_t>(_FCLEX)},
      {"SignI64", reinterpret_cast<uintptr_t>(SignI64HC)},
      {"RandI16", reinterpret_cast<uintptr_t>(RandI16HC)},
      {"RandU16", reinterpret_cast<uintptr_t>(RandU16HC)},
      {"RandI32", reinterpret_cast<uintptr_t>(RandI32HC)},
      {"RandU32", reinterpret_cast<uintptr_t>(RandU32HC)},
      {"RandI64", reinterpret_cast<uintptr_t>(RandI64HC)},
      {"RandU64", reinterpret_cast<uintptr_t>(RandU64HC)},
      {"Rand", reinterpret_cast<uintptr_t>(RandHC)},
      {"Seed", reinterpret_cast<uintptr_t>(SeedHC)},
      {"IsPixCovered0", reinterpret_cast<uintptr_t>(IsPixCovered0HC)},
      {"GrPlot0", reinterpret_cast<uintptr_t>(GrPlot0HC)},
      {"GrPeek0", reinterpret_cast<uintptr_t>(GrPeek0HC)},
      {"GrBlot", reinterpret_cast<uintptr_t>(GrBlotHC)},
      {"GrRect", reinterpret_cast<uintptr_t>(GrRectHC)},
      {"GrRectB", reinterpret_cast<uintptr_t>(GrRectBHC)},
      {"GrClamp", reinterpret_cast<uintptr_t>(GrClampHC)},
      {"GrPlot", reinterpret_cast<uintptr_t>(GrPlotHC)},
      {"GrFillCircle", reinterpret_cast<uintptr_t>(GrFillCircleHC)},
      {"GrPlot3B", reinterpret_cast<uintptr_t>(GrPlot3BHC)},
      {"GrPlot3", reinterpret_cast<uintptr_t>(GrPlot3HC)},
      {"SpriteSize", reinterpret_cast<uintptr_t>(SpriteSizeHC)},
      {"DC2Sprite", reinterpret_cast<uintptr_t>(DC2SpriteHC)},
      {"DCExt", reinterpret_cast<uintptr_t>(DCExtHC)},
      {"DCDiff", reinterpret_cast<uintptr_t>(DCDiffHC)},
      {"DocGR", reinterpret_cast<uintptr_t>(DocGRHC)},
      {"Sprite3", reinterpret_cast<uintptr_t>(Sprite3HC)},
      {"Sprite3B", reinterpret_cast<uintptr_t>(Sprite3BHC)},
      {"Sprite3Mat4x4B", reinterpret_cast<uintptr_t>(Sprite3Mat4x4BHC)},
      {"Sprite3XB", reinterpret_cast<uintptr_t>(Sprite3XBHC)},
      {"Sprite3YB", reinterpret_cast<uintptr_t>(Sprite3YBHC)},
      {"Sprite3ZB", reinterpret_cast<uintptr_t>(Sprite3ZBHC)},
      {"SpriteExtents", reinterpret_cast<uintptr_t>(SpriteExtentsHC)},
      {"Sprite2DC", reinterpret_cast<uintptr_t>(Sprite2DCHC)},
      {"SpriteInterpolate", reinterpret_cast<uintptr_t>(SpriteInterpolateHC)},
      {"SpriteElemSize", reinterpret_cast<uintptr_t>(SpriteElemSizeHC)},
      {"SpriteElem2Summary", reinterpret_cast<uintptr_t>(SpriteElem2SummaryHC)},
      {"Sprite2Code", reinterpret_cast<uintptr_t>(Sprite2CodeHC)},
      {"GrBlot3", reinterpret_cast<uintptr_t>(GrBlot3HC)},
      {"__unholyos_holyc.GrBlot3Guest", reinterpret_cast<uintptr_t>(GrBlot3GuestHC)},
      {"GrBitMap4ToBitMap8", reinterpret_cast<uintptr_t>(GrBitMap4ToBitMap8HC)},
      {"GrHLine", reinterpret_cast<uintptr_t>(GrHLineHC)},
      {"GrVLine", reinterpret_cast<uintptr_t>(GrVLineHC)},
      {"GrFillTri0", reinterpret_cast<uintptr_t>(GrFillTri0HC)},
      {"GrFillPoly3", reinterpret_cast<uintptr_t>(GrFillPoly3HC)},
      {"Gr3Mesh", reinterpret_cast<uintptr_t>(Gr3MeshHC)},
      {"GrRect3", reinterpret_cast<uintptr_t>(GrRect3HC)},
      {"GrBorder", reinterpret_cast<uintptr_t>(GrBorderHC)},
      {"GrArrow3", reinterpret_cast<uintptr_t>(GrArrow3HC)},
      {"GrPutChar", reinterpret_cast<uintptr_t>(GrPutCharHC)},
      {"GrPrint", reinterpret_cast<uintptr_t>(GrPrintHC)},
      {"GrVPrint", reinterpret_cast<uintptr_t>(GrVPrintHC)},
      {"GrPutChar3", reinterpret_cast<uintptr_t>(GrPutChar3HC)},
      {"GrPrint3", reinterpret_cast<uintptr_t>(GrPrint3HC)},
      {"GrVPrint3", reinterpret_cast<uintptr_t>(GrVPrint3HC)},
      {"GrTextBox3", reinterpret_cast<uintptr_t>(GrTextBox3HC)},
      {"GrTextDiamond3", reinterpret_cast<uintptr_t>(GrTextDiamond3HC)},
      {"PressAKey", reinterpret_cast<uintptr_t>(PressAKeyHC)},
      {"DCSymmetry3Set", reinterpret_cast<uintptr_t>(DCSymmetry3SetHC)},
      {"DCReflect", reinterpret_cast<uintptr_t>(DCReflectHC)},
      {"DocSprite", reinterpret_cast<uintptr_t>(DocSpriteHC)},
      {"Sprite", reinterpret_cast<uintptr_t>(SpriteHC)},
      {"GrPeek", reinterpret_cast<uintptr_t>(GrPeekHC)},
      {"GrFloodFill", reinterpret_cast<uintptr_t>(GrFloodFillHC)},
      {"__unholyos_holyc.GrFloodFillGuest", reinterpret_cast<uintptr_t>(GrFloodFillGuestHC)},
      {"GrFloodFill3", reinterpret_cast<uintptr_t>(GrFloodFill3HC)},
      {"GrLine", reinterpret_cast<uintptr_t>(GrLineHC)},
      {"__unholyos_holyc.GrLineGuest", reinterpret_cast<uintptr_t>(GrLineGuestHC)},
      {"GrLine3", reinterpret_cast<uintptr_t>(GrLine3HC)},
      {"Circle", reinterpret_cast<uintptr_t>(CircleHC)},
      {"Ellipse", reinterpret_cast<uintptr_t>(EllipseHC)},
      {"GrCircle", reinterpret_cast<uintptr_t>(GrCircleHC)},
      {"GrEllipse", reinterpret_cast<uintptr_t>(GrEllipseHC)},
      {"GrCircle3", reinterpret_cast<uintptr_t>(GrCircle3HC)},
      {"GrEllipse3", reinterpret_cast<uintptr_t>(GrEllipse3HC)},
      {"Arg", reinterpret_cast<uintptr_t>(ArgHC)},
      {"_ARG", reinterpret_cast<uintptr_t>(ArgHC)},
#define D3_EXPORT(name, label)                                                  \
      {#name, reinterpret_cast<uintptr_t>(label)},                               \
      {#label, reinterpret_cast<uintptr_t>(label)},
      D3_EXPORT(D3Norm, _D3_NORM)
      D3_EXPORT(D3NormSqr, _D3_NORM_SQR)
      D3_EXPORT(D3Dist, _D3_DIST)
      D3_EXPORT(D3DistSqr, _D3_DIST_SQR)
      D3_EXPORT(D3Cross, _D3_CROSS)
      D3_EXPORT(D3Dot, _D3_DOT)
      D3_EXPORT(D3Add, _D3_ADD)
      D3_EXPORT(D3Sub, _D3_SUB)
      D3_EXPORT(D3Mul, _D3_MUL)
      D3_EXPORT(D3Div, _D3_DIV)
      D3_EXPORT(D3Zero, _D3_ZERO)
      D3_EXPORT(D3Copy, _D3_COPY)
      D3_EXPORT(D3Equ, _D3_EQU)
      D3_EXPORT(D3AddEqu, _D3_ADD_EQU)
      D3_EXPORT(D3SubEqu, _D3_SUB_EQU)
      D3_EXPORT(D3MulEqu, _D3_MUL_EQU)
      D3_EXPORT(D3DivEqu, _D3_DIV_EQU)
      D3_EXPORT(D3Unit, _D3_UNIT)
#undef D3_EXPORT
      {"Line", reinterpret_cast<uintptr_t>(LineHC)},
      {"RegPoly", reinterpret_cast<uintptr_t>(RegPolyHC)},
      {"GrRegPoly", reinterpret_cast<uintptr_t>(GrRegPolyHC)},
      {"GrRegPoly3", reinterpret_cast<uintptr_t>(GrRegPoly3HC)},
      {"Bezier2", reinterpret_cast<uintptr_t>(Bezier2HC)},
      {"BSpline2", reinterpret_cast<uintptr_t>(BSpline2HC)},
      {"Gr2Bezier", reinterpret_cast<uintptr_t>(Gr2BezierHC)},
      {"Gr2Bezier3", reinterpret_cast<uintptr_t>(Gr2Bezier3HC)},
      {"Gr2BSpline", reinterpret_cast<uintptr_t>(Gr2BSplineHC)},
      {"Gr2BSpline3", reinterpret_cast<uintptr_t>(Gr2BSpline3HC)},
      {"Bezier3", reinterpret_cast<uintptr_t>(Bezier3HC)},
      {"BSpline3", reinterpret_cast<uintptr_t>(BSpline3HC)},
      {"Gr3Bezier", reinterpret_cast<uintptr_t>(Gr3BezierHC)},
      {"Gr3Bezier3", reinterpret_cast<uintptr_t>(Gr3Bezier3HC)},
      {"Gr3BSpline", reinterpret_cast<uintptr_t>(Gr3BSplineHC)},
      {"Gr3BSpline3", reinterpret_cast<uintptr_t>(Gr3BSpline3HC)},
      {"D3I32Dist", reinterpret_cast<uintptr_t>(D3I32DistHC)},
      {"D3I32DistSqr", reinterpret_cast<uintptr_t>(D3I32DistSqrHC)},
      {"D3I32NormSqr", reinterpret_cast<uintptr_t>(D3I32NormSqrHC)},
      {"DCThickScale", reinterpret_cast<uintptr_t>(DCThickScaleHC)},
      {"ClipLine", reinterpret_cast<uintptr_t>(ClipLineHC)},
      {"Mat4x4MulXYZ", reinterpret_cast<uintptr_t>(Mat4x4MulXYZHC)},
      {"D3I32Norm", reinterpret_cast<uintptr_t>(D3I32NormHC)},
      {"DCTransform", reinterpret_cast<uintptr_t>(DCTransformHC)},
      {"Mat4x4IdentEqu", reinterpret_cast<uintptr_t>(Mat4x4IdentEquHC)},
      {"Mat4x4IdentNew", reinterpret_cast<uintptr_t>(Mat4x4IdentNewHC)},
      {"Mat4x4NormSqr65536", reinterpret_cast<uintptr_t>(Mat4x4NormSqr65536HC)},
      {"DCMat4x4Set", reinterpret_cast<uintptr_t>(DCMat4x4SetHC)},
      {"DCLighting", reinterpret_cast<uintptr_t>(DCLightingHC)},
      {"DCFill", reinterpret_cast<uintptr_t>(DCFillHC)},
      {"DCClear", reinterpret_cast<uintptr_t>(DCClearHC)},
      {"DCRst", reinterpret_cast<uintptr_t>(DCRstHC)},
      {"DCExtentsInit", reinterpret_cast<uintptr_t>(DCExtentsInitHC)},
      {"DCAlias", reinterpret_cast<uintptr_t>(DCAliasHC)},
      {"DCNew", reinterpret_cast<uintptr_t>(DCNewHC)},
      {"DCDel", reinterpret_cast<uintptr_t>(DCDelHC)},
      {"DCSize", reinterpret_cast<uintptr_t>(DCSizeHC)},
      {"DCDepthBufRst", reinterpret_cast<uintptr_t>(DCDepthBufRstHC)},
      {"DCDepthBufAlloc", reinterpret_cast<uintptr_t>(DCDepthBufAllocHC)},
      {"DCCopy", reinterpret_cast<uintptr_t>(DCCopyHC)},
      {"DCMono", reinterpret_cast<uintptr_t>(DCMonoHC)},
      {"DCColorChg", reinterpret_cast<uintptr_t>(DCColorChgHC)},
      {"DCSave", reinterpret_cast<uintptr_t>(DCSaveHC)},
      {"DCLoad", reinterpret_cast<uintptr_t>(DCLoadHC)},
      {"GRWrite", reinterpret_cast<uintptr_t>(GRWriteHC)},
      {"GRRead", reinterpret_cast<uintptr_t>(GRReadHC)},
      {"DCScrnCapture", reinterpret_cast<uintptr_t>(DCScrnCaptureHC)},
      {"GRScrnCaptureRead", reinterpret_cast<uintptr_t>(GRScrnCaptureReadHC)},
      {"GRScrnCaptureWrite", reinterpret_cast<uintptr_t>(GRScrnCaptureWriteHC)},
      {"Mat4x4Equ", reinterpret_cast<uintptr_t>(Mat4x4EquHC)},
      {"Mat4x4MulMat4x4Equ", reinterpret_cast<uintptr_t>(Mat4x4MulMat4x4EquHC)},
      {"Mat4x4MulMat4x4New", reinterpret_cast<uintptr_t>(Mat4x4MulMat4x4NewHC)},
      {"Mat4x4RotX", reinterpret_cast<uintptr_t>(Mat4x4RotXHC)},
      {"Mat4x4RotY", reinterpret_cast<uintptr_t>(Mat4x4RotYHC)},
      {"Mat4x4RotZ", reinterpret_cast<uintptr_t>(Mat4x4RotZHC)},
      {"Mat4x4Scale", reinterpret_cast<uintptr_t>(Mat4x4ScaleHC)},
      {"Mat4x4TranslationEqu", reinterpret_cast<uintptr_t>(Mat4x4TranslationEquHC)},
      {"Mat4x4TranslationAdd", reinterpret_cast<uintptr_t>(Mat4x4TranslationAddHC)},
      {"DCSymmetrySet", reinterpret_cast<uintptr_t>(DCSymmetrySetHC)},
      {"Refresh", reinterpret_cast<uintptr_t>(RefreshHC)},
      {"Mat4x4New", reinterpret_cast<uintptr_t>(Mat4x4NewHC)},
      {"PutKey", reinterpret_cast<uintptr_t>(PutKeyHC)},
      {"KeyDescSet", reinterpret_cast<uintptr_t>(KeyDescSetHC)},
      {"KeyDevAdd", reinterpret_cast<uintptr_t>(KeyDevAddHC)},
      {"KeyDevRem", reinterpret_cast<uintptr_t>(KeyDevRemHC)},
      {"CtrlAltCBSet", reinterpret_cast<uintptr_t>(CtrlAltCBSetHC)},
      {"CtrlAltZ", reinterpret_cast<uintptr_t>(CtrlAltZHC)},
      {"Scrn2Clip", reinterpret_cast<uintptr_t>(Scrn2ClipHC)},
      {"CtrlAltS", reinterpret_cast<uintptr_t>(CtrlAltSHC)},
      {"ScanChar", reinterpret_cast<uintptr_t>(ScanCharHC)},
      {"ScanKey", reinterpret_cast<uintptr_t>(ScanKeyHC)},
      {"GetKey", reinterpret_cast<uintptr_t>(GetKeyHC)},
      {"GetStr", reinterpret_cast<uintptr_t>(GetStrHC)},
      {"GetI64", reinterpret_cast<uintptr_t>(GetI64HC)},
      {"GetF64", reinterpret_cast<uintptr_t>(GetF64HC)},
      {"GetDate", reinterpret_cast<uintptr_t>(GetDateHC)},
      {"GetS", reinterpret_cast<uintptr_t>(GetSHC)},
      {"GetChar", reinterpret_cast<uintptr_t>(GetCharHC)},
      {"Ona2Freq", reinterpret_cast<uintptr_t>(Ona2FreqHC)},
      {"LowPass1", reinterpret_cast<uintptr_t>(LowPass1HC)},
      {"ODENew", reinterpret_cast<uintptr_t>(ODENewHC)},
      {"ODEPause", reinterpret_cast<uintptr_t>(ODEPauseHC)},
      {"ODEDel", reinterpret_cast<uintptr_t>(ODEDelHC)},
      {"ODESize", reinterpret_cast<uintptr_t>(ODESizeHC)},
      {"ODERenum", reinterpret_cast<uintptr_t>(ODERenumHC)},
      {"MassFind", reinterpret_cast<uintptr_t>(MassFindHC)},
      {"SpringFind", reinterpret_cast<uintptr_t>(SpringFindHC)},
      {"MassOrSpringFind", reinterpret_cast<uintptr_t>(MassOrSpringFindHC)},
      {"MassFindNum", reinterpret_cast<uintptr_t>(MassFindNumHC)},
      {"ODERstInactive", reinterpret_cast<uintptr_t>(ODERstInactiveHC)},
      {"ODECallDerivative", reinterpret_cast<uintptr_t>(ODECallDerivativeHC)},
      {"ODEOneStep", reinterpret_cast<uintptr_t>(ODEOneStepHC)},
      {"ODERK4OneStep", reinterpret_cast<uintptr_t>(ODERK4OneStepHC)},
      {"ODERK5OneStep", reinterpret_cast<uintptr_t>(ODERK5OneStepHC)},
      {"ODEsUpdate", reinterpret_cast<uintptr_t>(ODEsUpdateHC)},
      {"ode_alloced_factor_ptr", reinterpret_cast<uintptr_t>(&ode_alloced_factor_ptr)},
      {"Freq2Ona", reinterpret_cast<uintptr_t>(Freq2OnaHC)},
      {"Snd", reinterpret_cast<uintptr_t>(SndHC)},
      {"ScrnCast", reinterpret_cast<uintptr_t>(ScrnCastHC)},
      {"GR2MV", reinterpret_cast<uintptr_t>(GR2MVHC)},
      {"SndShift", reinterpret_cast<uintptr_t>(SndShiftHC)},
      {"AUWrite", reinterpret_cast<uintptr_t>(AUWriteHC)},
      {"SndRst", reinterpret_cast<uintptr_t>(SndRstHC)},
      {"SndTaskEndCB", reinterpret_cast<uintptr_t>(SndTaskEndCBHC)},
      {"Saw", reinterpret_cast<uintptr_t>(SawHC)},
      {"FullSaw", reinterpret_cast<uintptr_t>(FullSawHC)},
      {"Caw", reinterpret_cast<uintptr_t>(CawHC)},
      {"FullCaw", reinterpret_cast<uintptr_t>(FullCawHC)},
      {"Tri", reinterpret_cast<uintptr_t>(TriHC)},
      {"FullTri", reinterpret_cast<uintptr_t>(FullTriHC)},
      {"tM", reinterpret_cast<uintptr_t>(tMHC)},
      {"Beat", reinterpret_cast<uintptr_t>(BeatHC)},
      {"MusicSetOctave", reinterpret_cast<uintptr_t>(MusicSetOctaveHC)},
      {"MusicSetMeter", reinterpret_cast<uintptr_t>(MusicSetMeterHC)},
      {"MusicSetNoteLen", reinterpret_cast<uintptr_t>(MusicSetNoteLenHC)},
      {"Note2Ona", reinterpret_cast<uintptr_t>(Note2OnaHC)},
      {"Ona2Note", reinterpret_cast<uintptr_t>(Ona2NoteHC)},
      {"Ona2Octave", reinterpret_cast<uintptr_t>(Ona2OctaveHC)},
      {"SndWaveCtrlNew", reinterpret_cast<uintptr_t>(SndWaveCtrlNewHC)},
      {"SndWaveCtrlDel", reinterpret_cast<uintptr_t>(SndWaveCtrlDelHC)},
      {"SndWaveAddBuf", reinterpret_cast<uintptr_t>(SndWaveAddBufHC)},
      {"SndFileCreate", reinterpret_cast<uintptr_t>(SndFileCreateHC)},
      {"Play", reinterpret_cast<uintptr_t>(PlayHC)},
      {"MusicSettingsRst", reinterpret_cast<uintptr_t>(MusicSettingsRstHC)},
      {"CurSongTask", reinterpret_cast<uintptr_t>(CurSongTaskHC)},
      {"SoundEffectEndTaskCB", reinterpret_cast<uintptr_t>(SoundEffectEndTaskCBHC)},
      {"SoundEffectTask", reinterpret_cast<uintptr_t>(SoundEffectTaskHC)},
      {"Noise", reinterpret_cast<uintptr_t>(NoiseHC)},
      {"Sweep", reinterpret_cast<uintptr_t>(SweepHC)},
      {"Beep", reinterpret_cast<uintptr_t>(BeepHC)},
      {"Mute", reinterpret_cast<uintptr_t>(MuteHC)},
      {"IsMute", reinterpret_cast<uintptr_t>(IsMuteHC)},
      {"Silent", reinterpret_cast<uintptr_t>(SilentHC)},
      {"IsSilent", reinterpret_cast<uintptr_t>(IsSilentHC)},
      {"IsRaw", reinterpret_cast<uintptr_t>(IsRawHC)},
      {"Raw", reinterpret_cast<uintptr_t>(RawHC)},
      {"RawPutChar", reinterpret_cast<uintptr_t>(RawPutCharHC)},
      {"VGAFlush", reinterpret_cast<uintptr_t>(VGAFlushHC)},
      {"SysDbg", reinterpret_cast<uintptr_t>(SysDbgHC)},
      {"IsSysDbg", reinterpret_cast<uintptr_t>(IsSysDbgHC)},
      {"DbgMode", reinterpret_cast<uintptr_t>(DbgModeHC)},
      {"IsDbgMode", reinterpret_cast<uintptr_t>(IsDbgModeHC)},
      {"CPURep", reinterpret_cast<uintptr_t>(CPURepHC)},
      {"PCIRep", reinterpret_cast<uintptr_t>(PCIRepHC)},
      {"MemBIOSRep", reinterpret_cast<uintptr_t>(MemBIOSRepHC)},
      {"MemPageRep", reinterpret_cast<uintptr_t>(MemPageRepHC)},
      {"PutFileLink", reinterpret_cast<uintptr_t>(PutFileLinkHC)},
      {"FunSegFind", reinterpret_cast<uintptr_t>(FunSegFindHC)},
      {"SrcLineNum", reinterpret_cast<uintptr_t>(SrcLineNumHC)},
      {"SrcFileName", reinterpret_cast<uintptr_t>(SrcFileNameHC)},
      {"SrcEdLink", reinterpret_cast<uintptr_t>(SrcEdLinkHC)},
      {"PutSrcLink", reinterpret_cast<uintptr_t>(PutSrcLinkHC)},
      {"E", reinterpret_cast<uintptr_t>(EHC)},
      {"Man", reinterpret_cast<uintptr_t>(ManHC)},
      {"EdLite", reinterpret_cast<uintptr_t>(EdLiteHC)},
      {"EdLiteFileLine", reinterpret_cast<uintptr_t>(EdLiteFileLineHC)},
      {"ToFileLine", reinterpret_cast<uintptr_t>(ToFileLineHC)},
      {"FixSet", reinterpret_cast<uintptr_t>(FixSetHC)},
      {"Fix", reinterpret_cast<uintptr_t>(FixHC)},
      {"AdamErr", reinterpret_cast<uintptr_t>(AdamErrHC)},
      {"AdamLog", reinterpret_cast<uintptr_t>(AdamLogHC)},
      {"DefineLoad", reinterpret_cast<uintptr_t>(DefineLoadHC)},
      {"DefineLstLoad", reinterpret_cast<uintptr_t>(DefineLstLoadHC)},
      {"Define", reinterpret_cast<uintptr_t>(DefineHC)},
      {"DefineSub", reinterpret_cast<uintptr_t>(DefineSubHC)},
      {"DefineCnt", reinterpret_cast<uintptr_t>(DefineCntHC)},
      {"DefineMatch", reinterpret_cast<uintptr_t>(DefineMatchHC)},
      {"DefinePrint", reinterpret_cast<uintptr_t>(DefinePrintHC)},
      {"Color2Str", reinterpret_cast<uintptr_t>(Color2StrHC)},
      {"str2color_lst", reinterpret_cast<uintptr_t>(&str2color_lst)},
      {"Str2ColorU16", reinterpret_cast<uintptr_t>(Str2ColorU16HC)},
      {"Str2ColorU32", reinterpret_cast<uintptr_t>(Str2ColorU32HC)},
      {"WinHorz", reinterpret_cast<uintptr_t>(WinHorzHC)},
      {"WinVert", reinterpret_cast<uintptr_t>(WinVertHC)},
      {"WinRefocus", reinterpret_cast<uintptr_t>(WinRefocusHC)},
      {"WinToTop", reinterpret_cast<uintptr_t>(WinToTopHC)},
      {"WinFocus", reinterpret_cast<uintptr_t>(WinFocusHC)},
      {"WinTileHorz", reinterpret_cast<uintptr_t>(WinTileHorzHC)},
      {"WinTileVert", reinterpret_cast<uintptr_t>(WinTileVertHC)},
      {"WinMax", reinterpret_cast<uintptr_t>(WinMaxHC)},
      {"WinGrid", reinterpret_cast<uintptr_t>(WinGridHC)},
      {"WinBorder", reinterpret_cast<uintptr_t>(WinBorderHC)},
      {"WinScrollNull", reinterpret_cast<uintptr_t>(WinScrollNullHC)},
      {"WinScrollRestore", reinterpret_cast<uintptr_t>(WinScrollRestoreHC)},
      {"CtrlFindUnique", reinterpret_cast<uintptr_t>(CtrlFindUniqueHC)},
      {"CtrlInside", reinterpret_cast<uintptr_t>(CtrlInsideHC)},
      {"WinScrollsInit", reinterpret_cast<uintptr_t>(WinScrollsInitHC)},
      {"ViewAnglesNew", reinterpret_cast<uintptr_t>(ViewAnglesNewHC)},
      {"ViewAnglesDel", reinterpret_cast<uintptr_t>(ViewAnglesDelHC)},
      {"CtrlBttnNew", reinterpret_cast<uintptr_t>(CtrlBttnNewHC)},
      {"CtrlBttnDel", reinterpret_cast<uintptr_t>(CtrlBttnDelHC)},
      {"AutoComplete", reinterpret_cast<uintptr_t>(AutoCompleteHC)},
      {"ACInit", reinterpret_cast<uintptr_t>(ACInitHC)},
      {"ACDictGen", reinterpret_cast<uintptr_t>(ACDictGenHC)},
      {"ACDWordsLoad", reinterpret_cast<uintptr_t>(ACDWordsLoadHC)},
      {"ACDWordPtAt", reinterpret_cast<uintptr_t>(ACDWordPtAtHC)},
      {"ACDDefGet", reinterpret_cast<uintptr_t>(ACDDefGetHC)},
      {"ACDDefsGet", reinterpret_cast<uintptr_t>(ACDDefsGetHC)},
      {"ACDDefsPut", reinterpret_cast<uintptr_t>(ACDDefsPutHC)},
      {"ACDPopUpDef", reinterpret_cast<uintptr_t>(ACDPopUpDefHC)},
      {"MenuSubEntryFind", reinterpret_cast<uintptr_t>(MenuSubEntryFindHC)},
      {"MenuEntryFind", reinterpret_cast<uintptr_t>(MenuEntryFindHC)},
      {"MenuNew", reinterpret_cast<uintptr_t>(MenuNewHC)},
      {"MenuFile", reinterpret_cast<uintptr_t>(MenuFileHC)},
      {"MenuDel", reinterpret_cast<uintptr_t>(MenuDelHC)},
      {"MenuPush", reinterpret_cast<uintptr_t>(MenuPushHC)},
      {"MenuFilePush", reinterpret_cast<uintptr_t>(MenuFilePushHC)},
      {"MenuPop", reinterpret_cast<uintptr_t>(MenuPopHC)},
      {"Char2KeyName", reinterpret_cast<uintptr_t>(Char2KeyNameHC)},
      {"ScanCode2KeyName", reinterpret_cast<uintptr_t>(ScanCode2KeyNameHC)},
      {"sys_cur_submenu_entry", reinterpret_cast<uintptr_t>(&sys_cur_submenu_entry)},
      {"SettingsPush", reinterpret_cast<uintptr_t>(SettingsPushHC)},
      {"SettingsPop", reinterpret_cast<uintptr_t>(SettingsPopHC)},
      {"HostChgDsk", reinterpret_cast<uintptr_t>(HostChgDskHC)},
      {"WinZBufUpdate", reinterpret_cast<uintptr_t>(WinZBufUpdateHC)},
      {"TextChar", reinterpret_cast<uintptr_t>(TextCharHC)},
      {"_TEXT_CHAR", reinterpret_cast<uintptr_t>(TextCharHC)},
      {"TextLenStr", reinterpret_cast<uintptr_t>(TextLenStrHC)},
      {"_TEXT_LEN_STR", reinterpret_cast<uintptr_t>(TextLenStrHC)},
      {"TextLenAttrStr", reinterpret_cast<uintptr_t>(TextLenAttrStrHC)},
      {"_TEXT_LEN_ATTR_STR", reinterpret_cast<uintptr_t>(TextLenAttrStrHC)},
      {"TextLenAttr", reinterpret_cast<uintptr_t>(TextLenAttrHC)},
      {"_TEXT_LEN_ATTR", reinterpret_cast<uintptr_t>(TextLenAttrHC)},
      {"TextPrint", reinterpret_cast<uintptr_t>(TextPrintHC)},
      {"TextRect", reinterpret_cast<uintptr_t>(TextRectHC)},
      {"TextBorder", reinterpret_cast<uintptr_t>(TextBorderHC)},
      {"DocPut", reinterpret_cast<uintptr_t>(DocPutHC)},
      {"DocDisplay", reinterpret_cast<uintptr_t>(DocDisplayHC)},
      {"DocBorder", reinterpret_cast<uintptr_t>(DocBorderHC)},
      {"DocRecalc", reinterpret_cast<uintptr_t>(DocRecalcHC)},
      {"DocPutKey", reinterpret_cast<uintptr_t>(DocPutKeyHC)},
      {"DocBorderNew", reinterpret_cast<uintptr_t>(DocBorderNewHC)},
      {"DocTermNew", reinterpret_cast<uintptr_t>(DocTermNewHC)},
      {"DocGetKey", reinterpret_cast<uintptr_t>(DocGetKeyHC)},
      {"DocScanLine", reinterpret_cast<uintptr_t>(DocScanLineHC)},
      {"DocLock", reinterpret_cast<uintptr_t>(DocLockHC)},
      {"DocUnlock", reinterpret_cast<uintptr_t>(DocUnlockHC)},
      {"DocEntryRun", reinterpret_cast<uintptr_t>(DocEntryRunHC)},
      {"DocTop", reinterpret_cast<uintptr_t>(DocTopHC)},
      {"DocBottom", reinterpret_cast<uintptr_t>(DocBottomHC)},
      {"DocCenter", reinterpret_cast<uintptr_t>(DocCenterHC)},
      {"DocCollapse", reinterpret_cast<uintptr_t>(DocCollapseHC)},
      {"DocClear", reinterpret_cast<uintptr_t>(DocClearHC)},
      {"DocCursor", reinterpret_cast<uintptr_t>(DocCursorHC)},
      {"DocHighlight", reinterpret_cast<uintptr_t>(DocHighlightHC)},
      {"DocHighlightCursor", reinterpret_cast<uintptr_t>(DocHighlightCursorHC)},
      {"DocScroll", reinterpret_cast<uintptr_t>(DocScrollHC)},
      {"Now", reinterpret_cast<uintptr_t>(NowHC)},
      {"NowDateTimeStruct", reinterpret_cast<uintptr_t>(NowDateTimeStructHC)},
      {"Bcd2Bin", reinterpret_cast<uintptr_t>(Bcd2BinHC)},
      {"Struct2Date", reinterpret_cast<uintptr_t>(Struct2DateHC)},
      {"Date2Struct", reinterpret_cast<uintptr_t>(Date2StructHC)},
      {"MPrintDate", reinterpret_cast<uintptr_t>(MPrintDateHC)},
      {"MPrintTime", reinterpret_cast<uintptr_t>(MPrintTimeHC)},
      {"YearStartDate", reinterpret_cast<uintptr_t>(YearStartDateHC)},
      {"DayOfWeek", reinterpret_cast<uintptr_t>(DayOfWeekHC)},
      {"FirstDayOfMon", reinterpret_cast<uintptr_t>(FirstDayOfMonHC)},
      {"LastDayOfMon", reinterpret_cast<uintptr_t>(LastDayOfMonHC)},
      {"FirstDayOfYear", reinterpret_cast<uintptr_t>(FirstDayOfYearHC)},
      {"LastDayOfYear", reinterpret_cast<uintptr_t>(LastDayOfYearHC)},
      {"DocNew", reinterpret_cast<uintptr_t>(DocNewHC)},
      {"DocRst", reinterpret_cast<uintptr_t>(DocRstHC)},
      {"DocDel", reinterpret_cast<uintptr_t>(DocDelHC)},
      {"DocLoad", reinterpret_cast<uintptr_t>(DocLoadHC)},
      {"DocSize", reinterpret_cast<uintptr_t>(DocSizeHC)},
      {"DocEntrySize", reinterpret_cast<uintptr_t>(DocEntrySizeHC)},
      {"DocSave", reinterpret_cast<uintptr_t>(DocSaveHC)},
      {"DocWrite", reinterpret_cast<uintptr_t>(DocWriteHC)},
      {"DocRead", reinterpret_cast<uintptr_t>(DocReadHC)},
      {"CursorRem", reinterpret_cast<uintptr_t>(CursorRemHC)},
      {"Collapse", reinterpret_cast<uintptr_t>(CollapseHC)},
      {"DocOpt", reinterpret_cast<uintptr_t>(DocOptHC)},
      {"Sort", reinterpret_cast<uintptr_t>(SortHC)},
      {"Words", reinterpret_cast<uintptr_t>(WordsHC)},
      {"LongLines", reinterpret_cast<uintptr_t>(LongLinesHC)},
      {"SU", reinterpret_cast<uintptr_t>(SUHC)},
      {"S2T", reinterpret_cast<uintptr_t>(S2THC)},
      {"Diff", reinterpret_cast<uintptr_t>(DiffHC)},
      {"ZipRep", reinterpret_cast<uintptr_t>(ZipRepHC)},
      {"Merge", reinterpret_cast<uintptr_t>(MergeHC)},
      {"NewFiles", reinterpret_cast<uintptr_t>(NewFilesHC)},
      {"BMP4To", reinterpret_cast<uintptr_t>(BMP4ToHC)},
      {"BMPRLE4To", reinterpret_cast<uintptr_t>(BMPRLE4ToHC)},
      {"BMP24To", reinterpret_cast<uintptr_t>(BMP24ToHC)},
      {"BMPWrite", reinterpret_cast<uintptr_t>(BMPWriteHC)},
      {"BMPRead", reinterpret_cast<uintptr_t>(BMPReadHC)},
      {"DocBMP", reinterpret_cast<uintptr_t>(DocBMPHC)},
      {"BMPScrnCapture", reinterpret_cast<uintptr_t>(BMPScrnCaptureHC)},
      {"GR2BMPLst", reinterpret_cast<uintptr_t>(GR2BMPLstHC)},
      {"DocCut", reinterpret_cast<uintptr_t>(DocCutHC)},
      {"DocCopy", reinterpret_cast<uintptr_t>(DocCopyHC)},
      {"DocInsDoc", reinterpret_cast<uintptr_t>(DocInsDocHC)},
      {"ClipDel", reinterpret_cast<uintptr_t>(ClipDelHC)},
      {"ClipCopy", reinterpret_cast<uintptr_t>(ClipCopyHC)},
      {"ClipCut", reinterpret_cast<uintptr_t>(ClipCutHC)},
      {"ClipPaste", reinterpret_cast<uintptr_t>(ClipPasteHC)},
      {"EdLineUp", reinterpret_cast<uintptr_t>(EdLineUpHC)},
      {"EdLineDown", reinterpret_cast<uintptr_t>(EdLineDownHC)},
      {"SysMacroStripKey", reinterpret_cast<uintptr_t>(SysMacroStripKeyHC)},
      {"SysMacro2Str", reinterpret_cast<uintptr_t>(SysMacro2StrHC)},
      {"PlaySysMacro", reinterpret_cast<uintptr_t>(PlaySysMacroHC)},
      {"EdInsCapturedMacro", reinterpret_cast<uintptr_t>(EdInsCapturedMacroHC)},
      {"PopUpMacroMenu", reinterpret_cast<uintptr_t>(PopUpMacroMenuHC)},
      {"MacroTask", reinterpret_cast<uintptr_t>(MacroTaskHC)},
      {"EdMacroUtil", reinterpret_cast<uintptr_t>(EdMacroUtilHC)},
      {"DocTreeFind", reinterpret_cast<uintptr_t>(DocTreeFindHC)},
      {"DocTreeFFind", reinterpret_cast<uintptr_t>(DocTreeFFindHC)},
      {"DocTreeMake", reinterpret_cast<uintptr_t>(DocTreeMakeHC)},
      {"DocTreeWrite", reinterpret_cast<uintptr_t>(DocTreeWriteHC)},
      {"DocTreeAppend", reinterpret_cast<uintptr_t>(DocTreeAppendHC)},
      {"DocTreeFWrite", reinterpret_cast<uintptr_t>(DocTreeFWriteHC)},
      {"DocTreeFAppend", reinterpret_cast<uintptr_t>(DocTreeFAppendHC)},
      {"DocTreeWriteJoin", reinterpret_cast<uintptr_t>(DocTreeWriteJoinHC)},
      {"DocTreeAppendJoin", reinterpret_cast<uintptr_t>(DocTreeAppendJoinHC)},
      {"ExeDoc", reinterpret_cast<uintptr_t>(ExeDocHC)},
      {"DocTreeExe", reinterpret_cast<uintptr_t>(DocTreeExeHC)},
      {"DocTreeFExe", reinterpret_cast<uintptr_t>(DocTreeFExeHC)},
      {"RegDft", reinterpret_cast<uintptr_t>(RegDftHC)},
      {"RegExe", reinterpret_cast<uintptr_t>(RegExeHC)},
      {"RegWrite", reinterpret_cast<uintptr_t>(RegWriteHC)},
      {"RegCnt", reinterpret_cast<uintptr_t>(RegCntHC)},
      {"RegAppend", reinterpret_cast<uintptr_t>(RegAppendHC)},
      {"GodBitsIns", reinterpret_cast<uintptr_t>(GodBitsInsHC)},
      {"GodHexIns", reinterpret_cast<uintptr_t>(GodHexInsHC)},
      {"GodBits", reinterpret_cast<uintptr_t>(GodBitsHC)},
      {"GodInit", reinterpret_cast<uintptr_t>(GodInitHC)},
      {"GodWordStr", reinterpret_cast<uintptr_t>(GodWordStrHC)},
      {"GodWord", reinterpret_cast<uintptr_t>(GodWordHC)},
      {"GodSongStr", reinterpret_cast<uintptr_t>(GodSongStrHC)},
      {"GodSong", reinterpret_cast<uintptr_t>(GodSongHC)},
      {"GodBiblePassage", reinterpret_cast<uintptr_t>(GodBiblePassageHC)},
      {"BibleLine2Verse", reinterpret_cast<uintptr_t>(BibleLine2VerseHC)},
      {"BookLines", reinterpret_cast<uintptr_t>(BookLinesHC)},
      {"BibleVerse", reinterpret_cast<uintptr_t>(BibleVerseHC)},
      {"BibleDoc", reinterpret_cast<uintptr_t>(BibleDocHC)},
      {"BibleView", reinterpret_cast<uintptr_t>(BibleViewHC)},
      {"GodDoodleSprite", reinterpret_cast<uintptr_t>(GodDoodleSpriteHC)},
      {"GodDoodle", reinterpret_cast<uintptr_t>(GodDoodleHC)},
      {"Who", reinterpret_cast<uintptr_t>(WhoHC)},
      {"HashDepthRep", reinterpret_cast<uintptr_t>(HashDepthRepHC)},
      {"DocHelpIdx", reinterpret_cast<uintptr_t>(DocHelpIdxHC)},
      {"PopUpHelpIndex", reinterpret_cast<uintptr_t>(PopUpHelpIndexHC)},
      {"MapFileLoad", reinterpret_cast<uintptr_t>(MapFileLoadHC)},
      {"AOnceFlush", reinterpret_cast<uintptr_t>(AOnceFlushHC)},
      {"OnceFlush", reinterpret_cast<uintptr_t>(OnceFlushHC)},
      {"AOnce", reinterpret_cast<uintptr_t>(AOnceHC)},
      {"Once", reinterpret_cast<uintptr_t>(OnceHC)},
      {"AOnceDrv", reinterpret_cast<uintptr_t>(AOnceDrvHC)},
      {"OnceDrv", reinterpret_cast<uintptr_t>(OnceDrvHC)},
      {"OnceExe", reinterpret_cast<uintptr_t>(OnceExeHC)},
      {"OneTimePopUp", reinterpret_cast<uintptr_t>(OneTimePopUpHC)},
      {"RegOneTimePopUp", reinterpret_cast<uintptr_t>(RegOneTimePopUpHC)},
      {"InsReg", reinterpret_cast<uintptr_t>(InsRegHC)},
      {"InsRereg", reinterpret_cast<uintptr_t>(InsReregHC)},
      {"InsUnreg", reinterpret_cast<uintptr_t>(InsUnregHC)},
      {"BootMHDOldRead", reinterpret_cast<uintptr_t>(BootMHDOldReadHC)},
      {"BootMHDOldWrite", reinterpret_cast<uintptr_t>(BootMHDOldWriteHC)},
      {"BootMHDZero", reinterpret_cast<uintptr_t>(BootMHDZeroHC)},
      {"BootHDInsRecord", reinterpret_cast<uintptr_t>(BootHDInsRecordHC)},
      {"BootMHDIns", reinterpret_cast<uintptr_t>(BootMHDInsHC)},
      {"DocType", reinterpret_cast<uintptr_t>(DocTypeHC)},
      {"Type", reinterpret_cast<uintptr_t>(TypeHC)},
      {"KeyMap", reinterpret_cast<uintptr_t>(KeyMapHC)},
      {"TipOfDay", reinterpret_cast<uintptr_t>(TipOfDayHC)},
      {"DocPrint", reinterpret_cast<uintptr_t>(DocPrintHC)},
      {"Doc2PlainText", reinterpret_cast<uintptr_t>(Doc2PlainTextHC)},
      {"DocBinsValidate", reinterpret_cast<uintptr_t>(DocBinsValidateHC)},
      {"char_bmp_alpha", reinterpret_cast<uintptr_t>(char_bmp_alpha)},
      {"char_bmp_alpha_numeric",
       reinterpret_cast<uintptr_t>(char_bmp_alpha_numeric)},
      {"char_bmp_alpha_numeric_no_at",
       reinterpret_cast<uintptr_t>(char_bmp_alpha_numeric_no_at)},
      {"char_bmp_word", reinterpret_cast<uintptr_t>(char_bmp_word)},
      {"char_bmp_filename", reinterpret_cast<uintptr_t>(char_bmp_filename)},
      {"char_bmp_dec_numeric",
       reinterpret_cast<uintptr_t>(char_bmp_dec_numeric)},
      {"char_bmp_hex_numeric",
       reinterpret_cast<uintptr_t>(char_bmp_hex_numeric)},
      {"char_bmp_white_space",
       reinterpret_cast<uintptr_t>(char_bmp_white_space)},
      {"char_bmp_non_eol_white_space",
       reinterpret_cast<uintptr_t>(char_bmp_non_eol_white_space)},
      {"char_bmp_zero_cr_nl_cursor",
       reinterpret_cast<uintptr_t>(char_bmp_zero_cr_nl_cursor)},
      {"char_bmp_zero_tab_cr_nl_cursor",
       reinterpret_cast<uintptr_t>(char_bmp_zero_tab_cr_nl_cursor)},
      {"char_bmp_zero_tab_cr_nl_cursor_dollar",
       reinterpret_cast<uintptr_t>(char_bmp_zero_tab_cr_nl_cursor_dollar)},
      {"char_bmp_macro", reinterpret_cast<uintptr_t>(char_bmp_macro)},
      {"char_bmp_printable", reinterpret_cast<uintptr_t>(char_bmp_printable)},
      {"char_bmp_displayable",
       reinterpret_cast<uintptr_t>(char_bmp_displayable)},
      {"char_bmp_safe_dollar",
       reinterpret_cast<uintptr_t>(char_bmp_safe_dollar)},
      {"char_bmp_non_eol", reinterpret_cast<uintptr_t>(char_bmp_non_eol)},
  };
  // System V entries used by host-built C++ modules.
[[gnu::used,gnu::section(".kernel_exports")]]
static const CKernelExport native_exports[] asm("kernel_native_exports") {
      {"ACInitCpp", reinterpret_cast<uintptr_t>(ACInitCpp)},
      {"AdamErrCpp", reinterpret_cast<uintptr_t>(AdamErrCpp)},
      {"ATAPIDiscPacketCpp", reinterpret_cast<uintptr_t>(ATAPIDiscPacketCpp)},
      {"ATAPIReadBytes", reinterpret_cast<uintptr_t>(ATAPIReadBytes)},
      {"BlkDevLockTarget", reinterpret_cast<uintptr_t>(BlkDevLockTarget)},
      {"BlkDevLockOwner", reinterpret_cast<uintptr_t>(BlkDevLockOwner)},
      {"BlkDevUnlockOwner", reinterpret_cast<uintptr_t>(BlkDevUnlockOwner)},
      {"BlkDevMediaPinned", reinterpret_cast<uintptr_t>(BlkDevMediaPinned)},
      {"CAlloc", reinterpret_cast<uintptr_t>(CAlloc)},
      {"CmpCall", reinterpret_cast<uintptr_t>(CmpCall)},
      {"Date2Struct", reinterpret_cast<uintptr_t>(Date2Struct)},
      {"DvdPrepareStage1", reinterpret_cast<uintptr_t>(DvdPrepareStage1)},
      {"DefineCpp", reinterpret_cast<uintptr_t>(DefineCpp)},
      {"DirTreeDel2Cpp", reinterpret_cast<uintptr_t>(DirTreeDel2Cpp)},
      {"FOpenCpp", reinterpret_cast<uintptr_t>(FOpenCpp)},
      {"FSizeCpp", reinterpret_cast<uintptr_t>(FSizeCpp)},
      {"FilesFindCpp", reinterpret_cast<uintptr_t>(FilesFindCpp)},
      {"ScanFlagsCpp", reinterpret_cast<uintptr_t>(ScanFlagsCpp)},
      {"StrICmpCpp", reinterpret_cast<uintptr_t>(StrICmpCpp)},
      {"DefineLstLoadCpp",
       reinterpret_cast<uintptr_t>(DefineLstLoadCpp)},
      {"DirCurCpp", reinterpret_cast<uintptr_t>(DirCurCpp)},
      {"DirFileCpp", reinterpret_cast<uintptr_t>(DirFileCpp)},
      {"DirTreeDelCpp", reinterpret_cast<uintptr_t>(DirTreeDelCpp)},
      {"Doc2PlainTextCpp",
       reinterpret_cast<uintptr_t>(Doc2PlainTextCpp)},
      {"DocDelCpp", reinterpret_cast<uintptr_t>(DocDelCpp)},
      {"DocBinFindNum", reinterpret_cast<uintptr_t>(DocBinFindNum)},
      {"DocLoadCpp", reinterpret_cast<uintptr_t>(DocLoadCpp)},
      {"DocNewCpp", reinterpret_cast<uintptr_t>(DocNewCpp)},
      {"DocPrintCpp", reinterpret_cast<uintptr_t>(DocPrintCpp)},
      {"DocReadCpp", reinterpret_cast<uintptr_t>(DocReadCpp)},
      {"DocPutS", reinterpret_cast<uintptr_t>(DocPutS)},
      {"DocSaveCpp", reinterpret_cast<uintptr_t>(DocSaveCpp)},
      {"DocSizeCpp", reinterpret_cast<uintptr_t>(DocSizeCpp)},
      {"ExeCmdLine", reinterpret_cast<uintptr_t>(ExeCmdLine)},
      {"ExtChgCpp", reinterpret_cast<uintptr_t>(ExtChgCpp)},
      {"ExtDftCpp", reinterpret_cast<uintptr_t>(ExtDftCpp)},
      {"F64PowerBits",
       reinterpret_cast<uintptr_t>(F64PowerBits)},
      {"FileNameAbs", reinterpret_cast<uintptr_t>(FileNameAbs)},
      {"FileReadCpp", reinterpret_cast<uintptr_t>(FileReadCpp)},
      {"FileWriteCpp",
       reinterpret_cast<uintptr_t>(FileWriteCpp)},
      {"FileUtilityFlags", reinterpret_cast<uintptr_t>(FileUtilityFlags)},
      {"FixSetCpp", reinterpret_cast<uintptr_t>(FixSetCpp)},
      {"Free", reinterpret_cast<uintptr_t>(Free)},
      {"GetStrCpp", reinterpret_cast<uintptr_t>(GetStrCpp)},
      {"QueVectU8NewCpp", reinterpret_cast<uintptr_t>(QueVectU8NewCpp)},
      {"QueVectU8PutCpp", reinterpret_cast<uintptr_t>(QueVectU8PutCpp)},
      {"DocCenterCpp", reinterpret_cast<uintptr_t>(DocCenterCpp)},
      {"DocGoToLineCpp", reinterpret_cast<uintptr_t>(DocGoToLineCpp)},
      {"DocWriteCpp", reinterpret_cast<uintptr_t>(DocWriteCpp)},
      {"EdCurU8Cpp", reinterpret_cast<uintptr_t>(EdCurU8Cpp)},
      {"EdGoToFunCpp", reinterpret_cast<uintptr_t>(EdGoToFunCpp)},
      {"EdReplaceCpp", reinterpret_cast<uintptr_t>(EdReplaceCpp)},
      {"EdSelAllCpp", reinterpret_cast<uintptr_t>(EdSelAllCpp)},
      {"EdSelFunCpp", reinterpret_cast<uintptr_t>(EdSelFunCpp)},
      {"FileFindCpp", reinterpret_cast<uintptr_t>(FileFindCpp)},
      {"FileNameAbsCpp", reinterpret_cast<uintptr_t>(FileNameAbsCpp)},
      {"GetI64Cpp", reinterpret_cast<uintptr_t>(GetI64Cpp)},
      {"GetMsgCpp", reinterpret_cast<uintptr_t>(GetMsgCpp)},
      {"JobResScanCpp", reinterpret_cast<uintptr_t>(JobResScanCpp)},
      {"PopUpCpp", reinterpret_cast<uintptr_t>(PopUpCpp)},
      {"PopUpMenuCpp", reinterpret_cast<uintptr_t>(PopUpMenuCpp)},
      {"PopUpOkCpp", reinterpret_cast<uintptr_t>(PopUpOkCpp)},
      {"QueVectU8DelCpp", reinterpret_cast<uintptr_t>(QueVectU8DelCpp)},
      {"QueVectU8GetCpp", reinterpret_cast<uintptr_t>(QueVectU8GetCpp)},
      {"RegOneTimePopUpCpp", reinterpret_cast<uintptr_t>(RegOneTimePopUpCpp)},
      {"SleepCpp", reinterpret_cast<uintptr_t>(SleepCpp)},
      {"SettingsPushCpp", reinterpret_cast<uintptr_t>(SettingsPushCpp)},
      {"SettingsPopCpp", reinterpret_cast<uintptr_t>(SettingsPopCpp)},
      {"SndCpp", reinterpret_cast<uintptr_t>(SndCpp)},
      {"SpawnCpp", reinterpret_cast<uintptr_t>(SpawnCpp)},
      {"SrvCmdLineHC", reinterpret_cast<uintptr_t>(SrvCmdLineHC)},
      {"StrNCmpCpp", reinterpret_cast<uintptr_t>(StrNCmpCpp)},
      {"StrCpyCpp", reinterpret_cast<uintptr_t>(StrCpyCpp)},
      {"TaskExeCpp", reinterpret_cast<uintptr_t>(TaskExeCpp)},
      {"JobPost", reinterpret_cast<uintptr_t>(JobPost)},
      {"WinHorzCpp", reinterpret_cast<uintptr_t>(WinHorzCpp)},
      {"WinVertCpp", reinterpret_cast<uintptr_t>(WinVertCpp)},
      {"ToFileLine", reinterpret_cast<uintptr_t>(ToFileLine)},
      {"DocEntryCopy", reinterpret_cast<uintptr_t>(DocEntryCopy)},
      {"DocEntryDel", reinterpret_cast<uintptr_t>(DocEntryDel)},
      {"DocInsEntry", reinterpret_cast<uintptr_t>(DocInsEntry)},
      {"DocBinDel", reinterpret_cast<uintptr_t>(DocBinDel)},
      {"TextCharCpp", reinterpret_cast<uintptr_t>(TextCharCpp)},
      {"DocUpdateTaskDocs", reinterpret_cast<uintptr_t>(DocUpdateTaskDocs)},
      {"DrawCtrlsCpp", reinterpret_cast<uintptr_t>(DrawCtrlsCpp)},
      {"WinCursorPosSetCpp", reinterpret_cast<uintptr_t>(WinCursorPosSetCpp)},
      {"ACDFillin", reinterpret_cast<uintptr_t>(ACDFillin)},
      {"ACDDef", reinterpret_cast<uintptr_t>(ACDDef)},
      {"ACFillIn", reinterpret_cast<uintptr_t>(ACFillIn)},
      {"ACMan", reinterpret_cast<uintptr_t>(ACMan)},
      {"SerialPutS", reinterpret_cast<uintptr_t>(SerialPutS)},
      {"SerialPutHex", reinterpret_cast<uintptr_t>(SerialPutHex)},
      {"SysGetStr2Cpp", reinterpret_cast<uintptr_t>(SysGetStr2Cpp)},
      {"MemTaskHeap", reinterpret_cast<uintptr_t>(MemTaskHeap)},
      {"EdCursorRight", reinterpret_cast<uintptr_t>(EdCursorRight)},
      {"DocCaptureUndo", reinterpret_cast<uintptr_t>(DocCaptureUndo)},
      {"DocEntryInsert", reinterpret_cast<uintptr_t>(DocEntryInsert)},
      {"DocEntryNewTag", reinterpret_cast<uintptr_t>(DocEntryNewTag)},
      {"DocRemSoftNewLines", reinterpret_cast<uintptr_t>(DocRemSoftNewLines)},
      {"DocPutKeyCpp", reinterpret_cast<uintptr_t>(DocPutKeyCpp)},
      {"CallHolyC3", reinterpret_cast<uintptr_t>(CallHolyC3)},
      {"Yield", reinterpret_cast<uintptr_t>(_YIELD)},
      {"DocUndoCntSet", reinterpret_cast<uintptr_t>(DocUndoCntSet)},
      {"DocRst", reinterpret_cast<uintptr_t>(DocRst)},
      {"DocEntryNewBase", reinterpret_cast<uintptr_t>(DocEntryNewBase)},
      {"DocPut", reinterpret_cast<uintptr_t>(DocPut)},
      {"DocLock", reinterpret_cast<uintptr_t>(DocLock)},
      {"KillTask", reinterpret_cast<uintptr_t>(KillTask)},
      {"DocRecalc", reinterpret_cast<uintptr_t>(DocRecalc)},
      {"DocUnlock", reinterpret_cast<uintptr_t>(DocUnlock)},
      {"HashStr", reinterpret_cast<uintptr_t>(_HASH_STR)},
      {"HashBucketFind", reinterpret_cast<uintptr_t>(_HASH_BUCKET_FIND)},
      {"HashBucketFindCpp", reinterpret_cast<uintptr_t>(HashBucketFindCpp)},
      {"HashAddAfter", reinterpret_cast<uintptr_t>(_HASH_ADD_AFTER)},
      {"HashAdd", reinterpret_cast<uintptr_t>(HashAdd)},
      {"HashDel", reinterpret_cast<uintptr_t>(HashDel)},
      {"HashFind", reinterpret_cast<uintptr_t>(HashFind)},
      {"QSortNative", reinterpret_cast<uintptr_t>(QSortNative)},
      {"HashRemove", reinterpret_cast<uintptr_t>(HashRemove)},
      {"HashSingleTableFind",
       reinterpret_cast<uintptr_t>(HashSingleTableFind)},
      {"HashSrcFileSetCpp",
       reinterpret_cast<uintptr_t>(HashSrcFileSetCpp)},
      {"HashTableDelCpp",
       reinterpret_cast<uintptr_t>(HashTableDelCpp)},
      {"HashTableNew",
       reinterpret_cast<uintptr_t>(HashTableNew)},
      {"I64MulF64Bits",
       reinterpret_cast<uintptr_t>(I64MulF64Bits)},
      {"IsRawCpp", reinterpret_cast<uintptr_t>(IsRawCpp)},
      {"RawDrCpp", reinterpret_cast<uintptr_t>(RawDrCpp)},
      {"IsDbgModeCpp", reinterpret_cast<uintptr_t>(IsDbgModeCpp)},
      {"DefineSubCpp", reinterpret_cast<uintptr_t>(DefineSubCpp)},
      {"SrcEdLink", reinterpret_cast<uintptr_t>(SrcEdLink)},
      {"LinkedLstDelCpp",
       reinterpret_cast<uintptr_t>(LinkedLstDelCpp)},
      {"LinkedLstSizeCpp",
       reinterpret_cast<uintptr_t>(LinkedLstSizeCpp)},
      {"LstMatchCpp", reinterpret_cast<uintptr_t>(LstMatchCpp)},
      {"MAlloc", reinterpret_cast<uintptr_t>(MAlloc)},
      {"MSize", reinterpret_cast<uintptr_t>(MSize)},
      {"MSize2", reinterpret_cast<uintptr_t>(MSize2)},
      {"Now", reinterpret_cast<uintptr_t>(Now)},
      {"Str2DateCpp", reinterpret_cast<uintptr_t>(Str2DateCpp)},
      {"DefineLoadCpp", reinterpret_cast<uintptr_t>(DefineLoadCpp)},
      {"Char2KeyNameCpp", reinterpret_cast<uintptr_t>(Char2KeyNameCpp)},
      {"SetKeyDescription", reinterpret_cast<uintptr_t>(SetKeyDescription)},
      {"MStrPrintCpp",
       reinterpret_cast<uintptr_t>(MStrPrintCpp)},
      {"Pow10I64Cpp", reinterpret_cast<uintptr_t>(Pow10I64Cpp)},
      {"PrintCpp", reinterpret_cast<uintptr_t>(PrintCpp)},
      {"PrintErrCpp", reinterpret_cast<uintptr_t>(PrintErrCpp)},
      {"PrintWarnCpp",
       reinterpret_cast<uintptr_t>(PrintWarnCpp)},
      {"PutFileLinkCpp", reinterpret_cast<uintptr_t>(PutFileLinkCpp)},
      {"PutS", reinterpret_cast<uintptr_t>(PutS)},
      {"RaiseHolyC", reinterpret_cast<uintptr_t>(RaiseHolyC)},
      {"RethrowHolyC",
       reinterpret_cast<uintptr_t>(RethrowHolyC)},
      {"StrCmpCpp", reinterpret_cast<uintptr_t>(StrCmpCpp)},
      {"TaskCallerCpp", reinterpret_cast<uintptr_t>(TaskCallerCpp)},
      {"QSortI64Native", reinterpret_cast<uintptr_t>(QSortI64Native)},
      {"CallHolyC1Checked", reinterpret_cast<uintptr_t>(CallHolyC1Checked)},
      {"GrInitStart", reinterpret_cast<uintptr_t>(GrInitStart)},
      {"GrInitPrepare", reinterpret_cast<uintptr_t>(GrInitPrepare)},
      {"GrInitAbort", reinterpret_cast<uintptr_t>(GrInitAbort)},
      {"F64FromI64", reinterpret_cast<uintptr_t>(F64FromI64)},
      {"F64MulBits", reinterpret_cast<uintptr_t>(F64MulBits)},
      {"F64DivBits", reinterpret_cast<uintptr_t>(F64DivBits)},
      {"F64AddBits", reinterpret_cast<uintptr_t>(F64AddBits)},
      {"F64SubBits", reinterpret_cast<uintptr_t>(F64SubBits)},
      {"tSCpp", reinterpret_cast<uintptr_t>(tSCpp)},
      {"RegWriteCpp", reinterpret_cast<uintptr_t>(RegWriteCpp)},
      {"F64CompareBits", reinterpret_cast<uintptr_t>(F64CompareBits)},
      {"F64ToI64", reinterpret_cast<uintptr_t>(F64ToI64)},
      {"Str2ColorU32Cpp", reinterpret_cast<uintptr_t>(Str2ColorU32Cpp)},
      {"PopUpPrintCpp", reinterpret_cast<uintptr_t>(PopUpPrintCpp)},
      {"Sprite2CodeCpp", reinterpret_cast<uintptr_t>(Sprite2CodeCpp)},
      {"SpriteEditorImports", reinterpret_cast<uintptr_t>(SpriteEditorImports)},
      {"SpriteElemSize", reinterpret_cast<uintptr_t>(SpriteElemSize)},
      {"StrNew", reinterpret_cast<uintptr_t>(StrNew)},
      {"StrOccCpp", reinterpret_cast<uintptr_t>(StrOccCpp)},
      {"StrPrintJoin",
       reinterpret_cast<uintptr_t>(StrPrintJoin)},
      {"SysSymImportsResolveCpp",
       reinterpret_cast<uintptr_t>(SysSymImportsResolveCpp)},
      {"AutoCompleteCpp", reinterpret_cast<uintptr_t>(AutoCompleteCpp)},
      {"BibleLine2VerseCpp", reinterpret_cast<uintptr_t>(BibleLine2VerseCpp)},
      {"CdCpp", reinterpret_cast<uintptr_t>(CdCpp)},
      {"ClipDelCpp", reinterpret_cast<uintptr_t>(ClipDelCpp)},
      {"DirCpp", reinterpret_cast<uintptr_t>(DirCpp)},
      {"DocTermNewCpp", reinterpret_cast<uintptr_t>(DocTermNewCpp)},
      {"FindCpp", reinterpret_cast<uintptr_t>(FindCpp)},
      {"FsFileLookup", reinterpret_cast<uintptr_t>(FsFileLookup)},
      {"FsIsDir", reinterpret_cast<uintptr_t>(FsIsDir)},
      {"KbdTypeMaticCpp", reinterpret_cast<uintptr_t>(KbdTypeMaticCpp)},
      {"KeyDevAddCpp", reinterpret_cast<uintptr_t>(KeyDevAddCpp)},
      {"MapFileLoad", reinterpret_cast<uintptr_t>(MapFileLoad)},
      {"PathDrive", reinterpret_cast<uintptr_t>(PathDrive)},
      {"PutKeyCpp", reinterpret_cast<uintptr_t>(PutKeyCpp)},
      {"RandU32Cpp", reinterpret_cast<uintptr_t>(RandU32Cpp)},
      {"GrHLineCpp", reinterpret_cast<uintptr_t>(GrHLineCpp)},
      {"GrVLineCpp", reinterpret_cast<uintptr_t>(GrVLineCpp)},
      {"SilentCpp", reinterpret_cast<uintptr_t>(SilentCpp)},
      {"TaskValidateCpp", reinterpret_cast<uintptr_t>(TaskValidateCpp)},
      {"TaskWaitCpp", reinterpret_cast<uintptr_t>(TaskWaitCpp)},
      {"TypeCpp", reinterpret_cast<uintptr_t>(TypeCpp)},
      {"UserCpp", reinterpret_cast<uintptr_t>(UserCpp)},
      {"WinBorderCpp", reinterpret_cast<uintptr_t>(WinBorderCpp)},
      {"WinMaxCpp", reinterpret_cast<uintptr_t>(WinMaxCpp)},
      {"WinTileHorzCpp", reinterpret_cast<uintptr_t>(WinTileHorzCpp)},
      {"WinTileVertCpp", reinterpret_cast<uintptr_t>(WinTileVertCpp)},
      {"WinToTopCpp", reinterpret_cast<uintptr_t>(WinToTopCpp)},
      {"WinZBufUpdateCpp", reinterpret_cast<uintptr_t>(WinZBufUpdateCpp)},
      {"XTalk", reinterpret_cast<uintptr_t>(XTalk)},
  };
