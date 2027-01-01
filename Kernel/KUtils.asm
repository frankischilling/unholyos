%include "Kernel/KernelA.inc"

GLOBAL SET_GS_BASE,SET_FS_BASE,_RET,CallModuleMain,CallHolyC0,CallHolyC2
GLOBAL _MEMCPY,_MEMSET,_MEMSET_U16,_MEMSET_U32,_MEMSET_I64,_MEMCMP,_BEQU,_CALL,_CLAMP_I64
GLOBAL _LBEQU
GLOBAL _CALL_IND,_CALLEXTNUM,_CALLEXTSTR,CallExtStr0
GLOBAL CallExtStr2:function (CallExtStr2.end-CallExtStr2)
GLOBAL _REP_IN_U32,_REP_IN_U16,_REP_IN_U8,_REP_OUT_U32,_REP_OUT_U16,_REP_OUT_U8
GLOBAL _CLAMP_U64
GLOBAL _CPUID,_SET_MSR,_SYS_HLT,SysHlt
GLOBAL CPUId:function (CPUId.end-CPUId)
GLOBAL _XCHG_I64,_XCHG_U32,_XCHG_U16,_XCHG_U8
GLOBAL _LXCHG_I64,_LXCHG_U32,_LXCHG_U16,_LXCHG_U8
GLOBAL _BIT_FIELD_OR_U32,_BIT_FIELD_EXT_U32
GLOBAL memcpy:function (memcpy.end-memcpy)
GLOBAL memset:function (memset.end-memset)
GLOBAL MemPageTableHC
GLOBAL HeapCtrlInitHC,HeapCtrlDelHC
GLOBAL StrOccHC,LstSubHC
GLOBAL Spaces2TabsHC,StrUtilHC,StrFirstOccHC,StrFirstRemHC,StrLastOccHC,StrLastRemHC
GLOBAL StrFindHC,WildMatchHC,Tabs2SpacesHC,ScaleIndentHC,MStrUtilHC
GLOBAL Str2I64HC,Str2DateHC,StrScanHC
GLOBAL Str2F64HC
GLOBAL DocMaxHC
GLOBAL DocEdHC,ViewHC,HomeSetHC,ToUpperHC
GLOBAL EdHC,PopUpEdHC,EdLeftClickLinkHC,DocEntryLinkHC
GLOBAL DocCenterHC,DocCollapseHC
GLOBAL GetI64HC,GetF64HC,GetDateHC
EXTERN SYS_HASH_FIND,SYS_HASH_FIND1,_HASH_REM_DEL
GLOBAL HashValHC,HashDelHC,HashTableDelHC,HashSrcFileSetHC,SysSymImportsResolveHC
GLOBAL HashPublicHC
GLOBAL HashTablePurgeHC
GLOBAL HashTableNewHC,HashTypeNumHC
GLOBAL HashEntrySizeHC
GLOBAL HashGenericAddHC,FramePtrHC,FramePtrAddHC,FramePtrSetHC,FramePtrDelHC
GLOBAL HashLstAddHC,HashDefineLstAddHC
GLOBAL LinkedLstDelHC,LinkedLstCopyHC,LinkedLstCntHC,LinkedLstSizeHC
GLOBAL QueDelHC,QueCopyHC,QueCntHC,QueSizeHC
GLOBAL QueVectU8NewHC,QueVectU8PutHC,QueVectU8GetHC,QueVectU8DelHC
GLOBAL FifoU8NewHC,FifoU8DelHC,FifoU8InsHC,FifoU8RemHC
GLOBAL FifoU8PeekHC,FifoU8FlushHC,FifoU8CntHC
GLOBAL FifoI64NewHC,FifoI64DelHC,FifoI64InsHC,FifoI64RemHC
GLOBAL FifoI64PeekHC,FifoI64FlushHC,FifoI64CntHC
GLOBAL LstMatchHC
GLOBAL FileReadHC,FileNameAbsHC,DirNameAbsHC,DirCurHC,DirFileHC,ExtChgHC,ExtDftHC
GLOBAL FileExtDotHC
GLOBAL FileExtRemHC
GLOBAL IsDotZHC
GLOBAL IsDotCHC
GLOBAL FileNameChkHC
GLOBAL ToggleZorNotZHC
GLOBAL FileNameTmpTxtHC
GLOBAL CFileNameToHC
GLOBAL Name2DirClusHC
GLOBAL Name2ParentDirClusHC
GLOBAL Cd2DirEntryHC
GLOBAL DirEntryCompareNameHC
GLOBAL DirEntryCompareClusHC
GLOBAL DirFilesSortHC
GLOBAL DirFilesFlattenHC
GLOBAL FilesFind2HC
GLOBAL DrvLockHC
GLOBAL DrvUnlockHC
GLOBAL DrvsReleaseHC
GLOBAL BlkDevLockHC
GLOBAL BlkDevUnlockHC
GLOBAL BlkDevInitHC,BlkDevInitReadHC,BlkDevDelReadHC,FOpenImageHC
GLOBAL FileFindImageHC,MStrPrintImageHC
EXTERN FileFindImageCpp,adam_task
GLOBAL BlkDevsReleaseHC
GLOBAL DskCacheInitHC
GLOBAL DskCacheHashHC
GLOBAL DskCacheQueRemHC
GLOBAL DskCacheQueInsHC
GLOBAL DskCacheFindHC
GLOBAL DskCacheAddHC
GLOBAL DskCacheInvalidate2HC
GLOBAL RCacheHC
GLOBAL DrvChkHC
GLOBAL DrvEnableHC
GLOBAL DrvDelHC
GLOBAL DrvBlkDevDelHC,DrvBlkDevDelDetachedHC
GLOBAL BlkDevDelHC
GLOBAL DVDEjectHC
EXTERN Let2BlkDevTypeHC
GLOBAL DrvIsWritableHC
GLOBAL BlkDevChkHC
GLOBAL Let2BlkDevHC
GLOBAL CdHC,IsDirHC,DirHC,PutDirLinkHC,FilesFindHC,FileFindHC,FilesFindMatchHC
GLOBAL DirEntryDelHC,DirEntryDel2HC,DirTreeDelHC,DirTreeDel2HC
GLOBAL Clus2BlkHC
GLOBAL ClusReadHC
GLOBAL ClusWriteHC
GLOBAL ClusAllocHC
GLOBAL FAT32AllocClusHC
GLOBAL FAT32AllocContiguousClusHC
GLOBAL FAT32FreeClusHC
GLOBAL RedSeaAllocClusHC
GLOBAL RedSeaFreeClusHC
GLOBAL RedSeaFreeFreeLstHC,RedSeaFreeLstBuildHC,RedSeaFmtHC
GLOBAL FAT32DirNewHC
GLOBAL RedSeaDirNewHC
GLOBAL DirNewHC
GLOBAL DirContextNewHC,DirContextDelHC
GLOBAL FileWriteHC,BlkDevNextFreeSlotHC,BlkDevAddHC,Let2DrvHC,BlkWriteZeroHC
GLOBAL BlkReadHC:function (BlkReadHC.end-BlkReadHC)
GLOBAL BlkWriteHC:function (BlkWriteHC.end-BlkWriteHC)
GLOBAL FSizeHC,FOpenHC,FCloseHC,FSetClusHC,FBlkReadHC,FBlkWriteHC
GLOBAL FmtHC
GLOBAL FileAttrHC,CopySingleHC
GLOBAL DelHC,DirMkHC,ScanFlagsHC
GLOBAL CompressBufHC,ExpandBufHC
GLOBAL ArcCompressBufHC,ArcFinishCompressionHC,ArcExpandBufHC,ArcCtrlNewHC,ArcCtrlDelHC
GLOBAL YorNHC,StrPrintFlagsHC,GetOutOfDollarHC,AreYouSureHC
GLOBAL StrPrintJoinHC:function (StrPrintJoinHC.end-StrPrintJoinHC)
GLOBAL StrPrintHC,CatPrintHC,MStrPrintHC,PrintHC,PrintErrHC,PrintWarnHC
GLOBAL PutHexHC,StrPrintHexHC,MPrintDateHC,MPrintTimeHC
GLOBAL DocCutHC,DocCopyHC,DocTreeFindHC,DocTreeFFindHC,DocTreeMakeHC
GLOBAL ClipDelHC,ClipCopyHC,ClipCutHC,ClipPasteHC
GLOBAL SysMacroStripKeyHC,Cmd2MTHC,SysMacro2StrHC,PlaySysMacroHC,EdInsCapturedMacroHC
GLOBAL PopUpMacroMenuHC,MacroTaskHC,EdMacroUtilHC
GLOBAL DocTreeWriteHC,DocTreeAppendHC,DocTreeFWriteHC,DocTreeFAppendHC
GLOBAL DocTreeWriteJoinHC,DocTreeAppendJoinHC,ExeDocHC,DocTreeExeHC,DocTreeFExeHC
GLOBAL RegCacheHC,RegInitHC
GLOBAL RegDftHC,RegExeHC,RegWriteHC,RegCntHC,RegAppendHC
GLOBAL OneTimePopUpHC,RegOneTimePopUpHC
GLOBAL InsRegHC,InsReregHC,InsUnregHC
GLOBAL AOnceFlushHC,OnceFlushHC,AOnceHC,OnceHC,AOnceDrvHC,OnceDrvHC,OnceExeHC
GLOBAL DocPrintHC,DocBinsValidateHC
GLOBAL DocDisplayHC,DocBorderHC
GLOBAL DocCharDistHC,DocDelToNumHC,DocDelToEntryHC,DocBorderLstDrawHC
GLOBAL CtrlFindUniqueHC
GLOBAL CtrlsUpdateHC
GLOBAL CtrlInsideRectHC,CtrlInsideHC
GLOBAL WinScrollsInitHC,ViewAnglesNewHC,ViewAnglesDelHC
GLOBAL DrawViewAnglesCtrlHC,UpdateDerivedViewAnglesCtrlHC,LeftClickViewAnglesHC
GLOBAL D3I32NormHC
GLOBAL WinDerivedScrollValsUpdateHC
GLOBAL DrawWinScrollHC
GLOBAL LeftClickHWinScrollHC
GLOBAL LeftClickVWinScrollHC
GLOBAL WheelChangeWinScrollHC
GLOBAL MenuSubEntryFindHC
GLOBAL MenuEntryFindHC
GLOBAL MenuNewHC
GLOBAL MenuFileHC
GLOBAL MenuDelHC
GLOBAL MenuPushHC
GLOBAL MenuFilePushHC
GLOBAL MenuPopHC
GLOBAL DocBottomHC,DocClearHC,NowHC
GLOBAL DocCursorHC,DocHighlightCursorHC,DocScrollHC
GLOBAL Struct2DateHC,Date2StructHC,YearStartDateHC,DayOfWeekHC,NowDateTimeStructHC,Bcd2BinHC
GLOBAL FirstDayOfMonHC,LastDayOfMonHC,FirstDayOfYearHC,LastDayOfYearHC
GLOBAL DocGetKeyHC,DocScanLineHC
GLOBAL TextCharHC,TextLenStrHC,TextLenAttrStrHC,TextLenAttrHC,TextPrintHC
GLOBAL TextRectHC,TextBorderHC,WinZBufUpdateHC
GLOBAL RawPutCharHC,VGAFlushHC,PutFileLinkHC
GLOBAL WallPaperHC,DrawTermBttnHC,LeftClickTermBttnHC
GLOBAL WinDerivedValsUpdateHC
GLOBAL WinInsideHC
GLOBAL SndTaskEndCBHC,BeatHC,MusicSetOctaveHC,MusicSetMeterHC,MusicSetNoteLenHC
GLOBAL SawHC,FullSawHC,CawHC,FullCawHC,TriHC,FullTriHC
GLOBAL Note2OnaHC,Ona2NoteHC,Ona2OctaveHC,PlayHC,MusicSettingsRstHC
GLOBAL CurSongTaskHC
GLOBAL SoundEffectEndTaskCBHC,SoundEffectTaskHC,NoiseHC,SweepHC
GLOBAL RebootHC
GLOBAL CtrlAltWHC,CtrlAltZHC
GLOBAL Scrn2ClipHC,CtrlAltSHC
GLOBAL DocPutSHC,KDDocPutSHC,DocPutSBoundedHC
GLOBAL GrPaletteIndicesSetHC,GrPaletteColorSetHC,GrPaletteColorGetHC
GLOBAL GrPaletteGetHC,GrPaletteSetHC,PaletteSetStdHC
GLOBAL CallHolyC1,CallHolyC3,CallHolyC4,CallHolyC5
GLOBAL HelpHC,DocTopHC
GLOBAL DrawGrabMsHC
GLOBAL BootTextLayerHC
GLOBAL SignI64HC
GLOBAL IsPixCovered0HC
GLOBAL ClipLineHC
GLOBAL DCThickScaleHC
GLOBAL D3I32DistHC
GLOBAL D3I32DistSqrHC
GLOBAL D3I32NormSqrHC
GLOBAL DCExtHC,DocGRHC
GLOBAL PressAKeyHC
GLOBAL Mat4x4MulXYZHC,DCTransformHC,Mat4x4IdentEquHC,Mat4x4IdentNewHC
GLOBAL Mat4x4NormSqr65536HC,DCMat4x4SetHC,DCLightingHC,DCFillHC
GLOBAL DCClearHC,DCRstHC,DCExtentsInitHC,DCAliasHC
GLOBAL DCNewHC,DCDelHC,DCSizeHC,DCDepthBufRstHC
GLOBAL DCDepthBufAllocHC,DCCopyHC,DCMonoHC,DCColorChgHC
GLOBAL DCSaveHC,DCLoadHC,GRWriteHC,GRReadHC
GLOBAL DCScrnCaptureHC
GLOBAL Mat4x4EquHC,Mat4x4NewHC
GLOBAL Mat4x4MulMat4x4EquHC,Mat4x4MulMat4x4NewHC,Mat4x4RotXHC,Mat4x4RotYHC
GLOBAL Mat4x4RotZHC,Mat4x4ScaleHC,Mat4x4TranslationEquHC,Mat4x4TranslationAddHC
GLOBAL DCSymmetrySetHC
EXTERN RebootCpp
EXTERN OneTimePopUpCpp,RegOneTimePopUpGuestCpp
EXTERN CtrlAltWCpp,CtrlAltZCpp
EXTERN Scrn2ClipCpp,CtrlAltSCpp
EXTERN DocPutSCpp,KDDocPutSCpp,DocPutSBoundedCpp
EXTERN GrPaletteIndicesSetCpp,GrPaletteColorSetCpp,GrPaletteColorGetCpp
EXTERN GrPaletteGetCpp,GrPaletteSetCpp,PaletteSetStdCpp
EXTERN DrawGrabMsCpp
EXTERN BootTextLayer
EXTERN SignI64Cpp
EXTERN IsPixCovered0Cpp
EXTERN ClipLineCpp
EXTERN DCThickScaleCpp
EXTERN D3I32DistCpp
EXTERN D3I32DistSqrCpp
EXTERN D3I32NormSqrCpp
EXTERN DCExtCpp,DocGRCpp
EXTERN PressAKeyCpp
EXTERN Mat4x4MulXYZCpp,DCTransformCpp,Mat4x4IdentEquCpp
EXTERN Mat4x4NormSqr65536Cpp,DCMat4x4SetCpp,DCLightingCpp,DCFillCpp
EXTERN DCClearCpp,DCRstCpp,DCExtentsInitCpp,DCAliasGuestCpp
EXTERN DCNewGuestCpp,DCDelGuestCpp,DCSizeCpp,DCDepthBufRstCpp
EXTERN DCDepthBufAllocGuestCpp,DCCopyGuestCpp,DCMonoCpp,DCColorChgCpp
EXTERN DCSaveGuestCpp,DCLoadCpp,GRWriteCpp,GRReadCpp
EXTERN DCScrnCapture
EXTERN Mat4x4EquCpp
EXTERN Mat4x4MulMat4x4EquCpp,Mat4x4RotXCpp,Mat4x4RotYCpp
EXTERN Mat4x4RotZCpp,Mat4x4ScaleCpp,Mat4x4TranslationEquCpp,Mat4x4TranslationAddCpp
EXTERN DCSymmetrySetCpp
EXTERN MemPageTable,HeapCtrlInitGuest,HeapCtrlDelGuest
EXTERN StrOccCpp,LstSub
EXTERN Spaces2TabsCpp,StrUtilCpp,StrFirstOccCpp,StrFirstRemCpp,StrLastOccCpp,StrLastRemCpp
EXTERN StrFindCpp,WildMatchCpp,Tabs2SpacesCpp,ScaleIndentCpp,MStrUtilGuestCpp
EXTERN ext
EXTERN HashValCpp,HashDelCpp,HashTableDelGuestCpp,HashSrcFileSetGuestCpp,SysSymImportsResolveCpp
EXTERN HashPublicCpp
EXTERN HashGenericAddGuestCpp,FramePtrCpp,FramePtrSetCpp
EXTERN HashLstAddCpp,HashDefineLstAddHolyC
EXTERN HashTablePurgeCpp
EXTERN HashTableNewGuestCpp,HashTypeNumCpp
EXTERN HashEntrySizeCpp
EXTERN LinkedLstDelGuestCpp,LinkedLstCopyGuestCpp,LinkedLstCntCpp,LinkedLstSizeCpp
EXTERN QueDelGuestCpp,QueCopyCpp,QueCntCpp,QueSizeCpp
EXTERN QueVectU8NewCpp,QueVectU8PutCpp,QueVectU8GetCpp,QueVectU8DelCpp
EXTERN FifoU8NewCpp,FifoU8DelCpp,FifoU8InsCpp,FifoU8RemCpp
EXTERN FifoU8PeekCpp,FifoU8FlushCpp,FifoU8CntCpp
EXTERN FifoI64NewCpp,FifoI64DelCpp,FifoI64InsCpp,FifoI64RemCpp
EXTERN FifoI64PeekCpp,FifoI64FlushCpp,FifoI64CntCpp
EXTERN LstMatchCpp
EXTERN FileReadGuestCpp,FileNameAbsGuestCpp,DirNameAbsGuestCpp
EXTERN DirCurGuestCpp,DirFileGuestCpp,ExtChgGuestCpp,ExtDftGuestCpp
EXTERN FileExtDotCpp
EXTERN FileExtRemCpp
EXTERN IsDotZCpp
EXTERN IsDotCCpp
EXTERN FileNameChkCpp
EXTERN ToggleZorNotZCpp
EXTERN FileNameTmpTxtCpp
EXTERN CFileNameToCpp
EXTERN Name2DirClusGuestCpp
EXTERN Name2ParentDirClusGuestCpp
EXTERN Cd2DirEntryCpp
EXTERN DirEntryCompareNameCpp
EXTERN DirEntryCompareClusCpp
EXTERN DirFilesSortCpp
EXTERN DirFilesFlattenCpp
EXTERN FilesFind2Cpp
EXTERN DrvLockCpp
EXTERN DrvUnlockCpp
EXTERN DrvsReleaseNext
EXTERN BlkDevLockCpp
EXTERN BlkDevUnlockCpp
EXTERN BlkDevInitGuestCpp,BlkDevInitReadCpp,BlkDevDelReadCpp,FOpenImageCpp,ThrowHC
EXTERN BlkDevsReleaseNext
EXTERN DskCacheInitGuestCpp
EXTERN DskCacheHash
EXTERN DskCacheQueRem
EXTERN DskCacheQueIns
EXTERN DskCacheFind
EXTERN DskCacheAddCpp
EXTERN DskCacheInvalidate2Cpp
EXTERN RCacheCpp
EXTERN DrvChkCpp
EXTERN DrvEnableCpp
EXTERN DrvDelCpp
EXTERN DrvBlkDevDelCpp,DrvBlkDevDelDetachedCpp
EXTERN BlkDevDelCpp
EXTERN DVDEjectCpp
EXTERN DrvIsWritableCpp
EXTERN BlkDevChkCpp
EXTERN Let2BlkDevCpp
EXTERN CdGuestCpp,IsDirGuestCpp,DirGuestCpp,PutDirLinkGuestCpp,FilesFindAdapterCpp,FileFindGuestCpp,FilesFindMatchCpp
EXTERN DirEntryDelCpp,DirEntryDel2Cpp,DirTreeDelCpp,DirTreeDel2Cpp
EXTERN Clus2BlkCpp
EXTERN ClusReadCpp
EXTERN ClusWriteCpp
EXTERN ClusAllocCpp
EXTERN FAT32AllocClusCpp
EXTERN FAT32AllocContiguousClusCpp
EXTERN FAT32FreeClusCpp
EXTERN RedSeaAllocClusCpp
EXTERN RedSeaFreeClusCpp
EXTERN RedSeaFreeFreeLstGuestCpp,RedSeaFreeLstBuildCpp,RedSeaFmtCpp
EXTERN FAT32DirNewCpp
EXTERN RedSeaDirNewCpp
EXTERN DirNewCpp
EXTERN DirContextNewGuestCpp,DirContextDelGuestCpp,Str2I64Cpp,Str2DateGuestCpp,StrScanCpp
EXTERN Str2F64Cpp,HelpCpp,DocTopCpp
EXTERN DocMaxCpp
EXTERN DocEdCpp,ViewCpp,HomeSetGuestCpp,ToUpperCpp
EXTERN EdGuestCpp,PopUpEdCpp,EdLeftClickLinkCpp,DocEntryLinkCpp
EXTERN DocCenterCpp,DocCollapseCpp
EXTERN GetI64GuestCpp,GetF64Cpp,GetDateCpp
EXTERN FileWriteGuestCpp,BlkDevNextFreeSlotCpp,BlkDevAddGuestCpp,Let2DrvLookupCpp,BlkReadGuestCpp,BlkWriteGuestCpp,BlkWriteZeroCpp
EXTERN FmtCpp
EXTERN FSizeCpp,FOpenGuestCpp,FCloseGuestCpp,FSetClusCpp,FBlkReadGuestCpp,FBlkWriteGuestCpp
EXTERN FileAttrCpp,CopySingleCpp
EXTERN DelGuestCpp,DirMkGuestCpp,ScanFlagsCpp
EXTERN MacInfoCpp,WebCamPreviewCpp
GLOBAL MacInfoHC,WebCamPreviewHC
EXTERN EFIStretchCpp,EFIDimCpp
GLOBAL EFIStretchHC,EFIDimHC
EXTERN WebCamStartCpp,WebCamReadCpp,WebCamStopCpp
GLOBAL WebCamStartHC,WebCamReadHC,WebCamStopHC
EXTERN ISightPreviewCpp
GLOBAL ISightPreviewHC
EXTERN CompressBufFromHolyC,ExpandBufCpp
EXTERN ArcCompressBufCpp,ArcFinishCompressionCpp,ArcExpandBufCpp,ArcCtrlNewCpp,ArcCtrlDelCpp
EXTERN YorNCpp,StrPrintFlagsCpp,GetOutOfDollar,AreYouSureCpp
EXTERN StrPrintJoinGuest,StrNewHC,PutSHC,PrintErrBuf,PrintWarnBuf
EXTERN DefineHC,DefineSubHC
EXTERN _MALLOC,_FREE
EXTERN StrPrintHexCpp,MPrintDateCpp,MPrintTimeCpp
EXTERN PutHexCpp
EXTERN DocCutCpp,DocCopyCpp,DocTreeFindCpp,DocTreeFFindCpp,DocTreeMakeCpp
EXTERN ClipDelCpp,ClipCopyCpp,ClipCutCpp,ClipPasteCpp
EXTERN SysMacroStripKeyCpp,Cmd2MT,SysMacro2StrCpp,PlaySysMacroCpp,EdInsCapturedMacroCpp
EXTERN PopUpMacroMenuCpp,MacroTaskCpp,EdMacroUtilCpp
EXTERN DocTreeWriteCpp,DocTreeAppendCpp,DocTreeFWriteCpp,DocTreeFAppendCpp
EXTERN ExeDocCpp,DocTreeExeCpp,DocTreeFExeCpp
EXTERN RegCacheCpp,RegInitCpp
EXTERN RegDftCpp,RegExeCpp,RegWriteCpp,RegCntCpp,RegAppendCpp
EXTERN InsRegCpp,InsReregCpp,InsUnregCpp
EXTERN AOnceFlushCpp,OnceFlushCpp,AOnceCpp,OnceCpp,AOnceDrvCpp,OnceDrvCpp,OnceExeCpp
EXTERN DocTreeWriteJoin,DocTreeAppendJoin
EXTERN DocPrint,DocBinsValidateGuestCpp
EXTERN DocDisplayCpp,DocBorderCpp
EXTERN DocCharDistCpp,DocDelToNum,DocDelToEntry,DocBorderLstDraw
EXTERN CtrlFindUniqueCpp
EXTERN CtrlsUpdate
EXTERN CtrlInsideRectCpp,CtrlInside
EXTERN WinScrollsInitCpp,ViewAnglesNewCpp,ViewAnglesDelCpp
EXTERN DrawViewAnglesCtrlCpp,UpdateDerivedViewAnglesCtrlCpp,LeftClickViewAnglesCpp
EXTERN D3I32NormCpp
EXTERN WinDerivedScrollValsUpdateCpp
EXTERN DrawWinScrollCpp
EXTERN LeftClickHWinScrollCpp
EXTERN LeftClickVWinScrollCpp
EXTERN WheelChangeWinScrollCpp
EXTERN MenuSubEntryFindCpp
EXTERN MenuEntryFindCpp
EXTERN MenuNewCpp
EXTERN MenuFileCpp
EXTERN MenuDelCpp
EXTERN MenuPushCpp
EXTERN MenuFilePushCpp
EXTERN MenuPopCpp
EXTERN DocBottomCpp,DocClearCpp,NowCpp
EXTERN DocCursorCpp,DocHighlightCursorCpp,DocScrollCpp
EXTERN Struct2DateCpp,Date2StructCpp,YearStartDateCpp,DayOfWeekCpp
EXTERN NowDateTimeStructCpp,Bcd2BinCpp
EXTERN FirstDayOfMonCpp,LastDayOfMonCpp,FirstDayOfYearCpp,LastDayOfYearCpp
EXTERN DocGetKeyGuestCpp,DocScanLineGuestCpp
EXTERN TextCharCpp,TextLenStrCpp,TextLenAttrStrCpp,TextLenAttrCpp,TextPrintCpp
EXTERN TextRectCpp,TextBorderCpp,WinZBufUpdateCpp
EXTERN RawPutChar,VGAFlush,PutFileLinkGuestCpp
EXTERN WallPaper,DrawTermBttn,LeftClickTermBttn
EXTERN WinDerivedValsUpdate
EXTERN WinInside
EXTERN SawCpp,FullSawCpp,CawCpp,FullCawCpp,TriCpp,FullTriCpp
EXTERN SoundEffectEndTaskCBCpp,SoundEffectTaskCpp,NoiseCpp,SweepCpp
EXTERN SndTaskEndCBCpp,BeatCpp,MusicSetOctaveCpp,MusicSetMeterCpp,MusicSetNoteLenCpp
EXTERN Note2OnaCpp,Ona2NoteCpp,Ona2OctaveCpp,PlayCpp,MusicSettingsRstCpp
EXTERN CurSongTaskCpp

