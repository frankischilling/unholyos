// Load the original circuit editor in a private task and run its layout code.
I64 supplemental_circuit_result,supplemental_circuit_done;

U0 SupplementalCircuitTask(U8 *file)
{
  U8 *probe="::/CircuitLayout.HC";
  if (!FileFind(probe)) probe="B:/CircuitLayout.HC";
  try {
    if (ExeFile(file,CCF_JUST_LOAD))
      ExeFile2(probe);
  } catch {
    supplemental_circuit_result=-1;
    Fs->catch_except=TRUE;
  }
  supplemental_circuit_done=TRUE;
}

U0 SupplementalCircuit()
{
  CTask *task;
  I64 i;
  U8 *file="::/Home/Supplemental/Sup1CodeScraps/Circuit.HC.Z";
  if (!FileFind(file)) file="B:/Circuit.HC.Z";
  supplemental_circuit_result=0;
  supplemental_circuit_done=FALSE;
  task=Spawn(&SupplementalCircuitTask,file,"Circuit Probe",,Fs);
  for (i=0;i<60000 && !supplemental_circuit_done && TaskValidate(task);i++) Sleep(1);
  if (TaskValidate(task)) Kill(task);
  "Circuit layout %X %d DONE\n",supplemental_circuit_result,supplemental_circuit_done;
}

SupplementalCircuit;
