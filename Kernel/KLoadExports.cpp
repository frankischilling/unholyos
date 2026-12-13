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
#include "../Adam/Opt/Utils/FileBMP.hpp"
#include "../Compiler/CompilerA.hpp"
#include "KExts.hpp"
#include "KernelB.hpp"
#include "../Adam/AMathODE.hpp"

static_assert(offsetof(CTask, hash_table) == 0x3D0 &&
              offsetof(CHash, type) == 16 && offsetof(CHashExport, val) == 64 &&
              HTT_EXPORT_SYS_SYM == 1 && HTT_FUN == 0x40);
static_assert(sizeof(CD3) == 24 && offsetof(CD3, x) == 0 &&
              offsetof(CD3, y) == 8 && offsetof(CD3, z) == 16);

extern CTask *ext_ASCII_task;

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
int64_t DCSizeCpp(CDC *dc);
int64_t DrvUnusedCpp(uint8_t drv_let);
int64_t ODESizeCpp(const CMathODE *ode);
int64_t UnusedStkCpp(const CTask *task, uintptr_t rsp);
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
CHeapCtrl *HeapCtrlInitCpp(CHeapCtrl *, CTask *, CBlkPool *);
CHeapCtrl *MHeapCtrlCpp(const void *);
uint8_t *CallerCpp(const uintptr_t *, int64_t);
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
void DirTreeSerializeSizeHC(), DirTreeSerializeFillHC(), DirTreeSerializeHC(),
    DirTreeUnserialize2HC(), DirTreeUnserializeHC(), FOFlattenHC(), Size1HC(),
    SizeHC(), FileCntHC(), FFHC(), ZipHC(), UnzipHC();
void LineRep1HC(), LineRep2HC(), LineRepHC(), SizeRep1HC(), SizeRep2HC(),
    SizeRepHC();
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
void Core0StartMPHC(), CoreAPSethTaskHC();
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
void GridInitHC(), MsUpdateHC(), MsSetHC(), MsInitHC();
void MsHardSpeedSetHC(), MsHardSetPreHC(), MsHardSetPostHC(), MsHardHndlrHC(),
    MsHardSetHC();
void GrPaletteIndicesSetHC(), GrPaletteColorSetHC(), GrPaletteColorGetHC();
void GrPaletteGetHC(),GrPaletteSetHC(),PaletteSetStdHC();
void GrUpdateTaskODEsHC(),GrUpdateTaskWinHC(),GrUpdateTasksHC();
void GrFixZoomScaleHC(),GrZoomInScrnHC(),GrUpdateTextBGHC(),GrUpdateTextFGHC();
void DCBlotColor8HC(),GrUpdateTextModeTextHC(),GrUpdateVGAGraphicsHC(),GrUpdateScrnHC();
void GrScaleZoomHC(),DrawStdMsHC(),DrawWaitMsHC(),DrawGrabMsHC();
void SignI64HC(),RandI16HC(),RandU16HC(),RandI32HC();
void RandU32HC(),RandI64HC(),RandU64HC(),RandHC();
void SeedHC(),IsPixCovered0HC(),GrPlot0HC(),GrPeek0HC();
void GrBlotHC(),GrRectHC(),GrRectBHC(),GrClampHC();
void DCClipLineHC(), GrPlot1HC(), GrFloodFillRayHC(), GrFillSemiCircleHC();
void GrLinePlot0HC(), GrLinePlotHC(), GrLineFat3HC();
void GrPlotHC(),GrPeekHC(),GrLineHC(),GrLineGuestHC(),ClipLineHC();
void GrFloodFillHC(), GrFloodFill3HC();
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
void SpriteElemSizeHC(),SpriteElem2SummaryHC(),SpriteElem2CodeHC(),Sprite2CodeHC();
void SpriteElemQuedBaseSizeHC(), SpriteTypeMaskHC(), SpriteSelAllHC();
void DC2SpriteHC(),DCExtHC(),DCDiffHC(),DocGRHC();
void GrBlot3HC(),GrBlot3GuestHC(),DCSymmetry3SetHC(),DCReflectHC();
extern uintptr_t gr_flood_fill_source, gr_line_source, gr_blot3_source;
extern uintptr_t gr_blot_source, dc_diff_source;
void GrBitMap4ToBitMap8HC(), GrBitMap1ToBitMap8HC(), GrRayLenMinusHC(),
    GrRayLenHC();
