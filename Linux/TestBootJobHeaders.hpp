#pragma once

// Terry A. Davis's KernelC.HH supplies the public signatures, including
// zero-argument declarations for the two command loops.
namespace JobHeaders {
struct CBinding {
  const char *name,*source,*index;
  uint16_t flags;
  unsigned argc;
  bool published;
};

constexpr char Jobs[]="Job/Exe;Task/Job/Exe";
constexpr char JobText[]="Job/Text & Msgs;Task/Job/Text & Msgs";
constexpr char JobMsg[]="Job/Text & Msgs;Task/Job/Text & Msgs;Messages";
constexpr char JobCompile[]="Job/Exe;Task/Job/Exe;Compiler";
constexpr char JobFile[]="Job/Text & Msgs;Task/Job/Text & Msgs;InFile;StdIn/InFile";
constexpr char TaskDeath[]="Task";
constexpr char TaskSpawn[]="Task;Job/Exe;Task/Job/Exe;MultiCore";
constexpr char Messages[]="Messages";
constexpr char MsgInput[]="Keyboard Devices;Char/Input;StdIn";

constexpr CBinding bindings[]{
    {"Exit","KTask.HC.Z,1",TaskDeath,0,0,true},
    {"BirthWait","KTask.HC.Z,31",TaskDeath,FF_RET1,2,true},
    {"DeathWait","KTask.HC.Z,38",TaskDeath,FF_RET1,2,true},
    {"CallStkGrow","KTask.HC.Z,110","Call",FF_ARGPOP|FF_DOT_DOT_DOT,3,true},
    {"TaskDerivedValsUpdate","KTask.HC.Z,286","Task/Misc",FF_RET1,2,true},
    {"ExeCmdLine","KTask.HC.Z,302",Jobs,FF_RET1,1,true},
    {"TaskQueIns","Sched.HC.Z,287",TaskDeath,FF_RET1,2,true},
    {"TaskQueRem","Sched.HC.Z,301",TaskDeath,FF_RET1,1,true},
    {"WinDerivedValsUpdate","Display.HC.Z,93","Task/Misc",FF_RET1,1,true},
    {"RandI16","KMathB.HC.Z,77","Math",0,0,true},
    {"RandU16","KMathB.HC.Z,87","Math",0,0,true},
    {"RandI32","KMathB.HC.Z,97","Math",0,0,true},
    {"RandU32","KMathB.HC.Z,107","Math",0,0,true},
    {"RandI64","KMathB.HC.Z,117","Math",0,0,true},
    {"RandU64","KMathB.HC.Z,127","Math",0,0,true},
    {"Rand","KMathB.HC.Z,137","Math",0,0,true},
    {"Seed","KMathB.HC.Z,147","Math",FF_RET1,2,true},
    {"TaskRstAwaitingMsg","Job.HC.Z,25",Jobs,FF_RET1,1,true},
    {"TaskExe","Job.HC.Z,39",Jobs,FF_RET1,4,true},
    {"JobsHndlr","Job.HC.Z,349",Jobs,FF_RET1,2,true},
    {"AdamLog","Job.HC.Z,423",Jobs,FF_DOT_DOT_DOT,1,true},
    {"AdamErr","Job.HC.Z,433",Jobs,FF_DOT_DOT_DOT,1,true},
    {"TaskText","Job.HC.Z,75",JobText,FF_RET1,4,true},
    {"TaskMsg","Job.HC.Z,119",JobMsg,FF_RET1,6,true},
    {"PostMsg","Job.HC.Z,242",JobMsg,FF_RET1,5,true},
    {"PostMsgWait","Job.HC.Z,253",JobMsg,FF_RET1,5,true},
    {"Msg","Job.HC.Z,259",JobMsg,FF_RET1,4,true},
    {"PopUp","Job.HC.Z,376",JobCompile,FF_RET1,3,true},
    {"PopUpPrint","Job.HC.Z,397",JobCompile,FF_DOT_DOT_DOT,1,true},
    {"Adam","Job.HC.Z,406",JobCompile,FF_DOT_DOT_DOT,1,true},
    {"XTalk","Job.HC.Z,445",JobFile,FF_DOT_DOT_DOT,2,true},
    {"XTalkWait","Job.HC.Z,454",JobFile,FF_DOT_DOT_DOT,2,true},
    {"InStr","Job.HC.Z,464",JobFile,FF_DOT_DOT_DOT,1,true},
    {"InFile","Job.HC.Z,474",JobFile,FF_RET1,1,true},
    {"In","Job.HC.Z,482",JobFile,FF_DOT_DOT_DOT,1,true},
    {"XTalkStr","Job.HC.Z,489",JobFile,FF_DOT_DOT_DOT,2,true},
    {"XTalkStrWait","Job.HC.Z,496",JobFile,FF_DOT_DOT_DOT,2,true},
    {"SrvTaskCont","KTask.HC.Z,368",Jobs,0,0,true},
    {"UserTaskCont","KTask.HC.Z,384",Jobs,0,0,true},
    {"SrvCmdLine","KTask.HC.Z,406",Jobs,0,0,false},
    {"TaskValidate","KTask.HC.Z,22",TaskDeath,FF_RET1,1,true},
    {"Kill","KTask.HC.Z,48",TaskDeath,FF_RET1,3,true},
    {"Suspend","KTask.HC.Z,77",TaskDeath,FF_RET1,2,true},
    {"IsSuspended","KTask.HC.Z,91",TaskDeath,FF_RET1,1,true},
    {"UserCmdLine","KTask.HC.Z,414",TaskDeath,0,0,true},
    {"User","KTask.HC.Z,424",TaskDeath,FF_DOT_DOT_DOT,1,true},
    {"Spawn","KTask.HC.Z,242",TaskSpawn,FF_RET1,7,true},
    {"ScanMsg","SerialDev/Message.HC.Z,37",Messages,FF_RET1,4,true},
    {"FlushMsgs","SerialDev/Message.HC.Z,87",Messages,FF_RET1,1,true},
    {"GetMsg","SerialDev/Message.HC.Z,95",Messages,FF_RET1,4,true},
    {"ScanChar","SerialDev/Message.HC.Z,110",MsgInput,0,0,true},
    {"ScanKey","SerialDev/Message.HC.Z,123",MsgInput,FF_RET1,3,true},
    {"GetKey","SerialDev/Message.HC.Z,142",MsgInput,FF_RET1,3,true},
    {"GetChar","SerialDev/Message.HC.Z,182",MsgInput,FF_RET1,3,true},
    {"GetStr","SerialDev/Message.HC.Z,193",MsgInput,FF_RET1,3,true},
    {"GetS","SerialDev/Message.HC.Z,209",MsgInput,FF_RET1,3,true},
    {"PressAKey","StrB.HC.Z,103",MsgInput,0,0,true},
};
}
