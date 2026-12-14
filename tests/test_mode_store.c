#include "mode_store.h"
#include <assert.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
static char file[16384];
static unsigned used,pos, writes, fail_at;
static int io(void *ctx,char *line,unsigned size,bool write) {
  (void)ctx;
  if (write) {
    unsigned n=(unsigned)strlen(line);
    if (++writes==fail_at) return -1;
    assert(n+1<size && used+n+1<sizeof(file));
    memcpy(file+used,line,n); used+=n; file[used++]='\n'; return 1;
  }
  if (pos==used) return 0;
  unsigned n=0;
  while (pos<used && file[pos]!='\n') {
    if (n>=size-1 || !file[pos]) return -1;
    line[n++]=file[pos++];
  }
  if (pos==used) return -1;
  ++pos; line[n]=0; return 1;
}
static const h4_store_limits limits={600,2000000000u,21,401,0x19f,30,13,8};
static void write_file(h4_mode_id id, uint32_t hash, uint32_t *sum) {
  used=pos=writes=0; fail_at=0;
  assert(h4_store_write(id,hash,io,0,sum));
}
static bool read_file(uint32_t hash,bool install,h4_mode_id *id,uint32_t *sum) {
  pos=0; return h4_store_read(&limits,hash,io,0,install,id,sum);
}
// Construct a version-1 fixture using the original ordered record format
// and checksum (the legacy format has no SWR0 record).
static void make_legacy(void) {
  file[used]=0;
  char *swr=strstr(file,"SWR0="); assert(swr);
  char *next=strchr(swr,'\n')+1;
  memmove(swr,next,strlen(next)+1);
  file[strlen("Breeze0=")]='1';
  uint32_t h=2166136261u;
  char *p=file;
  while (strncmp(p,"Checksum0=",10)) {
    p=strchr(p,'=')+1;
    for (;;) {
      char *end; uint32_t v=(uint32_t)strtoul(p,&end,10); assert(end!=p);
      for (unsigned i=0;i<4;i++,v>>=8) h=(h^(v&255u))*16777619u;
      if (*end=='\n') {p=end+1;break;}
      assert(*end==','); p=end+1;
    }
  }
  used=(unsigned)(p-file)+(unsigned)sprintf(p,"Checksum0=%u\n",(unsigned)h);
}
int main(void) {
  uint32_t bands=h4_store_band_hash(h4_default_bands,h4_default_band_count), sum, sum2;
  h4_mode_id id=H4_MODE_NONE;
  h4_mode_range *r=h4_mode_range_for(H4_MODE_SWR);
  h4_mode_view *v=h4_mode_view_for(H4_MODE_SWR);
  *r=(h4_mode_range){.range={7000000,7200000},.mask=64,.points=401,.bandwidth=79,.expansion=10,.vf=66,.valid=true,.per_band=true};
  *v=(h4_mode_view){.valid=true,.marker_previous_idx=-1};
  v->tr[0]=(h4_mode_trace){1,6,0,3,0.25f,1.0f};
  v->mk[0]=(h4_mode_marker){7100000,200,1};
  h4_swr_settings[0]=4; h4_swr_settings[1]=3;
  write_file(H4_MODE_SWR,bands,&sum);
  assert(h4_store_write(H4_MODE_SWR,bands,NULL,NULL,&sum2)&&sum2==sum);
  assert(used<sizeof(file));
  unsigned good_size=used;
  memset(r,0,sizeof(*r));memset(v,0,sizeof(*v));
  h4_swr_settings[0]=h4_swr_settings[1]=0;
  assert(read_file(bands,true,&id,&sum2)&&id==H4_MODE_SWR&&sum==sum2);
  assert(r->mask==64&&r->range.start==7000000&&v->tr[0].scale==0.25f&&v->mk[0].index==200&&v->marker_previous_idx==-1);
  assert(h4_swr_settings[0]==4 && h4_swr_settings[1]==3);
  assert(h4_mode_range_for(H4_MODE_BODE)==r);
  assert(read_file(bands^1,true,&id,&sum2)&&r->mask==0&&r->manual&&r->range.stop==7200000);
  // An incomplete, corrupt or incompatible file must leave the live state unchanged.
  r->range.start=1234567; v->tr[0].scale=0.5f;
  for (unsigned n=0;n<good_size;n+=17) {used=n;assert(!read_file(bands,true,&id,&sum2));assert(r->range.start==1234567&&v->tr[0].scale==0.5f);}
  used=good_size; file[10]^=1; assert(!read_file(bands,true,&id,&sum2));file[10]^=1;
  file[used++]='x';assert(!read_file(bands,true,&id,&sum2));--used;
  assert(read_file(bands,false,&id,&sum2)&&r->range.start==1234567);h4_store_install();assert(r->range.start==7000000);
  // Correctly checksummed but invalid fields are rejected too.
  r->points=65535;write_file(H4_MODE_SWR,bands,&sum);r->points=401;assert(!read_file(bands,true,&id,&sum2)&&r->points==401);
  v->tr[0].type=255;write_file(H4_MODE_SWR,bands,&sum);v->tr[0].type=6;assert(!read_file(bands,true,&id,&sum2));
  v->tr[0].scale=0;write_file(H4_MODE_SWR,bands,&sum);v->tr[0].scale=0.25f;assert(!read_file(bands,true,&id,&sum2));
  used=pos=writes=0;fail_at=3;assert(!h4_store_write(H4_MODE_SWR,bands,io,0,&sum));
  write_file(H4_MODE_SWR,bands,&sum);assert(read_file(bands,true,&id,&sum2));
  make_legacy();
  assert(read_file(bands,false,&id,&sum2));
  assert(h4_swr_settings[0]==4 && h4_swr_settings[1]==3);
  h4_store_install();
  assert(h4_swr_settings[0]==0 && h4_swr_settings[1]==0);
  printf("Profile round trip, checksum, truncation, changed bands, invalid fields, I/O errors: OK (%u bytes).\n",used);
  return 0;
}
