#pragma once

#include "BootMedia.hpp"
#include "TestMediaWrite.hpp"
#include "Bootstrap/RedSeaMedia.hpp"
#include "Bootstrap/MapLinks.hpp"
#include "../Adam/God/GodBible.UHPP"
#include "../Adam/Opt/Boot/BootDVD.UHPP"
#include "../Kernel/KernelA.UHPP"
#include "../Kernel/KStart16.UHPP"

#include <algorithm>
#include <array>
#include <bit>
#include <cerrno>
#include <chrono>
#include <csignal>
#include <fcntl.h>
#include <iomanip>
#include <initializer_list>
#include <iostream>
#include <map>
#include <poll.h>
#include <regex>
#include <set>
#include <span>
#include <sstream>
#include <string>
#include <sys/mman.h>
#include <sys/socket.h>
#include <sys/stat.h>
#include <sys/wait.h>
#include <thread>
#include <unistd.h>
#include <utility>

namespace fs = std::filesystem;
using namespace std::chrono_literals;
using Clock = std::chrono::steady_clock;
using namespace std::string_view_literals;

inline constexpr auto DVD_PORT_PROMPT="CD/DVD I/O Port Base0: 0x";
inline constexpr auto DVD_UNIT_PROMPT="Unit (0 or 1): ";
inline constexpr std::string_view BOOT_MARKER =
    "UnholyOS: kernel entered in 64-bit mode";
inline constexpr std::string_view COMPILER_FAILURE_MARKER =
    "UnholyOS: Could not load compiler module\r\n";
inline constexpr std::string_view COMPILER_BIND_FAILURE_MARKER =
    "UnholyOS: Could not bind compiler imports\r\n";
inline constexpr std::string_view COMPILER_INIT_FAILURE_MARKER =
    "UnholyOS: Could not initialize compiler module\r\n";
inline constexpr std::string_view ADAM_SOURCE_FAILURE_MARKER =
    "UnholyOS: Could not load Adam sources\r\n";

enum class CBootPhase
{
  Desktop,
  CompilerUnavailable,
  CompilerInvalid,
  CompilerMissingExport,
  CompilerMissingGlobals,
  CompilerMissingCopy,
  CompilerInvalidMove,
  CompilerOldMenu,
  CompilerOldDocument,
  CompilerInvalidExport,
  CompilerUnresolvedImport,
  CompilerUnknownDocImport,
  OpcodeUnavailable,
  OpcodeInvalid,
  AdamSourceFailed
};

inline bool CompilerLoaded(CBootPhase phase)
{
  return phase != CBootPhase::CompilerUnavailable &&
         phase != CBootPhase::CompilerInvalid;
}

inline bool CompilerBound(CBootPhase phase)
{
  return phase == CBootPhase::Desktop || phase == CBootPhase::OpcodeUnavailable ||
         phase == CBootPhase::OpcodeInvalid || phase == CBootPhase::AdamSourceFailed;
}

inline bool CompilerInitialized(CBootPhase phase)
{
  return phase == CBootPhase::Desktop || phase == CBootPhase::AdamSourceFailed;
}

inline std::string_view CompilerFailureMarker(CBootPhase phase)
{
  if (phase == CBootPhase::AdamSourceFailed)
    return ADAM_SOURCE_FAILURE_MARKER;
  if (!CompilerLoaded(phase))
    return COMPILER_FAILURE_MARKER;
  return CompilerBound(phase) ? COMPILER_INIT_FAILURE_MARKER
                              : COMPILER_BIND_FAILURE_MARKER;
}

inline void Check(bool ok, const char *msg)
{
  if (!ok)
    throw std::runtime_error(msg);
}

inline std::string ReadText(const fs::path &path)
{
  std::ifstream file(path);
  std::ostringstream out;
  out << file.rdbuf();
  return out.str();
}

inline std::string ProgramFinish(const char *path, char checks)
{
  return std::string("UnholyOS: finished ") + path +
         ", checks 0x000000000000000" + checks + "\r\n";
}

inline std::string_view ProgramOutput(std::string_view serial, const char *path,
                                     char checks = '3')
{
  auto start = std::string("UnholyOS: executing ") + path + "\r\n";
  auto finish = ProgramFinish(path, checks);
  auto begin = serial.find(start);
  Check(begin != std::string::npos,
        (std::string("Missing execution marker for ") + path).c_str());
  begin += start.size();
  auto end = serial.find(finish, begin);
  Check(end != std::string::npos,
        (std::string("Execution or heap cleanup failed for ") + path).c_str());
  return serial.substr(begin, end - begin);
}

// The serial port carries the DolDoc colors that the screen consumes.
// DiagOutputProbe checks both labels byte for byte at the output hook.
inline std::string DiagnosticText(std::string_view serial)
{
  std::string text(serial);
  auto label=[&](std::string_view marked,std::string_view visible) {
    size_t pos=0;
    while ((pos=text.find(marked,pos))!=text.npos) {
      text.replace(pos,marked.size(),visible);
      pos+=visible.size();
    }
  };
  label(ST_ERR_ST,"ERROR: ");
  label(ST_WARN_ST,"WARNING: ");
  return text;
}

inline std::string ProgramTextOutput(std::string_view serial, const char *path,
                                     char checks)
{
  static const std::regex local_warning(
      R"warn(^PrsFun PrsGlblVarLst PrsStmt &LexStmt2Bin WARNING: (Unused var|Unneeded no_warn)\r?\n)warn"
      R"warn( \$LK,"FL:[^"\r\n]+,[0-9]+"\$ '[^'\r\n]+' in '[^'\r\n]+'\r?\n)warn",
      std::regex::ECMAScript | std::regex::multiline);
  return std::regex_replace(DiagnosticText(ProgramOutput(serial,path,checks)),
                            local_warning, "");
}

inline void CheckProgramOutput(std::string_view serial, const char *path,
                               std::string_view expected, char checks = '3')
{
  const auto actual=ProgramTextOutput(serial,path,checks);
  if (actual!=expected)
    throw std::runtime_error(std::string("Native HolyC source output differed for ")+
                             path+"\nExpected:\n"+std::string(expected)+
                             "\nActual:\n"+std::string(actual));
}

using CBootHelpFiles=std::set<std::array<std::string,3>>;

struct CBootMaps
{
  bool present[2]{};
  std::set<std::string,std::less<>> tags;
  std::map<std::string,std::string,std::less<>> labels;
};

struct CBootMedia
{
  uint64_t lba, shift, drive, blocks, root, bitmap, kernel_clus, kernel_size,
      kernel_hash;
  Bytes compiler;
  CBootMaps native_maps;
  bool heap_log, mem_rep;
  CBootHelpFiles help_files;
};

inline constexpr std::string_view compiler_native_names[]{"AsmHashLoad",
                                                   "LexStmt2Bin",
                                                   "ExePutS",
                                                   "ClassMemberLstDel",
                                                   "CmpAsmHashLoad",
                                                   "LexSourceInit",
                                                   "LexSourceDel",
                                                   "Lex",
                                                   "PrsDollarCmdResult",
                                                   "MemberMetaDataCpp",
                                                   "AsmHashFind",
                                                   "CmpAsmHashNew",
                                                   "LexAttachDoc",
                                                   "LexRaw",
                                                   "LexExpression2Bin",
                                                   "ExeFile",
                                                   "LexExceptReport"};
inline constexpr std::string_view compiler_ctrl_names[]{
    "CmpCtrlNew", "CmpCtrlDelCpp", "ExeCmdLineRun", "MenuParseSrc"};