SECTION .text
BITS 64

HC_KERNEL_FRAMES GLOBAL
HOLYC_CPP RebootHC,RebootCpp,0
HOLYC_CPP GrPaletteIndicesSetHC,GrPaletteIndicesSetCpp,0
HOLYC_CPP GrPaletteColorSetHC,GrPaletteColorSetCpp,2
HOLYC_CPP GrPaletteColorGetHC,GrPaletteColorGetCpp,1
HOLYC_CPP GrPaletteGetHC,GrPaletteGetCpp,1
HOLYC_CPP GrPaletteSetHC,GrPaletteSetCpp,1
HOLYC_CPP PaletteSetStdHC,PaletteSetStdCpp,0
HOLYC_CPP DrawGrabMsHC,DrawGrabMsCpp,4
HOLYC_CPP BootTextLayerHC,BootTextLayer,1
; Keep the short arithmetic and pixel checks inline.
%undef HC_SHARED_RETURNS
HOLYC_CPP SignI64HC,SignI64Cpp,1
HOLYC_CPP IsPixCovered0HC,IsPixCovered0Cpp,3
%define HC_SHARED_RETURNS
HOLYC_CPP DCExtHC,DCExtCpp,6
HOLYC_CPP DocGRHC,DocGRCpp,2
HOLYC_CPP D3I32DistHC,D3I32DistCpp,2
HOLYC_CPP D3I32DistSqrHC,D3I32DistSqrCpp,2
HOLYC_CPP D3I32NormSqrHC,D3I32NormSqrCpp,1
HOLYC_CPP DCThickScaleHC,DCThickScaleCpp,1
HOLYC_CPP ClipLineHC,ClipLineCpp,8
HOLYC_CPP Mat4x4MulXYZHC,Mat4x4MulXYZCpp,4
HOLYC_CPP D3I32NormHC,D3I32NormCpp,1
HOLYC_CPP DCTransformHC,DCTransformCpp,4
HOLYC_CPP Mat4x4IdentEquHC,Mat4x4IdentEquCpp,1
; The three constructors in GrDC.HC and GrMath.HC allocate 16 I64s.
; The last argument is the heap owner. The others follow the new matrix.
%macro MATRIX_NEW 3
%1:
	PUSH	RBP
	MOV	RBP,RSP
	PUSH	QWORD [RBP+8+8*%3]
	PUSH	16*8
	CALL	_MALLOC
