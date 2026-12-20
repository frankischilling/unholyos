// Terry A. Davis's Kernel/StrPrint.HC prints all four callers.
U0 PCD()
{
  PrintErr("Err %X\n",42);
  PrintWarn("Warn %s\n","ok");
}
U0 PCC() {PCD;}
U0 PCB() {PCC;}
U0 PCA() {PCB;}

"Print callers\n";
PCA;
"Print callers DONE\n";
