#pragma once
#include <stdint.h>

constexpr int64_t MT_CD=1, MT_DVD=2;

// Packet words follow Kernel/BlkDev/DskATA.HC by Terry A. Davis.
// A transport returns 0 for completion, 1 for CHECK CONDITION, and -1
// for an incomplete transfer.
template <typename Packet>
bool ATAPIWritableProfile(Packet send)
{
  uint8_t config[8];
  auto result=send({0x4600,0,0,0,0x0800,0},config,-8,5000);
  if (result)
    return result>0; // Drives without GET CONFIGURATION can still accept WRITE.
  uint16_t profile=(uint16_t(config[6])<<8)|config[7];
  return profile && profile!=0x0008 && profile!=0x0010 &&
         profile!=0x0040 && profile!=0x0050;
}

template <typename Packet>
bool ATAPIWriteBlks(Packet send,uint8_t *buf,uint32_t blk,
                   uint32_t cnt,int64_t bytes)
{
  uint16_t hi=blk>>16,lo=blk,cnt_hi=cnt>>16,cnt_lo=cnt;
  const uint16_t seek[6]{0x2B00,hi,lo,0,0,0};
  // The reference proceeds past CHECK CONDITION from these setup packets.
  return send(seek,nullptr,0,5000)>=0 &&
         send({0x0400,hi,lo,cnt_hi,cnt_lo,0},nullptr,0,120000)>=0 &&
         send(seek,nullptr,0,5000)>=0 &&
         !send({0xAA00,hi,lo,cnt_hi,cnt_lo,0},buf,bytes,30000);
}

template <typename Packet,typename TrackClosed>
bool ATAPICloseDisc(Packet send,int64_t media_type,TrackClosed track_closed)
{
  auto sync=[&] {return !send({0x3500,0,0,0,0,0},nullptr,0,120000);};
  auto close=[&](uint16_t what,uint16_t track) {
    return send({0x5B00,what,track,0,0,0},nullptr,0,120000);
  };
  if (!sync() || close(0x100,0)<0)
    return false;
  track_closed();
  if (close(0x100,1))
    return false;
  track_closed();
  return sync() && !close(0x200,0) && sync() &&
         (media_type!=MT_DVD || (!close(0x300,0) && sync()));
}

uint64_t DVDImageWrite(uint8_t dvd_drv_let,const char *in_name,int64_t media_type);
