// The stock DVD loads Adam/ASnd.HC. Load the pinned split waveform source
// with the class declaration from Terry A. Davis's Adam/Snd/MakeSnd.HC.
class CSndWaveCtrl
{
  I64 sample_rate,sample_bits,channels;
  F64 freq_multiplier,amp_multiplier;
  F64 phase,last_y,last_dydt,next_y;
};

#include "B:/SndMath.HC"
