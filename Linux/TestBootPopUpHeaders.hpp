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

constexpr JobHeaders::CBinding bindings[]{
    {"DocPrint","DocPutS.HC.Z,148",ViewOutput,FF_DOT_DOT_DOT,2,true},
    {"DocPrintPartial","DocPutS.HC.Z,157",ViewOutput,FF_DOT_DOT_DOT,2,true},
    {"DocPrintAtomic","DocPutS.HC.Z,232",ViewOutput,FF_DOT_DOT_DOT,2,true},
    {"DocDump","DocPutS.HC.Z,251",ViewOutput,FF_RET1,2,false},
    {"DocPutLine","DocPutS.HC.Z,272",ViewOutput,FF_RET1,2,true},
    {"DocDm","DocPutS.HC.Z,312",HexOutput,FF_RET1,2,true},
    {"DocD","DocPutS.HC.Z,325",HexOutput,FF_RET1,2,true},
    {"DocHighlight","DocHighlight.HC.Z,8","DolDoc/Misc",FF_RET1,4,false},
    {"DocCursor","DocRecalcLib.HC.Z,136",DocMisc,FF_RET1,2,true},
    {"DocHighlightCursor","DocRecalcLib.HC.Z,143",DocMisc,FF_RET1,2,true},
    {"DocScroll","DocRecalcLib.HC.Z,150",DocMisc,FF_RET1,2,true},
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
}
