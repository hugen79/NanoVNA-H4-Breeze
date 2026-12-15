/* Run on PC: cc -std=c11 -Wall -Wextra -Werror -I. bands.c tests/test_bands.c -o /tmp/test-bands && /tmp/test-bands bands.ini */
#include "bands.h"
#include <assert.h>
#include <stdio.h>
#include <string.h>

int main(int argc, char **argv) {
  h4_band_t rows[H4_BAND_MAX], r;
  unsigned n=0;
  assert(argc==2);
  FILE *f=fopen(argv[1],"r"); assert(f);
  char line[H4_BAND_LINE];
  assert(fgets(line,sizeof line,f));
  line[strcspn(line,"\n")]=0;
  assert(h4_band_header(line));
  assert(!h4_band_header("# Breeze bands v2"));
  assert(!h4_band_header("\"AM\",520000,1605000,false"));
  assert(h4_band_header("\xef\xbb\xbf" H4_BAND_HEADER "\r"));
  while (fgets(line,sizeof line,f)) {
    line[strcspn(line,"\n")]=0;
    int rc=h4_band_parse(line,&r); assert(rc>=0);
    if (rc) assert(h4_band_append(rows,&n,&r));
  }
  fclose(f);
  assert(n==22 && n==h4_default_band_count);
  for (unsigned i=0;i<n;++i) {
    assert(!strcmp(rows[i].name,h4_default_bands[i].name));
    assert(rows[i].start==h4_default_bands[i].start && rows[i].stop==h4_default_bands[i].stop);
    assert(rows[i].quick==h4_default_bands[i].quick);
  }
  assert(!h4_band_append(rows,&n,&rows[0]));
  assert(h4_band_parse("\xef\xbb\xbf\"test\", 123, 456, TRUE\r",&r)==1 && r.quick);
  assert(h4_band_parse(" # comment",&r)==0);
  assert(h4_band_parse("\"foo\",4294967296,9999999999,true",&r)==-1);
  assert(h4_band_parse("foo,100,100,false",&r)==-1);
  assert(h4_band_parse("foo,100,99,false",&r)==-1);
  assert(h4_band_parse("foo,100,200,maybe",&r)==-1);
  assert(h4_band_parse("foo,100,200,trueX",&r)==-1);
  assert(h4_band_parse("foo,100,200,t",&r)==-1);
  assert(h4_band_parse("foo,100,200,",&r)==-1);
  assert(h4_band_parse("\"unterminated,100,200,true",&r)==-1);
  assert(h4_band_parse("0123456789012345,100,200,true",&r)==-1);
  assert(h4_band_parse("",&r)==0);
  h4_range_t span={6000000,16000000};
  assert(h4_band_visible_mask(rows,n,span,true)==((1u<<4)|(1u<<5)|(1u<<6)));
  assert(!h4_band_visible_mask(rows,n,span,false));
  assert(h4_band_plot_x(span,5000000,29,422)==29);
  assert(h4_band_plot_x(span,16000000,29,422)==450);
  assert(h4_band_plot_x(span,17000000,29,422)==450);
  uint32_t v;
  assert(h4_band_uint("1000",1000,&v) && v==1000);
  assert(!h4_band_uint("1001",1000,&v));
  assert(!h4_band_uint("4294967296",UINT32_MAX,&v));
  h4_range_t a;
  const uint32_t min=600,max=2000000000u;
  uint32_t m=UINT32_C(1)<<6;
  h4_band_t sample={10000000,15000000,"Test",true};
  assert(h4_band_range(&sample,1,1,30,min,max,&a));
  assert(a.start==7000000 && a.stop==19500000);
  assert(h4_band_range(&sample,1,1,0,min,max,&a));
  assert(a.start==10000000 && a.stop==15000000);
  assert(h4_band_range(rows,n,m,30,min,max,&a));
  assert(a.start==9800000 && a.stop==18655000);
  m=(1u<<4)|(1u<<5)|(1u<<6);
  assert(h4_band_range(rows,n,m,30,min,max,&a));
  assert(a.start==4900000 && a.stop==18655000);
  assert(h4_band_range(rows,n,m,0,min,max,&a));
  assert(a.start==7000000 && a.stop==14350000);
  assert(h4_band_range(rows,n,1u<<21,1000,min,max,&a));
  assert(a.start==min && a.stop==max);
  assert(h4_band_range(rows,n,m,100,min,max,&a));
  assert(a.start==min && a.stop==28700000);
  assert(!h4_band_range(rows,n,0,30,min,max,&a));
  assert(!h4_band_range(rows,n,1u<<31,30,min,max,&a));
  assert(!h4_band_range(rows,n,m,1001,min,max,&a));
  while(n<H4_BAND_MAX) {r=rows[0]; snprintf(r.name,sizeof r.name,"new%u",n); assert(h4_band_append(rows,&n,&r));}
  assert(h4_band_range(rows,n,1u<<31,30,min,max,&a));
  assert(!h4_band_append(rows,&n,&r));
  puts("Band parser and range tests passed (22 default rows, 32-entry limit, overflow, invalid data, expansion and clamping).");
}
