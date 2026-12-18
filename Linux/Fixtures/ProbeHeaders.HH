#include "::/Kernel/KernelA.HH"
#include "::/Compiler/CompilerA.HH"
#exe {Option(OPTf_EXTERNS_TO_IMPORTS,ON);}
#include "::/Kernel/KernelB.HH"
#include "::/Kernel/KernelC.HH"
#include "::/Compiler/CompilerB.HH"
#include "::/Adam/AExts.HC"
extern U8 *DocSave(CDoc *doc,I64 *_size=NULL);
extern U0 DocDataScan(CDoc *doc,CDocEntry *doc_e);

// Terry A. Davis, Adam/ASnd.HC
class CMusicGlbls
{
  U8 *cur_song;
  CTask *cur_song_task;
  I64 octave;
  F64 note_len;
  U8 note_map[7];
  Bool mute;
  I64 meter_top,meter_bottom;
  F64 tempo,stacatto_factor;
  I64 play_note_num;
  F64 tM_correction,last_Beat,last_tM;
};
extern CMusicGlbls music;
extern U0 Play(U8 *st,U8 *words=NULL);
extern I8 Note2Ona(I64 note,I64 octave=4);
extern I8 Ona2Note(I8 ona);
extern I8 Ona2Octave(I8 ona);
extern U8 *MusicSetNoteLen(U8 *st);
extern U0 MusicSettingsRst();
#exe {Option(OPTf_EXTERNS_TO_IMPORTS,OFF);}