inline constexpr std::string_view compiler_public_names[]{
    "KeyMapKeyMStrPrint", "KeyMapKeyPrint", "KeyMapCtrlAltFamily",
    "KMComparePrepare", "KMCompare", "KeyMapFamily2", "KeyMapFamily", "KeyMap",
    "TipOfDay", "SettingsPush", "SettingsPop2", "SettingsPop",
    "PCILookUpSingle", "PCILookUpDevs", "PCIRep",
    "MemBIOSRep", "MemPageRep", "SinPhaseCont",
    "SndWaveCtrlNew", "SndWaveCtrlDel", "SndWaveAddBuf",
    "SndFileCreate",
    "InGetStr", "InPrint", "InGetKey", "InGetChar",
    "InUntilKey", "InUntilChar", "InView", "InSetMsPlot",
    "InSetMs", "DrawCtrlBttn", "LeftClickCtrlBttn", "CtrlBttnNew",
    "CtrlBttnDel", "ClassRep2", "ClassRep", "ClassRepD",
    "UpdateRegVarImg", "FunRep", "Uf", "in_plot_l",
    "in_plot_r",
    "DirTreeSerializeSize", "DirTreeSerializeFill", "DirTreeSerialize",
    "DirTreeUnserialize2", "DirTreeUnserialize", "FOFlatten", "Size1",
    "Size", "FileCnt", "FF", "Zip", "Unzip",
    "HashEntriesCompare", "HashEntriesCompare2", "HelpIndexCnt", "HelpIndexStr",
    "HelpComment", "HashEntriesCompare3", "Who", "HashDepthRep",
    "DocHelpIdx", "PopUpHelpIndex", "MapFileLoad",
    "ChkDskConfirm", "RedSeaChkDskLst", "RedSeaChkDsk", "FAT32ChkDskLst",
    "FAT32ChkDsk", "DskChk", "RedSeaDrvView", "FAT32DrvView",
    "DrvView", "DskView", "RedSeaUnusedDrvSpace", "FAT32UnusedDrvSpace",
    "DrvUnused", "ACDictGen", "BMP4To", "BMPRLE4To",
    "BMP24To", "BMPWrite", "BMPPaletteNew", "ms_paint_palette",
    "BMP24Color", "BMPRead", "DocBMP", "DocPhoto",
    "BMPScrnCapture", "GR2BMPLst",
    "TimeStampCB", "KbdMsTimeCB", "PopUpTimerOk", "GodPick",
    "GodBitsIns", "GodHexIns", "GodBits", "GodInit",
    "GodWordStr", "GodWord", "InsNote", "god_simple_songs",
    "god_normal_songs", "god_complex_songs", "GodSongStr", "GodSong",
    "BibleInit", "CtrlAltB", "GodBiblePassage", "BibleLine2Verse",
    "BookLines", "BibleVerse", "BibleDoc", "BibleView",
    "GodDoodleDraw", "GodDoodleSmooth", "GodDoodleBitsIns", "GodDoodleHexIns",
    "GodDoodleBits", "GodDoodleSprite", "GodDoodle",
    "BootRAM", "BootDVDIns", "BootHDIns", "BootHDInsRecord",
    "BootMHDOldRead", "BootMHDOldWrite", "BootMHDZero", "BootMHDIns",
    "FillU16Palindrome", "FillU32Palindrome", "RedSeaISO9660Stage1",
    "RedSeaISO9660", "RedSeaISOPass1", "RedSeaISO",
    "DVDFileCreate2", "DVDTableLen", "DVDFillPathTable",
    "ISO9660ISO", "LoadDocDefines",
    "ToDolDoc", "Doc2TXT", "ToTXT", "TOSStaffIns", "TOSStdIns", "HostChgDsk",
    "MPCPURep", "CPURep",
    "Cmp", "HashEntrySize2", "HashTableSize2", "ExePutS", "ExePrint", "ExeFile", "RunFile", "ExePutS2",
    "ExePrint2", "ExeFile2", "RunFile2", "_LAST_FUN", "LastFun", "StreamExePrint",
    "StreamPrint", "StreamDoc", "StreamDir", "MemberMetaData", "MemberMetaFind",
    "MemberFind", "MemberClassBaseFind", "MemberAdd", "MemberLstNew", "MemberLstCmp",
    "MemberLstDel", "ClassMemberLstDel", "MemberLstSize",
    "CmpJoin", "CmpBuf",
    "ICU8", "ICRex", "ICOpSizeRex", "ICU16", "ICU24",
    "ICU32", "ICU64", "ICAddRSP", "ICModr1", "ICModr2",
    "ICSlashOp", "ICPush", "ICPushRegs", "ICPop", "ICPopRegs",
    "ICZero", "ICTest", "ICBuiltInFloatConst", "ICMov", "ICLea",
    "ICDeref",
    "OptPass5",
    "OptIC6", "OptPass6Lag", "OptPass6",
    "OptPass3",
    "OptIC4", "OptPass4",
    "OptPass012",
    "ICAddEct", "ICAddSubEctImm", "ICSub", "ICMul", "ICMulEqu",
    "ICDiv", "ICDivEqu", "ICMod", "ICAddSubEctEqu", "ICShift",
    "ICShiftEqu",
    "CMP_TEMPLATES", "CMP_TEMPLATES_DONT_POP", "CMP_TEMPLATES_DONT_PUSH",
    "CMP_TEMPLATES_DONT_PUSH_POP", "CMP_TEMPLATES_DONT_PUSH2",
    "cmp_templates", "cmp_templates_dont_pop", "cmp_templates_dont_push",
    "cmp_templates_dont_push_pop", "cmp_templates_dont_push2",
    "intermediate_code_table", "lex_zeros", "cmp_type_flags_src_code",
    "CmpNoteFloatOp", "CmpSetFloatOpPushPop", "ICCopyTemplate", "ICFCvt", "ICFCvt2",
    "ICFUnaryMinus", "ICFMod", "ICFPow", "ICFOp", "ICFCmp",
    "ICFModEqu",
    "ICFOpEqu", "ICFCmpAndBranch", "ICFMul", "ICFDiv", "ICFAdd",
    "ICFSub", "ICFPreIncDec", "ICFPostIncDec", "ICFTemplateFun",
    "ICUnaries", "ICNot", "ICAndAnd", "ICOrOr", "ICXorXor",
    "ICCmp", "ICBitOps", "ICToUpper", "ICToI64", "ICToF64",
    "ICToBool", "ICPreIncDec", "ICPostIncDec", "ICDerefPostIncDec", "ICAssignPostIncDec",
    "ICCmpAndBranch", "ICTestAndBranch", "ICFlagBranch",
    "ICAndBranch", "ICAssign", "ICBrBitOps", "ICQueInit", "ICQueIns",
    "ICQueInsRev", "ICQueRem", "ICMinMax", "ICSqr", "ICModU64",
    "ICSwap", "ICAndEqu", "ICOrEqu", "ICXorEqu", "ICSwitch",
    "ICLocalVarInit",
    "OptPass789A",
    "PrsAddOp", "PrsExpression2", "PrsExpression", "PrsSizeOf",
    "PrsOffsetOf", "PrsFunCall", "PrsUnaryTerm", "PrsUnaryModifier",
    "PrsVarInit", "PrsVarInit2", "PrsGlblInit", "PrsStaticInit",
    "PrsArrayDims", "PrsType", "PrsDotDotDot", "PrsVarLst",
    "PrsClass", "PrsFunJoin",
    "PrsFun", "PrsGlblVarLst", "PrsIf", "PrsWhile", "PrsDoWhile", "PrsFor",
    "PrsSwitch", "PrsNoWarn", "PrsStreamBlk", "PrsTryBlk", "PrsStmt",
    "COCCompile",
    "OptLabelFwd", "CmpFixUpJITAsm", "CmpFixUpAOTAsm",
    "OptSetNOP1", "OptSetNOP2", "OptFree", "OptLag",
    "OptLag1", "OptLag2", "OptLead1", "CmpOffset2Reg",
    "OptFixupBinaryOp1", "OptFixupBinaryOp2", "OptFixupUnaryOp",
    "OptBrZero", "OptBrNotZero", "OptFixSizeOf",
    "CmpRawType", "CmpRawTypePointed", "CmpMinTypePointed",
    "CmpF1PushPop", "CmpF2PushPop", "OptMVCompare",
    "OptClassFwd", "InstEntriesCompare", "InstEntryFind", "UAsmHashLoad",
    "AsmPrsInsFlags", "AsmHashLoad", "CInit", "CmpLoadDefines", "CmpFillTables",
    "U", "Ui", "Un", "Option", "GetOption", "PassTrace", "Trace", "Echo", "EdRenumAsm",
    "CmpCtrlNew", "CmpCtrlDel", "CmpCtrlSize", "Lex", "PrsKeyWord", "LexGetChar", "LexFirstRem", "LexAttachDoc",
    "PrsPush", "PrsPop", "PrsPush2", "PrsPop2", "PrsPopDeref", "PrsClassNew", "PrsFunNew",
    "ICAdd", "COCInit", "COCPush", "COCPopNoFree", "COCPop", "COCAppend", "COCMiscNew",
    "COCGoToLabelFind", "COCFloatConstFind", "COCDel",
    "AOTStoreCodeU8", "AOTStoreCodeU32", "AOTStoreCodeU64", "AOTStoreCodeU8At", "AsmLineLst",
    "AsmResolve", "AOTLocalsResolve", "AOTGlblsResolve", "AsmUnresolvedAdd",
    "AsmLexExpression", "PrsAsmImm", "PrsAsmArg", "AsmMakeArgMask", "AsmStoreNum",
    "asm_seg_prefixes", "PrsAsmInst", "PrsAsmDefine", "PrsBinFile", "PrsAsmBlk",
    "LexFilePush", "LexFilePop", "LexDollar", "LexIncludeStr", "LexDocRead", "LexInStr",
    "LexBackupLastChar", "LexPush", "LexPopRestore", "LexPopNoRestore",
    "LexPutLine", "LexPutPos", "LexPutToken", "LexSkipEol", "LexStmt2Bin", "LexWarn",
    "CmdLinePmt",
    "UndefinedExtern", "UnusedExternWarning", "ParenWarning", "ICClassPut",
    "ICArgPut", "ICPut", "COCHeaderPut", "MapFileWrite",
    "LexExcept", "IsLexExpression2Bin", "LexExpression", "LexExpression2Bin",
    "LexExpressionI64", "LexExpressionF64", "LexExtStr",
    "LexD2I32", "LexD3I32",
    "EdReplaceTroubleOne", "EdReplaceTroubleAll", "PopUpEdFmt",
    "EdRILex", "EdRIExp", "EdRIStmt", "EdRICode", "EdRemFunLeadingSpace",
    "EdRAGetU8", "EdRACollect", "EdCodeTools2", "EdPopUpChSC", "EdChSC",
    "EdCodeTools", "CtrlSliderGet",
    "TemplateCtrlSlider", "SpriteElem2Code", "Sprite2Code", "Code2SpriteElem", "Code2Sprite",
    "Sprite2SpriteQue", "SpriteQue2Sprite",
    "SpriteEdUpdate", "SpriteSetOrigin", "SpriteSetSettings", "SpriteEdText", "SpriteSelUnselShiftPts",
    "SpriteSideBarTask", "SpriteTransform", "PopUpGetStr2", "PopUpGetStr",
    "DocEntryDel", "DocEntryCopy", "DocInsEntry", "DocUpdateTaskDocs",
    "highlight_hash_type_colors", "DocHighlight", "DocWordWrapDel", "DocRecalcXY", "DocSplitTag",
    "DocWordWrapAdd", "DocTmpAttr", "DocRecalc", "DocEntryRun",
    "DocUndoDel", "DocUndoCntSet", "DocCaptureUndo", "DocUndoRestore",
    "DocInit", "EdCurU8", "EdCursorLeft", "EdCursorRight", "EdLineUp", "EdLineDown",
    "EdCharDel", "ChkDollarBufSize", "EdCharIns", "EdLineDel", "DocPutKey", "KDDocPutKey",
    "SysMacroStripKey", "Cmd2MT", "SysMacro2Str", "PlaySysMacro", "EdInsCapturedMacro",
    "PopUpMacroMenu", "MacroTask", "EdMacroUtil", "captured_macro_name", "sys_macro_repeat_n",
    "DocEntryLink", "DocFileEd", "EdLinkCvt", "DocLinkChk", "DocLinkFile",
    "DocGoToLine", "DocFind", "DocAnchorFind", "EdFindNext", "EdSelAll",
    "EdFindPaired", "EdGoToFun", "EdSelFun", "EdReplace",
    "PopUpReplaceSkipAllCancel", "EdFindReplace", "EdGoToLine", "EdUndoFilter",
    "DrawCtrls", "WinCursorPosSet", "ACDFillin", "ACDDef", "ACFillIn", "ACMan",
    "ACHashAdd", "ACSingleFileAdd", "ACMainFileLstTraverse", "ACDDictWordsAdd",
    "ACDocRst", "ACSkipCrap", "ACPriorWordInStr", "ACFillInAdd", "ACPutChoices",
    "ACTaskNormal", "ACTaskCtrl", "ACTaskAlt",
    "DocBinFindNum", "DocBinFindTag", "DocBinPtrRst",
    "DocBinDel", "DocDump", "DocPutLine", "DocD", "DocDm", "DBlk", "DClus", "Dump",
    "Copy", "Move", "CopyTree2", "CopyTree", "DelTreeDirs", "DelTreeFiles", "DelTree",
    "TouchFile", "Touch", "GR2MV", "SndShift", "AUWrite",
    "PopUpDiffMenu", "DiffEntriesCompare", "DiffSel", "DiffSub", "DiffBins", "ZRepCompare",
    "PopUpFindMenu", "FindFile",
    "MGFind", "Merge2",
    "LinkChkDoc", "LinkChkFile",
    "DEPtrCompare", "DocWordsFile", "LongLinesFile", "SUFile",
    "CursorRemFile", "CollapseFile", "DocOptEntry", "DocOptDoc", "DocOptFile", "DocOptLst",
    "TXTPutS",
    "EdSprite", "Diff", "ZipRep", "Find", "FileOcc", "FindWiz",
    "LineRep1", "LineRep2", "LineRep", "SizeRep1", "SizeRep2", "SizeRep",
    "LinkChk", "Merge", "NewFiles", "Sort", "Words", "LongLines", "SU", "S2T",
    "CursorRem", "Collapse", "DocOpt",
    "DocDblBufStart", "DocDblBufEnd", "DocDblBufSwap", "DocLineRead", "DocLineWrite",
    "ProfTimerInt", "Prof", "ProfCompare", "ProfRep"};
inline constexpr std::string_view compiler_code_tools_name = "__unholyos_sysv.EdCodeToolsCpp";
inline constexpr std::string_view compiler_sprite_resource_name =
    "__unholyos_sysv.DocSpriteResourceCpp";
inline constexpr std::string_view compiler_adam_startup_name = "__unholyos_sysv.MakeAdam";
inline constexpr std::string_view compiler_home_startup_name = "__unholyos_sysv.MakeHome";
inline constexpr const char *adam_math_names[]{
    "R2P","P2R","Wrap","DistSqrI64","ASin","ACos","Sinh","Cosh",
    "CAdd","CSub","CMul","CDiv","CScale","CCopy","CEqu","CPoly"};