%if %3=3
	PUSH	QWORD [RBP+24]
%endif
%if %3>=2
	PUSH	QWORD [RBP+16]
%endif
	PUSH	RAX
	CALL	%2
	POP	RBP
	RET	8*%3
%endmacro

MATRIX_NEW Mat4x4IdentNewHC,Mat4x4IdentEquHC,1
HOLYC_CPP Mat4x4NormSqr65536HC,Mat4x4NormSqr65536Cpp,1
HOLYC_CPP DCMat4x4SetHC,DCMat4x4SetCpp,2
HOLYC_CPP DCLightingHC,DCLightingCpp,5
HOLYC_CPP DCFillHC,DCFillCpp,2
HOLYC_CPP DCClearHC,DCClearCpp,1
HOLYC_CPP DCRstHC,DCRstCpp,1
HOLYC_CPP DCExtentsInitHC,DCExtentsInitCpp,1
HOLYC_COMMAND DCAliasHC,DCAliasGuestCpp,2,0,HC_CALL_USER
HOLYC_COMMAND DCNewHC,DCNewGuestCpp,4,0,HC_CALL_USER
HOLYC_COMMAND DCDelHC,DCDelGuestCpp,1,0,HC_CALL_USER
HOLYC_CPP DCSizeHC,DCSizeCpp,1
HOLYC_CPP DCDepthBufRstHC,DCDepthBufRstCpp,1
HOLYC_COMMAND DCDepthBufAllocHC,DCDepthBufAllocGuestCpp,1,0,HC_CALL_USER
HOLYC_COMMAND DCCopyHC,DCCopyGuestCpp,2,0,HC_CALL_USER
HOLYC_CPP DCMonoHC,DCMonoCpp,4
HOLYC_CPP DCColorChgHC,DCColorChgCpp,3
HOLYC_COMMAND DCSaveHC,DCSaveGuestCpp,3,0,HC_CALL_USER
HOLYC_COMMAND DCLoadHC,DCLoadCpp,3,0,HC_CALL_USER
HOLYC_COMMAND GRWriteHC,GRWriteCpp,3,0,HC_CALL_USER
HOLYC_COMMAND GRReadHC,GRReadCpp,2,0,HC_CALL_USER
HOLYC_CPP DCScrnCaptureHC,DCScrnCapture,2,0,{MOV RDX,R14}
HOLYC_CPP Mat4x4MulMat4x4EquHC,Mat4x4MulMat4x4EquCpp,3
MATRIX_NEW Mat4x4MulMat4x4NewHC,Mat4x4MulMat4x4EquHC,3
HOLYC_CPP Mat4x4RotXHC,Mat4x4RotXCpp,2
HOLYC_CPP Mat4x4RotYHC,Mat4x4RotYCpp,2
HOLYC_CPP Mat4x4RotZHC,Mat4x4RotZCpp,2
HOLYC_CPP Mat4x4ScaleHC,Mat4x4ScaleCpp,2
HOLYC_CPP Mat4x4TranslationEquHC,Mat4x4TranslationEquCpp,4
HOLYC_CPP Mat4x4TranslationAddHC,Mat4x4TranslationAddCpp,4
HOLYC_CPP DCSymmetrySetHC,DCSymmetrySetCpp,5
HOLYC_CPP Mat4x4EquHC,Mat4x4EquCpp,2
MATRIX_NEW Mat4x4NewHC,Mat4x4EquHC,2
%unmacro MATRIX_NEW 3
; BIOS-only probe kernels have no EFI callback to register.
SECTION .text.CtrlAltWHC progbits alloc exec nowrite align=1
HOLYC_CPP CtrlAltWHC,CtrlAltWCpp,1
GLOBAL CtrlAltYHC
EXTERN CtrlAltYCpp
SECTION .text.CtrlAltYHC progbits alloc exec nowrite align=1
HOLYC_CPP CtrlAltYHC,CtrlAltYCpp,1
SECTION .text
HOLYC_CPP CtrlAltZHC,CtrlAltZCpp,1
HOLYC_CPP Scrn2ClipHC,Scrn2ClipCpp,1
HOLYC_CPP CtrlAltSHC,CtrlAltSCpp,1
HOLYC_COMMAND KDDocPutSHC,KDDocPutSCpp,1,1,HC_CALL_PRINT
HOLYC_CPP PressAKeyHC,PressAKeyCpp,0

HOLYC_CPP MemPageTableHC,MemPageTable,1
HOLYC_COMMAND HeapCtrlInitHC,HeapCtrlInitGuest,3,0,HC_CALL_USER
HOLYC_COMMAND HeapCtrlDelHC,HeapCtrlDelGuest,1,0,HC_CALL_USER
; Keep the short string scans inline.
%undef HC_SHARED_RETURNS
HOLYC_CPP StrOccHC,StrOccCpp,2
HOLYC_CPP LstSubHC,LstSub,2
HOLYC_CPP Spaces2TabsHC,Spaces2TabsCpp,2
HOLYC_CPP StrUtilHC,StrUtilCpp,2
HOLYC_CPP StrFirstOccHC,StrFirstOccCpp,2
HOLYC_CPP StrFirstRemHC,StrFirstRemCpp,3
HOLYC_CPP StrLastOccHC,StrLastOccCpp,2
HOLYC_CPP StrLastRemHC,StrLastRemCpp,3
HOLYC_CPP StrFindHC,StrFindCpp,3
%define HC_SHARED_RETURNS
HOLYC_CPP WildMatchHC,WildMatchCpp,2
HOLYC_COMMAND Tabs2SpacesHC,Tabs2SpacesCpp,1,0,HC_CALL_USER
HOLYC_COMMAND ScaleIndentHC,ScaleIndentCpp,2,0,HC_CALL_USER
HOLYC_COMMAND MStrUtilHC,MStrUtilGuestCpp,3,0,HC_CALL_USER
HOLYC_CPP HashValHC,HashValCpp,1
HOLYC_COMMAND HashDelHC,HashDelCpp,1,0,HC_CALL_USER
HOLYC_COMMAND HashTableDelHC,HashTableDelGuestCpp,1,0,HC_CALL_USER
HOLYC_COMMAND HashTablePurgeHC,HashTablePurgeCpp,1,0,HC_CALL_USER
HOLYC_COMMAND HashSrcFileSetHC,HashSrcFileSetGuestCpp,3,0,HC_CALL_PRINT_HEAP
HOLYC_COMMAND HashPublicHC,HashPublicCpp,3,0,HC_CALL_USER
HOLYC_COMMAND HashGenericAddHC,HashGenericAddGuestCpp,6,0,HC_CALL_USER
HOLYC_COMMAND HashLstAddHC,HashLstAddCpp,3,0,HC_CALL_USER
HOLYC_COMMAND HashDefineLstAddHC,HashDefineLstAddHolyC,3,0,HC_CALL_USER
HOLYC_CPP FramePtrHC,FramePtrCpp,2
; KHashB.HC keeps the caller's task argument, including a null default.
FramePtrAddHC:
	PUSH	RBP
	MOV	RBP,RSP
	PUSH	QWORD [RBP+32]
	PUSH	BYTE 0
	PUSH	BYTE 0
	PUSH	QWORD [RBP+24]
	PUSH	HTT_FRAME_PTR
	PUSH	QWORD [RBP+16]
	CALL	HashGenericAddHC
	POP	RBP
	RET	24
HOLYC_CPP FramePtrSetHC,FramePtrSetCpp,3
FramePtrDelHC:
	PUSH	RBP
	MOV	RBP,RSP
	PUSH	RSI
	PUSH	RDI
	PUSH	RBX
	MOV	RDI,[RBP+24]
	TEST	RDI,RDI
	JNZ	.task
	MOV	RDI,[FS:0]
.task:
	MOV	RDI,[RDI+CTask_HASH_TABLE]
	MOV	RSI,[RBP+16]
	MOV	EBX,HTT_FRAME_PTR
	CALL	SYS_HASH_FIND1
	JZ	.done
	; A parent entry supplies the result. Only the first table can lose it.
	PUSH	QWORD [RAX+CHashGeneric_USER_DATA0]
	PUSH	BYTE 1
	PUSH	RDI
	PUSH	RAX
	CALL	_HASH_REM_DEL
	POP	RAX
.done:
	POP	RBX
	POP	RDI
	POP	RSI
	POP	RBP
	RET	16