void GrHLineHC(),GrVLineHC(),GrFillTri0HC(),GrFillPoly3HC(),GrRect3HC();
void Gr3MeshHC();
void GrBorderHC(),GrArrow3HC(),GrPutCharHC(),GrPrintHC(),PressAKeyHC();
void GrPutSHC(),GrVPutSHC();
void GrVPrintHC(),GrPutChar3HC(),GrPrint3HC(),GrVPrint3HC();
void GrTextBox3HC(),GrTextDiamond3HC();
void Mat4x4MulXYZHC(), Mat4x4IdentEquHC(), Mat4x4IdentNewHC();
void Mat4x4NormSqr65536HC(), DCMat4x4SetHC(), DCFillHC();
void DCClearHC(),DCRstHC(),DCExtentsInitHC(),DCAliasHC();
void DCNewHC(),DCDelHC(),DCSizeHC(),DCDepthBufRstHC();
void DCDepthBufAllocHC(),DCCopyHC(),DCMonoHC(),DCColorChgHC();
void DCSaveHC(),DCLoadHC(),GRWriteHC(),GRReadHC();
void DCScrnCaptureHC(),GRScrnCaptureReadHC(),GRScrnCaptureWriteHC();
void Mat4x4EquHC(),Mat4x4NewHC(),Mat4x4MulMat4x4EquHC(),Mat4x4MulMat4x4NewHC();
void Mat4x4RotXHC(),Mat4x4RotYHC(),Mat4x4RotZHC(),Mat4x4ScaleHC();
void Mat4x4TranslationEquHC(),Mat4x4TranslationAddHC(),DCSymmetrySetHC();
void RefreshHC(),WinQueIPMsgsHC(),WinCalcIdlesHC();
void WinMgrSleepHC(),WinKeyNavMenuHC();
[[noreturn]] void WinMgrTaskEntry();
void ScanCharHC(),ScanKeyHC(),GetKeyHC(),GetCharHC();
void _HASH_REM_DEL(), SysSymImportsResolveHC(), LoadPass2HC(), LoadHC();
void DocNewHC(), DocRstHC(), DocDelHC(), DocLoadHC(), DocSizeHC(), DocSaveHC(),
    DocWriteHC();
void DocEntrySizeHC();
void DocReadHC(), DocTypeHC(), TypeHC();
void KeyMapKeyMStrPrintHC(),KeyMapKeyPrintHC(),KeyMapCtrlAltFamilyHC();
void KMComparePrepareHC(),KMCompareHC(),KeyMapFamily2HC(),KeyMapFamilyHC();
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
void DrawProgressBarsHC(), DrawWinGridHC(), WinGridHC(), DrawMsHC();
void CtrlAltGHC(),ExtendedASCIIHC(),CtrlAltAHC();
void WinFinalUpdateHC(), WinMsUpdateHC(), WinOnTopWindowsHC();
void WinScrollNullHC(), WinScrollRestoreHC();
void CtrlFindUniqueHC(), CtrlInsideHC(), WinScrollsInitHC();
void DrawCtrlsCpp(CTask *task);
CDoc *WinCursorPosSetCpp(CTask *task,int64_t msx,int64_t msy,bool set_cursor);
void CtrlBttnNewHC(), CtrlBttnDelHC();
void ViewAnglesNewHC(), ViewAnglesDelHC(), D3I32NormHC(), AutoCompleteHC(),
     ACInitHC(), AutoCompleteSizeHC();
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
void ODERstPtrsHC(), ODESetMassesPtrsHC(), ODEState2InternalHC(),
    ODEInternal2StateHC();
void ODECalcSpringsHC(), ODECalcDragHC(), ODEApplyAccelerationLimitHC();
void ODEMPTaskHC(), ODEMPWakeHC(), ODEMPSleepHC(), ODECallMPDerivativeHC(),
    ODECashKarpHC();
void LowPass1HC(),ODENewHC(),ODEPauseHC(),ODEDelHC(),ODESizeHC(),ODERenumHC();
void MassFindHC(),SpringFindHC(),MassOrSpringFindHC(),MassFindNumHC();
void ODERstInactiveHC(),ODEsUpdateHC();
void ODECallDerivativeHC(),ODEOneStepHC(),ODERK4OneStepHC(),ODERK5OneStepHC();
void FindHC(),FileOccHC();
void CursorRemHC(),CollapseHC(),DocOptHC();
void SortHC(),WordsHC(),LongLinesHC(),SUHC(),S2THC();
void DiffHC(),ZipRepHC(),MergeHC(),NewFilesHC();
void BMP4ToHC(),BMPRLE4ToHC(),BMP24ToHC(),BMPWriteHC(),BMPReadHC();
void BMPPaletteNewHC(),BMP24ColorHC();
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

// The packers copy each name into its TOSB export record. Keep the original
// names alongside the discarded ELF descriptions, outside the live payload.
#define KERNEL_EXPORT(name,value) name "\0"
[[gnu::section(".kernel_export_names")]] static constexpr char export_names[]=
#include "KLoadExports.inc"
;
[[gnu::section(".kernel_export_names")]] static constexpr char native_export_names[]=
#include "KLoadNativeExports.inc"
;
#undef KERNEL_EXPORT

consteval const char *KernelExportName(const char *pool,const char *name)
{
  while (*pool) {
    size_t i=0;
    while (pool[i] && pool[i]==name[i]) i++;
    if (!pool[i] && !name[i])
      return pool;
    while (*pool++) {}
  }
  __builtin_unreachable();
}

// The linker keeps these descriptions for MakeBIN and the native source map.
#define KERNEL_EXPORT(name,value) {KernelExportName(export_names,name),value},
[[gnu::used,gnu::section(".kernel_exports")]]
static const CKernelExport exports[] asm("kernel_exports") {
#include "KLoadExports.inc"
};
#undef KERNEL_EXPORT

// System V entries used by host-built C++ modules.
#define KERNEL_EXPORT(name,value) {KernelExportName(native_export_names,name),value},
[[gnu::used,gnu::section(".kernel_exports")]]
static const CKernelExport native_exports[] asm("kernel_native_exports") {
#include "KLoadNativeExports.inc"
};
#undef KERNEL_EXPORT
