public extern I8i Option(I64i num,I8i val);
Option(0,0);
#include "/Kernel/KernelA.HH"
#include "/Compiler/CompilerA.HH"
#include "/Kernel/KernelB.HH"
#include "/Kernel/KernelC.HH"
#include "/Compiler/CompilerB.HH"

U0 StartupWorker(U8 *state)
{
  Raw(OFF);
  throw('Child',TRUE);
  *state=1+!IsRaw+2*!IsDbgMode;
}

U0 WaitForWorker()
{
  U8 state=0;
  CTask *task=Spawn(&StartupWorker,&state,"Startup worker",,Fs);
  while (TaskValidate(task))
    Yield;
  Print("Startup worker resumed %d\n",state);
}

WaitForWorker;
