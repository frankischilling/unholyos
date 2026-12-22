public extern I8i Option(I64i num,I8i val);
Option(0,0);
#include "/Kernel/KernelA.HH"
#include "/Compiler/CompilerA.HH"
#include "/Kernel/KernelB.HH"
#include "/Kernel/KernelC.HH"
#include "/Compiler/CompilerB.HH"

Raw(OFF);
Silent(ON);
throw('BootTest',TRUE);
Print("Unreachable startup code\n");
