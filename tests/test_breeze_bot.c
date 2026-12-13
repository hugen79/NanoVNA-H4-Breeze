#include "breeze_bot.h"
#include <assert.h>
#include <string.h>
#include <stdio.h>
static unsigned reads,writes,syncs;
static bool read_ok=true,write_ok=true,sync_ok=true;
static uint8_t last_write[512];
static bool rd(uint32_t lba,uint8_t*p){reads++; if (!read_ok) return false; memset(p,(uint8_t)lba,512);return true;}
static bool wr(uint32_t lba,const uint8_t*p){(void)lba;writes++;memcpy(last_write,p,512);return write_ok;}
static bool sy(void){syncs++;return sync_ok;}
static const breeze_bot_io io={rd,wr,sy};
static uint8_t p[512]; static breeze_bot b;
static void le(uint8_t*q,uint32_t v){for(int i=0;i<4;i++)q[i]=(uint8_t)(v>>(i*8));}
static void be(uint8_t*q,uint32_t v){for(int i=0;i<4;i++)q[i]=(uint8_t)(v>>((3-i)*8));}
static uint32_t getle(const uint8_t*q){return (uint32_t)q[0]|(uint32_t)q[1]<<8|(uint32_t)q[2]<<16|(uint32_t)q[3]<<24;}
static void cbw(unsigned op,unsigned len,bool in,unsigned cdb_len){assert(b.action==BOT_RX_CBW);memset(p,0,sizeof(p));le(p,0x43425355);le(p+4,0x12345678);le(p+8,len);p[12]=in?0x80:0;p[14]=cdb_len;p[15]=op;}
static void complete(unsigned len){breeze_bot_complete(&b,&io,p,len);}
static void status(unsigned status,unsigned residue){assert(b.action==BOT_TX_CSW&&b.length==13);assert(getle(p)==0x53425355&&getle(p+4)==0x12345678&&getle(p+8)==residue&&p[12]==status);complete(13);}
static void reset(bool writable){breeze_bot_init(&b,4096,writable);}
static void rw(unsigned op,uint32_t lba,unsigned blocks,unsigned bytes,bool in){cbw(op,bytes,in,10);be(p+17,lba);p[22]=(uint8_t)(blocks>>8);p[23]=(uint8_t)blocks;complete(31);}
int main(void){
 reset(false);
 cbw(0x12,36,true,6);p[19]=36;complete(31);assert(b.action==BOT_TX_DATA&&b.length==36&&p[1]==0x80);complete(36);status(0,0);
 cbw(0x25,8,true,10);complete(31);assert(b.length==8&&p[2]==0x0f&&p[3]==0xff&&p[6]==2);complete(8);status(0,0);
 cbw(0x1a,4,true,6);p[17]=0x3f;p[19]=4;complete(31);assert(p[2]==0x80);complete(4);status(0,0);
 rw(0x28,42,2,1024,true);assert(b.action==BOT_TX_DATA&&b.length==512&&p[0]==42);complete(512);assert(p[0]==43);complete(512);status(0,0);assert(reads==2);
 rw(0x2a,5,1,512,false);assert(b.action==BOT_RX_DATA&&b.length==512);memset(p,7,512);complete(512);status(1,512);assert(writes==0);
 cbw(0x03,18,true,6);p[19]=18;complete(31);assert(p[2]==7&&p[12]==0x27);complete(18);status(0,0);
 rw(0x28,4095,2,1024,true);assert(b.action==BOT_TX_DATA&&b.length==0);complete(0);status(1,1024);assert(reads==2);
 cbw(0x12,64,true,6);p[19]=36;complete(31);assert(b.length==36);complete(36);status(0,28);
 read_ok=false;rw(0x28,0,1,512,true);assert(b.action==BOT_TX_DATA&&b.length==0);complete(0);status(1,512);read_ok=true;
 reset(true);rw(0x2a,4095,1,512,false);memset(p,0xa5,512);complete(512);assert(writes==1&&last_write[0]==0xa5&&last_write[511]==0xa5&&syncs==1);status(0,0);
 rw(0x2a,1,2,1024,false);memset(p,0x5a,512);complete(512);assert(writes==2);memset(p,0x33,512);complete(512);assert(writes==3);status(0,0);
 rw(0x2a,0,1,512,false);complete(63);status(2,512);assert(b.action==BOT_STALL&&writes==3);
 reset(true);rw(0x2a,0,1,511,false);complete(511);status(2,511);assert(b.action==BOT_STALL&&writes==3);
 reset(true);rw(0x2a,4096,1,512,false);complete(512);status(1,512);assert(writes==3);
 write_ok=false;rw(0x2a,0,2,1024,false);complete(512);assert(writes==4);complete(512);status(1,1024);assert(writes==4);write_ok=true;
 reset(true);sync_ok=false;unsigned before_w=writes,before_s=syncs;
 rw(0x2a,9,2,1024,false);memset(p,0x33,512);complete(512);assert(writes==before_w+1&&syncs==before_s+1);complete(512);status(1,1024);assert(writes==before_w+1);
 cbw(0x35,0,false,10);complete(31);status(1,0);sync_ok=true;
 cbw(0x35,0,false,10);complete(31);status(0,0);
 reset(true);cbw(0x1e,0,false,6);p[19]=1;complete(31);status(0,0);cbw(0x1b,0,false,6);p[19]=2;complete(31);status(1,0);assert(b.action==BOT_RX_CBW);
 cbw(0x1e,0,false,6);complete(31);status(0,0);cbw(0x1b,0,false,6);p[19]=2;complete(31);status(0,0);assert(b.action==BOT_EJECT);
 reset(false);cbw(0x1b,0,false,6);complete(31);status(0,0);assert(b.action==BOT_EJECT);
 reset(true);cbw(0x1b,0,false,6);complete(31);status(0,0);assert(b.action==BOT_RX_CBW);
 reset(false);cbw(0x1e,0,false,6);p[19]=1;complete(31);status(0,0);cbw(0x1b,0,false,6);complete(31);status(0,0);assert(b.action==BOT_RX_CBW);
 reset(true);sync_ok=false;cbw(0x1b,0,false,6);p[19]=2;complete(31);status(1,0);assert(b.action==BOT_RX_CBW);sync_ok=true;
 reset(true);cbw(0x00,0,false,6);p[0]=0;complete(31);assert(b.action==BOT_STALL);
 reset(true);cbw(0x2a,512,false,10);p[13]=1;complete(31);assert(b.action==BOT_STALL);
 reset(true);cbw(0x00,0,false,6);complete(30);assert(b.action==BOT_STALL);
 puts("Breeze BOT: inquiry, capacity, mode sense, multi-sector read/write, bounds, write protection, short packets, sense, sync and eject passed");
}
