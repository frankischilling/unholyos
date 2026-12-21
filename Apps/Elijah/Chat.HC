#define ELIJAH_NO_AUTORUN
#include "holyllama.HC"

U0 RunElijah()
{
  LinearInitMP;
  // Selecting AVX2 can fault in HQRot, including on the reference system.
  if (g_lin_simd_max>ELIJAH_SSE2) {
    g_lin_simd_max=ELIJAH_SSE2;
    g_lin_simd=ELIJAH_SSE2;
  }
  ElijahChat;
  LinearStopMP;
}

RunElijah;