inline constexpr const char *adam_ode_names[]{
    "ODERstPtrs", "ODENew", "ODEPause", "ODEDel",
    "ODESize", "ODESetMassesPtrs", "ODEState2Internal", "ODEInternal2State",
    "ODERenum", "MassFind", "SpringFind", "MassOrSpringFind",
    "MassFindNum", "ODERstInactive", "ODECalcSprings", "ODECalcDrag",
    "ODEApplyAccelerationLimit", "ODEMPTask", "ODEMPWake", "ODEMPSleep",
    "ODECallMPDerivative", "ODECallDerivative", "ODEOneStep", "ODERK4OneStep",
    "ODECashKarp", "ODERK5OneStep", "ODEsUpdate"};
inline constexpr const char *adam_task_names[]{
    "TaskMemAlloced", "TaskMemUsed", "HeapRep", "IsInHeapCtrl",
    "HeapCtrlWalk", "IsInHeap", "HeapWalk", "TaskRepTask", "TaskRep",
    "HeapLogMAlloc", "HeapLogFree", "HeapLog", "HeapLogAddrRep", "HeapLogSizeRep",
    "TSSSize", "PenBrushesSize", "ScrnZoomTablesSize", "TaskStkSize",
    "TaskQueSize", "BlkDevsSize", "DrvsSize", "MemRepTask", "MemRep"};
inline constexpr const char *adam_mesh_names[]{
    "MeshVertexNew", "MeshTriNew", "MeshVertexFindScrPt", "MeshVertexFindNum",
    "MeshTriDel", "MeshVertexDel", "MeshFence", "MeshPolygon",
    "MeshPrism", "MeshVertexSelAll", "MeshTriSelAll", "MeshVertexIgnoreSet",
    "MeshP0Capture", "MeshP0Offset", "MeshVertexSelRect", "MeshTriSelRect",
    "MeshSelCnt", "MeshSwapAxes", "MeshInvertAxis", "MeshTransformSel",
    "MeshColorTris", "MeshRevTris", "MeshRecalcCxCy", "MeshCurSnap",
    "MeshScaleZoom", "MPDrawIt", "MeshW2S", "MeshS2W",
    "MeshSetW2S", "MeshCursorW", "MeshClipInit", "MeshClipRst",
    "MeshClipCopy", "MeshClipCut", "MeshClipDel", "MeshClipPaste",
    "DrawIt", "MeshInit", "MeshLoad", "MeshSize",
    "MeshSave", "MeshCleanUp", "MeshUpdateMenu", "SpriteMeshEd"};
inline constexpr const char *adam_sprite_edit_names[]{
    "SpriteSideBar2SpriteQue", "SpriteSideBarPickNew", "SpriteSideBarTask2",
    "SpriteTransformCircle", "SpriteTransformEllipse", "SpriteTransformRect",
    "SpriteTransformBitMap", "SpriteTransformQue",
    "SpritePolyPtPlot", "SpriteQueSelCnt", "SpriteQueSelAll", "GrInit3",
    "PopUpSpriteEd", "EdSpriteNew", "SpritePtQueNew", "SpriteCtrlPtsDraw",
    "SpriteCtrlPtsMove", "SpriteEd",
    "PopUpSpriteMain", "PopUpExtents", "SpriteScrnInit", "SMLine", "SMArrow",
    "SMPlanarSymmetry", "SMRect", "SMScrnBitMap", "SMCircle", "SMEllipse",
    "SMPolygon", "SMPolyLineFamily", "SMPolyPoint", "SMTextFamily", "SMBitMap",
    "SMMesh", "SMShiftableMesh", "SMTaskTitleSet", "SpriteMainEd",
    "EdSpriteIns", "EdSpriteEd"};
inline constexpr const char *adam_gr_init_names[]{
    "GrInit1", "GrSetUpTables", "WinZBufFill", "WinZBufUpdate", "GrInit2"};
inline constexpr const char *adam_bitmap_editor_names[]{
    "GrInit4", "PopUpSpriteBitMap", "GrBitMapEdPrepPersistentDC",
    "GrBitMapEdTrimToExtents", "GrBitMapEdAddOutline", "GrBitMapEdEtch",
    "SpriteBitMapEd"};
// Measured on the pinned TempleOS DVD after MakeAdam. These routines
// leave R9 free for a live value across the call.
inline constexpr bool AdamEntryMasks(std::string_view name,uint64_t masks)
{
  constexpr std::string_view saves_r9[]{
      "ACos","ASin","CAdd","CCopy","CEqu","CScale","CSub",
      "DCColorChg","DCExtentsInit","DCMono","DCThickScale",
      "GrBitMap1ToBitMap8","GrBitMap4ToBitMap8","GrPeek0",
      "HeapCtrlWalk","IsInHeapCtrl","MassFindNum","Mat4x4Scale",
      "Mat4x4TranslationAdd","Mat4x4TranslationEqu","MeshClipInit",
      "MeshColorTris","MeshP0Offset","MeshSelCnt","MeshTriSelAll",
      "MeshVertexFindNum","MeshVertexIgnoreSet","MeshVertexSelAll",
      "ODERenum","ODERstInactive","ODERstPtrs","ODESetMassesPtrs",
      "P2R","SpriteCtrlPtsMove","SpriteElemQuedBaseSize","SpriteQueSelCnt",
      "SpriteSetOrigin","Wrap"};
  const bool saved=std::find(std::begin(saves_r9),std::end(saves_r9),name)!=std::end(saves_r9);
  const uint32_t expected=saved?0x13F:0x33F;
  return (masks>>32)==expected && (masks&0x33F)==expected;
}

inline constexpr std::string_view compiler_status_name =
    "__unholyos_compiler.CInitStatus";
inline constexpr std::string_view compiler_types_name = "internal_types_table";
inline constexpr std::string_view compiler_glbls_name = "cmp";

// TempleOS Compiler/CInit.HC fields and names, Terry A. Davis.
// C++ initializes the unused name bytes to zero.
struct CExpectedInternalType
{
  uint8_t type, size;
  char name[8];
};
inline constexpr CExpectedInternalType compiler_internal_types[]{
    {2, 0, "I0i"},  {2, 0, "I0"},    {3, 0, "U0i"},   {3, 0, "U0"},
    {4, 1, "I8i"},  {4, 1, "I8"},    {4, 1, "Bool"},  {5, 1, "U8i"},
    {5, 1, "U8"},   {6, 2, "I16i"},  {7, 2, "U16i"},  {8, 4, "I32i"},
    {9, 4, "U32i"}, {10, 8, "I64i"}, {11, 8, "U64i"}, {14, 8, "F64i"},
    {14, 8, "F64"}};
static_assert(sizeof(CExpectedInternalType) == 10 &&
              sizeof(compiler_internal_types) == 170);
inline constexpr auto compiler_internal_type_bytes =
    std::bit_cast<std::array<uint8_t, 170>>(compiler_internal_types);

struct CCompilerRecord
{
  size_t offset, name_offset, offsets_offset = 0;
  uint8_t type;
  uint32_t value;
  std::string name;
  std::vector<uint32_t> offsets;
};

inline std::vector<CCompilerRecord> CompilerRecords(const Bytes &image)
{
  Check(image.size() >= 33 && HasBytes(image, 4, "TOSB") &&
            ReadLE(image, 8, 8) == INT64_MAX &&
            ReadLE(image, 24, 8) == image.size(),
        "Invalid host-built compiler header");
  const auto patch = ReadLE(image, 16, 8);
  Check(patch >= 32 && patch < image.size() && image[2] >= 4 && image[2] < 31,
        "Invalid compiler payload bounds or alignment");
  const auto payload = patch - 32;
  std::vector<CCompilerRecord> records;
  bool importing = false;
  size_t at = patch;
  while (at < image.size() && image[at]) {
    const auto begin = at;
    const auto type = image[at++];
    const auto value = uint32_t(ReadLE(image, at, 4));
    at += 4;
    const auto name_begin = at;
    while (at < image.size() && image[at])
      ++at;
    Check(at < image.size(), "Unterminated compiler patch name");
    CCompilerRecord record{begin, name_begin, 0, type, value,
                           std::string(image.begin() + name_begin,
                                       image.begin() + at), {}};
    ++at;
    if (type == 8 || type == 9 || type == 11) {
      const size_t width = type == 11 ? 8 : 4;
      Check((!record.name.empty() || importing) && value <= payload &&
                width <= payload - value,
            "Invalid compiler import patch");
      importing = true;
    } else {
      importing = false;
      if (type == 16 || type == 17) {
        Check(!record.name.empty() && (type == 17 || value < payload),
              "Invalid compiler export patch");
      } else if (type == 20) {
        Check(value <= (image.size() - at) / 4,
              "Truncated compiler absolute patches");
        record.offsets_offset = at;
        for (uint32_t i = 0; i < value; ++i) {
          const auto offset = uint32_t(ReadLE(image, at, 4));
          Check(offset <= payload && 4 <= payload - offset,
                "Compiler absolute patch outside payload");
          record.offsets.push_back(offset);
          at += 4;
        }
      } else
        Check(type == 25 && value < payload && record.name.empty(),
              "Unexpected compiler patch record");
    }
    records.push_back(std::move(record));
  }
  Check(at < image.size() && image.size() - at <= 16 &&
            std::all_of(image.begin() + at, image.end(),
                        [](uint8_t byte) { return byte == 0; }),
        "Invalid compiler patch terminator or padding");
  return records;
}

inline void CheckCompilerTemplates(const Bytes &image,
                                   const std::vector<CCompilerRecord> &records)
{
  std::set<uint32_t> patches;
  for (const auto &r:records)
    if (r.type==20)
      patches.insert(r.offsets.begin(),r.offsets.end());
  auto address=[&](std::string_view name) {
    for (const auto &r:records)
      if (r.type==16 && r.name==name)
        return r.value;
    throw std::runtime_error("Missing template export "+std::string(name));
  };
  const auto payload=ReadLE(image,16,8)-32;
  uint64_t previous_end=0;
  for (const std::string name:{"cmp_templates","cmp_templates_dont_pop",
                               "cmp_templates_dont_push","cmp_templates_dont_push_pop",
                               "cmp_templates_dont_push2"}) {
    auto label=name;
    for (auto &ch:label)
      if (ch>='a' && ch<='z')
        ch-='a'-'A';
    const auto table=address(name);
    Check(table==address(label) && table+80ULL<=payload &&
              (!previous_end || previous_end==table),
          "Unexpected compiler template table address");
    previous_end=table+80;
    for (unsigned i=0;i<20;i++) {
      const auto slot=table+4*i;
      const auto target=ReadLE(image,32+slot,4);
      Check(patches.contains(slot) && target>=previous_end && target<payload &&
                (i || target==previous_end),
            "Invalid absolute compiler template entry");
      previous_end=target;
    }
  }
}

