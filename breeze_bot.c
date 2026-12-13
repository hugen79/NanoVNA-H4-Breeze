#include "breeze_bot.h"
#include <string.h>

static uint32_t le32(const uint8_t *p) {
    return (uint32_t)p[0] | (uint32_t)p[1]<<8 | (uint32_t)p[2]<<16 | (uint32_t)p[3]<<24;
}
static uint32_t be32(const uint8_t *p) {
    return (uint32_t)p[0]<<24 | (uint32_t)p[1]<<16 | (uint32_t)p[2]<<8 | p[3];
}
static unsigned be16(const uint8_t *p) { return (unsigned)p[0]<<8 | p[1]; }
static void put_le(uint8_t *p, uint32_t v) { for (unsigned i=0;i<4;i++) p[i]=(uint8_t)(v>>(i*8)); }
static void put_be(uint8_t *p, uint32_t v) { for (unsigned i=0;i<4;i++) p[i]=(uint8_t)(v>>((3-i)*8)); }
static unsigned min_u(unsigned a, unsigned b) { return a<b?a:b; }
static void action(breeze_bot *b, unsigned a, unsigned len) { b->action=a; b->length=len; }
static void cbw(breeze_bot *b) {
    b->reading=b->writing=b->eject=b->zlp=false;
    b->status=0; b->remaining=0;
    action(b,BOT_RX_CBW,31);
}
void breeze_bot_init(breeze_bot *b, uint32_t sectors, bool writable) {
    memset(b,0,sizeof(*b)); b->sectors=sectors; b->writable=writable; cbw(b);
}
static void csw(breeze_bot *b, uint8_t *p) {
    put_le(p,0x53425355u); put_le(p+4,b->tag); put_le(p+8,b->residue); p[12]=b->status;
    action(b,BOT_TX_CSW,13);
}
static void fail(breeze_bot *b, unsigned key, unsigned asc, unsigned ascq) {
    b->status=1; b->sense=key; b->asc=asc; b->ascq=ascq;
}
static void end_in(breeze_bot *b, uint8_t *p) {
    /* A short packet terminates an IN data phase. If the last payload was
     * packet-aligned, emit a ZLP before CSW when the host expected more. */
    if (b->residue && (b->length%64u)==0 && !b->zlp) {
        b->zlp=true; action(b,BOT_TX_DATA,0);
    } else csw(b,p);
}
static void reject(breeze_bot *b, uint8_t *p, bool in) {
    b->reading=b->writing=false;
    if (!b->residue) csw(b,p);
    else if (in) { b->zlp=true; action(b,BOT_TX_DATA,0); }
    else { b->remaining=b->residue; action(b,BOT_RX_DATA,min_u(b->remaining,512)); }
}
static void phase_error(breeze_bot *b, uint8_t *p, bool in) {
    b->status=2; reject(b,p,in);
}
static void response(breeze_bot *b, uint8_t *p, bool in, unsigned n, unsigned alloc) {
    n=min_u(n,alloc); n=min_u(n,b->residue);
    if (!b->residue) { csw(b,p); return; }
    if (!in) { phase_error(b,p,in); return; }
    b->zlp=(n==0); action(b,BOT_TX_DATA,n);
}
static void read_next(breeze_bot *b, const breeze_bot_io *io, uint8_t *p) {
    if (!io->read(b->lba,p)) {
        fail(b,3,0x11,0); b->reading=false; b->length=0; end_in(b,p); return;
    }
    action(b,BOT_TX_DATA,512);
}
static void command(breeze_bot *b, const breeze_bot_io *io, uint8_t *p, unsigned actual) {
    if (actual!=31 || le32(p)!=0x43425355u || (p[12]&0x7fu) || p[13] || !p[14] || p[14]>16) {
        action(b,BOT_STALL,0); return;
    }
    uint8_t c[16]; memcpy(c,p+15,16);
    unsigned cblen=p[14]; bool in=(p[12]&0x80)!=0;
    b->tag=le32(p+4); b->residue=le32(p+8); b->status=0;
    unsigned need=6;
    switch(c[0]) { case 0x23:case 0x25:case 0x28:case 0x2a:case 0x2f:case 0x35:case 0x5a:need=10;break; case 0xa0:case 0xa8:case 0xaa:need=12;break; }
    if (cblen<need) { fail(b,5,0x24,0); reject(b,p,in); return; }
    switch(c[0]) {
    case 0x12: /* INQUIRY, standard and supported VPD pages */
        memset(p,0,36);
        if (c[1]&1) {
            if (c[2]!=0) { fail(b,5,0x24,0); reject(b,p,in); return; }
            p[3]=1; response(b,p,in,5,c[4]); return;
        }
        if (c[2]) { fail(b,5,0x24,0); reject(b,p,in); return; }
        p[1]=0x80; p[2]=4; p[3]=2; p[4]=31;
        memcpy(p+8,"Breeze  ",8); memcpy(p+16,"NanoVNA-H4 SD   ",16); memcpy(p+32,"042a",4);
        response(b,p,in,36,c[4]); return;
    case 0x03: /* REQUEST SENSE */
        memset(p,0,18); p[0]=0x70; p[2]=b->sense; p[7]=10; p[12]=b->asc; p[13]=b->ascq;
        b->sense=b->asc=b->ascq=0; response(b,p,in,18,c[4]); return;
    case 0x25: /* READ CAPACITY(10) */
        put_be(p,b->sectors-1); put_be(p+4,512); response(b,p,in,8,8); return;
    case 0x23: /* READ FORMAT CAPACITIES */
        memset(p,0,12); p[3]=8; put_be(p+4,b->sectors); p[8]=2; p[10]=2;
        response(b,p,in,12,be16(c+7)); return;
    case 0x1a: { /* MODE SENSE(6), write-through cache page */
        if ((c[2]&0x3f)!=8 && (c[2]&0x3f)!=0 && (c[2]&0x3f)!=0x3f) { fail(b,5,0x24,0); reject(b,p,in); return; }
        memset(p,0,24); unsigned n=(c[2]&0x3f)?24:4; p[0]=(uint8_t)(n-1); p[2]=b->writable?0:0x80;
        if (n>4) {p[4]=8;p[5]=18;} /* WCE=0, no write-back cache */
        response(b,p,in,n,c[4]); return;
    }
    case 0x5a: { /* MODE SENSE(10) */
        if ((c[2]&0x3f)!=8 && (c[2]&0x3f)!=0 && (c[2]&0x3f)!=0x3f) { fail(b,5,0x24,0); reject(b,p,in); return; }
        memset(p,0,28); unsigned n=(c[2]&0x3f)?28:8; p[1]=(uint8_t)(n-2); p[3]=b->writable?0:0x80;
        if (n>8) {p[8]=8;p[9]=18;}
        response(b,p,in,n,be16(c+7)); return;
    }
    case 0xa0: /* REPORT LUNS */
        memset(p,0,16); p[3]=8; response(b,p,in,16,be32(c+6)); return;
    case 0x28: case 0xa8: case 0x2a: case 0xaa: {
        bool rd=c[0]==0x28 || c[0]==0xa8;
        uint32_t lba=be32(c+2), count=(c[0]==0xa8||c[0]==0xaa)?be32(c+6):be16(c+7);
        if (count>b->sectors || lba>b->sectors-count || count>UINT32_MAX/512u) {
            fail(b,5,0x21,0); reject(b,p,in); return;
        }
        if (b->residue!=count*512u || (count && in!=rd)) { phase_error(b,p,in); return; }
        if (!count) { csw(b,p); return; }
        if (!rd && !b->writable) { fail(b,7,0x27,0); reject(b,p,in); return; }
        b->lba=lba; b->remaining=count*512u; b->reading=rd; b->writing=!rd;
        if (rd) read_next(b,io,p); else action(b,BOT_RX_DATA,512);
        return;
    }
    case 0x00: /* TEST UNIT READY */
        break;
    case 0x1e: /* PREVENT ALLOW */
        if (!b->residue) b->prevent=(c[4]&1)!=0;
        break;
    case 0x1b: /* START STOP UNIT */
        if (b->residue) { phase_error(b,p,in); return; }
        if ((c[4]&3)==2 && b->prevent) { fail(b,5,0x53,2); break; }
        if (!(c[4]&1)) {
            if (!io->sync()) { fail(b,3,0x0c,0); break; }
            /* Some hosts use STOP (LOEJ=0) instead of EJECT. Only
             * release on STOP in the read-only prototype, and honor PREVENT. */
            if ((c[4]&2) || (!b->writable && !b->prevent && c[4]==0)) b->eject=true;
        }
        break;
    case 0x35: /* SYNCHRONIZE CACHE */
        if (!b->residue && !io->sync()) fail(b,3,0x0c,0);
        break;
    case 0x2f: /* VERIFY(10), BYTCHK unsupported */
        if (c[1]&2) { fail(b,5,0x24,0); reject(b,p,in); return; }
        if (be16(c+7)>b->sectors || be32(c+2)>b->sectors-be16(c+7)) fail(b,5,0x21,0);
        break;
    default: fail(b,5,0x20,0); reject(b,p,in); return;
    }
    if (b->residue) phase_error(b,p,in); else csw(b,p);
}
void breeze_bot_complete(breeze_bot *b,const breeze_bot_io *io,uint8_t *p,unsigned actual) {
    switch (b->action) {
    case BOT_RX_CBW: command(b,io,p,actual); break;
    case BOT_RX_DATA:
        if (actual!=b->length || actual>b->remaining) { b->status=2; b->writing=false; csw(b,p); break; }
        if (b->writing) {
            if (io->write(b->lba,p) && io->sync()) { b->lba++; b->residue-=actual; }
            else { fail(b,3,0x0c,0); b->writing=false; }
        }
        b->remaining-=actual;
        if (b->remaining) action(b,BOT_RX_DATA,min_u(b->remaining,512)); else csw(b,p);
        break;
    case BOT_TX_DATA:
        if (actual!=b->length || actual>b->residue) { action(b,BOT_STALL,0); break; }
        b->residue-=actual;
        if (b->reading) {
            b->remaining-=actual; b->lba++;
            if (b->remaining) read_next(b,io,p); else csw(b,p);
        } else end_in(b,p);
        break;
    case BOT_TX_CSW:
        if (actual!=13) { action(b,BOT_STALL,0); break; }
        if (b->eject && b->status==0) action(b,BOT_EJECT,0);
        else if (b->status==2) action(b,BOT_STALL,0);
        else cbw(b);
        break;
    default: break;
    }
}
