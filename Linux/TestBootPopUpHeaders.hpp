#pragma once

#include "TestBootJobHeaders.hpp"

// Declaration lines in Terry A. Davis's Adam/DolDoc sources.
namespace PopUpHeaders {
constexpr char ViewOutput[]="DolDoc/Output;StdOut/DolDoc";
constexpr char HexOutput[]="Debugging/Dump;DolDoc/Cmd Line (Typically);"
                           "Cmd Line (Typically);DolDoc/Output;StdOut/DolDoc";
constexpr char FileInput[]="DolDoc/Input;File/FileNames;StdIn/DolDoc";
constexpr char DocMisc[]="DolDoc";
constexpr char ListInput[]="DolDoc/Input;Char/Lists;StdIn/DolDoc";
constexpr char DefineInput[]="DolDoc/Input;Char/Lists;Char/Define;StdIn/DolDoc";
constexpr char DocInput[]="DolDoc/Input;StdIn/DolDoc";
constexpr char DocJob[]="Job/Exe;Task/Job/Exe;Compiler";

constexpr char root[]="FL:::/Doc/Source/Adam/DolDoc/";
constexpr JobHeaders::CBinding editing[]{
    {"EdReplaceTroubleOne","DocCodeTools.HC.Z,3","DolDoc/Misc",FF_RET1,6,false},
    {"EdReplaceTroubleAll","DocCodeTools.HC.Z,14","DolDoc/Misc",FF_RET1,3,false},
    {"PopUpEdFmt","DocCodeTools.HC.Z,38","DolDoc/Misc",0,0,false},
    {"EdRILex","DocCodeTools.HC.Z,65","DolDoc/Misc",FF_RET1,1,false},
    {"EdRIExp","DocCodeTools.HC.Z,94","DolDoc/Misc",FF_RET1,1,false},
    {"EdRIStmt","DocCodeTools.HC.Z,120","DolDoc/Misc",FF_RET1,2,false},
    {"EdRICode","DocCodeTools.HC.Z,244","DolDoc/Misc",FF_RET1,1,false},
    {"EdRemFunLeadingSpace","DocCodeTools.HC.Z,271","DolDoc/Misc",FF_RET1,1,false},
    {"EdRAGetU8","DocCodeTools.HC.Z,335","DolDoc/Misc",FF_RET1,1,false},
    {"EdRACollect","DocCodeTools.HC.Z,346","DolDoc/Misc",FF_RET1,2,false},
    {"EdRenumAsm","DocCodeTools.HC.Z,387","DolDoc/Misc",FF_RET1,1,false},
    {"EdCodeTools2","DocCodeTools.HC.Z,422","DolDoc/Misc",FF_RET1,3,false},
    {"EdPopUpChSC","DocCodeTools.HC.Z,600","DolDoc/Misc",FF_RET1,2,false},
    {"EdChSC","DocCodeTools.HC.Z,610","DolDoc/Misc",FF_RET1,1,false},
    {"EdCodeTools","DocCodeTools.HC.Z,642","DolDoc/Misc",FF_RET1,1,false},
    {"PopUpColor","DocGr.HC.Z,3","Graphics/Input",FF_RET1,3,true},
    {"PopUpColorLighting","DocGr.HC.Z,21","Graphics/Input",FF_RET1,1,true},
    {"PopUpTransform","DocGr.HC.Z,69","Graphics/Input;Graphics/Math/3D Transformation",FF_RET1,1,true},
    {"DitherColor2","DocGr.HC.Z,127","Graphics/Input",FF_RET1,1,false},
    {"PopUpColorDither","DocGr.HC.Z,158","Graphics/Input",FF_RET1,1,true},
    {"EdCurU8","DocChar.HC.Z,3","DolDoc/Editor",FF_RET1,1,true},
    {"EdCursorLeft","DocChar.HC.Z,21","DolDoc/Editor",FF_RET1,2,true},
    {"EdCursorRight","DocChar.HC.Z,93","DolDoc/Editor",FF_RET1,2,true},
    {"EdLineUp","DocChar.HC.Z,169","DolDoc/Editor",FF_RET1,2,true},
    {"EdLineDown","DocChar.HC.Z,280","DolDoc/Editor",FF_RET1,2,true},
    {"EdCharDel","DocChar.HC.Z,388","DolDoc/Editor",FF_RET1,1,false},
    {"ChkDollarBufSize","DocChar.HC.Z,426","DolDoc/Editor",FF_RET1,1,false},
    {"EdCharIns","DocChar.HC.Z,438","DolDoc/Editor",FF_RET1,3,false},
    {"EdLineDel","DocChar.HC.Z,636","DolDoc/Editor",FF_RET1,1,false},
    {"View","DocEd.HC.Z,3","DolDoc/Output;StdOut/DolDoc",0,0,true},
    {"EdOverStrikeCB","DocEd.HC.Z,12","DolDoc",FF_RET1,3,false},
    {"EdAutoSaveCB","DocEd.HC.Z,24","DolDoc",FF_RET1,3,false},
    {"EdFilterCB","DocEd.HC.Z,36","DolDoc",FF_RET1,3,false},
    {"EdDollarCB","DocEd.HC.Z,48","DolDoc",FF_RET1,3,false},
    {"EdMoreCB","DocEd.HC.Z,60","DolDoc",FF_RET1,3,false},
    {"EdDollarTypeCB","DocEd.HC.Z,71","DolDoc",FF_RET1,3,false},
    {"DocEd","DocEd.HC.Z,84","DolDoc",FF_RET1,2,true},
    {"Ed","DocEd.HC.Z,204","DolDoc/Cmd Line (Typically);Cmd Line (Typically)",FF_RET1,2,true},
    {"Plain","DocEd.HC.Z,249","DolDoc/Cmd Line (Typically);Cmd Line (Typically)",FF_RET1,2,true},
    {"PopUpEd","DocEd.HC.Z,259","DolDoc;Job/Exe;Task/Job/Exe",FF_RET1,3,true},
    {"EdUndoFilter","DocGet.HC.Z,3","DolDoc",FF_RET1,1,false},
    {"DocGetKey","DocGet.HC.Z,16","DolDoc",FF_RET1,1,true},
    {"DocScanLine","DocGet.HC.Z,39","DolDoc/Input;StdIn/DolDoc",FF_RET1,4,true},
    {"DocGetStr2","DocGet.HC.Z,98","DolDoc/Input;StdIn/DolDoc",FF_RET1,1,false},
    {"GetI64","DocGet.HC.Z,172","Keyboard Devices;Char/Input;StdIn",FF_RET1,4,true},
    {"GetF64","DocGet.HC.Z,198","Keyboard Devices;Char/Input;StdIn",FF_RET1,4,true},
    {"GetDate","DocGet.HC.Z,224","Keyboard Devices;Char/Input;StdIn",FF_RET1,4,true},
    {"DocInit","DocInit.HC.Z,3","DolDoc",0,0,false},
    {"DocPutKey","DocPutKey.HC.Z,3","DolDoc/Output;StdOut/DolDoc",FF_RET1,3,true},
    {"KDDocPutKey","DocPutKey.HC.Z,723","DolDoc/Output;StdOut/DolDoc",FF_RET1,2,false},
    {"DocPutS","DocPutS.HC.Z,3","DolDoc/Output;StdOut/DolDoc",FF_RET1,2,false},
    {"KDDocPutS","DocPutS.HC.Z,224","DolDoc/Output;StdOut/DolDoc",FF_RET1,1,false},
    {"DocTreeFind","DocTree.HC.Z,3","DolDoc/Tree",FF_RET1,5,true},
    {"DocTreeFFind","DocTree.HC.Z,61","DolDoc/Tree",FF_RET1,2,true},
    {"DocTreeMake","DocTree.HC.Z,69","DolDoc/Tree",FF_RET1,2,true},
    {"DocTreeWriteJoin","DocTree.HC.Z,124","DolDoc/Tree",FF_RET1,6,false},
    {"DocTreeAppendJoin","DocTree.HC.Z,145","DolDoc/Tree",FF_RET1,6,false},
    {"DocTreeWrite","DocTree.HC.Z,165","DolDoc/Tree",FF_DOT_DOT_DOT,4,true},
    {"DocTreeAppend","DocTree.HC.Z,170","DolDoc/Tree",FF_DOT_DOT_DOT,4,true},
    {"DocTreeFWrite","DocTree.HC.Z,175","DolDoc/Tree",FF_DOT_DOT_DOT,3,true},
    {"DocTreeFAppend","DocTree.HC.Z,183","DolDoc/Tree",FF_DOT_DOT_DOT,3,true},
    {"ExeDoc","DocTree.HC.Z,192","DolDoc/Compiler;Compiler",FF_RET1,2,true},
    {"DocTreeExe","DocTree.HC.Z,220","DolDoc/Tree;DolDoc/Compiler;Compiler",FF_RET1,2,true},
    {"DocTreeFExe","DocTree.HC.Z,236","DolDoc/Tree;DolDoc/Compiler;Compiler",FF_RET1,2,true},
};

constexpr JobHeaders::CBinding bindings[]{
    {"DocPut","DocDblBuf.HC.Z,2","DolDoc/Task;StdOut/Task",FF_RET1,1,true},
    {"DocDisplay","DocDblBuf.HC.Z,15","DolDoc/Task;StdOut/Task",FF_RET1,1,true},
    {"DocBorder","DocDblBuf.HC.Z,25","DolDoc/Task;StdOut/Task",FF_RET1,1,true},
    {"DocDblBufStart","DocDblBuf.HC.Z,35","DolDoc/Task;StdOut/Task",FF_RET1,1,true},
    {"DocDblBufEnd","DocDblBuf.HC.Z,65","DolDoc/Task;StdOut/Task",FF_RET1,1,true},
    {"DocDblBufSwap","DocDblBuf.HC.Z,82","DolDoc/Task;StdOut/Task",FF_RET1,1,true},
    {"ClipDel","DocClipBoard.HC.Z,5","DolDoc/Clip",0,0,true},
    {"ClipCopy","DocClipBoard.HC.Z,10","DolDoc/Clip",FF_RET1,1,true},
    {"ClipCut","DocClipBoard.HC.Z,33","DolDoc/Clip",FF_RET1,1,true},
    {"ClipPaste","DocClipBoard.HC.Z,65","DolDoc/Clip",FF_RET1,1,true},
    {"DocCut","DocClipBoard.HC.Z,86","DolDoc/Clip",FF_RET1,3,true},
    {"DocCopy","DocClipBoard.HC.Z,107","DolDoc/Clip",FF_RET1,3,true},
    {"DocEntryRun","DocRun.HC.Z,3","DolDoc",FF_RET1,4,true},
    {"DocBinFindNum","DocBin.HC.Z,3","DolDoc/Bin",FF_RET1,2,false},
    {"DocBinFindTag","DocBin.HC.Z,14","DolDoc/Bin",FF_RET1,2,false},
    {"DocBinsValidate","DocBin.HC.Z,28","DolDoc/Bin",FF_RET1,1,false},
    {"DocBinDel","DocBin.HC.Z,83","DolDoc/Bin",FF_RET1,2,false},
    {"DocBinPtrRst","DocBin.HC.Z,97","DolDoc/Bin",FF_RET1,2,false},
    {"DocPrint","DocPutS.HC.Z,148",ViewOutput,FF_DOT_DOT_DOT,2,true},
    {"DocPrintPartial","DocPutS.HC.Z,157",ViewOutput,FF_DOT_DOT_DOT,2,true},
    {"DocPrintAtomic","DocPutS.HC.Z,232",ViewOutput,FF_DOT_DOT_DOT,2,true},
    {"DocDump","DocPutS.HC.Z,251",ViewOutput,FF_RET1,2,false},
    {"DocPutLine","DocPutS.HC.Z,272",ViewOutput,FF_RET1,2,true},
    {"DocDm","DocPutS.HC.Z,312",HexOutput,FF_RET1,2,true},
    {"DocD","DocPutS.HC.Z,325",HexOutput,FF_RET1,2,true},
    {"DocHighlight","DocHighlight.HC.Z,8","DolDoc/Misc",FF_RET1,4,false},
    {"DocWordWrapDel","DocRecalc.HC.Z,3",DocMisc,FF_RET1,8,false},
    {"DocRecalcXY","DocRecalc.HC.Z,55",DocMisc,FF_RET1,12,false},
    {"DocSplitTag","DocRecalc.HC.Z,131",DocMisc,FF_RET1,6,false},
    {"DocWordWrapAdd","DocRecalc.HC.Z,159",DocMisc,FF_RET1,7,false},
    {"DocTmpAttr","DocRecalc.HC.Z,204",DocMisc,FF_RET1,3,false},
    {"DocRecalc","DocRecalc.HC.Z,256",DocMisc,FF_RET1,2,true},
    {"DocCharDist","DocRecalcLib.HC.Z,3",DocMisc,FF_RET1,3,false},
    {"DocDelToNum","DocRecalcLib.HC.Z,9",DocMisc,FF_RET1,2,false},
    {"DocDelToEntry","DocRecalcLib.HC.Z,25",DocMisc,FF_RET1,3,false},
    {"DocBorderLstDraw","DocRecalcLib.HC.Z,43",DocMisc,FF_RET1,1,false},
    {"DocTop","DocRecalcLib.HC.Z,73",DocMisc,FF_RET1,1,true},
    {"DocCenter","DocRecalcLib.HC.Z,92",DocMisc,FF_RET1,2,true},
    {"DocBottom","DocRecalcLib.HC.Z,107",DocMisc,FF_RET1,1,true},
    {"DocClear","DocRecalcLib.HC.Z,120",DocMisc,FF_RET1,2,true},
    {"DocCursor","DocRecalcLib.HC.Z,136",DocMisc,FF_RET1,2,true},
    {"DocHighlightCursor","DocRecalcLib.HC.Z,143",DocMisc,FF_RET1,2,true},
    {"DocScroll","DocRecalcLib.HC.Z,150",DocMisc,FF_RET1,2,true},
    {"DocCollapse","DocRecalcLib.HC.Z,157",DocMisc,FF_RET1,2,true},
    {"DocMax","DocRecalcLib.HC.Z,176",
     "DolDoc/Cmd Line (Typically);Cmd Line (Typically)",FF_RET1,1,true},
    {"DocUpdateTaskDocs","DocRecalcLib.HC.Z,193","DolDoc/Task;StdOut/Task",FF_RET1,1,false},
    {"DocLoad","DocFile.HC.Z,3","DolDoc/File",FF_RET1,3,true},
    {"DocRead","DocFile.HC.Z,35","DolDoc/File",FF_RET1,2,true},
    {"DocSave","DocFile.HC.Z,56","DolDoc/File",FF_RET1,2,true},
    {"DocWrite","DocFile.HC.Z,173","DolDoc/File",FF_RET1,2,true},
    {"DocInsDoc","DocFile.HC.Z,187",DocMisc,FF_RET1,2,true},
    {"StreamDoc","DocFile.HC.Z,226","DolDoc/Compiler;Compiler/Directive",FF_RET1,1,true},
    {"DocCaptureUndo","DocFile.HC.Z,245",DocMisc,FF_RET1,2,false},
    {"DocUndoRestore","DocFile.HC.Z,276",DocMisc,FF_RET1,1,false},
    {"DocType","DocFile.HC.Z,300","Graphics/GR Files;DolDoc/Output;StdOut/DolDoc",FF_RET1,3,true},
    {"Type","DocFile.HC.Z,325","Graphics/GR Files;File/Cmd Line (Typically);DolDoc/Cmd Line (Typically);StdOut;Cmd Line (Typically)",FF_RET1,2,true},
    {"DocLineRead","DocFile.HC.Z,332","DolDoc/File",FF_RET1,3,true},
    {"DocLineWrite","DocFile.HC.Z,342","DolDoc/File",FF_RET1,3,true},
    {"DocLock","DocNew.HC.Z,3",DocMisc,FF_RET1,1,true},
    {"DocUnlock","DocNew.HC.Z,16",DocMisc,FF_RET1,1,true},
    {"IsEditableText","DocNew.HC.Z,30",DocMisc,FF_RET1,1,false},
    {"DocEntryNewBase","DocNew.HC.Z,38",DocMisc,FF_RET1,6,false},
    {"DocEntryNewTag","DocNew.HC.Z,50",DocMisc,FF_RET1,3,false},
    {"DocEntryDel","DocNew.HC.Z,63",DocMisc,FF_RET1,2,true},
    {"DocEntrySize","DocNew.HC.Z,93",DocMisc,FF_RET1,2,true},
    {"DocUndoDel","DocNew.HC.Z,117",DocMisc,FF_RET1,2,false},
    {"DocUndoCntSet","DocNew.HC.Z,123",DocMisc,FF_RET1,1,false},
    {"DocEntryCopy","DocNew.HC.Z,136",DocMisc,FF_RET1,2,true},
    {"DocRemSoftNewLines","DocNew.HC.Z,175",DocMisc,FF_RET1,2,false},
    {"DocInsEntry","DocNew.HC.Z,199",DocMisc,FF_RET1,2,true},
    {"DocRst","DocNew.HC.Z,236",DocMisc,FF_RET1,2,true},
    {"DocDel","DocNew.HC.Z,311",DocMisc,FF_RET1,1,true},
    {"DocSize","DocNew.HC.Z,323",DocMisc,FF_RET1,1,true},
    {"DocNew","DocNew.HC.Z,363",DocMisc,FF_RET1,2,true},
    {"PopUpViewDoc","DocPopUp.HC.Z,2",ViewOutput,FF_RET1,2,true},
    {"PopUpViewPrint","DocPopUp.HC.Z,11",ViewOutput,FF_DOT_DOT_DOT,1,true},
    {"PopUpPickFile","DocPopUp.HC.Z,25",FileInput,FF_RET1,1,true},
    {"PopUpPickDir","DocPopUp.HC.Z,40",FileInput,FF_RET1,1,true},
    {"FileNameForm","DocPopUp.HC.Z,55",FileInput,FF_RET1,3,true},
    {"PopUpFileName","DocPopUp.HC.Z,68",FileInput,FF_RET1,2,true},
    {"PopUpCd","DocPopUp.HC.Z,77",DocMisc,0,0,false},
    {"PopUpPickLst","DocPopUp.HC.Z,90",ListInput,FF_RET1,1,true},
    {"PopUpPickDefineSub","DocPopUp.HC.Z,110",DefineInput,FF_RET1,1,true},
    {"PopUp1","DocPopUp.HC.Z,116",DocInput,FF_RET1,4,true},
    {"PopUp2","DocPopUp.HC.Z,128",DocInput,FF_RET1,6,true},
    {"PopUpOk","DocPopUp.HC.Z,147",DocInput,FF_RET1,2,true},
    {"PopUpNoYes","DocPopUp.HC.Z,152",DocInput,FF_RET1,2,true},
    {"PopUpCancelOk","DocPopUp.HC.Z,157",DocInput,FF_RET1,2,true},
    {"PopUpGetStr2","DocPopUp.HC.Z,162",DocInput,FF_RET1,2,false},
    {"PopUpGetStr","DocPopUp.HC.Z,173",DocInput,FF_RET1,1,true},
    {"PopUpGetI64","DocPopUp.HC.Z,181",DocInput,FF_RET1,4,true},
    {"PopUpGetF64","DocPopUp.HC.Z,189",DocInput,FF_RET1,4,true},
    {"PopUpRangeI64","DocPopUp.HC.Z,197",DocInput,FF_RET1,5,true},
    {"PopUpRangeF64","DocPopUp.HC.Z,214",DocInput,FF_RET1,6,true},
    {"PopUpRangeF64Exp","DocPopUp.HC.Z,235",DocInput,FF_RET1,6,true},
    {"PopUpRangeF64Log","DocPopUp.HC.Z,256",DocInput,FF_RET1,6,true},
    {"AdamFile","DocPopUp.HC.Z,263",DocJob,FF_RET1,2,true},
    {"PopUpFile","DocPopUp.HC.Z,280",DocJob,FF_RET1,4,true},
    {"PopUpRunFile","DocPopUp.HC.Z,304",DocJob,FF_DOT_DOT_DOT,2,true},
    {"DocFormFwd","DocForm.HC.Z,3","DolDoc/Form",FF_RET1,2,false},
    {"DocFormBwd","DocForm.HC.Z,32","DolDoc/Form",FF_RET1,2,false},
    {"DocDataFmt","DocForm.HC.Z,59","DolDoc/Form",FF_RET1,3,false},
    {"DocDataScan","DocForm.HC.Z,131","DolDoc/Form",FF_RET1,2,false},
    {"DocForm","DocForm.HC.Z,209",DocInput,FF_RET1,5,true},
    {"DocMenuEndTaskCB","DocForm.HC.Z,289",DocInput,0,0,false},
    {"DocMenu","DocForm.HC.Z,295",DocInput,FF_RET1,2,true},
    {"PopUpMenu","DocForm.HC.Z,333",DocInput,FF_RET1,2,true},
    {"PopUpForm","DocForm.HC.Z,339",DocInput,FF_RET1,5,true},
    {"PrsDocFlagSingle","DocPlain.HC.Z,3",DocMisc,FF_RET1,4,false},
    {"PrsDocFlags","DocPlain.HC.Z,26",DocMisc,FF_RET1,3,false},
    {"Doc2PlainText","DocPlain.HC.Z,43",DocMisc,FF_RET1,2,false},
    {"PrsDollarCmd","DocPlain.HC.Z,217",DocMisc,FF_RET1,2,false},
    {"DocEntryToggle","DocPlain.HC.Z,490",DocMisc,FF_RET1,1,false},
    {"DocFlagsToggle","DocPlain.HC.Z,586",DocMisc,FF_RET1,2,false},
};
constexpr struct CEditorDefine
{
  const char *name,*source,*index,*value;
} editor_defines[]{
    {"C_INDENT_SPACES","DocCodeTools.HC.Z,29","DolDoc/Misc","2"},
    {"ASM_RENUM_SPACING","DocCodeTools.HC.Z,30","DolDoc/Misc","5"},
    {"EF_REINDENT","DocCodeTools.HC.Z,32","DolDoc/Misc","0"},
    {"EF_CMP_CHK","DocCodeTools.HC.Z,33","DolDoc/Misc","1"},
    {"EF_RENUM_ASM","DocCodeTools.HC.Z,34","DolDoc/Misc","2"},
    {"EF_CTRL_SLIDER","DocCodeTools.HC.Z,35","DolDoc/Misc","3"},
    {"EF_CH_SC","DocCodeTools.HC.Z,36","DolDoc/Misc","4"},
    {"PU_SPACING","DocGr.HC.Z,101","Graphics/Input","10"},
    {"BIBLE_FILENAME","MakeDoc.HC.Z,35","God","\"::/Misc/Bible.TXT.Z\""},
    {"LK_FILE","DocLink.HC.Z,29","DolDoc/Link","0"},
    {"LK_FILE_ANCHOR","DocLink.HC.Z,30","DolDoc/Link","1"},
    {"LK_FILE_FIND","DocLink.HC.Z,31","DolDoc/Link","2"},
    {"LK_FILE_LINE","DocLink.HC.Z,32","DolDoc/Link","3"},
    {"LK_MAN_PAGE","DocLink.HC.Z,33","DolDoc/Link","4"},
    {"LK_PLAIN","DocLink.HC.Z,34","DolDoc/Link","5"},
    {"LK_PLAIN_FIND","DocLink.HC.Z,35","DolDoc/Link","6"},
    {"LK_PLAIN_LINE","DocLink.HC.Z,36","DolDoc/Link","7"},
    {"LK_BIBLE_FIND","DocLink.HC.Z,37","DolDoc/Link","8"},
    {"LK_DEF","DocLink.HC.Z,38","DolDoc/Link","9"},
    {"LK_HELP_INDEX","DocLink.HC.Z,39","DolDoc/Link","10"},
    {"LK_ADDR","DocLink.HC.Z,40","DolDoc/Link","11"},
    {"LK_DOC","DocLink.HC.Z,41","DolDoc/Link","12 "},
    {"LK_DOC_ANCHOR","DocLink.HC.Z,42","DolDoc/Link","13"},
    {"LK_DOC_FIND","DocLink.HC.Z,43","DolDoc/Link","14"},
    {"LK_DOC_LINE","DocLink.HC.Z,44","DolDoc/Link","15"},
    {"LK_PLACE_ANCHOR","DocLink.HC.Z,45","DolDoc/Link","16"},
    {"DFT_ADDR_LINK_BIN_SIZE","DocLink.HC.Z,178","DolDoc/Link","64"},
};

inline bool EditorDefine(const std::array<uint64_t,11> &def,const std::string &name,
                         const std::string &link,const std::string &help,
                         const std::string &value,std::set<std::string> &found)
{
  for (const auto &e:editor_defines)
    if (name==e.name) {
      Check(uint32_t(def[2])==HTT_DEFINE_STR && !def[9] && def[10]==UINT64_MAX &&
                link==root+std::string(e.source) && help==e.index && value==e.value &&
                found.insert(name).second,("Invalid editor definition "+name).c_str());
      return true;
    }
  return false;
}
static bool DrawIt(CMonitor &vm,const CBootSymbols &symbols,const std::string &name,
                   const std::array<uint64_t,21> &fun,std::set<std::string> &found)
{
  if (name!="DrawIt" || !fun[3] ||
      ReadGuestName(vm,fun[3])!="FL:::/Doc/Source/Adam/DolDoc/DocGr.HC.Z,102")
    return false;
  Check(uint32_t(fun[2])==HTT_FUN && fun[4] && ReadGuestName(vm,fun[4])=="Graphics/Input" &&
            !fun[5] && !fun[6] && (fun[10]>>48)==FF_RET1 && uint32_t(fun[17])==2 &&
            fun[19]==symbols.exports.at("DitherColorDrawIt") && found.insert(name).second,
        "Invalid dither picker DrawIt");
  return true;
}

constexpr size_t binding_count=std::size(editing)+std::size(bindings)+std::size(editor_defines)+1;
}