inline size_t
CompilerInternalTypesOffset(const Bytes &image,
                            const std::vector<CCompilerRecord> &records)
{
  const CCompilerRecord *table = nullptr;
  for (const auto &record : records)
    if (record.name == compiler_types_name) {
      Check(!table && record.type == 16,
            "Compiler internal type table needs one relative export");
      table = &record;
    }
  const auto payload = ReadLE(image, 16, 8) - 32;
  Check(table && table->value <= payload &&
            compiler_internal_type_bytes.size() <= payload - table->value,
        "Compiler internal type table is outside its payload");
  const size_t offset = 32 + size_t(table->value);
  Check(std::equal(compiler_internal_type_bytes.begin(),
                   compiler_internal_type_bytes.end(), image.begin() + offset),
        "Compiler internal type table differs from its C++ initializer");
  return offset;
}

inline Bytes CompilerVariant(Bytes image, CBootPhase phase)
{
  if (phase == CBootPhase::CompilerInvalid) {
    Check(HasBytes(image, 4, "TOSB"), "Missing compiler signature to corrupt");
    image[4] ^= 1;
  } else if (phase==CBootPhase::CompilerOldMenu || phase==CBootPhase::CompilerOldDocument) {
    const bool menu=phase==CBootPhase::CompilerOldMenu;
    const std::string_view current=menu ? "__unholyos_sysv.MenuParseSrc"
                                        : "__unholyos_sysv.PrsDollarCmdResult";
    const std::string_view prior=menu ? "__unholyos_sysv.MenuParseRbp"
                                      : "__unholyos_sysv.PrsDollarCmdFramed";
    Check(current.size()==prior.size(),"Changing the parser export would move patch records");
    for (const auto &record:CompilerRecords(image))
      if (record.type==16 && record.name==current) {
        std::copy(prior.begin(),prior.end(),image.begin()+record.name_offset);
        return image;
      }
    throw std::runtime_error("Missing private parser export "+std::string(current));
  } else if (phase == CBootPhase::CompilerMissingExport ||
             phase == CBootPhase::CompilerMissingGlobals ||
             phase == CBootPhase::CompilerMissingCopy ||
             phase == CBootPhase::CompilerInvalidMove ||
             phase == CBootPhase::CompilerInvalidExport ||
             phase == CBootPhase::CompilerUnresolvedImport ||
             phase == CBootPhase::CompilerUnknownDocImport) {
    const auto records = CompilerRecords(image);
    bool changed = false;
    for (const auto &record : records) {
      if (phase==CBootPhase::CompilerUnknownDocImport) {
        // The prefix alone cannot qualify a symbol for late binding.
        if (record.name!="__unholyos_sysv.DocNewCpp")
          continue;
        image[record.name_offset+std::string_view("__unholyos_sysv.DocN").size()]='o';
      } else if (phase == CBootPhase::CompilerUnresolvedImport) {
        if ((record.type != 8 && record.type != 9 && record.type != 11) || record.name.empty())
          continue;
        image[record.name_offset] = '!';
      } else {
        std::string_view name="__unholyos_sysv.AsmHashLoad";
        if (phase==CBootPhase::CompilerMissingGlobals)
          name=compiler_glbls_name;
        else if (phase==CBootPhase::CompilerMissingCopy)
          name="Copy";
        else if (phase==CBootPhase::CompilerInvalidMove)
          name="Move";
        if (record.type!=16 || record.name!=name)
          continue;
        if (phase!=CBootPhase::CompilerInvalidExport && phase!=CBootPhase::CompilerInvalidMove)
          image[record.name_offset] = '!';
        else {
          image[record.offset] = 17;
          WriteLE(image, record.offset + 1, 0, 4);
        }
      }
      changed = true;
      break;
    }
    Check(changed, "Required compiler failure-test record is missing");
  }
  return image;
}

std::string_view RedSeaName(std::span<const uint8_t> image, size_t entry);
size_t RedSeaDirectory(std::span<const uint8_t> image, uint64_t cluster);

inline size_t FindRedSeaEntryOrZero(std::span<const uint8_t> disc, uint64_t directory,
                                    std::string_view name)
{
  constexpr size_t blk = 512;
  auto end = RedSeaDirectory(disc, directory);
  for (size_t entry = directory * blk + 128; entry < end; entry += 64) {
    auto found = RedSeaName(disc, entry);
    if (found.empty())
      break;
    if (found == name)
      return entry;
  }
  return 0;
}

inline size_t FindRedSeaEntry(std::span<const uint8_t> disc, uint64_t directory,
                              std::string_view name)
{
  if (auto entry = FindRedSeaEntryOrZero(disc, directory, name))
    return entry;
  throw std::runtime_error("Missing RedSea entry " + std::string(name));
}

inline CBootHelpFiles BootHelpFiles(std::span<const uint8_t> disc,uint64_t root)
{
  CBootHelpFiles files;
  for (const auto part:{"Doc","Source"}) {
    const auto entry=FindRedSeaEntryOrZero(disc,root,part);
    if (!entry)
      return files;
    root=ReadLE(disc,entry+40,8);
  }
  const auto entry=FindRedSeaEntryOrZero(disc,root,"HelpFiles.TXT.Z");
  if (!entry)
    return files;
  const auto start=ReadLE(disc,entry+40,8),size=ReadLE(disc,entry+48,8);
  Check(start<disc.size()/512 && size<=disc.size()-start*512,"Invalid help file index extent");
  const auto first=disc.begin()+start*512;
  const auto data=RedSeaMedia::Expand("HelpFiles.TXT.Z",Bytes(first,first+size));
  std::istringstream input(std::string(data.begin(),data.end()));
  std::string row;
  while (std::getline(input,row)) {
    std::istringstream fields(row);
    std::string group,file,source,line;
    Check(std::getline(fields,group,'\t') && std::getline(fields,file,'\t') &&
          std::getline(fields,source,'\t') && std::getline(fields,line) &&
          file.starts_with("::/") &&
          files.insert({"T"+file.substr(1),"FL:::"+source+","+line,group}).second,
          "Invalid startup help file registration");
  }
  Check(files.size()==33,"Incomplete startup help file index");
  return files;
}

inline void VerifyStartDoc(std::span<const uint8_t> disc, uint64_t root)
{
  constexpr size_t blk = 512;
  auto entry = FindRedSeaEntry(disc, root, "Doc");
  Check(ReadLE(disc, entry, 2) == 0x810, "Invalid Doc directory attributes");
  auto doc = ReadLE(disc, entry + 40, 8);
  auto file = FindRedSeaEntry(disc, doc, "Start.DD.Z");
  Check(ReadLE(disc, doc * blk + 64 + 40, 8) == root,
        "Doc directory has the wrong parent");
  auto start = ReadLE(disc, file + 40, 8);
  auto size = ReadLE(disc, file + 48, 8);
  Check(ReadLE(disc, file, 2) == 0xC00 && size == 200 &&
            start < disc.size() / blk && size <= disc.size() - start * blk,
        "Invalid Start.DD.Z extent");
  uint64_t hash = 14695981039346656037ULL;
  for (size_t i = 0; i < size; i++)
    hash = (hash ^ disc[start * blk + i]) * 1099511628211ULL;
  Check(hash == 0x0C20EFB983195E6C0ULL, "Start.DD.Z differs from TempleOS");
}

inline void VerifyOpcodeResource(std::span<const uint8_t> disc, uint64_t root,
                                  CBootPhase phase)
{
  constexpr size_t blk = 512;
  auto entry = FindRedSeaEntry(disc, root, "Compiler");
  Check(ReadLE(disc, entry, 2) == 0x810,
        "Invalid Compiler directory attributes");
  auto compiler = ReadLE(disc, entry + 40, 8);
  if (phase == CBootPhase::OpcodeUnavailable) {
    Check(!FindRedSeaEntryOrZero(disc, compiler, "OpCodes.DD"),
          "Failure image still contains the opcode dictionary");
    return;
  }
  auto file = FindRedSeaEntry(disc, compiler, "OpCodes.DD");
  auto start = ReadLE(disc, file + 40, 8);
  auto size = ReadLE(disc, file + 48, 8);
  Bytes source = FileRead("Compiler/OpCodes.DD");
  if (phase == CBootPhase::OpcodeInvalid) {
    Check(source.size() >= 2, "Opcode dictionary is too short to corrupt");
    source[0] = ';';
    source[1] = 0;
  }
  Check(ReadLE(disc, file, 2) == 0x800 && source.size() == 26808 &&
            size == source.size() && start < disc.size() / blk &&
            size <= disc.size() - start * blk,
        "Invalid Compiler/OpCodes.DD extent");
  Check(std::equal(source.begin(), source.end(), disc.begin() + start * blk),
        "Packaged Compiler/OpCodes.DD differs from the reference source");
}

