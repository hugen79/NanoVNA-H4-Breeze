#include "mode_store.h"
#include <string.h>
#pragma GCC optimize ("Os")
_Static_assert(sizeof(float)==4, "Profile floats require 32-bit representation");
#if defined(__arm__) || defined(__thumb__)
#define STORE_CCM __attribute__((section(".ram4_clear.h4_ui"), aligned(4)))
#else
#define STORE_CCM
#endif
/* Separate transaction staging, never used by DMA or native measurement code. */
static STORE_CCM h4_mode_range staged_ranges[H4_GROUP_COUNT];
static STORE_CCM h4_mode_view staged_views[H4_MODE_COUNT];
static STORE_CCM char line[H4_STORE_LINE];
static STORE_CCM uint8_t staged_swr[2];
static const h4_mode_id group_ids[]={H4_MODE_RESPONSE,H4_MODE_SWR,H4_MODE_MULTI,H4_MODE_CABLE,H4_MODE_COMPONENTS};
static uint32_t hash_word(uint32_t h, uint32_t v) {
  for (unsigned i=0;i<4;i++,v>>=8) h=(h^(v&255u))*16777619u;
  return h;
}
uint32_t h4_store_band_hash(const h4_band_t *table, unsigned count) {
  uint32_t h=hash_word(2166136261u,count);
  for (unsigned i=0;i<count;++i) {
    h=hash_word(hash_word(h,table[i].start),table[i].stop);
    for (unsigned j=0;j<H4_BAND_NAME && table[i].name[j];++j)
      h=hash_word(h,(unsigned char)table[i].name[j]);
    h=hash_word(h,table[i].quick);
  }
  return h;
}
static char *put_num(char *p, uint32_t n) {
  char rev[10]; unsigned i=0;
  do {rev[i++]=(char)('0'+n%10); n/=10;} while (n);
  while (i) *p++=rev[--i];
  return p;
}
static bool get_num(const char **p, uint32_t *v) {
  const char *s=*p; uint32_t n=0;
  if (*s<'0'||*s>'9') return false;
  do {
    unsigned d=(unsigned)(*s++-'0');
    if (n>UINT32_MAX/10u || (n==UINT32_MAX/10u && d>UINT32_MAX%10u)) return false;
    n=n*10u+d;
  } while (*s>='0'&&*s<='9');
  *p=s; *v=n; return true;
}
static uint32_t float_bits(float x) {uint32_t n; memcpy(&n,&x,4); return n;}
static float bits_float(uint32_t n) {float x; memcpy(&x,&n,4); return x;}
static bool finite_bits(uint32_t n) {return (n&0x7f800000u)!=0x7f800000u;}
/* A canonical ordered key=value list; checksum covers parsed words, not CRLF. */
static bool record(h4_store_io io, void *ctx, bool write, const char *key, unsigned idx,
                   uint32_t *v, unsigned n, uint32_t *hash) {
  if (write && !io) {
    if (hash) for (unsigned i=0;i<n;++i) *hash=hash_word(*hash,v[i]);
    return true;
  }
  char *p=line;
  while (*key) *p++=*key++;
  p=put_num(p,idx); *p++='='; unsigned prefix=(unsigned)(p-line);
  if (write) {
    for (unsigned i=0;i<n;++i) {if (i) *p++=','; p=put_num(p,v[i]);}
    *p=0;
    if (io && io(ctx,line,H4_STORE_LINE,true)!=1) return false;
  } else {
    char expected[16]; memcpy(expected,line,prefix); expected[prefix]=0;
    if (!io || io(ctx,line,H4_STORE_LINE,false)!=1 || strncmp(line,expected,prefix)) return false;
    const char *s=line+prefix;
    for (unsigned i=0;i<n;++i) {
      if (i && *s++!=',') return false;
      if (!get_num(&s,&v[i])) return false;
    }
    if (*s) return false;
  }
  if (hash) for (unsigned i=0;i<n;++i) *hash=hash_word(*hash,v[i]);
  return true;
}
static bool transfer(bool write, const h4_store_limits *lim, uint32_t bands,
                     h4_store_io io, void *ctx, bool install, h4_mode_id *active, uint32_t *checksum) {
  uint32_t h=2166136261u, v[10]={2,(uint32_t)*active,bands};
  if (!record(io,ctx,write,"Breeze",0,v,3,&h)) return false;
  if ((v[0]!=1 && v[0]!=2) || (v[1]>=H4_MODE_COUNT && v[1]!=H4_MODE_NONE)) return false;
  h4_mode_id last=(h4_mode_id)v[1]; bool same_bands=v[2]==bands;
  if (v[0]==2) {
    if (write) {v[0]=h4_swr_settings[0]; v[1]=h4_swr_settings[1];}
    if (!record(io,ctx,write,"SWR",0,v,2,&h)) return false;
    if (v[0]>=H4_SWR_SCALE_COUNT || v[1]>=H4_SWR_LIMIT_COUNT) return false;
    if (!write) {staged_swr[0]=v[0]; staged_swr[1]=v[1];}
  } else {
    // Legacy profiles did not persist these settings.
    staged_swr[0]=staged_swr[1]=0;
  }
  for (unsigned i=0;i<H4_GROUP_COUNT;++i) {
    h4_mode_range *r=write?h4_mode_range_for(group_ids[i]):&staged_ranges[i];
    if (write) {
      v[0]=r->valid; v[1]=r->range.start; v[2]=r->range.stop; v[3]=r->mask;
      v[4]=r->points; v[5]=r->bandwidth; v[6]=r->expansion; v[7]=r->vf;
      v[8]=r->manual; v[9]=r->per_band;
    }
    if (!record(io,ctx,write,"Range",i,v,10,&h)) return false;
    if (!write) {
      if (v[0]>1 || v[8]>1 || v[9]>1 || v[4]>65535 || v[5]>511 || v[6]>H4_BAND_EXP_MAX || v[7]>255) return false;
      if (v[0] && (v[1]<lim->min_freq || v[2]>lim->max_freq || v[1]>=v[2] ||
          v[4]<lim->min_points || v[4]>lim->max_points || (i==H4_GROUP_CABLE && (!v[7] || v[7]>100)))) return false;
      *r=(h4_mode_range){.range={v[1],v[2]},.mask=same_bands?v[3]:0,.points=v[4],.bandwidth=v[5],
        .expansion=v[6],.vf=v[7],.valid=v[0],.manual=!same_bands||v[8],.per_band=v[9]};
    }
  }
  for (unsigned i=0;i<H4_MODE_COUNT;++i) {
    h4_mode_view *w=write?h4_mode_view_for((h4_mode_id)i):&staged_views[i];
    if (write) {
      v[0]=w->valid; v[1]=w->flags; v[2]=w->active_trace+1; v[3]=w->marker_active_idx+1;
      v[4]=w->marker_previous_idx+1; v[5]=w->measure;
    }
    if (!record(io,ctx,write,"View",i,v,6,&h)) return false;
    if (!write) {
      if (v[0]>1 || (v[1]&~(uint32_t)lim->flags) || (v[1]&6u)==6u || (v[1]&24u)==24u ||
          v[2]>4 || v[3]>8 || v[4]>8 || v[5]>=lim->measure_types) return false;
      memset(w,0,sizeof(*w)); w->valid=v[0]; w->flags=v[1]; w->active_trace=(int)v[2]-1;
      w->marker_active_idx=(int)v[3]-1; w->marker_previous_idx=(int)v[4]-1; w->measure=v[5];
    }
    for (unsigned j=0;j<4;++j) {
      h4_mode_trace *t=&w->tr[j];
      if (write) {v[0]=t->enabled;v[1]=t->type;v[2]=t->channel;v[3]=t->smith;v[4]=float_bits(t->scale);v[5]=float_bits(t->refpos);}
      if (!record(io,ctx,write,"Trace",i*4+j,v,6,&h)) return false;
      if (!write) {
        if (v[0]>1 || v[1]>=lim->trace_types || v[2]>1 || v[3]>=lim->smith_types || !finite_bits(v[4]) || !finite_bits(v[5])) return false;
        float scale=bits_float(v[4]), ref=bits_float(v[5]);
        if ((v[0] && (scale<1e-30f || scale>1e20f)) || ref < -1e6f || ref > 1e6f) return false;
        *t=(h4_mode_trace){v[0],v[1],v[2],v[3],scale,ref};
      }
    }
    for (unsigned j=0;j<8;++j) {
      h4_mode_marker *m=&w->mk[j];
      if (write) {v[0]=m->frequency;v[1]=m->index;v[2]=m->enabled;}
      if (!record(io,ctx,write,"Marker",i*8+j,v,3,&h)) return false;
      if (!write) {
        if (v[0]>lim->max_freq || v[1]>=lim->max_points || v[2]>1) return false;
        *m=(h4_mode_marker){v[0],v[1],v[2]};
      }
    }
  }
  v[0]=h;
  if (!record(io,ctx,write,"Checksum",0,v,1,0) || v[0]!=h) return false;
  if (!write) {
    if (io(ctx,line,H4_STORE_LINE,false)!=0) return false;
    if (last!=H4_MODE_NONE && (!staged_views[last].valid || !staged_ranges[h4_mode_group_for(last)].valid)) return false;
    if (install) h4_store_install();
  }
  *active=last; *checksum=h;
  return true;
}
void h4_store_install(void) {
  memcpy(h4_swr_settings,staged_swr,sizeof(staged_swr));
  for (unsigned i=0;i<H4_GROUP_COUNT;++i) *h4_mode_range_for(group_ids[i])=staged_ranges[i];
  for (unsigned i=0;i<H4_MODE_COUNT;++i) *h4_mode_view_for((h4_mode_id)i)=staged_views[i];
}
bool h4_store_write(h4_mode_id active, uint32_t bands, h4_store_io io, void *ctx, uint32_t *checksum) {
  return transfer(true,0,bands,io,ctx,false,&active,checksum);
}
bool h4_store_read(const h4_store_limits *limits, uint32_t bands, h4_store_io io, void *ctx,
                   bool install, h4_mode_id *active, uint32_t *checksum) {
  h4_mode_id last=H4_MODE_NONE;
  if (!transfer(false,limits,bands,io,ctx,install,&last,checksum)) return false;
  *active=last; return true;
}