HOLYC_CPP SysSymImportsResolveHC,SysSymImportsResolveCpp,2
HOLYC_COMMAND HashTableNewHC,HashTableNewGuestCpp,2,0,HC_CALL_USER
HOLYC_CPP HashTypeNumHC,HashTypeNumCpp,1
HOLYC_CPP HashEntrySizeHC,HashEntrySizeCpp,1
HOLYC_COMMAND LinkedLstDelHC,LinkedLstDelGuestCpp,1,0,HC_CALL_USER
HOLYC_COMMAND LinkedLstCopyHC,LinkedLstCopyGuestCpp,2,0,HC_CALL_USER
HOLYC_CPP LinkedLstCntHC,LinkedLstCntCpp,1
HOLYC_CPP LinkedLstSizeHC,LinkedLstSizeCpp,1
HOLYC_COMMAND QueDelHC,QueDelGuestCpp,2,0,HC_CALL_USER
HOLYC_CPP QueCopyHC,QueCopyCpp,2
HOLYC_CPP QueCntHC,QueCntCpp,1
HOLYC_CPP QueSizeHC,QueSizeCpp,1
HOLYC_CPP QueVectU8NewHC,QueVectU8NewCpp,1
HOLYC_CPP QueVectU8PutHC,QueVectU8PutCpp,3
HOLYC_CPP QueVectU8GetHC,QueVectU8GetCpp,2
HOLYC_CPP QueVectU8DelHC,QueVectU8DelCpp,1
HOLYC_CPP FifoU8NewHC,FifoU8NewCpp,2
HOLYC_CPP FifoU8DelHC,FifoU8DelCpp,1
HOLYC_CPP FifoU8InsHC,FifoU8InsCpp,2,1
HOLYC_CPP FifoU8RemHC,FifoU8RemCpp,2,1
HOLYC_CPP FifoU8PeekHC,FifoU8PeekCpp,2,1
HOLYC_CPP FifoU8FlushHC,FifoU8FlushCpp,1
HOLYC_CPP FifoU8CntHC,FifoU8CntCpp,1
HOLYC_CPP FifoI64NewHC,FifoI64NewCpp,2
HOLYC_CPP FifoI64DelHC,FifoI64DelCpp,1
HOLYC_CPP FifoI64InsHC,FifoI64InsCpp,2,1
HOLYC_CPP FifoI64RemHC,FifoI64RemCpp,2,1
HOLYC_CPP FifoI64PeekHC,FifoI64PeekCpp,2,1
HOLYC_CPP FifoI64FlushHC,FifoI64FlushCpp,1
HOLYC_CPP FifoI64CntHC,FifoI64CntCpp,1
HOLYC_CPP LstMatchHC,LstMatchCpp,3
HOLYC_COMMAND FileReadHC,FileReadGuestCpp,3,0,HC_CALL_PRINT_HEAP
HOLYC_COMMAND FileNameAbsHC,FileNameAbsGuestCpp,2,0,HC_CALL_PRINT_HEAP
HOLYC_COMMAND DirNameAbsHC,DirNameAbsGuestCpp,1,0,HC_CALL_PRINT_HEAP
HOLYC_COMMAND DirCurHC,DirCurGuestCpp,2,0,HC_CALL_USER
HOLYC_COMMAND DirFileHC,DirFileGuestCpp,3,0,HC_CALL_PRINT_HEAP
HOLYC_COMMAND ExtChgHC,ExtChgGuestCpp,2,0,HC_CALL_PRINT_HEAP
HOLYC_COMMAND ExtDftHC,ExtDftGuestCpp,2,0,HC_CALL_PRINT_HEAP
HOLYC_CPP FileExtDotHC,FileExtDotCpp,1
HOLYC_CPP FileExtRemHC,FileExtRemCpp,2
HOLYC_CPP IsDotZHC,IsDotZCpp,1
HOLYC_CPP IsDotCHC,IsDotCCpp,1
HOLYC_CPP FileNameChkHC,FileNameChkCpp,1
HOLYC_COMMAND ToggleZorNotZHC,ToggleZorNotZCpp,1,0,HC_CALL_PRINT
HOLYC_COMMAND FileNameTmpTxtHC,FileNameTmpTxtCpp,0,0,HC_CALL_PRINT
HOLYC_CPP CFileNameToHC,CFileNameToCpp,2
HOLYC_COMMAND Name2DirClusHC,Name2DirClusGuestCpp,2,0,HC_CALL_DISK
HOLYC_COMMAND Name2ParentDirClusHC,Name2ParentDirClusGuestCpp,2,0,HC_CALL_DISK
HOLYC_CPP Cd2DirEntryHC,Cd2DirEntryCpp,2
HOLYC_CPP DirEntryCompareNameHC,DirEntryCompareNameCpp,2
HOLYC_CPP DirEntryCompareClusHC,DirEntryCompareClusCpp,2
HOLYC_COMMAND DirFilesSortHC,DirFilesSortCpp,2,0,HC_CALL_USER
HOLYC_COMMAND DirFilesFlattenHC,DirFilesFlattenCpp,3,0,HC_CALL_USER
HOLYC_COMMAND FilesFind2HC,FilesFind2Cpp,2,0,HC_CALL_PRINT

%macro DISK_DRIVE_CHECK 2
	TEST	%1,%1
	JZ	%2
	CMP	DWORD [%1+CDrv_DV_SIGNATURE],DRV_SIGNATURE_VAL
	JNE	%2
%endmacro

%macro DISK_DEVICE_CHECK 3
	TEST	%1,%1
	JZ	%3
	CMP	DWORD [%1+CBlkDev_BD_SIGNATURE],BD_SIGNATURE_VAL
	JNE	%3
	MOV	%2,[%1+CBlkDev_TYPE]
	DEC	%2
	CMP	%2,BDT_TYPES_NUM-2
	JA	%3
%endmacro

; The four public calls can return FALSE on the original HolyC stack.
; Changes of ownership, resets and yields stay in DskDrv and DskBlkDev.
; Enter the nested HolyC checks on errors for Fs->except_callers.
%macro DISK_LOCK_CHECK 2
	MOV	RCX,[RSP+8]
%ifidni %1,DRV
	DISK_DRIVE_CHECK RCX,%%bad_drv
%ifidni %2,UNLOCK
	TEST	BYTE [RCX+CDrv_LOCKED_FLAGS],1
	JZ	%%no
	MOV	RDX,[FS:0]
	CMP	[RCX+CDrv_OWNING_TASK],RDX
	JNE	%%no
%endif
	MOV	RCX,[RCX+CDrv_BD]
%endif
	DISK_DEVICE_CHECK RCX,EAX,%%bad_bd
%ifidni %1 %+ %2,DRVUNLOCK
	JMP	%%native
%else
	; Longer private chains and cycles go through BlkDevLockFwding.
	MOV	RDX,[RCX+CBlkDev_LOCK_FWDING]
	TEST	RDX,RDX
	JZ	%%owner
	MOV	EAX,BLKDEVS_NUM
%%next:
	MOV	RCX,RDX
	DEC	EAX
	JZ	%%native
	MOV	RDX,[RCX+CBlkDev_LOCK_FWDING]
	TEST	RDX,RDX
	JNZ	%%next
%%owner:
	TEST	BYTE [RCX+CBlkDev_LOCKED_FLAGS],1
%ifidni %2,LOCK
	JZ	%%native
	MOV	RDX,[FS:0]
	CMP	[RCX+CBlkDev_OWNING_TASK],RDX
	JNE	%%native
%ifidni %1,DRV
	MOV	RCX,[RSP+8]
	TEST	BYTE [RCX+CDrv_LOCKED_FLAGS],1
	JZ	%%native
	CMP	[RCX+CDrv_OWNING_TASK],RDX
	JNE	%%native
%endif
	XOR	EAX,EAX
	RET	8
%else
	JZ	%%no
	MOV	RDX,[FS:0]
	CMP	[RCX+CBlkDev_OWNING_TASK],RDX
	JE	%%native
%endif
%endif
%ifidni %2,UNLOCK
%%no:
	XOR	EAX,EAX
	RET	16
%endif
%ifidni %1,DRV
%%bad_drv:
	PUSH	RBP
	MOV	RBP,RSP
	PUSH	BYTE 1
	PUSH	RCX
	CALL	DrvChkHC
	LEAVE
	JMP	%%native
%endif
%%bad_bd:
	PUSH	RBP
	MOV	RBP,RSP
%ifidni %1,DRV
%ifidni %2,UNLOCK
	PUSH	QWORD [RBP+24]
	PUSH	RCX
	CALL	BlkDevUnlockHC
%else
	PUSH	RCX
	CALL	BlkDevLockHC
%endif
%else
	PUSH	BYTE 1
	PUSH	RCX
	CALL	BlkDevChkHC
%endif
	LEAVE
%%native:
%endmacro
HOLYC_CPP DrvLockHC,DrvLockCpp,1,0,{DISK_LOCK_CHECK DRV,LOCK}
HOLYC_CPP DrvUnlockHC,DrvUnlockCpp,2,0,{DISK_LOCK_CHECK DRV,UNLOCK}
; Resume after the last slot even when Unlock yields or follows a
; different controller. Keep the public release frame for exceptions.
%macro DISK_RELEASE 3
%1:
	HC_FRAME_SETUP 0
	SUB	RSP,16
	MOV	QWORD [RSP],0
%%next:
	MOV	RDI,RSP
	CALL	%2
	TEST	RAX,RAX
	JZ	HC_RETURN_0
	PUSH	BYTE 1
	PUSH	RAX
	CALL	%3
	JMP	%%next
%endmacro
DISK_RELEASE DrvsReleaseHC,DrvsReleaseNext,DrvUnlockHC
HOLYC_CPP BlkDevLockHC,BlkDevLockCpp,1,0,{DISK_LOCK_CHECK BD,LOCK}
HOLYC_CPP BlkDevUnlockHC,BlkDevUnlockCpp,2,0,{DISK_LOCK_CHECK BD,UNLOCK}

HOLYC_COMMAND BlkDevInitHC,BlkDevInitGuestCpp,1,0,HC_CALL_DISK
; BlkDevAdd passes a private drive until the backing file is ready.
HOLYC_COMMAND BlkDevInitReadHC,BlkDevInitReadCpp,1,0,HC_CALL_DISK,BlkDevInitHC
DISK_RELEASE BlkDevsReleaseHC,BlkDevsReleaseNext,BlkDevUnlockHC
HOLYC_CPP DskCacheInitHC,DskCacheInitGuestCpp,1
HOLYC_CPP DskCacheHashHC,DskCacheHash,1
HOLYC_CPP DskCacheQueRemHC,DskCacheQueRem,1
HOLYC_CPP DskCacheQueInsHC,DskCacheQueIns,1
HOLYC_CPP DskCacheFindHC,DskCacheFind,2
HOLYC_CPP DskCacheAddHC,DskCacheAddCpp,4
HOLYC_CPP DskCacheInvalidate2HC,DskCacheInvalidate2Cpp,1
HOLYC_CPP RCacheHC,RCacheCpp,4
; Take the C++ fast path once. On failure, enter the same nested HolyC
; checks as DskDrv.HC so the exception records each caller in order.
%macro DRV_LOOKUP 2
%1:
	HC_FRAME_SETUP 2
	XOR	ESI,ESI
	CALL	%2
	TEST	RAX,RAX
	JNZ	HC_RETURN_2
	CMP	BYTE [RBP+24],0
	JE	HC_RETURN_2
%endmacro
DRV_LOOKUP DrvChkHC,DrvChkCpp
	PUSH	BYTE 0
	PUSH	DWORD 'Drv'
	CALL	ThrowHC
	UD2
HOLYC_CPP DrvEnableHC,DrvEnableCpp,2
HOLYC_COMMAND DrvDelHC,DrvDelCpp,1,0,HC_CALL_PRINT_HEAP
HOLYC_COMMAND DrvBlkDevDelHC,DrvBlkDevDelCpp,1
; BlkDevDel has already detached the drives while it held the table locks.
HOLYC_COMMAND DrvBlkDevDelDetachedHC,DrvBlkDevDelDetachedCpp,2,0,0,DrvBlkDevDelHC
HOLYC_COMMAND BlkDevDelHC,BlkDevDelCpp,1,0,HC_CALL_PRINT_HEAP
HOLYC_COMMAND BlkDevDelReadHC,BlkDevDelReadCpp,1,0,HC_CALL_PRINT_HEAP,BlkDevDelHC
HOLYC_CPP DVDEjectHC,DVDEjectCpp,1
DRV_LOOKUP DrvIsWritableHC,DrvIsWritableCpp
	PUSH	BYTE 1
	PUSH	QWORD [RBP+16]
	CALL	Let2BlkDevHC
	PUSH	BYTE 0
	PUSH	DWORD 'Drv'
	CALL	ThrowHC
	UD2
DRV_LOOKUP BlkDevChkHC,BlkDevChkCpp
	MOV	RAX,'BlkDev'
	PUSH	BYTE 0
	PUSH	RAX
	CALL	ThrowHC
	UD2
DRV_LOOKUP Let2BlkDevHC,Let2BlkDevCpp
	PUSH	BYTE 1
	PUSH	QWORD [RBP+16]
	CALL	Let2DrvHC
	PUSH	BYTE 1
	PUSH	QWORD [RAX+CDrv_BD]
	CALL	BlkDevChkHC
	JMP	HC_RETURN_2
