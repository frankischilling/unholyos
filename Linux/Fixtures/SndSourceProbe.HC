// Read the actual declarations in Terry A. Davis's split sound sources.
Bool SndSource(U8 *name,U8 *path,I64 row,U8 *idx,I64 type,
               I64 argc=0,Bool published=FALSE)
{
  CHashSrcSym *sym=HashFind(name,Fs->hash_table,type);
  CHashFun *f=sym;
  U8 *link=MStrPrint("MN:%s",name),*file=NULL,*line;
  I64 num=0;
  Bool ok=FALSE;
  if (sym && ToBool(sym->type&HTF_PUBLIC)==published &&
      sym->idx && !StrCmp(sym->idx,idx) && sym->src_link &&
      StrMatch(path,sym->src_link) &&
      (!argc || f->arg_cnt==argc && f->exe_addr && !f->import_name &&
       f->flags==1<<Ff_RET1) &&
      EdLinkCvt(link,&file,,&num,EDF_BAIL)==LK_FILE_LINE &&
      file && StrMatch(path,file) && num==row) {
    line=DocLineRead(file,num);
    if (line && StrMatch(name,line)) ok=TRUE;
    Free(line);
  }
  if (!ok) "Bad sound source %s\n",name;
  Free(file);
  Free(link);
  return ok;
}

U0 SndSourceProbe()
{
  U8 *math="/Doc/Source/Adam/Snd/SndMath.HC.Z",*mi="Snd/Math";
  U8 *file="/Doc/Source/Adam/Snd/SndFile.HC.Z",*fi="Snd/Snd Files";
  I64 n=SndSource("CSndWaveCtrl","/Doc/Source/Adam/Snd/MakeSnd.HC.Z",4,"Snd",HTT_CLASS);
  n+=SndSource("SinPhaseCont",math,103,mi,HTT_FUN,4);
  n+=SndSource("SndWaveCtrlNew",math,117,mi,HTT_FUN,4,TRUE);
  n+=SndSource("SndWaveCtrlDel",math,130,mi,HTT_FUN,1,TRUE);
  n+=SndSource("WF_NULL",math,135,mi,HTT_DEFINE_STR);
  n+=SndSource("WF_SQUARE",math,136,mi,HTT_DEFINE_STR);
  n+=SndSource("WF_SINE",math,137,mi,HTT_DEFINE_STR);
  n+=SndSource("WF_TRI",math,138,mi,HTT_DEFINE_STR);
  n+=SndSource("WF_SAWTOOTH",math,139,mi,HTT_DEFINE_STR);
  n+=SndSource("WF_NOISE",math,140,mi,HTT_DEFINE_STR);
  n+=SndSource("WF_WAVEFORMS_NUM",math,141,mi,HTT_DEFINE_STR);
  n+=SndSource("SndWaveAddBuf",math,143,mi,HTT_FUN,8,TRUE);
  n+=SndSource("SNDFILE_SAMPLE_RATE",file,2,fi,HTT_DEFINE_STR);
  n+=SndSource("CFileSND",file,4,fi,HTT_CLASS);
  n+=SndSource("SND_FILE_DATA_MAX",file,17,fi,HTT_DEFINE_STR);
  n+=SndSource("SndFileCreate",file,19,fi,HTT_FUN,7,TRUE);
  "Sound sources %d DONE\n",n;
}

SndSourceProbe;