inline Bytes VerifyCompilerMedia(std::span<const uint8_t> disc, uint64_t root,
                                  const fs::path &kernel_path, CBootPhase phase)
{
  constexpr size_t blk = 512;
  const auto directory = FindRedSeaEntry(disc, root, "Compiler");
  const auto compiler = ReadLE(disc, directory + 40, 8);
  if (phase == CBootPhase::CompilerUnavailable) {
    Check(!FindRedSeaEntryOrZero(disc, compiler, "Compiler.BIN"),
          "Failure image still contains the compiler module");
    return {};
  }
  const auto file = FindRedSeaEntry(disc, compiler, "Compiler.BIN");
  const auto start = ReadLE(disc, file + 40, 8);
  const auto size = ReadLE(disc, file + 48, 8);
  auto expected = FileRead(kernel_path.parent_path().parent_path() /
                           "Compiler/Compiler.BIN");
  const auto records = CompilerRecords(expected);
  CheckCompilerTemplates(expected,records);
  std::set<std::string> import_names, export_names;
  constexpr std::string_view holyc_import_names[]{
      "HashFind", "In", "InStr", "PopUp", "MStrUtil", "DocType", "TaskWait", "XTalkWait", "Kill",
      "Spawn", "Suspend", "MPInt",
      "JobDel", "TaskValidate", "WinRefocus", "XTalkStrWait", "PostMsgWait",
      "Arg", "PutChars", "HashAddAfter", "ExeCmdLine", "UserTaskCont", "ExeDoc", "StrPrintJoin",
      "DCRst", "DCSymmetry3Set", "GrLine3", "GrArrow3", "GrRect3", "GrCircle3",
      "GrEllipse3", "GrRegPoly3",
      "DCScrnCapture", "DCExt", "DCColorChg", "GrScaleZoom", "GrPrint3",
      "GrTextBox3", "GrTextDiamond3", "GrPeek", "Sprite3", "SpriteSelAll", "SpriteExtents",
      "GrBlot", "GrPlot", "GrPlot3B", "GrPlot3", "GrFloodFill", "DCCopy", "Color2Str",
      "DCNew", "DCAlias", "DCDel", "GRRead", "DCSave", "ExtDft", "FileWrite", "QueCnt",
      "GRWrite", "DocForm", "DocRemSoftNewLines", "DocDataScan", "DocDataFmt", "GrPrint",
      "CtrlFindUnique", "Mat4x4IdentNew", "Mat4x4RotX", "Mat4x4RotY", "Mat4x4RotZ",
      "Mat4x4Scale", "CtrlInside", "FramePtr", "FramePtrAdd", "FramePtrDel",
      "JobQue", "TaskDerivedValsUpdate", "GridInit", "Yield", "GrLine",
      "GrFillTri0", "DCDepthBufAlloc", "D3I32Norm", "GrCircle", "MenuPush",
      "MenuPop", "MenuEntryFind", "ViewAnglesNew", "ViewAnglesDel", "WinBorder",
      "PopUp2", "PopUpMenu", "Noise", "Beep", "Freq2Ona",
      "MAlloc", "CAlloc", "MAllocIdent", "Free", "LinkedLstDel", "QueDel", "DirEntryDel",
      "GetStr", "SysGetStr2", "PutKey", "RawDr", "DirCur",
      "MStrPrint", "CatPrint", "PutFileLink", "FixSet", "AdamErr", "StrNew", "StrLastRem",
      "FilesFind", "DirTreeDel", "DocTop", "DocCenter", "DocRead", "DocWrite", "Cd2DirEntry", "DocPut", "DocDisplay",
      "FilesFindMatch", "DocPrint", "DocBinsValidate", "DocEntryNewBase", "DocEntryNewTag", "DocDel", "Print",
      "DocTermNew", "Type", "Dir", "WinTileVert", "tS", "XTalk", "ACInit",
      "User", "WinToTop", "ScanCode2KeyName", "SrcEdLink", "QSortI64", "QSort",
      "PostMsg", "Sleep", "DocNew", "DocLoad", "DocInsDoc", "DocMax",
      "MenuFilePush", "WinZBufUpdate", "Refresh", "Ed",
      "Plain", "AdamFile", "PopUpFile", "Cd", "Silent", "Load", "CopySingle",
      "Del", "DirMk", "PopUpCancelOk", "Define", "PopUpOk", "DirContextNew", "DirContextDel",
      "DirNew", "LinkedLstCnt", "Now", "ScanFlags", "StrFirstRem", "StrPrintFlags", "throw",
      "DefineLstLoad", "DefinePrint", "Str2Date", "HashDel",
      "HashTableNew", "HashTableDel", "HashDefineLstAdd", "HashSrcFileSet",
      "SysSymImportsResolve",
      "GetChar", "GetS", "GetI64", "AreYouSure", "ATARep", "ATARepFind",
      "Str2I64", "StrCpy", "StrPrint", "DrvRep", "Let2Let", "AStrNew",
      "DrvNextFreeLet", "DrvMakeFreeSlot", "BlkDevNextFreeSlot", "DrvDel", "BlkDevDel",
      "Msg", "DskChg", "BlkDevAdd", "Let2BlkDev", "Fmt", "DirNameAbs", "FileFind", "IsDir",
      "Let2BlkDevType", "Drv", "FileNameAbs", "PutExcept",
      "Let2Drv", "FOpen", "FClose", "FBlkRead", "FBlkWrite", "FileAttr", "BlkDevInit",
      "BlkRead", "BlkWrite", "Clus2Blk", "ClusNumNext", "RedSeaFreeClus", "FAT32FreeClus",
      "ClusRead", "ClusWrite", "FileRead", "View",
      "FlushMsgs", "DocGetKey", "DocScanLine",
      "SysTry", "SysUntry", "Busy", "DocBottom", "DocLock", "DocUnlock", "Exit", "Ln", "Exp", "LowPass1", "SYS_POW",
      "Drv2Let", "DrvUnlock", "DrvTextAttrGet", "DocCursor", "DCFill", "WinMax",
      "ScanKey", "DocDelToEntry", "DocDelToNum",
      "MPHalt", "RegWrite", "OnceExe", "DocClear", "InsRereg", "PressAKey",
      "Once", "YorN", "Reboot", "PrintErr", "PrintWarn", "Dbg", "DocEd", "DocCollapse", "DirFile",
      "__unholyos_holyc.DocReadHome", "__unholyos_holyc.FileNameAbsLink",
      "_CALL", "_CALLEXTSTR", "_MEMCMP"};
  size_t native_imports = 0, data_imports = 0, holyc_imports = 0;
  for (const auto &record : records)
    if ((record.type == 8 || record.type == 9 || record.type == 11) && !record.name.empty()) {
      Check(import_names.insert(record.name).second,
            "Duplicate compiler import group");
      if (record.name.starts_with("__unholyos_sysv."))
        ++native_imports;
      else if (std::ranges::find(holyc_import_names, record.name) !=
               std::end(holyc_import_names))
        ++holyc_imports;
      else
        ++data_imports;
    } else if (record.type == 16 || record.type == 17) {
      Check(record.type == 16 && export_names.insert(record.name).second,
            "Compiler exports must be unique and relative");
    }
  constexpr std::string_view home_imports[]{
      "AutoCompleteCpp", "CdCpp", "ClipDelCpp",
      "DocTermNewCpp", "FsFileLookup", "FsIsDir", "KbdTypeMaticCpp",
      "KeyDevAddCpp", "PathDrive", "PutKeyCpp", "RandU32Cpp", "SilentCpp",
      "TaskValidateCpp", "WinBorderCpp", "WinMaxCpp",
      "WinTileHorzCpp", "WinTileVertCpp", "WinZBufUpdateCpp",
      "JobPost", "DCSizeCpp", "DocBorderCpp",
      "UnusedStkCpp"};
  constexpr std::string_view god_imports[]{
      "CtrlAltCBSetCpp", "DCExtCpp",
      "DefineCntCpp", "DefineMatchCpp", "GrBorderCpp", "GrCircle3Cpp",
      "GrEllipse3Cpp", "GrFloodFill3Cpp", "GrLine3Cpp", "KbdMsEvtTimeCpp",
      "PopUpFormCpp", "SpriteCpp", "StrLastOccCpp"};
  constexpr std::string_view device_data[]{
      "SYS_PCI_BUSES", "MEM_E801", "MEM_E820",
      "MEM_PML2", "MEM_PML3", "MEM_PML4",
      "MEM_2MEG_NUM", "MEM_1GIG_NUM", "MEM_512GIG_NUM",
      "MEM_PAGE_SIZE", "ins_reg", "sys_macro_head", "sys_macro_task", "char_bmp_macro"};
  constexpr std::string_view utility_imports[]{
      "IsDotCCpp", "PressAKeyCpp", "DskChgCpp", "PutExceptCpp",
      "BlkDevImageBacking", "BlkDevImageCanWrite", "BlkDevReadBytes", "BlkDevWriteBytes",
      "BlkWriteCpp", "Clus2BlkCpp", "DirNewChecked", "DrvReadBytes",
      "FAT32GetClusLink", "FAT32MkDir", "FAT32StreamEnsure", "FileWriteProtected",
      "RedSeaAllocated", "RedSeaMkDir",
      "DocReadGuestCpp", "PCIReadU8", "PCIReadU16",
      "F64AbsBits", "FileExtRemCpp", "LowPass1Cpp",
      "Ona2FreqCpp", "RandI16Cpp",
      "CatPrintCpp", "DocMaxCpp",
      "GetKeyCpp", "GrRectCpp", "HashValCpp", "LineCpp",
      "LstSub", "MsSetCpp", "MsgCpp", "ScanCode2KeyNameCpp",
      "TaskRegAddr", "ViewCpp", "DocDataFmt", "ChkPtrRange",
      "SourceSymbol", "ChkPtr",
      "BlkReadCpp", "CAllocCpp", "DC2SpriteCpp", "DCAliasCpp",
      "DCDelCpp", "DCFillCpp", "DCNewCpp", "DCScrnCaptureCpp",
      "DelCpp", "DocClearCpp", "DocSpriteCpp",
      "Drv2LetCpp", "DrvChecked", "F64CosBits",
      "F64SinBits", "GRReadCheckedCpp", "GetCharCpp", "GrBlotCpp",
      "GrPaletteGetCpp",
      "GrPlotCpp", "GrPrintCpp", "Let2BlkDevCpp",
      "ToUpperCpp", "FilesFindForRepair", "DrvLockOwner",
      "DrvUnlockOwner", "FAT32OrphanChain", "FAT32FreeOrphan",
      "FileWriteChecked", "FileWriteAtCpp", "FilesFindReadDir",
      "CallHolyC4Checked", "CompressBufCpp", "DirCurGuestCpp",
      "DocCollapseCpp",
      "DocInsDocCpp", "EdCpp", "FileNameAbsChecked",
      "FileNameChkCpp", "FileReadCheckedCpp", "FileReadAtCpp", "FileGuard", "FileCleanup",
      "DskCacheRevision", "FileReadStored", "FileExpandStored",
      "IsDotZCpp", "IsSilentCpp", "LinkedLstCntCpp", "MStrUtilCpp",
      "StrFindCpp", "StrMatchCpp", "CeilU64Cpp",
      "FilesFindMatch", "DocInsDoc",
      "StrPrintFunSeg", "FunSegColumnsCpp"};
  constexpr std::string_view ode_imports[]{
      "CallHolyC2Checked", "CallHolyC3Checked", "CallHolyC4",
      "ClampCpp", "D3AddEquCpp", "D3DivEquCpp", "D3MulCpp",
      "D3MulEquCpp", "D3NormBits", "D3NormSqrBits", "D3SubCpp",
      "D3SubEquCpp", "SuspendCpp"};
  constexpr std::string_view doc_output_imports[]{
      "RawCpp", "PutCharsCpp", "DocEntryDelCpp",
      "DocUndoRestore", "DocUndoDelCpp", "EdUndoFilter", "DocFormCpp",
      "DocCanLock", "DocBorderLstDraw", "DocFormBwd",
      "DocDataScan", "HashFindPrehashedCpp",
      "MAllocIdentCpp", "MusicSettingsRstCpp", "DCDepthBufAllocCpp", "DCRstCpp",
      "Mat4x4RotXCpp", "Mat4x4RotYCpp", "Mat4x4RotZCpp", "SpriteSize", "SpriteTypeMask",
      "Sprite3", "TextBorderCpp", "TextCharCpp", "TextLenAttrCpp", "TextLenAttrStrCpp",
      "TextLenStrCpp", "StrPrintBuf",
      "ClipCopyCpp", "ClipCutCpp", "ClipPasteCpp", "DocMenuCpp",
      "DocFormFwd", "DocFormEntry",
      "DocPutPlainText", "DirContextNewChecked",
      "DocEntryNewTag", "DocRemSoftNewLines", "DocPutLine", "CallHolyC2", "CallHolyC3", "Yield"};
  constexpr std::string_view iso_imports[]{
      "RedSeaISODescriptors", "FDel", "RedSeaISO9660Write", "ISO1NameMode", "MountedDrive", "DrvDVDBoot",
      "Date2Struct", "DefineCpp", "DirTreeDel2Cpp", "FOpenCpp", "FSizeCpp",
      "StrICmpCpp", "ATAPIReadBlks2", "FOpenChecked", "FOpenNew", "FCloseOwned"};
  constexpr std::string_view file_and_capture_imports[]{
      "DCSaveMovie", "DirContextDelChecked"};
  constexpr std::string_view doc_conversion_imports[]{
      "DocBinFindTag", "DocBinPtrRstCpp",
      "DirTreeDelCpp",
      "DocReadCpp", "DocReadAtCpp", "DocWriteChecked",
      "StrCpyCpp"};
  constexpr std::string_view training_imports[]{
      "Char2ScanCodeCpp", "ScanCode2CharCpp", "RandU16Cpp",
      "CdGuestCpp", "GrPaletteSetCpp", "DirCurChecked"};
  constexpr std::string_view win_registry_imports[]{"tSCpp"};
  constexpr std::string_view float_imports[]{
      "F64FromI64", "F64MulBits", "F64DivBits", "F64AddBits", "F64SubBits",
      "F64RemBits", "F64NegBits", "F64CompareBits", "F64ToI64"};
  constexpr std::string_view ac_imports[]{
      "ACHashAddCpp", "ACSingleFileAddCpp", "ACMainFileLstTraverseCpp",
      "ACDDictWordsAddCpp", "ACDocRstCpp", "ACSkipCrapCpp", "ACPriorWordInStrCpp",
      "ACFillInAddCpp", "ACPutChoicesCpp", "ACTaskNormalCpp", "ACTaskCtrlCpp", "ACTaskAltCpp"};
  constexpr std::string_view span_imports[]{"GrHLineCpp","GrVLineCpp","GrSpan"};
  constexpr std::string_view gr_init_imports[]{
      "GrSetUpTablesHolyC","WinZBufFillCpp","GrInit2HolyC","GrPaletteInit"};
  constexpr std::string_view mount_imports[]{
      "ATARepartition", "Str2I64Cpp"};
  constexpr std::string_view report_imports[]{
      "HashEntrySizeCpp", "HashTypeNumCpp", "FunSegFind", "HashSourceSymbol", "NativeMapBase"};
  constexpr std::string_view editor_imports[]{
      "sys_macro_lock", "MPrintQCpp", "StrPrintHexCpp",
      "RefreshCpp", "DocDataFmtCpp", "SpriteElem2SummaryCpp", "DocHighlightCursorCpp",
      "DocPutCpp", "BlinkCpp", "ScanMsgCpp", "Mat4x4MulXYZCpp", "Mat4x4NormSqr65536Cpp",
      "DCMat4x4SetCpp", "GrBlot3Cpp", "F64SqrtBits", "F64ArgBits", "Line",
      "SpriteRecordStep", "SpriteElemQuedBaseSize", "FramePtrCpp", "FramePtrAddCpp",
      "FramePtrDelCpp", "MAllocCpp"};
  Check(native_imports == 142 + std::size(editor_imports) +
            std::size(span_imports) + std::size(mount_imports) +
            std::size(report_imports) + std::size(god_imports) +
            std::size(home_imports) + std::size(doc_output_imports) +
            std::size(iso_imports) + std::size(doc_conversion_imports) +
            std::size(file_and_capture_imports) + std::size(training_imports) +
            std::size(win_registry_imports) + std::size(ode_imports) + std::size(ac_imports) +
            std::size(utility_imports) + std::size(float_imports) + std::size(gr_init_imports) &&
            std::ranges::all_of(utility_imports, [&](auto name) {
              return import_names.contains("__unholyos_sysv." + std::string(name));
            }) &&
            import_names.contains("DocEd") && import_names.contains("DocCollapse") &&
            import_names.contains("__unholyos_holyc.DocReadHome") &&
            import_names.contains("__unholyos_holyc.FileNameAbsLink") &&
            import_names.contains("DirFile") &&
            import_names.contains("_CALL") && import_names.contains("_CALLEXTSTR") &&
            import_names.contains("_MEMCMP") &&
            !import_names.contains("__unholyos_sysv.FindCpp") &&
            std::ranges::all_of(ac_imports, [&](auto name) {
              return import_names.contains("__unholyos_sysv." + std::string(name));
            }) &&
            !import_names.contains("__unholyos_sysv.mount_flags") &&
            std::ranges::all_of(mount_imports, [&](auto name) {
              return import_names.contains("__unholyos_sysv." + std::string(name));
            }) &&
            std::ranges::all_of(report_imports, [&](auto name) {
              return import_names.contains("__unholyos_sysv." + std::string(name));
            }) &&
            !import_names.contains("__unholyos_sysv.MapFileLoad") &&
            std::ranges::all_of(god_imports, [&](auto name) {
              return import_names.contains("__unholyos_sysv." + std::string(name));
            }) &&
            !import_names.contains("__unholyos_sysv.BibleLine2VerseCpp") &&
            import_names.contains("char_bmp_word") && import_names.contains("rev_bits_table") &&
            data_imports == 64 + std::size(device_data) &&
            import_names.contains("ac") && import_names.contains("keydev") &&
            !import_names.contains("blkdev_text_attr") &&
            !import_names.contains("drv_text_attr") &&
            std::ranges::all_of(device_data,[&](auto name) {
              return import_names.contains(std::string(name));
            }) && import_names.contains("doldoc") &&
            import_names.contains("char_bmp_alpha") &&
            import_names.contains("char_bmp_dec_numeric") &&
            import_names.contains("char_bmp_hex_numeric") &&
            import_names.contains("sys_num_spawned_tasks") &&
            import_names.contains("SYS_COMPILE_TIME") &&
            import_names.contains("sys_os_version") &&
            import_names.contains("ode_update") &&
            std::ranges::all_of(ode_imports, [&](auto name) {
              return import_names.contains("__unholyos_sysv." + std::string(name));
            }) &&
            std::ranges::all_of(home_imports, [&](auto name) {
              return import_names.contains("__unholyos_sysv." + std::string(name));
            }) &&
            std::ranges::all_of(doc_output_imports, [&](auto name) {
              return import_names.contains("__unholyos_sysv." + std::string(name));
            }) &&
            import_names.contains("FilesFind") &&
            import_names.contains("__unholyos_sysv.RethrowHolyC") &&
            std::ranges::all_of(iso_imports, [&](auto name) {
              return import_names.contains("__unholyos_sysv." + std::string(name));
            }) &&
            std::ranges::all_of(file_and_capture_imports, [&](auto name) {
              return import_names.contains("__unholyos_sysv." + std::string(name));
            }) &&
            std::ranges::all_of(training_imports, [&](auto name) {
              return import_names.contains("__unholyos_sysv." + std::string(name));
            }) &&
            std::ranges::all_of(doc_conversion_imports, [&](auto name) {
              return import_names.contains("__unholyos_sysv." + std::string(name));
            }) &&
            std::ranges::all_of(win_registry_imports, [&](auto name) {
              return import_names.contains("__unholyos_sysv." + std::string(name));
            }) &&
            import_names.contains("__unholyos_sysv.ExeCmdLineCpp") &&
            import_names.contains("__unholyos_sysv.ExeCmdLineRetainedCpp") &&
            import_names.contains("__unholyos_sysv.CallHolyC1ResultChecked") &&
            import_names.contains("char_bmp_safe_dollar") &&
            import_names.contains("gr_point_offsets") &&
            holyc_imports == std::size(holyc_import_names) &&
            import_names.contains("SYS_CODE_BP") &&
            import_names.contains("SYS_DATA_BP") &&
            import_names.contains("SYS_IDLE_PT") &&
            import_names.contains("cpu_structs") &&
            import_names.contains("god") &&
            import_names.contains("sys_progresses") &&
            import_names.contains("__unholyos_sysv.ATAPIDiscPacketCpp") &&
            import_names.contains("__unholyos_sysv.ATAPIReadBytes") &&
            import_names.contains("__unholyos_sysv.DefineLstLoadCpp") &&
            import_names.contains("__unholyos_sysv.CallHolyC0Checked") &&
            import_names.contains("__unholyos_sysv.Now") &&
            import_names.contains("MEM_BOOT_BASE") &&
            import_names.contains("SYS_RAM_REBOOT") &&
            import_names.contains("SYS_RAM_REBOOT_END") &&
            import_names.contains("MEM_PHYSICAL_SPACE") &&
            import_names.contains("__unholyos_sysv.FixSetCpp") &&
            import_names.contains("__unholyos_sysv.HashBucketFindCpp") &&
            import_names.contains("__unholyos_sysv.HashCodeSize") &&
            import_names.contains("__unholyos_sysv.HashGlobalSizeCpp") &&
            import_names.contains("__unholyos_sysv.HashTableNew") &&
            import_names.contains("__unholyos_sysv.HashTableNewCpp") &&
            import_names.contains("__unholyos_sysv.IsRawCpp") &&
            !import_names.contains("__unholyos_sysv.RawDrCpp") &&
            import_names.contains("__unholyos_sysv.IsDbgModeCpp") &&
            import_names.contains("__unholyos_sysv.DefineSubCpp") &&
            import_names.contains("__unholyos_sysv.DocBinFindNum") &&
            import_names.contains("__unholyos_sysv.DocSizeCpp") &&
            import_names.contains("__unholyos_sysv.MSize") &&
            import_names.contains("__unholyos_sysv.MSize2") &&
            import_names.contains("__unholyos_sysv.LinkedLstSizeCpp") &&
            import_names.contains("__unholyos_sysv.QueDelCpp") &&
            import_names.contains("__unholyos_sysv.PutFileLinkCpp") &&
            import_names.contains("__unholyos_sysv.QSortNative") &&
            import_names.contains("__unholyos_sysv.QSortI64Native") &&
            import_names.contains("__unholyos_sysv.TaskCallerCpp") &&
            import_names.contains("__unholyos_sysv.SrcEdLink") &&
            import_names.contains("__unholyos_sysv.DocCaptureUndo") &&
            import_names.contains("__unholyos_sysv.DocUndoCntSet") &&
            import_names.contains("__unholyos_sysv.DocEntryCopy") &&
            import_names.contains("__unholyos_sysv.DocEntryCopyCpp") &&
            import_names.contains("__unholyos_sysv.DocInsEntryCpp") &&
            import_names.contains("__unholyos_sysv.DocBinDel") &&
            !import_names.contains("__unholyos_sysv.DocSplitTagCpp") &&
            !import_names.contains("__unholyos_sysv.DocRecalc") &&
            import_names.contains("__unholyos_sysv.DocUpdateTaskDocs") &&
            import_names.contains("__unholyos_sysv.DrawCtrlsCpp") &&
            import_names.contains("__unholyos_sysv.WinCursorPosSetCpp") &&
            import_names.contains("__unholyos_sysv.ACDFillin") &&
            import_names.contains("__unholyos_sysv.ACDDef") &&
            import_names.contains("__unholyos_sysv.ACFillIn") &&
            import_names.contains("__unholyos_sysv.ACMan") &&
            import_names.contains("__unholyos_sysv.SerialPutS") &&
            import_names.contains("__unholyos_sysv.SerialPutHex") &&
            import_names.contains("SysGetStr2") &&
            import_names.contains("CatPrint") &&
            !import_names.contains("__unholyos_sysv.SysGetStr2Cpp") &&
            !import_names.contains("__unholyos_sysv.EdReplaceCpp") &&
            import_names.contains("__unholyos_sysv.GetMsgCpp") &&
            import_names.contains("__unholyos_sysv.TaskExeCpp") &&
            import_names.contains("__unholyos_sysv.CallHolyC1Checked") &&
            import_names.contains("__unholyos_sysv.CallHolyC0") &&
            std::ranges::all_of(gr_init_imports,[&](auto name) {
              return import_names.contains("__unholyos_sysv."+std::string(name));
            }) &&
            import_names.contains("__unholyos_sysv.GrInitStart") &&
            import_names.contains("__unholyos_sysv.GrInitPrepare") &&
            import_names.contains("__unholyos_sysv.GrInitPrepareNative") &&
            import_names.contains("__unholyos_sysv.GrInitAbort") &&
            std::ranges::all_of(span_imports,[&](auto name) {
              return import_names.contains("__unholyos_sysv."+std::string(name));
            }) &&
            std::ranges::all_of(float_imports, [&](auto name) {
              return import_names.contains("__unholyos_sysv." + std::string(name));
            }) &&
            import_names.contains("__unholyos_sysv.GetTSC") &&
            import_names.contains("__unholyos_sysv.StrOccCpp") &&
            import_names.contains("__unholyos_sysv.StrIMatchCpp") &&
            import_names.contains("__unholyos_sysv.Str2ColorU32Cpp") &&
            import_names.contains("__unholyos_sysv.PopUpPrintCpp") &&
            !import_names.contains("__unholyos_sysv.Sprite2CodeCpp") &&
            import_names.contains("__unholyos_sysv.SpriteElemSize") &&
            !import_names.contains("__unholyos_sysv.SpriteEditorImports") &&
            std::ranges::all_of(editor_imports, [&](auto name) {
              return import_names.contains("__unholyos_sysv." + std::string(name));
            }) &&
            import_names.contains("sys_clip_doc") &&
            import_names.contains("ode_alloced_factor_ptr") &&
            import_names.contains("dbg") && import_names.contains("sys_semas") &&
            import_names.contains("SYS_EXTERN_TABLE") &&
            import_names.contains("__unholyos_sysv.CallerCpp") &&
            import_names.contains("__unholyos_sysv.HeapCtrlInitCpp") &&
            import_names.contains("__unholyos_sysv.HeapCtrlDel") &&
            import_names.contains("__unholyos_sysv.MHeapCtrlCpp") &&
            import_names.contains("char_bmp_white_space") &&
            import_names.contains("char_bmp_displayable") &&
            !import_names.contains("gr_palette_std") &&
            !import_names.contains("gr_palette_gray") &&
            !import_names.contains("gr_rainbow_10") &&
            !import_names.contains("sys_cur_submenu_entry") &&
            !import_names.contains("__unholyos_sysv.F64PowerBits"),
        "Compiler native or data import contract differs");
  std::set<std::string> expected_exports{std::string(compiler_status_name),
                                         std::string(compiler_types_name),
                                         std::string(compiler_glbls_name),
                                         "uasm",
                                         std::string(compiler_code_tools_name),
                                         std::string(compiler_sprite_resource_name),
                                         std::string(compiler_adam_startup_name),
                                         std::string(compiler_home_startup_name),
                                         "__unholyos_holyc.GrHLineGuest",
                                         "__unholyos_holyc.GrVLineGuest",
                                         "__unholyos_holyc.GrPlotGuest",
                                         "__unholyos_holyc.GrPeekGuest",
                                         "__unholyos_holyc.GrPlot3BGuest",
                                         "__unholyos_holyc.GrPlot3Guest",
                                         "__unholyos_sysv.DocKeyCommandCpp",
                                         "__unholyos_sysv.EdCurU8Cpp", "__unholyos_sysv.EdCursorLeft",
                                         "__unholyos_sysv.EdCursorRight", "__unholyos_sysv.DocPutKeyCpp",
                                         "__unholyos_sysv.DocPlainToggleCpp",
                                         "PrsDocFlagSingle",
                                         "PrsDocFlags",
                                         "DocEntryToggle",
                                         "DocFlagsToggle",
                                         "__unholyos_sysv.DocPickNameCpp",
                                         "__unholyos_sysv.EdInsWidgetWizCpp",
                                         "ctrl_L_footer",
                                         "PopUpLinkType", "GetLink", "EdInsLink",
                                         "PopUpColorType", "PopUpPageSettingType", "EdInsColor",
                                         "EdInsPageSetting", "PopUpWidgetType", "EdInsText",
                                         "EdInsSong", "EdInsHtml", "EdInsMacroMenu",
                                         "EdInsBttn", "EdInsCursorMovement", "EdInsData",
                                         "EdInsCheckBox", "EdInsLst", "EdInsHexEd",
                                         "EdInsBin", "EdInsTree", "EdInsWidgetWiz",
                                         "PopUpSpriteType", "EdSpriteLink",
                                         "PopUpColor", "PopUpColorLighting", "PopUpTransform",
                                         "DitherColorDrawIt", "DitherColor2", "PopUpColorDither",
                                         "__unholyos_sysv.SpriteEditorImports",
                                         "__unholyos_sysv.DocRecalc",
                                         "__unholyos_sysv.DocEntryRunCpp",
                                         "__unholyos_sysv.EdHexInsCpp",
                                         "__unholyos_sysv.DocDump",
                                         "__unholyos_sysv.ScrnCastCDateDelta",
                                         "__unholyos_sysv.DocPrintPartialData",
                                         "__unholyos_sysv.DocLinkFallback",
                                         "__unholyos_sysv.DocLinkSymbol",
                                         "__unholyos_holyc.DocFileEdHome",
                                         "__unholyos_holyc.EdLinkCvtHome",
                                         "__unholyos_sysv.DocDefineSource",
                                         "__unholyos_sysv.DocEntryLinkCpp",
                                         "__unholyos_sysv.DocLinkFileCpp",
                                         "__unholyos_sysv.DocEntryLinkChecked",
                                         "__unholyos_sysv.DocLinkFileChecked",
                                         "DocPrintPartial", "DocPrintAtomic",
                                         "DVDImageRead", "DVDImageWriteTask", "DVDImageWrite",
                                         "Mount2", "Mount", "Unmount", "MountFile", "DskPrt",
                                         "DirFileDoc", "FMCollectUncollapsedLst", "FMMarkUncollapsed",
                                         "FMDelUncollapsedLst", "FMRebuildDocDrv", "FMRebuildDoc",
                                         "FMRename", "FMMkDir", "FMDelete",
                                         "FMChgDsk", "FMMountISO", "FMUnmount",
                                         "FMFmtDrv", "FMMakeISO", "FMBurnISO",
                                         "FMCopy", "PopUpFMRight", "FMRightClick",
                                         "FMFinalScrnUpdate", "fm_ms_str", "fp_old_final_scrn_update",
                                         "FileMgr", "PopUpViewDoc", "PopUpViewPrint",
                                         "PopUpPickFile", "PopUpPickDir",
                                         "FileNameForm", "PopUpFileName", "PopUpCd",
                                         "PopUpPickLst", "PopUpPickDefineSub",
                                         "PopUpNoYes", "PopUpGetI64", "PopUpRangeI64",
                                         "PopUpGetF64", "PopUpRangeF64", "PopUpRangeF64Exp",
                                         "PopUpRangeF64Log",
                                         "DocGetStr2", "pf_jiffy_start", "pf_jiffy_end",
                                         "pf_array", "pf_cpu", "pf_buf_in_ptr", "pf_depth",
                                         "pf_prof_active"};
  for (const std::string name : adam_math_names)
    expected_exports.insert("__unholyos_holyc."+name+"Guest");
  for (const std::string name : adam_ode_names)
    expected_exports.insert("__unholyos_holyc."+name+"Guest");
  for (const std::string name : adam_task_names)
    expected_exports.insert("__unholyos_holyc."+name+"Guest");
  for (const std::string name : adam_mesh_names)
    expected_exports.insert("__unholyos_holyc."+name+"Guest");
  for (const std::string name : adam_gr_init_names)
    expected_exports.insert("__unholyos_holyc."+name+"Guest");
  for (const std::string name : adam_bitmap_editor_names)
    expected_exports.insert("__unholyos_holyc."+name+"Guest");
  for (const std::string name : adam_sprite_edit_names)
    expected_exports.insert("__unholyos_holyc."+name+"Guest");
  expected_exports.insert("__unholyos_sysv.BibleLine2VerseCpp");
  expected_exports.insert("__unholyos_sysv.LexDefineCpp");
  expected_exports.insert("__unholyos_sysv.PrsLayoutCpp");
  expected_exports.insert("__unholyos_sysv.CmpBufBinCpp");
  for (auto name : compiler_native_names)
    expected_exports.insert("__unholyos_sysv." + std::string(name));
  for (auto name : compiler_ctrl_names)
    expected_exports.insert("__unholyos_sysv." + std::string(name));
  for (auto name : compiler_public_names)
    expected_exports.emplace(name);
  if (export_names!=expected_exports) {
    std::string error="Compiler native, HolyC, or data export contract differs";
    for (const auto &name:expected_exports)
      if (!export_names.contains(name)) error+="\nMissing "+name;
    for (const auto &name:export_names)
      if (!expected_exports.contains(name)) error+="\nUnexpected "+name;
    throw std::runtime_error(error);
  }
  const auto globals = std::find_if(records.begin(), records.end(),
      [](const auto &record) { return record.type == 16 &&
                                    record.name == compiler_glbls_name; });
  const auto payload = ReadLE(expected, 16, 8) - 32;
  Check(globals != records.end() && !(globals->value & 7) &&
            globals->value <= payload && payload - globals->value >= 536 &&
            ReadLE(expected, 32 + globals->value + 528, 8) == 0,
        "Compiler line counter is outside the image or starts nonzero");
  CompilerInternalTypesOffset(expected, records);
  expected = CompilerVariant(std::move(expected), phase);
  Check(ReadLE(disc, file, 2) == 0x800 && !expected.empty() &&
            size == expected.size() && start < disc.size() / blk &&
            size <= disc.size() - start * blk,
        "Invalid Compiler/Compiler.BIN extent");
  Check(std::equal(expected.begin(), expected.end(), disc.begin() + start * blk),
        "Packaged Compiler/Compiler.BIN differs from the expected module");
  return expected;
}

