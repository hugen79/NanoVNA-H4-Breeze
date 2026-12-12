/* H4 band presets and range arithmetic. */
#include "bands.h"
#include <string.h>
#pragma GCC optimize ("Os")
const h4_band_t h4_default_bands[] = {
  {100000u, 900000000u, "100k to 900M", false},
  {100000u, 1500000000u, "100k to 1.5G", false},
  {520000u, 1605000u, "AM", true},
  {1800000u, 2000000u, "160m", true},
  {3500000u, 3800000u, "80m", true},
  {5250000u, 5450000u, "60m", true},
  {7000000u, 7200000u, "40m", true},
  {10100000u, 10150000u, "30m", true},
  {14000000u, 14350000u, "20m", true},
  {18068000u, 18168000u, "17m", true},
  {21000000u, 21450000u, "15m", true},
  {24890000u, 24990000u, "12m", true},
  {26965000u, 27405000u, "CB CEPT", false},
  {27601250u, 27991250u, "CB UK", false},
  {28000000u, 29700000u, "10m", true},
  {50000000u, 52000000u, "6m", true},
  {70000000u, 70500000u, "4m", true},
  {88000000u, 108000000u, "FM", false},
  {118000000u, 136000000u, "Air", false},
  {144000000u, 146000000u, "2m", true},
  {430000000u, 440000000u, "70cm", true},
  {433075000u, 434775000u, "LPD 433", false},
  {446006250u, 446193750u, "PMR 446", false},
  {1240000000u, 1300000000u, "23cm", true},
};
const unsigned h4_default_band_count = sizeof(h4_default_bands)/sizeof(h4_default_bands[0]);
static const char *spaces(const char *p) {
  while (*p==' ' || *p=='\t' || *p=='\r') ++p;
  return p;
}
static bool decimal(const char **p, uint32_t max, uint32_t *out) {
  const char *s=spaces(*p);
  uint32_t n=0;
  if (*s<'0' || *s>'9') return false;
  do {
    unsigned d=(unsigned)(*s++-'0');
    if (n>max/10u || (n==max/10u && d>max%10u)) return false;
    n=n*10u+d;
  } while (*s>='0' && *s<='9');
  *p=spaces(s); *out=n; return true;
}
bool h4_band_uint(const char *s, uint32_t max, uint32_t *out) {
  uint32_t n;
  if (!decimal(&s,max,&n) || *s) return false;
  *out=n; return true;
}
static bool word(const char **p, const char *w) {
  const char *s=*p;
  while (*w) {
    unsigned c=(unsigned char)*s++;
    if ((c|32u)!=(unsigned char)*w++) return false;
  }
  *p=spaces(s); return true;
}
int h4_band_parse(const char *line, h4_band_t *out) {
  const char *p=line;
  if ((unsigned char)p[0]==0xef && (unsigned char)p[1]==0xbb && (unsigned char)p[2]==0xbf) p+=3;
  p=spaces(p);
  if (!*p || *p=='#' || *p==';') return 0;
  h4_band_t r={0};
  bool quoted=*p=='"';
  if (quoted) ++p;
  unsigned n=0;
  while (*p && *p!=(quoted?'"':',')) {
    unsigned c=(unsigned char)*p++;
    if (c<32 || c>126 || c==',' || c=='"' || n>=H4_BAND_NAME-1) return -1;
    r.name[n++]=(char)c;
  }
  if (quoted) {if (*p!='"') return -1; ++p;}
  while (n && r.name[n-1]==' ') r.name[--n]=0;
  p=spaces(p);
  if (!n || *p++!=',' || !decimal(&p,UINT32_MAX,&r.start) || *p++!=',' ||
      !decimal(&p,UINT32_MAX,&r.stop) || *p++!=',' || !r.start || r.start>=r.stop) return -1;
  p=spaces(p);
  if (word(&p,"true")) r.quick=true;
  else if (!word(&p,"false")) return -1;
  if (*p) return -1;
  *out=r; return 1;
}
bool h4_band_append(h4_band_t *table, unsigned *count, const h4_band_t *row) {
  if (*count>=H4_BAND_MAX) return false;
  for (unsigned i=0;i<*count;++i)
    if (!strcmp(table[i].name,row->name)) return false;
  table[(*count)++]=*row; return true;
}
/* Expand in uint64_t before clamping: 2 GHz * 1000% exceeds uint32_t. */
static uint64_t margin(uint32_t span, unsigned expansion) {
  return ((uint64_t)span*expansion+50u)/100u;
}
bool h4_band_range(const h4_band_t *table, unsigned count, uint32_t mask,
                   unsigned expansion, bool per_band, uint32_t min, uint32_t max,
                   h4_range_t *out) {
  if (!count || count>H4_BAND_MAX || !mask || min>=max || expansion>H4_BAND_EXP_MAX ||
      (count<32 && (mask>>count))) return false;
  uint64_t lo=UINT64_MAX, hi=0;
  for (unsigned i=0;i<count;++i) {
    if (!(mask&(UINT32_C(1)<<i))) continue;
    uint32_t a=table[i].start, b=table[i].stop;
    if (a>=b || a<min || b>max) return false;
    uint64_t d=per_band?margin(b-a,expansion):0;
    uint64_t l=d>a?0:a-d, h=(uint64_t)b+d;
    if (l<lo) lo=l;
    if (h>hi) hi=h;
  }
  if (!per_band) {
    uint64_t d=margin((uint32_t)(hi-lo),expansion);
    lo=d>lo?0:lo-d; hi+=d;
  }
  if (lo<min) lo=min;
  if (hi>max) hi=max;
  if (lo>=hi) return false;
  out->start=(uint32_t)lo; out->stop=(uint32_t)hi; return true;
}