HOLYC_COMMAND CdHC,CdGuestCpp,2,0,HC_CALL_PRINT_HEAP
HOLYC_COMMAND IsDirHC,IsDirGuestCpp,1,0,HC_CALL_PRINT_HEAP
HOLYC_COMMAND DirHC,DirGuestCpp,2,0,HC_CALL_PRINT_HEAP
HOLYC_COMMAND PutDirLinkHC,PutDirLinkGuestCpp,2,0,HC_CALL_PRINT_HEAP
HOLYC_COMMAND FilesFindHC,FilesFindAdapterCpp,2
HOLYC_COMMAND FileFindHC,FileFindGuestCpp,3,0,HC_CALL_PRINT_HEAP
HOLYC_COMMAND FileFindImageHC,FileFindImageCpp,3,0,HC_CALL_PRINT_HEAP,FileFindHC
HOLYC_COMMAND FilesFindMatchHC,FilesFindMatchCpp,3,0,HC_CALL_PRINT_HEAP
HOLYC_COMMAND DirEntryDelHC,DirEntryDelCpp,1,0,HC_CALL_USER
; RedSea stores sector numbers directly. Keep the DrvChk and Clus2Blk
; frames when a disabled filesystem or a bad drive stops FBlkRead.
%define CDrv_FS_TYPE	14
%define CDrv_SPC	80
%macro CLUS2BLK_CHECK 0
	MOV	RCX,[RSP+8]
	DISK_DRIVE_CHECK RCX,%%drive
	MOVZX	EAX,WORD [RCX+CDrv_FS_TYPE]
	CMP	EAX,1		; FSt_REDSEA
	JE	%%linear
	SUB	EAX,2		; FSt_FAT32 or the ISO9660 supplement
	CMP	EAX,1
	JBE	%%native
	HC_FRAME_SETUP 2
	PUSH	BYTE 0
	PUSH	DWORD 'Drv'
	CALL	ThrowHC
	UD2
%%drive:
	HC_FRAME_SETUP 2
	PUSH	BYTE 1
	PUSH	QWORD [RBP+16]
	CALL	DrvChkHC
	UD2
%%linear:
	MOV	RAX,[RSP+16]
	RET	16
%%native:
%endmacro
HOLYC_CPP Clus2BlkHC,Clus2BlkCpp,2,0,CLUS2BLK_CHECK
HOLYC_COMMAND ClusReadHC,ClusReadCpp,4
HOLYC_COMMAND ClusWriteHC,ClusWriteCpp,4
HOLYC_COMMAND ClusAllocHC,ClusAllocCpp,4
HOLYC_COMMAND FAT32AllocClusHC,FAT32AllocClusCpp,3,0,HC_CALL_DISK
HOLYC_COMMAND FAT32AllocContiguousClusHC,FAT32AllocContiguousClusCpp,2,0,HC_CALL_DISK
HOLYC_COMMAND FAT32FreeClusHC,FAT32FreeClusCpp,2,0,HC_CALL_DISK
HOLYC_COMMAND RedSeaAllocClusHC,RedSeaAllocClusCpp,2,0,HC_CALL_DISK
HOLYC_COMMAND RedSeaFreeClusHC,RedSeaFreeClusCpp,3,0,HC_CALL_DISK
HOLYC_COMMAND RedSeaFreeFreeLstHC,RedSeaFreeFreeLstGuestCpp,1,0,HC_CALL_DISK
HOLYC_COMMAND RedSeaFreeLstBuildHC,RedSeaFreeLstBuildCpp,1,0,HC_CALL_DISK
HOLYC_COMMAND RedSeaFmtHC,RedSeaFmtCpp,2,0,HC_CALL_DISK
HOLYC_COMMAND FAT32DirNewHC,FAT32DirNewCpp,4,0,HC_CALL_DISK
HOLYC_COMMAND RedSeaDirNewHC,RedSeaDirNewCpp,4,0,HC_CALL_DISK
HOLYC_COMMAND DirNewHC,DirNewCpp,4
HOLYC_COMMAND DirEntryDel2HC,DirEntryDel2Cpp,1,0,HC_CALL_USER
HOLYC_COMMAND DirTreeDelHC,DirTreeDelCpp,1
HOLYC_COMMAND DirTreeDel2HC,DirTreeDel2Cpp,1
HOLYC_COMMAND DirContextNewHC,DirContextNewGuestCpp,4,0,HC_CALL_PRINT_HEAP
HOLYC_COMMAND DirContextDelHC,DirContextDelGuestCpp,2,0,HC_CALL_USER
HOLYC_CPP Str2I64HC,Str2I64Cpp,3
HOLYC_COMMAND Str2DateHC,Str2DateGuestCpp,1,0,HC_CALL_USER
HOLYC_CPP Str2F64HC,Str2F64Cpp,2
HOLYC_PRINT StrScanHC,StrScanCpp,2,HC_PRINT_FRAME,HC_CALL_USER
HOLYC_CPP HelpHC,HelpCpp,0
HOLYC_COMMAND DocTopHC,DocTopCpp,1,0,HC_CALL_USER
HOLYC_CPP DocMaxHC,DocMaxCpp,1
HOLYC_CPP DocEdHC,DocEdCpp,2
HOLYC_COMMAND EdHC,EdGuestCpp,2,1
HOLYC_CPP PopUpEdHC,PopUpEdCpp,3
HOLYC_CPP EdLeftClickLinkHC,EdLeftClickLinkCpp,2
HOLYC_CPP DocEntryLinkHC,DocEntryLinkCpp,2
HOLYC_CPP ViewHC,ViewCpp,0
HOLYC_COMMAND HomeSetHC,HomeSetGuestCpp,1,0,HC_CALL_USER
HOLYC_CPP ToUpperHC,ToUpperCpp,1
HOLYC_COMMAND FileWriteHC,FileWriteGuestCpp,5,0,HC_CALL_PRINT_HEAP
HOLYC_CPP FSizeHC,FSizeCpp,1
HOLYC_COMMAND FOpenHC,FOpenGuestCpp,3,0,HC_CALL_USER
; The image stream has to stay on Adam's heap after the caller exits.
HOLYC_COMMAND FOpenImageHC,FOpenImageCpp,3,0,HC_CALL_USER,FOpenHC
HOLYC_COMMAND FCloseHC,FCloseGuestCpp,1,0,HC_CALL_USER

; KernelA.UHPP checks the CFile offsets. A hit in DskCFile.HC neither
; touches the cluster buffer nor changes file_clus_num.
%define CFile_DE_CLUS   96
%define CFile_DV        120
%define CFile_FBLK_NUM  128
%define CFile_CLUS      136
%define CFile_FILE_CLUS_NUM 144
%define CFile_MAX_BLK   152
%define CFile_CLUS_BUF  160
%macro FSET_CLUS_HIT 0
	MOV	RCX,[RSP+8]
	TEST	RCX,RCX
	JZ	%%change
	MOV	RAX,[RSP+16]
	CMP	RAX,[RCX+CFile_CLUS]
	JNE	%%change
	RET	32
%%change:
%endmacro

; DskCFile.HC copies a buffered sector without looking up another link.
; With spc=1 the sector number is also the file cluster index. Leave
; larger files, FFB_NEXT_BLK and all drive I/O to the full entry.
%macro FBLK_READ_COUNT 0
	CMP	QWORD [RSP+32],1
	JL	FBlkEmptyRead
	JNE	%%normal
	MOV	RAX,[RSP+8]
	TEST	RAX,RAX
	JZ	%%normal
	TEST	BYTE [RAX],16|64	; FF_CONTIGUOUS | FF_IMAGE_PREFIX
	JNZ	%%normal
	MOV	RDX,[RSP+24]
	CMP	RDX,0x7FFFFF
	JA	%%normal
	CMP	RDX,[RAX+CFile_FILE_CLUS_NUM]
	JNE	%%normal
	CMP	RDX,[RAX+CFile_MAX_BLK]
	JG	%%normal
	MOV	RCX,[RAX+CFile_DV]
	TEST	RCX,RCX
	JZ	%%normal
	CMP	QWORD [RCX+CDrv_SPC],1
	JNE	%%normal
	MOVZX	ECX,WORD [RCX+CDrv_FS_TYPE]
	AND	ECX,0x7FFF
	DEC	ECX
	CMP	ECX,1		; RedSea or FAT32, including a disabled drive
	JA	%%normal
	CMP	QWORD [RAX+CFile_CLUS_BUF],0
	JE	%%normal
	CMP	QWORD [RSP+16],0
	JE	%%normal
	PUSH	RSI
	PUSH	RDI
	MOV	RSI,[RAX+CFile_CLUS_BUF]
	MOV	RDI,[RSP+32]
	MOV	ECX,BLK_SIZE
	CLD
	REP MOVSB
	POP	RDI
	POP	RSI
	INC	RDX
	MOV	[RAX+CFile_FBLK_NUM],RDX
	MOV	EAX,1
	RET	32
%%normal:
%endmacro
%macro FBLK_WRITE_COUNT 0
	CMP	QWORD [RSP+32],0
	JLE	FBlkEmptyWrite
%endmacro
HOLYC_COMMAND FSetClusHC,FSetClusCpp,4,0,HC_CALL_CHECK,FSET_CLUS_HIT
; DskCFile.HC calls the parent with Clus2Blk(dv,c)+blk. The image
; extent checked before the call must still match the resulting sector.
%macro FBLK_PARENT 1
.mounted:
	PUSH	RBP
	MOV	RBP,RSP
	MOV	RAX,[RBP+16]
	PUSH	QWORD [RAX+CFile_DE_CLUS]
	PUSH	QWORD [RAX+CFile_DV]
	CALL	Clus2BlkHC
	ADD	RAX,[RBP+32]
	CMP	RAX,R13
	JNE	%%changed
	MOV	RAX,[RBP+16]
	PUSH	QWORD [RBP+40]
	PUSH	R13
	PUSH	QWORD [RBP+24]
	PUSH	QWORD [RAX+CFile_DV]
	CALL	%1 %+ .parent
	LEAVE
	RET	32
%%changed:
	XOR	EAX,EAX
	LEAVE
	RET	32
%endmacro
HOLYC_COMMAND FBlkReadHC,FBlkReadGuestCpp,4,0,HC_CALL_CHECK,FBLK_READ_COUNT
	FBLK_PARENT BlkReadHC
HOLYC_COMMAND FBlkWriteHC,FBlkWriteGuestCpp,4,0,HC_CALL_CHECK,FBLK_WRITE_COUNT
	FBLK_PARENT BlkWriteHC
FBlkEmptyRead:
	MOV	RCX,[RSP+8]
	TEST	RCX,RCX
	JZ	FBlkEmpty.fail
	JMP	FBlkEmpty
FBlkEmptyWrite:
	MOV	RCX,[RSP+8]
	TEST	RCX,RCX
	JZ	FBlkEmpty.fail
	TEST	BYTE [RCX],1	; FF_WRITE
	JZ	FBlkEmpty.fail
FBlkEmpty:
	CMP	QWORD [RCX+CFile_DV],0
	JE	.fail
	MOV	RDX,[RSP+24]
	MOV	RAX,0x7FFFFFFFFFFFFFFF	; FFB_NEXT_BLK
	CMP	RDX,RAX
	CMOVE	RDX,[RCX+CFile_FBLK_NUM]
	ADD	RDX,[RSP+32]
	DEC	RDX
	XOR	EAX,EAX
	CMP	RDX,[RCX+CFile_MAX_BLK]
	SETLE	AL
	RET	32
.fail:
	XOR	EAX,EAX
	RET	32

HOLYC_CPP FileAttrHC,FileAttrCpp,2
HOLYC_COMMAND CopySingleHC,CopySingleCpp,2,0,HC_CALL_PRINT_HEAP
HOLYC_COMMAND DelHC,DelGuestCpp,4
HOLYC_COMMAND CompressBufHC,CompressBufFromHolyC,3,0,HC_CALL_USER
HOLYC_COMMAND ExpandBufHC,ExpandBufCpp,2,0,HC_CALL_USER
HOLYC_CPP ArcCompressBufHC,ArcCompressBufCpp,1
HOLYC_CPP ArcFinishCompressionHC,ArcFinishCompressionCpp,1,1
HOLYC_CPP ArcExpandBufHC,ArcExpandBufCpp,1
HOLYC_COMMAND ArcCtrlNewHC,ArcCtrlNewCpp,2,0,HC_CALL_USER
HOLYC_COMMAND ArcCtrlDelHC,ArcCtrlDelCpp,1,0,HC_CALL_USER
HOLYC_COMMAND DirMkHC,DirMkGuestCpp,2,0,HC_CALL_PRINT_HEAP
HOLYC_CPP ISightPreviewHC,ISightPreviewCpp,0
HOLYC_CPP MacInfoHC,MacInfoCpp,2
HOLYC_CPP WebCamPreviewHC,WebCamPreviewCpp,1
HOLYC_CPP WebCamStartHC,WebCamStartCpp,1
HOLYC_CPP WebCamReadHC,WebCamReadCpp,3
HOLYC_CPP WebCamStopHC,WebCamStopCpp,0
HOLYC_CPP EFIStretchHC,EFIStretchCpp,1
HOLYC_CPP EFIDimHC,EFIDimCpp,1
HOLYC_COMMAND ScanFlagsHC,ScanFlagsCpp,3,0,HC_CALL_USER
BlkDevNextFreeSlotHC:
	HC_FRAME_SETUP 2
	TEST	DIL,DIL
	JNZ	.slot
	PUSH	BYTE 0
	CALL	Let2BlkDevTypeHC
	MOV	RDI,[RBP+16]
	MOV	RSI,[RBP+24]