// Each call checks one file. Let the host page in just the directory
// entries and file contents it uses, even on the full distribution DVD.
class CTestDisc
{
  void *data;
  size_t size;

public:
  explicit CTestDisc(const fs::path &iso)
  {
    const int fd=open(iso.c_str(),O_RDONLY|O_CLOEXEC);
    if (fd<0)
      throw std::runtime_error("Cannot open "+iso.string());
    struct stat st{};
    if (fstat(fd,&st) || !S_ISREG(st.st_mode) || st.st_size<=0) {
      close(fd);
      throw std::runtime_error("Invalid DVD image "+iso.string());
    }
    size=st.st_size;
    data=mmap(nullptr,size,PROT_READ,MAP_PRIVATE,fd,0);
    close(fd);
    if (data==MAP_FAILED)
      throw std::runtime_error("Cannot map "+iso.string());
  }

  CTestDisc(const CTestDisc &)=delete;
  CTestDisc &operator=(const CTestDisc &)=delete;
  ~CTestDisc() { munmap(data,size); }

  std::span<const uint8_t> BytesView() const
  {
    return {static_cast<const uint8_t *>(data),size};
  }
};

inline void VerifyHostModuleMedia(const fs::path &iso, const fs::path &module,
                                  const char *name = "HostModuleProbe.BIN",
                                  const char *directory = nullptr)
{
  constexpr size_t blk = 512, redsea = 88 * blk;
  const CTestDisc image(iso);
  const auto disc=image.BytesView();
  const auto expected=FileRead(module);
  auto root = ReadLE(disc, redsea + 24, 8);
  if (directory)
    for (const auto &part : fs::path(directory)) {
      const auto dir = FindRedSeaEntry(disc, root, part.string());
      Check(ReadLE(disc, dir, 2) & 0x10, "Expected media directory");
      root = ReadLE(disc, dir + 40, 8);
    }
  const auto entry = FindRedSeaEntry(disc, root, name);
  const auto start = ReadLE(disc, entry + 40, 8);
  const auto size = ReadLE(disc, entry + 48, 8);
  if (ReadLE(disc, entry, 2) != 0x800 || expected.empty() ||
      size != expected.size() || start >= disc.size() / blk ||
      size > disc.size() - start * blk)
    throw std::runtime_error("Invalid " + std::string(name) + " extent");
  if (!std::equal(expected.begin(), expected.end(), disc.begin() + start * blk))
    throw std::runtime_error("Packaged " + std::string(name) +
                             " differs from the host module");
  std::cout << "Verified " << size << " packaged host module bytes\n";
}

