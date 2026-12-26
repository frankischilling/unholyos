// Watch the printed characters without sharing COM1 with boot diagnostics.
CTask *comm_owner=Fs;
I64 comm_chars=0;
Bool comm_seen=FALSE;

Bool CommWatchKey(I64 ch,I64 sc)
{
  if (Fs!=comm_owner) return FALSE;
  U8 *expected="TestingTesting";
  if (!comm_seen) {
    if (ch==expected[comm_chars])
      comm_chars++;
    else
      comm_chars=ch=='T';
    if (comm_chars==14) {
      comm_seen=TRUE;
      TaskMsg(Fs,NULL,MSG_KEY_DOWN,'q',0x10,0);
      TaskMsg(Fs,NULL,MSG_KEY_UP,'q',0x10|SCF_KEY_UP,0);
    }
  }
  return TRUE;
}

Bool CommWatchString(U8 *s)
{
  if (Fs!=comm_owner) return FALSE;
  while (*s)
    CommWatchKey(*s++,0);
  return TRUE;
}

CKeyDevEntry *comm_watch=KeyDevAdd(&CommWatchKey,&CommWatchString,0x20000000);
#include "::/Home/Supplemental/Sup1CodeScraps/Comm/CommTest.HC.Z"

KeyDevRem(comm_watch);
if (comm_seen)
  CommPutS(1,"\nComm echo DONE\n");
else
  CommPutS(1,"\nComm echo failed\n");
while (TRUE) Sleep(100);