.slot:
	CALL	BlkDevNextFreeSlotCpp
	TEST	RAX,RAX
	JNZ	HC_RETURN_2
	MOV	RAX,'BlkDev'
	PUSH	BYTE 0
	PUSH	RAX
	CALL	ThrowHC
	UD2
HOLYC_COMMAND BlkDevAddHC,BlkDevAddGuestCpp,4,0,HC_CALL_PRINT_HEAP
Let2DrvHC:
	HC_FRAME_SETUP 2
	CALL	Let2DrvLookupCpp
	TEST	EDX,EDX
	JZ	HC_RETURN_2
	CMP	BYTE [RBP+24],0
	JE	.null
	CMP	EDX,1		; CDrvLookup::BadDrive
	JNE	.invalid
	PUSH	BYTE 1
	PUSH	RAX
	CALL	DrvChkHC
	JMP	HC_RETURN_2
.invalid:
	PUSH	BYTE 0
	PUSH	DWORD 'Drv'
	CALL	ThrowHC
	UD2
.null:
	XOR	EAX,EAX
	JMP	HC_RETURN_2
EXTERN SysTryHC,SysUntryHC,FileGuard.release
; DskBlk.HC keeps the public block call on the stack through FBlkRead
; or FBlkWrite and releases the drive in its catch on a nested throw.
%macro BLK_TRANSFER 2
%1:
	HC_FRAME_SETUP 4
	XOR	R9D,R9D
	JMP	%%transfer
%ifidn %1,BlkWriteHC
EXTERN BlkWriteFileCpp
GLOBAL BlkWriteHC.file
.file:
	HC_FRAME_SETUP 4
	HC_FILE_BLOCKS R9
	MOV	R8,RBP
	CALL	BlkWriteFileCpp
	JMP	%%result
%endif
GLOBAL %1 %+ .execute
	HC_COMMAND_EXECUTE HC_CALL_DISK
%1 %+ .parent:
	HC_FRAME_SETUP 4
	MOV	R9,[RBP]
	MOV	R9,[R9+16]	; The calling FBlkRead or FBlkWrite owns this CFile.
%%transfer:
	MOV	R8,RBP
	CALL	%2
%%result:
	CMP	RAX,1
	JBE	HC_RETURN_4
	; DskBlk.HC checks the drive before calling DrvLock. Recover those
	; nested frames only for a rejected signature or device type.
	MOV	RCX,[RBP+16]
	DISK_DRIVE_CHECK RCX,%%bad_drv
	MOV	RDX,[RCX+CDrv_BD]
	DISK_DEVICE_CHECK RDX,R8D,%%bad_bd
	JMP	%%raise
%%bad_bd:
	PUSH	RCX
	CALL	DrvLockHC
	MOV	RAX,'BlkDev'
	JMP	%%raise
%%bad_drv:
	PUSH	BYTE 1
	PUSH	RCX
	CALL	DrvChkHC
	MOV	EAX,'Drv'
%%raise:
	PUSH	BYTE 0
	PUSH	RAX
	CALL	ThrowHC
	UD2
; The public transfer's handler covers nested image I/O too.
; FBlkRead and FBlkWrite take the mapped block number in R13.
GLOBAL %1 %+ .image
%1 %+ .image:
	PUSH	RBP
	PUSH	R13
	MOV	RBP,RDI
	MOV	R13,R9
	PUSH	R8
	PUSH	RCX
	PUSH	RDX
	PUSH	RSI
	CALL	F %+ %1 %+ .mounted
	POP	R13
	POP	RBP
	RET
%1 %+ .end:
%endmacro
BLK_TRANSFER BlkReadHC,BlkReadGuestCpp
BLK_TRANSFER BlkWriteHC,BlkWriteGuestCpp
HOLYC_COMMAND BlkWriteZeroHC,BlkWriteZeroCpp,3,0,HC_CALL_USER
HOLYC_COMMAND FmtHC,FmtCpp,4,0,HC_CALL_PRINT_HEAP
HOLYC_CPP YorNHC,YorNCpp,0
HOLYC_COMMAND StrPrintFlagsHC,StrPrintFlagsCpp,3,0,HC_CALL_PRINT
HOLYC_COMMAND GetOutOfDollarHC,GetOutOfDollar,0,0,HC_CALL_USER
HOLYC_CPP AreYouSureHC,AreYouSureCpp,0
; Heap hooks run under the original MAlloc or Free frame. They may
; change registers held by a native caller of the print adapters.
%macro PRINT_HEAP 1
	PUSH	RBX
	PUSH	R12
	PUSH	R13
	PUSH	R14
	PUSH	R15
%ifidni %1,_MALLOC
	PUSH	BYTE 0
	PUSH	144	; STR_LEN
%else
	PUSH	RAX
%endif
	CALL	%1
	CLD
	POP	R15
	POP	R14
	POP	R13
	POP	R12
	POP	RBX
%endmacro

StrPrintJoinHC:
	HC_FRAME_SETUP 0
	XOR	EAX,EAX
	CMP	QWORD [RBP+16],0
	JNE	.format
	CMP	QWORD [RBP+24],0
	JE	.format
	PRINT_HEAP _MALLOC
.format:
	MOV	R8,RAX
	MOV	RDI,[RBP+16]
	MOV	RSI,[RBP+24]
	MOV	RDX,[RBP+32]
	MOV	RCX,[RBP+40]
	CALL	StrPrintJoinGuest
	JMP	HC_RETURN_4

; %p and %P format an address in StrPrintJoin's bounded temporary.
EXTERN StrPrintFunSegHC.temp
GLOBAL StrPrintJoinHC.pointer
.pointer:
	PUSH	RBP
	MOV	RBP,RDI
	PUSH	R8
	PUSH	RCX
	PUSH	RDX
	PUSH	RSI
	CALL	StrPrintFunSegHC.temp
	POP	RBP
	RET

; Keep nested allocations and their releases in StrPrintJoin's frame.
GLOBAL StrPrintJoinHC.execute
.execute:
	CALL	HC_INVOKE_USER
	CALL	RDX
	JMP	HC_INVOKE_LEAVE

; %S and %Z call the named lookup with StrPrintJoin's HolyC frame.
GLOBAL StrPrintJoinHC.definition
.definition:
	PUSH	RBP
	MOV	RBP,RDI
	PUSH	RSI
	TEST	CL,CL
	JNZ	.sub
	CALL	DefineHC
	POP	RBP
	RET
.sub:
	PUSH	RDX
	CALL	DefineSubHC
	POP	RBP
	RET
.end:

%undef HC_SHARED_RETURNS
HOLYC_PRINT StrPrintHC,StrPrintJoinHC,2,HC_JOIN
HOLYC_PRINT CatPrintHC,StrPrintJoinHC,2,HC_JOIN
HOLYC_PRINT MStrPrintHC,StrNewHC,1,HC_JOIN
HOLYC_PRINT MStrPrintImageHC,StrNewHC,1,HC_JOIN
HOLYC_PRINT PrintHC,PutSHC,1,HC_JOIN
HOLYC_PRINT PrintErrHC,PrintErrBuf,1,HC_JOIN,HC_CALL_PRINT_HEAP
HOLYC_PRINT PrintWarnHC,PrintWarnBuf,1,HC_JOIN,HC_CALL_PRINT_HEAP
%define HC_SHARED_RETURNS
HOLYC_CPP PutHexHC,PutHexCpp,2
HOLYC_CPP StrPrintHexHC,StrPrintHexCpp,3
HOLYC_CPP MPrintDateHC,MPrintDateCpp,1
HOLYC_CPP MPrintTimeHC,MPrintTimeCpp,1
HOLYC_CPP CtrlFindUniqueHC,CtrlFindUniqueCpp,2
HOLYC_COMMAND CtrlsUpdateHC,CtrlsUpdate,1,0,HC_CALL_USER
HOLYC_CPP CtrlInsideRectHC,CtrlInsideRectCpp,3,1
HOLYC_COMMAND CtrlInsideHC,CtrlInside,3,0,HC_CALL_USER
HOLYC_COMMAND WinScrollsInitHC,WinScrollsInitCpp,1,0,HC_CALL_USER
HOLYC_CPP WinDerivedScrollValsUpdateHC,WinDerivedScrollValsUpdateCpp,1
HOLYC_CPP DrawWinScrollHC,DrawWinScrollCpp,2
%macro SCROLL_CLICK 1
	HC_FRAME_SETUP 4
	MOV	R8,RBP
	LEA	R9,[REL .divide]
	CALL	%1
	TEST	RAX,RAX
	JZ	HC_RETURN_4
	PUSH	QWORD [RBP+16]
	CALL	RAX
	JMP	HC_RETURN_4
.divide:
	; IntDivZero must find the click handler and its four stack arguments.
	PUSH	RBP
	MOV	RBP,RDX
	MOV	RAX,RDI
	CQO
	IDIV	RSI
	POP	RBP
	RET
%endmacro
LeftClickHWinScrollHC:
	SCROLL_CLICK LeftClickHWinScrollCpp
LeftClickVWinScrollHC:
	SCROLL_CLICK LeftClickVWinScrollCpp
HOLYC_COMMAND WheelChangeWinScrollHC,WheelChangeWinScrollCpp,2,0,HC_CALL_USER
HOLYC_COMMAND ViewAnglesNewHC,ViewAnglesNewCpp,1,0,HC_CALL_USER
HOLYC_COMMAND ViewAnglesDelHC,ViewAnglesDelCpp,1,0,HC_CALL_USER
HOLYC_CPP DrawViewAnglesCtrlHC,DrawViewAnglesCtrlCpp,2
HOLYC_CPP UpdateDerivedViewAnglesCtrlHC,UpdateDerivedViewAnglesCtrlCpp,1
HOLYC_COMMAND LeftClickViewAnglesHC,LeftClickViewAnglesCpp,4,0,HC_CALL_USER
HOLYC_CPP MenuSubEntryFindHC,MenuSubEntryFindCpp,2
HOLYC_COMMAND MenuEntryFindHC,MenuEntryFindCpp,2,0,HC_CALL_USER
HOLYC_COMMAND MenuNewHC,MenuNewCpp,3,0,HC_CALL_USER
HOLYC_COMMAND MenuFileHC,MenuFileCpp,3,0,HC_CALL_PRINT_HEAP
HOLYC_COMMAND MenuDelHC,MenuDelCpp,1,0,HC_CALL_USER
HOLYC_COMMAND MenuPushHC,MenuPushCpp,1
HOLYC_COMMAND MenuFilePushHC,MenuFilePushCpp,1
HOLYC_COMMAND MenuPopHC,MenuPopCpp,0,0,HC_CALL_USER
HOLYC_CPP WinZBufUpdateHC,WinZBufUpdateCpp,0
HOLYC_CPP TextCharHC,TextCharCpp,5
HOLYC_CPP TextLenStrHC,TextLenStrCpp,6
HOLYC_CPP TextLenAttrStrHC,TextLenAttrStrCpp,5
HOLYC_CPP TextLenAttrHC,TextLenAttrCpp,5
TextPrintHC:
	HC_FRAME_ENTER
	MOV	RDI,[RBP+16]
	MOV	RSI,[RBP+24]
	MOV	RDX,[RBP+32]
	MOV	RCX,[RBP+40]
	MOV	R8,[RBP+48]
	LEA	R9,[RBP+56]
	HC_FRAME_CALL TextPrintCpp
	RET
