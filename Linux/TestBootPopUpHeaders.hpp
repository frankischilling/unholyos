#pragma once

#include "TestBootJobHeaders.hpp"

// The original DVD records each function at its declaration in
// Terry A. Davis's Adam/DolDoc/DocPopUp.HC.
namespace PopUpHeaders {
constexpr char ViewOutput[]="DolDoc/Output;StdOut/DolDoc";
constexpr char FileInput[]="DolDoc/Input;File/FileNames;StdIn/DolDoc";
constexpr char DocMisc[]="DolDoc";
constexpr char ListInput[]="DolDoc/Input;Char/Lists;StdIn/DolDoc";
constexpr char DefineInput[]="DolDoc/Input;Char/Lists;Char/Define;StdIn/DolDoc";
constexpr char DocInput[]="DolDoc/Input;StdIn/DolDoc";
constexpr char DocJob[]="Job/Exe;Task/Job/Exe;Compiler";

constexpr JobHeaders::CBinding bindings[]{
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
};
}