inline uint64_t VerifyMediaDirectory(std::span<const uint8_t> disc, uint64_t parent,
                                     std::string_view name)
{
  constexpr size_t blk = 512;
  auto record = FindRedSeaEntry(disc, parent, name);
  auto clus = ReadLE(disc, record + 40, 8);
  auto pos = clus * blk;
  auto end = RedSeaDirectory(disc, clus);
  Check(ReadLE(disc, record, 2) == 0x810 &&
            ReadLE(disc, record + 48, 8) == end - pos &&
            RedSeaName(disc, pos) == name &&
            ReadLE(disc, pos + 40, 8) == clus &&
            RedSeaName(disc, pos + 64) == ".." &&
            ReadLE(disc, pos + 64 + 40, 8) == parent,
        "Invalid RedSea directory links or extent");
  return clus;
}

inline void VerifyHome(std::span<const uint8_t> disc, uint64_t root, bool supplemental)
{
  constexpr size_t blk = 512;
  const auto home = VerifyMediaDirectory(disc, root, "Home");
  const auto pos = home * blk;
  const auto end = RedSeaDirectory(disc, home);
  Check(end-pos==(supplemental?2:1)*blk, "Invalid RedSea Home directory size");
  if (!supplemental) {
    Check(RedSeaName(disc, pos + 128).empty(),
          "Expected an empty RedSea Home fixture");
    return;
  }
  std::set<std::string_view> expected{"Snippets", "Sup1", "Sup2", "Sup3", "Supplemental"};
  std::set<std::string_view> programs{"WebCam.HC","WebCamMeter.HC","WebCamSnap.HC","MacDrives.HC"};
  for (size_t entry = pos + 128; entry < end; entry += 64) {
    const auto name = RedSeaName(disc, entry);
    if (name.empty())
      break;
    if (programs.erase(name)) {
      const auto bytes=FileRead(fs::path("Home")/name);
      auto start=ReadLE(disc,entry+40,8);
      Check(ReadLE(disc,entry,2)==0x800 && !bytes.empty() &&
            ReadLE(disc,entry+48,8)==bytes.size() && start<disc.size()/blk &&
            bytes.size()<=disc.size()-start*blk &&
            std::equal(bytes.begin(),bytes.end(),disc.begin()+start*blk),
            "Packaged Home program differs from source");
      continue;
    }
    Check(expected.erase(name) == 1, "Unexpected RedSea Home entry");
    const auto child = VerifyMediaDirectory(disc, home, name);
    Check(!RedSeaName(disc, child * blk + 128).empty(),
          "Empty directory under RedSea Home");
  }
  Check(programs.empty(), "Missing iMac program under RedSea Home");
  Check(expected.empty(), "Missing directory under RedSea Home");
}