HOLYC_CPP TextRectHC,TextRectCpp,5
HOLYC_CPP TextBorderHC,TextBorderCpp,7
HOLYC_CPP DocDisplayHC,DocDisplayCpp,1
HOLYC_CPP DocBorderHC,DocBorderCpp,1
HOLYC_CPP DocCharDistHC,DocCharDistCpp,3
HOLYC_CPP DocDelToNumHC,DocDelToNum,2
HOLYC_CPP DocDelToEntryHC,DocDelToEntry,3
HOLYC_CPP DocBorderLstDrawHC,DocBorderLstDraw,1
HOLYC_COMMAND DocGetKeyHC,DocGetKeyGuestCpp,1,0,HC_CALL_USER
HOLYC_COMMAND DocScanLineHC,DocScanLineGuestCpp,4,0,HC_CALL_USER
HOLYC_COMMAND GetI64HC,GetI64GuestCpp,4,0,HC_CALL_PRINT_HEAP
HOLYC_COMMAND GetF64HC,GetF64Cpp,4,0,HC_CALL_PRINT_HEAP
HOLYC_COMMAND GetDateHC,GetDateCpp,4,0,HC_CALL_PRINT_HEAP
HOLYC_COMMAND DocCenterHC,DocCenterCpp,2
HOLYC_CPP DocCollapseHC,DocCollapseCpp,2
HOLYC_CPP DocBottomHC,DocBottomCpp,1
HOLYC_CPP DocClearHC,DocClearCpp,2
HOLYC_CPP DocCursorHC,DocCursorCpp,2,1
HOLYC_CPP DocHighlightCursorHC,DocHighlightCursorCpp,2,1
HOLYC_CPP DocScrollHC,DocScrollCpp,2,1
HOLYC_CPP NowHC,NowCpp,0
HOLYC_CPP Struct2DateHC,Struct2DateCpp,1
HOLYC_CPP Date2StructHC,Date2StructCpp,2
HOLYC_CPP YearStartDateHC,YearStartDateCpp,1
HOLYC_CPP DayOfWeekHC,DayOfWeekCpp,1
HOLYC_CPP NowDateTimeStructHC,NowDateTimeStructCpp,1
HOLYC_CPP Bcd2BinHC,Bcd2BinCpp,1
HOLYC_CPP FirstDayOfMonHC,FirstDayOfMonCpp,1
HOLYC_CPP LastDayOfMonHC,LastDayOfMonCpp,1
HOLYC_CPP FirstDayOfYearHC,FirstDayOfYearCpp,1
HOLYC_CPP LastDayOfYearHC,LastDayOfYearCpp,1
HOLYC_COMMAND DocCutHC,DocCutCpp,3,0,HC_CALL_USER
HOLYC_COMMAND DocCopyHC,DocCopyCpp,3,0,HC_CALL_USER
HOLYC_CPP ClipDelHC,ClipDelCpp,0
HOLYC_CPP ClipCopyHC,ClipCopyCpp,1
HOLYC_CPP ClipCutHC,ClipCutCpp,1
HOLYC_CPP ClipPasteHC,ClipPasteCpp,1
HOLYC_COMMAND SysMacroStripKeyHC,SysMacroStripKeyCpp,3,0,HC_CALL_USER
HOLYC_COMMAND Cmd2MTHC,Cmd2MT,1,0,HC_CALL_PRINT_HEAP
HOLYC_COMMAND SysMacro2StrHC,SysMacro2StrCpp,1,0,HC_CALL_USER
HOLYC_COMMAND PlaySysMacroHC,PlaySysMacroCpp,1,0,HC_CALL_PRINT_HEAP
HOLYC_COMMAND EdInsCapturedMacroHC,EdInsCapturedMacroCpp,0,0,HC_CALL_PRINT_HEAP
HOLYC_CPP PopUpMacroMenuHC,PopUpMacroMenuCpp,0
HOLYC_COMMAND MacroTaskHC,MacroTaskCpp,1,0,HC_CALL_USER
HOLYC_CPP EdMacroUtilHC,EdMacroUtilCpp,0
HOLYC_COMMAND DocTreeFindHC,DocTreeFindCpp,5,0,HC_CALL_PRINT_HEAP
HOLYC_COMMAND DocTreeFFindHC,DocTreeFFindCpp,2,0,HC_CALL_USER
HOLYC_COMMAND DocTreeMakeHC,DocTreeMakeCpp,2,0,HC_CALL_PRINT_HEAP
HOLYC_COMMAND DocTreeWriteJoinHC,DocTreeWriteJoin,6,0,HC_CALL_PRINT_HEAP
HOLYC_COMMAND DocTreeAppendJoinHC,DocTreeAppendJoin,6,0,HC_CALL_PRINT_HEAP
HOLYC_COMMAND ExeDocHC,ExeDocCpp,2,0,HC_CALL_DISK
HOLYC_COMMAND DocTreeExeHC,DocTreeExeCpp,2,0,HC_CALL_USER
HOLYC_COMMAND DocTreeFExeHC,DocTreeFExeCpp,2,0,HC_CALL_USER
HOLYC_COMMAND RegCacheHC,RegCacheCpp,0,0,HC_CALL_USER
HOLYC_COMMAND RegDftHC,RegDftCpp,3,0,HC_CALL_PRINT_HEAP
HOLYC_COMMAND RegExeHC,RegExeCpp,1,0,HC_CALL_USER
HOLYC_PRINT RegWriteHC,RegWriteCpp,2,HC_PRINT_FRAME,HC_CALL_USER
HOLYC_COMMAND RegCntHC,RegCntCpp,1,0,HC_CALL_USER
HOLYC_PRINT RegAppendHC,RegAppendCpp,2,HC_PRINT_FRAME,HC_CALL_USER
HOLYC_COMMAND RegInitHC,RegInitCpp,0,0,HC_CALL_PRINT_HEAP
HOLYC_COMMAND AOnceFlushHC,AOnceFlushCpp,0,0,HC_CALL_PRINT_HEAP
HOLYC_COMMAND OnceFlushHC,OnceFlushCpp,0,0,HC_CALL_PRINT_HEAP
HOLYC_PRINT AOnceHC,AOnceCpp,1,HC_PRINT_FRAME,HC_CALL_PRINT_HEAP
HOLYC_PRINT OnceHC,OnceCpp,1,HC_PRINT_FRAME,HC_CALL_PRINT_HEAP
HOLYC_PRINT AOnceDrvHC,AOnceDrvCpp,2,HC_PRINT_FRAME,HC_CALL_PRINT_HEAP
HOLYC_PRINT OnceDrvHC,OnceDrvCpp,2,HC_PRINT_FRAME,HC_CALL_PRINT_HEAP
HOLYC_COMMAND OnceExeHC,OnceExeCpp,0,0,HC_CALL_DISK
; Fixed arguments followed by the HolyC inline variadic arguments.
%macro DOC_TREE_PRINT 3
%1:
	HC_FRAME_ENTER
	MOV	RDI,[RBP+16]
	MOV	RSI,[RBP+24]
	MOV	RDX,[RBP+32]
	MOV	RCX,[RBP+40]
%if %3=4
	MOV	R8,[RBP+48]
	LEA	R9,[RBP+56]
%else
	LEA	R8,[RBP+48]
%endif
	AND	RSP,-16
	HC_FRAME_STACK 6,1
	CALL	%2
	JMP	HC_RETURN_0
	HC_COMMAND_EXECUTE HC_CALL_USER
%endmacro
DOC_TREE_PRINT DocTreeWriteHC,DocTreeWriteCpp,4
DOC_TREE_PRINT DocTreeAppendHC,DocTreeAppendCpp,4
DOC_TREE_PRINT DocTreeFWriteHC,DocTreeFWriteCpp,3
DOC_TREE_PRINT DocTreeFAppendHC,DocTreeFAppendCpp,3
HOLYC_COMMAND DocBinsValidateHC,DocBinsValidateGuestCpp,1,0,HC_CALL_USER
HOLYC_PRINT DocPrintHC,DocPrint,2,HC_PRINT_FRAME,HC_CALL_USER
HOLYC_CPP RawPutCharHC,RawPutChar,1
HOLYC_CPP VGAFlushHC,VGAFlush,0
HOLYC_CPP WallPaperHC,WallPaper,1
HOLYC_CPP DrawTermBttnHC,DrawTermBttn,2
HOLYC_CPP LeftClickTermBttnHC,LeftClickTermBttn,4
HOLYC_CPP WinDerivedValsUpdateHC,WinDerivedValsUpdate,1
HOLYC_CPP WinInsideHC,WinInside,4,1
GLOBAL HDMicReadHC
EXTERN HDMicReadCpp
HOLYC_CPP HDMicReadHC,HDMicReadCpp,2
HOLYC_CPP SndTaskEndCBHC,SndTaskEndCBCpp,0
HOLYC_CPP SawHC,SawCpp,2
HOLYC_CPP FullSawHC,FullSawCpp,2
HOLYC_CPP CawHC,CawCpp,2
HOLYC_CPP FullCawHC,FullCawCpp,2
HOLYC_CPP TriHC,TriCpp,2
HOLYC_CPP FullTriHC,FullTriCpp,2
HOLYC_CPP BeatHC,BeatCpp,0
HOLYC_CPP MusicSetOctaveHC,MusicSetOctaveCpp,1
HOLYC_CPP MusicSetMeterHC,MusicSetMeterCpp,1
HOLYC_CPP MusicSetNoteLenHC,MusicSetNoteLenCpp,1
HOLYC_CPP Note2OnaHC,Note2OnaCpp,2
HOLYC_CPP Ona2NoteHC,Ona2NoteCpp,1
HOLYC_CPP Ona2OctaveHC,Ona2OctaveCpp,1
HOLYC_CPP PlayHC,PlayCpp,2
HOLYC_CPP MusicSettingsRstHC,MusicSettingsRstCpp,0
HOLYC_CPP CurSongTaskHC,CurSongTaskCpp,0
HOLYC_CPP SoundEffectEndTaskCBHC,SoundEffectEndTaskCBCpp,0
HOLYC_CPP SoundEffectTaskHC,SoundEffectTaskCpp,1
HOLYC_CPP NoiseHC,NoiseCpp,3
HOLYC_CPP SweepHC,SweepCpp,3
HOLYC_COMMAND PutFileLinkHC,PutFileLinkGuestCpp,4,0,HC_CALL_PRINT_HEAP
HOLYC_COMMAND OneTimePopUpHC,OneTimePopUpCpp,3,0,HC_CALL_PRINT_HEAP
HOLYC_COMMAND RegOneTimePopUpHC,RegOneTimePopUpGuestCpp,2,0,HC_CALL_PRINT_HEAP
HOLYC_COMMAND InsRegHC,InsRegCpp,2,0,HC_CALL_PRINT_HEAP
HOLYC_COMMAND InsReregHC,InsReregCpp,1,0,HC_CALL_USER
HOLYC_COMMAND InsUnregHC,InsUnregCpp,1,0,HC_CALL_USER
%undef HC_SHARED_RETURNS

CALL_HOLYC_CALLBACK CallHolyC1,1
CALL_HOLYC_CALLBACK CallHolyC2,2
CALL_HOLYC_CALLBACK CallHolyC3,3
CALL_HOLYC_CALLBACK CallHolyC4,4
CALL_HOLYC_CALLBACK CallHolyC5,5

CallModuleMain:
CallHolyC0:
	PUSH	RBP
	MOV	RBP,RSP
	PUSH	RBX
	PUSH	R12
	PUSH	R13
	PUSH	R14
	PUSH	R15
	SUB	RSP,8
	CALL	RDI
	CLD
	ADD	RSP,8
	POP	R15
	POP	R14
	POP	R13
	POP	R12
	POP	RBX
	POP	RBP
	RET

; System V entry used by the freestanding C++ compiler for aggregate copies.
; Unlike _MEMCPY, return the original destination and leave argument cleanup
; to the caller.
memcpy:
	MOV	RAX,RDI
	MOV	RCX,RDX
	CLD
	REP MOVSB
	RET
.end:

; System V memset takes a byte value in ESI and returns the original pointer.
; Keep the HolyC _MEMSET entry and its advanced-pointer return unchanged.
memset:
	MOV	R8,RDI
	MOV	EAX,ESI
	MOV	RCX,RDX
	CLD
	REP STOSB
	MOV	RAX,R8
	RET
.end:

_MEMCPY:
	PUSH	RBP
	MOV	RBP,RSP
	PUSH	RSI
	PUSH	RDI
	CLD
	MOV	RDI,[RBP+16]
	MOV	RSI,[RBP+24]
	MOV	RCX,[RBP+32]
	REP MOVSB
	MOV	RAX,RDI
	POP	RDI
	POP	RSI
	POP	RBP
	RET	24

%macro MEMSET 2
%1:
	PUSH	RBP
	MOV	RBP,RSP
	PUSH	RDI
	CLD
	MOV	RDI,[RBP+16]
	MOV	RAX,[RBP+24]
	MOV	RCX,[RBP+32]
	REP %2
	MOV	RAX,RDI
	POP	RDI
	POP	RBP
	RET	24
%endmacro

%define MEMSET_U8_BYTES 16
_MEMSET:
	PUSH	RBP
	MOV	RBP,RSP
	PUSH	RDI
	CLD
	MOV	RDI,[RBP+16]
	MOV	RAX,[RBP+24]
	MOV	RCX,[RBP+32]
	PUSHFQ
	AND	RCX,-MEMSET_U8_BYTES
	JZ	.tail
.block:
	; Preserve byte stores in address order, including on device mappings.
%assign memset_u8_index 0
%rep MEMSET_U8_BYTES
	MOV	BYTE [RDI+memset_u8_index],AL
%assign memset_u8_index memset_u8_index+1
%endrep
%undef memset_u8_index
	ADD	RDI,MEMSET_U8_BYTES
	SUB	RCX,MEMSET_U8_BYTES
	JNZ	.block
