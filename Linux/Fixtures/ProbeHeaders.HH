#include "::/Kernel/KernelA.HH"
#include "::/Compiler/CompilerA.HH"
#exe {Option(OPTf_EXTERNS_TO_IMPORTS,ON);}
#include "::/Kernel/KernelB.HH"
#include "::/Kernel/KernelC.HH"
#include "::/Compiler/CompilerB.HH"
#include "::/Adam/AExts.HC"
extern I64 DocSize(CDoc *doc);
extern U0 DocLoad(CDoc *doc,U8 *src2,I64 size);
extern U8 *DocSave(CDoc *doc,I64 *_size=NULL);
extern CDoc *Doc2TXT(CDoc *doc_in);
extern U0 ToTXT(U8 *_in_name,U8 *_out_name=NULL,I64 width=70);
extern U0 DocDataScan(CDoc *doc,CDocEntry *doc_e);
extern I64 DocEntryRun(CDoc *doc,CDocEntry *doc_e,Bool exited,I64 *_has_action=NULL);
extern U0 DocPrintAtomic(CDoc *doc=NULL,U8 *fmt,...);
extern U0 DocPrintPartial(CDoc *doc=NULL,U8 *fmt,...);
extern U0 DocCut(CDoc *doc,CDocEntry *start,CDocEntry *end);
extern CDoc *DocCopy(CDoc *doc,CDocEntry *start,CDocEntry *end);
extern Bool DocTreeFind(CDoc *doc,U8 *path,CDocEntry **tree=NULL,
                        CDocEntry **start=NULL,CDocEntry **end=NULL);
extern Bool DocTreeFFind(U8 *name,U8 *path);
extern Bool DocTreeMake(CDoc *doc,U8 *path);
extern Bool DocTreeWrite(CDoc *doc,U8 *path,Bool write=TRUE,U8 *fmt,...);
extern Bool DocTreeAppend(CDoc *doc,U8 *path,Bool write=TRUE,U8 *fmt,...);
extern Bool DocTreeFWrite(U8 *name,U8 *path,U8 *fmt,...);
extern Bool DocTreeFAppend(U8 *name,U8 *path,U8 *fmt,...);
extern I64 DocTreeExe(CDoc *doc,U8 *path);
extern I64 DocTreeFExe(U8 *name,U8 *path);
extern CDoc *sys_registry_doc;
extern I64 sys_msg_flags[1];
extern Bool RegDft(U8 *path,U8 *val,Bool is_adam_entry=FALSE);
extern I64 RegExe(U8 *path);
extern I64 RegCnt(U8 *path);

// Terry A. Davis, Adam/Gr/GrGlbls.HC
class CGrGlbls
{
  I64	*to_8_bits,*to_8_colors;
  CDC	*scrn_image,
	*dc,
	*dc1,
	*dc2,
	*dc_cache,
	*zoomed_dc;
  U32	*text_base;
  U16	*win_z_buf;

  #define SPHT_ELEM_CODE	1
  CHashTable *sprite_hash;

  U16	*win_uncovered_bitmap;
  I64	highest_uncovered;
  U16	*vga_text_cache;
  I64	pan_text_x,pan_text_y;
  U0	(*fp_final_scrn_update)(CDC *dc);
  U0	(*fp_wall_paper)(CTask *task);
  U0	(*fp_draw_ms)(CDC *dc,I64 x,I64 y);
  U0	(*fp_draw_grab_ms)(CDC *dc,I64 x,I64 y,Bool closed);
  U8	*empty_sprite;

  #define GR_PEN_BRUSHES_NUM 64
  CDC	*pen_brushes[GR_PEN_BRUSHES_NUM],
	*collision_pen_brushes[GR_PEN_BRUSHES_NUM],
	*even_pen_brushes[GR_PEN_BRUSHES_NUM],
	*odd_pen_brushes[GR_PEN_BRUSHES_NUM];
  I8	circle_lo[GR_PEN_BRUSHES_NUM][GR_PEN_BRUSHES_NUM],
	circle_hi[GR_PEN_BRUSHES_NUM][GR_PEN_BRUSHES_NUM];

  #define GR_SCRN_ZOOM_MAX	8
  U8	*scrn_zoom_tables[GR_SCRN_ZOOM_MAX+1];
  I64	scrn_zoom,sx,sy;


  Bool	continuous_scroll,
	hide_row,hide_col;
};
extern CGrGlbls gr;
#exe {StreamPrint("#define TEXT_ROWS %d\n",text.rows);}
#define GR_FILE_MAX (offset(CDC.end)-offset(CDC.start)+COLORS_NUM*sizeof(CBGR48)+sizeof(CArcCtrl)+GR_WIDTH*GR_HEIGHT)
extern CDC *DCNew(I64 width,I64 height,CTask *task=NULL,Bool null_bitmap=FALSE);
extern U0 DCDel(CDC *dc);
extern CBGR48 gr_palette_std[COLORS_NUM],gr_palette_gray[COLORS_NUM];
extern U8 gr_rainbow_10[10];
extern I64 gr_x_offsets[8],gr_y_offsets[8],gr_x_offsets2[4],gr_y_offsets2[4];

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
extern F64 Saw(F64 t,F64 period);

// Terry A. Davis, Adam/Snd/MakeSnd.HC, SndMath.HC and SndEffects.HC
class CSndWaveCtrl
{
  I64 sample_rate,sample_bits,channels;
  F64 freq_multiplier,amp_multiplier;
  F64 phase,last_y,last_dydt,next_y;
};
#define WF_NULL 0
#define WF_SQUARE 1
#define WF_SINE 2
#define WF_TRI 3
#define WF_SAWTOOTH 4
#define WF_NOISE 5
#define WF_WAVEFORMS_NUM 6
#define SE_NOISE 0
#define SE_SWEEP 1
class CSoundEffectFrame
{
  I32	type;
  I8	ona1,ona2;
  F64	duration;
};
extern CSndWaveCtrl *SndWaveCtrlNew(I64 sample_rate=8000,I64 sample_bits=24,
  I64 channels=2,CTask *mem_task=NULL);
extern U0 SndWaveCtrlDel(CSndWaveCtrl *swc);
extern U0 SndWaveAddBuf(CSndWaveCtrl *swc,U8 *buf,I64 num_samples,
  F64 _freq,I64 _waveform=WF_SQUARE,F64 _amp=1.0,F64 _left=1.0, F64 _right=1.0);
extern CTask *Noise(I64 mS,F64 min_ona,F64 max_ona);
extern CTask *Sweep(I64 mS,F64 ona1,F64 ona2);
extern I64 SndFileCreate(U8 *base_filename,F64 normalized_vol=1.0,
	F64 averaging=0.0,I64 waveform=WF_SQUARE,
	F64 reverb_delay=0,F64 reverb_intensity=0,F64 time_shift=0);
#exe {Option(OPTf_EXTERNS_TO_IMPORTS,OFF);}