inline CBootMedia VerifyMedia(const fs::path &iso, const fs::path &kernel_path,
                              CBootPhase media_phase = CBootPhase::Desktop,
                              bool supplemental = false,
                              const Bytes *expected_disc = nullptr)
{
  constexpr size_t blk = 512, dvd = 4 * blk, primary = 16 * dvd,
                   catalog = 20 * dvd, loader = 21 * dvd, redsea = 88 * blk;
  const CTestDisc image(iso);
  const auto disc=image.BytesView();
  if (expected_disc)
    Check(disc.size()==expected_disc->size() &&
          std::equal(disc.data(),disc.data()+disc.size(),expected_disc->data()),
          "Compiler test DVD differs from the requested case");
  Check(disc.size() % dvd == 0, "CD ends on a partial sector");
  Check(HasBytes(disc, primary,
                 "\x01"
                 "CD001\x01") &&
            HasBytes(disc, primary + 314, "TempleOS RedSea"),
        "Missing RedSea primary descriptor");
  Check(ReadLE(disc, 17 * dvd + 71, 4) == 20, "Invalid El Torito catalog LBA");
  uint16_t sum = 0;
  for (size_t i = 0; i < 32; i += 2)
    sum += ReadLE(disc, catalog + i, 2);
  Check(!sum && HasBytes(disc, catalog + 4, "TempleOS\0"sv) &&
            ReadLE(disc, catalog + 30, 2) == 0xAA55,
        "Invalid El Torito catalog checksum");
  Check(ReadLE(disc, catalog + 32, 8) == 0x0004000000000088 &&
            ReadLE(disc, catalog + 40, 4) == 21,
        "Invalid BIOS boot entry");

  uint64_t drive = ReadLE(disc, redsea + 8, 8);
  uint64_t blocks = ReadLE(disc, redsea + 16, 8);
  uint64_t root = ReadLE(disc, redsea + 24, 8);
  uint64_t bitmap_blocks = ReadLE(disc, redsea + 32, 8);
  Check(disc[redsea + 3] == 0x88 && ReadLE(disc, redsea + 510, 2) == 0xAA55,
        "Invalid RedSea boot block");
  Check(drive == 88 && blocks == disc.size() / blk - drive &&
            bitmap_blocks == CeilDiv(blocks, 4096),
        "Invalid RedSea bounds");
  Check(root == drive + bitmap_blocks + 1 && root < disc.size() / blk,
        "Invalid RedSea root");
  VerifyStartDoc(disc, root);
  VerifyOpcodeResource(disc, root, media_phase);
  auto compiler = VerifyCompilerMedia(disc, root, kernel_path, media_phase);
  VerifyHome(disc, root, supplemental);

  // TempleOS packs CISOPriDesc and writes the cluster at the record start.
  for (size_t base : {16 * dvd, 18 * dvd}) {
    Check(ReadLE(disc, base + 152, 4) == root,
          "The ISO descriptor root differs from TempleOS");
    uint32_t root_big = 0;
    for (size_t i = 0; i < 4; i++)
      root_big = (root_big << 8) | disc[base + 156 + i];
    Check(root_big == root && ReadLE(disc, base + 160, 4) == 0,
          "The ISO root palindrome is misplaced");
    Check(HasBytes(disc, base + 314, "TempleOS RedSea") &&
              disc[base + 877] == 1 && ReadLE(disc, base + 2044, 4) == 0,
          "The packed ISO descriptor or sector tail differs from TempleOS");
  }

  size_t dir = root * blk + 128;
  Check(ReadLE(disc, dir, 2) == 0x810 &&
            HasBytes(disc, dir + 2, "0000Boot\0"sv),
        "Missing RedSea boot directory");
  uint64_t boot = ReadLE(disc, dir + 40, 8);
  Check(boot < disc.size() / blk, "Invalid boot directory extent");
  size_t entry = boot * blk + 128;
  Check(ReadLE(disc, entry, 2) == 0x800 &&
            HasBytes(disc, entry + 2, "0000Kernel.BIN.C\0"sv),
        "Missing RedSea kernel file");
  uint64_t start = ReadLE(disc, entry + 40, 8);
  uint64_t size = ReadLE(disc, entry + 48, 8);
  Bytes kernel = FileRead(kernel_path);
  Check(start < disc.size() / blk && size <= disc.size() - start * blk &&
            size == kernel.size() && size >= 36,
        "Invalid RedSea kernel extent");
  size_t header = start * blk;
  Check(std::equal(kernel.begin(), kernel.end(), disc.begin() + header),
        "RedSea kernel differs from the built kernel");
  Check(HasBytes(disc, header,
                 "\xEB\x1E\x07\x00"
                 "TOSB"sv) &&
            ReadLE(disc, header + 24, 8) == size && disc[header + 32] == 0xE9,
        "Invalid CBinFile or CKernel header");

  Check(loader+dvd<=disc.size(),"Truncated DVD loader");
  const auto layout=BootDVDPatch(disc.data()+loader);
  Check(layout.extent,"Missing DVD loader extent");
  const size_t off=loader+layout.extent;
  uint64_t lba = ReadLE(disc, off, 4), sectors = ReadLE(disc, off + 4, 2),
           shift = ReadLE(disc, off + 6, 2);
  const auto prefix=(start%4)*blk;
  const auto limit=CeilDiv(BOOT_RAM_FILE_LIMIT-BOOT_RAM_BASE,dvd);
  auto expected=CeilDiv(size,dvd)+(prefix!=0);
  const auto exact=CeilDiv(prefix+size,dvd);
  if (expected>limit && exact<=limit) expected=exact;
  Check(lba == start / 4 && shift == start % 4 &&
            size<=BOOT_RAM_FILE_LIMIT-BOOT_RAM_BASE && sectors == expected && sectors <= limit &&
            lba + sectors <= disc.size() / dvd,
        "Invalid DVD extent");
  uint64_t hash = 14695981039346656037ULL;
  for (uint8_t byte : kernel)
    hash = (hash ^ byte) * 1099511628211ULL;
  const auto has_file = [&](std::initializer_list<std::string_view> path,
                            std::string_view name) {
    uint64_t directory = root;
    for (auto part : path) {
      const auto entry = FindRedSeaEntryOrZero(disc, directory, part);
      if (!entry)
        return false;
      directory = ReadLE(disc, entry + 40, 8);
    }
    return FindRedSeaEntryOrZero(disc, directory, name) != 0;
  };
  CBootMaps native_maps;
  for (unsigned i=0;i<2;++i) {
    const char *directory=i?"Compiler":"Kernel";
    const char *name=i?"Compiler.MAP.Z":"Kernel.MAP.Z";
    const auto folder=FindRedSeaEntryOrZero(disc,root,directory);
    if (!folder)
      continue;
    const auto entry=FindRedSeaEntryOrZero(disc,ReadLE(disc,folder+40,8),name);
    if (!entry)
      continue;
    native_maps.present[i]=true;
    const auto start=ReadLE(disc,entry+40,8),length=ReadLE(disc,entry+48,8);
    Check(start<disc.size()/512 && length<=disc.size()-start*512,"Invalid source map extent");
    const auto first=disc.begin()+start*512;
    const auto data=RedSeaMedia::Expand(name,Bytes(first,first+length));
    const auto zero=std::find(data.begin(),data.end(),0);
    Check(zero!=data.end(),"Missing source map terminator");
    const std::string_view text(reinterpret_cast<const char *>(data.data()),zero-data.begin());
    const auto last=text.rfind(",BI=");
    const auto end=text.find('\n',last);
    Check(end!=text.npos,"Missing debugger links");
    for (auto rows=text;!rows.empty();) {
      const auto close=rows.find('"',5),nl=rows.find('\n');
      Check(rows.starts_with("$LK,\"") && nl!=rows.npos && close>5 && close<nl,
            "Missing source map tag");
      native_maps.tags.emplace(rows.substr(5,close-5));
      rows.remove_prefix(nl+1);
    }
    MapLabels(text.substr(end+1),[&](std::string_view tag,std::string_view location) {
      Check(native_maps.labels.emplace(tag,location).second,"Duplicate boot data link");
    });
  }
  return {lba, shift, drive, blocks, root, bitmap_blocks, start, size, hash,
          std::move(compiler), std::move(native_maps),
          has_file({"Adam", "Opt", "Utils"}, "HeapLog.HC"),
          has_file({"Adam", "Opt", "Utils"}, "MemRep.HC"),BootHelpFiles(disc,root)};
}