.tail:
	MOV	RCX,[RBP+32]
	AND	ECX,MEMSET_U8_BYTES-1
	POPFQ
	REP STOSB
	MOV	RAX,RDI
	POP	RDI
	POP	RBP
	RET	24
%undef MEMSET_U8_BYTES

MEMSET _MEMSET_U16,STOSW

%define MEMSET_U32_WORDS 16
_MEMSET_U32:
	PUSH	RBP
	MOV	RBP,RSP
	PUSH	RDI
	CLD
	MOV	RDI,[RBP+16]
	MOV	RAX,[RBP+24]
	MOV	RCX,[RBP+32]
	PUSHFQ
	AND	RCX,-MEMSET_U32_WORDS
	JZ	.tail
.block:
	; Keep 32-bit stores in address order, including on device mappings.
%assign memset_u32_index 0
%rep MEMSET_U32_WORDS
	MOV	DWORD [RDI+memset_u32_index*4],EAX
%assign memset_u32_index memset_u32_index+1
%endrep
%undef memset_u32_index
	ADD	RDI,MEMSET_U32_WORDS*4
	SUB	RCX,MEMSET_U32_WORDS
	JNZ	.block
.tail:
	MOV	RCX,[RBP+32]
	AND	ECX,MEMSET_U32_WORDS-1
	POPFQ
	REP STOSD
	MOV	RAX,RDI
	POP	RDI
	POP	RBP
	RET	24
%undef MEMSET_U32_WORDS

MEMSET _MEMSET_I64,STOSQ

_MEMCMP:
	PUSH	RBP
	MOV	RBP,RSP
	PUSH	RSI
	PUSH	RDI
	CLD
	MOV	RSI,[RBP+16]
	MOV	RDI,[RBP+24]
	MOV	RCX,[RBP+32]
	XOR	RAX,RAX
	REPE CMPSB
	JZ	.done
	MOV	AL,1
	JA	.done
	MOV	RAX,-1
.done:
	POP	RDI
	POP	RSI
	POP	RBP
	RET	24

_BEQU:
	PUSH	RBP
	MOV	RBP,RSP
	XOR	EAX,EAX
	MOV	RDX,[RBP+32]
	MOV	RBX,[RBP+16]
	MOV	RCX,[RBP+24]
	TEST	RDX,RDX
	JZ	.clear
	BTS	QWORD [RBX],RCX
	JMP	.old
.clear:
	BTR	QWORD [RBX],RCX
.old:
	ADC	AL,0
	POP	RBP
	RET	24

_LBEQU:
	PUSH	RBP
	MOV	RBP,RSP
	XOR	RAX,RAX
	MOV	RDX,[RBP+32]
	MOV	RBX,[RBP+16]
	MOV	RCX,[RBP+24]
	TEST	RDX,RDX
	JZ	.clear
	LOCK BTS QWORD [RBX],RCX
	JMP	.old
.clear:
	LOCK BTR QWORD [RBX],RCX
.old:
	ADC	AL,0
	POP	RBP
	RET	24

_CALL:
	PUSH	RBP
	MOV	RBP,RSP
	MOV	RAX,[RBP+16]
	TEST	RAX,RAX
	JZ	.done
	CALL	RAX
.done:
	POP	RBP
	RET	8

_CALL_IND:
	PUSH	RBP
	MOV	RBP,RSP
	PUSH	RSI
	PUSH	RDI
	MOV	RDX,[RBP+16]
	MOV	RCX,[RBP+24]
	LEA	RSI,[RBP+32]
	SHL	RCX,3
	SUB	RSP,RCX
	MOV	RDI,RSP
	REP MOVSB
	TEST	RDX,RDX
	JZ	.missing
	CALL	RDX
	POP	RDI
	POP	RSI
	POP	RBP
	RET

.missing:
	MOV	RCX,[RBP+24]
	SHL	RCX,3
	ADD	RSP,RCX
	XOR	RAX,RAX
	POP	RDI
	POP	RSI
	POP	RBP
	RET

_CALLEXTNUM:
	PUSH	RBP
	MOV	RBP,RSP
	PUSH	RSI
	PUSH	RDI
	MOV	RDX,[RBP+16]
	MOV	RCX,[RBP+24]
	LEA	RSI,[RBP+32]
	SHL	RCX,3
	SUB	RSP,RCX
	MOV	RDI,RSP
	REP MOVSB
	MOV	RAX,[REL ext]
	MOV	RAX,[RAX+RDX*8]
	TEST	RAX,RAX
	JZ	.missing
	CALL	RAX
	POP	RDI
	POP	RSI
	POP	RBP
	RET

.missing:
	MOV	RCX,[RBP+24]
	SHL	RCX,3
	ADD	RSP,RCX
	POP	RDI
	POP	RSI
	POP	RBP
	RET

_CALLEXTSTR:
	PUSH	RBP
	MOV	RBP,RSP
	PUSH	RSI
	PUSH	RDI
	MOV	RCX,[RBP+24]
	LEA	RSI,[RBP+32]
	SHL	RCX,3
	SUB	RSP,RCX
	MOV	RDI,RSP
	REP MOVSB
	MOV	RSI,[RBP+16]

	MOV	RCX,1
	XOR	RAX,RAX
	MOV	RDI,[FS:RAX+CTask_HASH_TABLE]
	MOV	RBX,HTT_FUN|HTT_EXPORT_SYS_SYM
	CALL	SYS_HASH_FIND
	JZ	.missing

	TEST	DWORD [RAX+CHash_TYPE],HTT_FUN
	JZ	.export
	MOV	RAX,[RAX+CHashFun_EXE_ADDR]
	JMP	.call
.export:
	MOV	RAX,[RAX+CHashExport_VAL]
.call:
	TEST	RAX,RAX
	JZ	.missing
	CALL	RAX
	POP	RDI
	POP	RSI
	POP	RBP
	RET

.missing:
	MOV	RCX,[RBP+24]
	SHL	RCX,3
	ADD	RSP,RCX
	POP	RDI
	POP	RSI
	POP	RBP
	RET

; Call the HolyC variadic entry with a name and an empty argument list.
CallExtStr0:
	MOV	RSI,RDI
	LEA	RDI,[REL .call]
	JMP	CallHolyC0
.call:
	PUSH	0
	PUSH	RSI
	CALL	_CALLEXTSTR
	ADD	RSP,16
	RET
; The callback can be a HolyC function with its own register allocation.
; Keep BlkDevInit's frame under CallExtStr and remove the variadic arguments.
CallExtStr2:
	PUSH	RBP
	PUSH	RBX
	PUSH	R12
	PUSH	R13
	PUSH	R14
	PUSH	R15
	MOV	RBP,RDI
	PUSH	RCX
	PUSH	RDX
	PUSH	BYTE 2
	PUSH	RSI
	CALL	_CALLEXTSTR
	ADD	RSP,32
	CLD
	POP	R15
	POP	R14
	POP	R13
	POP	R12
	POP	RBX
	POP	RBP
	RET
.end:

_BIT_FIELD_OR_U32:
	PUSH	RBP
	MOV	RBP,RSP
	MOV	RBX,[RBP+24]
	SHR	RBX,3
	ADD	RBX,[RBP+16]
	MOV	RAX,[RBP+32]
	MOV	RCX,[RBP+24]
	AND	CL,7
	SHL	RAX,CL
	OR	QWORD [RBX],RAX
	POP	RBP
	RET	24

_BIT_FIELD_EXT_U32:
	PUSH	RBP
	MOV	RBP,RSP
	MOV	RBX,[RBP+24]
	MOV	RCX,RBX
	SHR	RBX,3
	ADD	RBX,[RBP+16]
	MOV	RDX,[RBX]
	AND	CL,7
	SHR	RDX,CL
	MOV	RCX,[RBP+32]
	MOV	RAX,1
	SHL	RAX,CL
	DEC	RAX
	AND	RAX,RDX
	POP	RBP
	RET	24

_CLAMP_I64:
	PUSH	RBP
	MOV	RBP,RSP
	MOV	RAX,[RBP+16]
	MOV	RCX,[RBP+24]
	MOV	RDX,[RBP+32]
	CMP	RAX,RCX
	CMOVL	RAX,RCX
	CMP	RAX,RDX
	CMOVG	RAX,RDX
	POP	RBP
	RET	24

_CLAMP_U64:
	PUSH	RBP
	MOV	RBP,RSP
	MOV	RAX,[RBP+16]
	MOV	RCX,[RBP+24]
	MOV	RDX,[RBP+32]
	CMP	RAX,RCX
	CMOVB	RAX,RCX
	CMP	RAX,RDX
	CMOVA	RAX,RDX
	POP	RBP
	RET	24

%macro REP_IO 3
%1:
	PUSH	RBP
	MOV	RBP,RSP
	PUSH	%3
	MOV	%3,[RBP+16]
	MOV	RDX,[RBP+32]
	MOV	RCX,[RBP+24]
	REP %2
	POP	%3
	POP	RBP
	RET	24
%endmacro

REP_IO _REP_IN_U32,INSD,RDI
REP_IO _REP_IN_U16,INSW,RDI
REP_IO _REP_IN_U8,INSB,RDI
REP_IO _REP_OUT_U32,OUTSD,RSI
REP_IO _REP_OUT_U16,OUTSW,RSI
REP_IO _REP_OUT_U8,OUTSB,RSI

%macro XCHG_HC 3
%1:
	PUSH	RBP
	MOV	RBP,RSP
	MOV	RDX,[RBP+16]
%ifidni %2,AL
	MOVZX	EAX,BYTE [RBP+24]
%elifidni %2,AX
	MOVZX	EAX,WORD [RBP+24]
%else
	MOV	%2,[RBP+24]
%endif
%if %3
	LOCK XCHG [RDX],%2
%else
	XCHG	[RDX],%2
%endif
	POP	RBP
	RET	16
%endmacro

XCHG_HC _XCHG_I64,RAX,0
XCHG_HC _XCHG_U32,EAX,0
XCHG_HC _XCHG_U16,AX,0
XCHG_HC _XCHG_U8,AL,0
XCHG_HC _LXCHG_I64,RAX,1
XCHG_HC _LXCHG_U32,EAX,1
XCHG_HC _LXCHG_U16,AX,1
XCHG_HC _LXCHG_U8,AL,1

; SysV adapter. CPUID writes RBX, which C++ callers expect to keep.
CPUId:
	PUSH	RBX
	PUSH	RSI
	PUSH	RDI
	XOR	ECX,ECX
	CALL	_CPUID
	POP	RBX
	RET
.end:

_CPUID:
	PUSH	RBP
	MOV	RBP,RSP
	PUSH	RSI
	MOV	RAX,[RBP+16]
	CPUID
	MOV	RSI,[RBP+24]
	MOV	[RSI],RAX
	MOV	[RSI+8],RBX
	MOV	[RSI+16],RCX
	MOV	[RSI+24],RDX
	POP	RSI
	POP	RBP
	RET	16

SET_GS_BASE:
	PUSH	RCX
	MOV	ECX,0xC0000101
	JMP	SHORT SET_SEG_BASE
SET_FS_BASE:
	PUSH	RCX
	MOV	ECX,0xC0000100
SET_SEG_BASE:
	PUSH	RDX
	MOV	RDX,RAX
	SHR	RDX,32
	WRMSR
	POP	RDX
	POP	RCX
_RET:
	RET

_SET_MSR:
	PUSH	RBP
	MOV	RBP,RSP
	MOV	RAX,[RBP+24]
	MOV	RDX,RAX
	SHR	RDX,32
	MOV	RCX,[RBP+16]
	WRMSR
	POP	RBP
	RET	16

SysHlt:
_SYS_HLT:
	CLI
.halt:
	HLT
	JMP	.halt

; Keep the camera window adapters after the existing source links.
%define HC_SHARED_RETURNS
EXTERN WebCamWindowCpp,WebCamWindowTaskCpp,WebCamWindowEndCpp
GLOBAL WebCamWindowHC,WebCamWindowTaskHC,WebCamWindowEndHC
HOLYC_CPP WebCamWindowHC,WebCamWindowCpp,1
HOLYC_CPP WebCamWindowTaskHC,WebCamWindowTaskCpp,1
HOLYC_CPP WebCamWindowEndHC,WebCamWindowEndCpp,0
%undef HC_SHARED_RETURNS
HOLYC_COMMAND DocPutSHC,DocPutSCpp,2,0,HC_CALL_USER
HOLYC_COMMAND DocPutSBoundedHC,DocPutSBoundedCpp,4,0,HC_CALL_USER,DocPutSHC
%define HC_SHARED_RETURNS
EXTERN TermBttnNew,WallPaperInitCpp
GLOBAL TermBttnNewHC,WallPaperInitHC
HOLYC_CPP TermBttnNewHC,TermBttnNew,0
HOLYC_CPP WallPaperInitHC,WallPaperInitCpp,0
SECTION .note.GNU-stack noalloc noexec nowrite progbits
