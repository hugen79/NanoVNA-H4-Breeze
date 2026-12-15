/* Shared CPU-side raster primitives for the H4 Breeze plot tiles.
 * The caller owns spi_buffer and waits for LCD DMA before rendering.
 * No persistent storage, no LCD transfers, no measurement/UI state changes. */
#include "icons_marker.c"

static inline void breeze_graph_pixel(int x,int y,int left,int w,int h,pixel_t color) {
  if ((unsigned)(x-left)<(unsigned)w && (unsigned)y<(unsigned)h)
    spi_buffer[y*w+x-left]=color;
}

/* Both rectangular plots supply nondecreasing x coordinates. Preserve the
 * original Bresenham tie rules, including vertical and single-point lines.
 * SWR uses a second pixel below the curve; Response uses one pixel. */
static void breeze_graph_line(int x0,int y0,int x1,int y1,int left,int w,int h,
                              pixel_t color,bool thick) {
  int dx=x1-x0,dy=y1-y0,sy=1;
  if (dy<0) {dy=-dy;sy=-1;}
  int err=dx-dy;
  for (;;) {
    breeze_graph_pixel(x0,y0,left,w,h,color);
    if (thick) breeze_graph_pixel(x0,y0+1,left,w,h,color);
    if (x0==x1 && y0==y1) break;
    int e=2*err;
    if (e>-dy) {err-=dy;++x0;}
    if (e<dx) {err+=dx;y0+=sy;}
  }
}

/* Prepare the solid background and visible band stripes, one row at a
 * time using the existing tile stride. Labels and grid remain caller-owned. */
static void breeze_graph_background(int left,int w,int h,int graph_x,int graph_w,
                                    h4_range_t range,uint32_t visible) {
  for (int x=0;x<w;++x) spi_buffer[x]=breeze_theme.graph_background;
  for (unsigned i=0;i<band_count;++i) {
    if (!(visible&(UINT32_C(1)<<i))) continue;
    int lo=h4_band_plot_x(range,band_table[i].start,graph_x,graph_w)-left;
    int hi=h4_band_plot_x(range,band_table[i].stop,graph_x,graph_w)-left;
    if (lo<0) lo=0;
    if (hi>=w) hi=w-1;
    for (int x=lo;x<=hi;++x) spi_buffer[x]=breeze_theme.band_fill;
  }
  for (int y=1;y<h;++y) memcpy(spi_buffer+y*w,spi_buffer,w*sizeof(pixel_t));
}

/* x is the left edge of the marker, y the original curve position.
 * Keep bitmap orientation, plate/symbol draw order and theme contrast. */
static void breeze_graph_marker(int left,int w,int h,int x,int y,int number,
                                pixel_t color,bool reverse) {
  y+=reverse?1:-Y_MARKER_OFFSET;
  const uint8_t *plate=reverse?MARKER_RBITMAP(0):MARKER_BITMAP(0);
  const uint8_t *symbol=reverse?MARKER_RBITMAP(number):MARKER_BITMAP(number);
  const pixel_t ink=breeze_theme_marker_ink(color);
  const int stride=(MARKER_WIDTH+7)/8;
  for (int r=0;r<MARKER_HEIGHT;++r) for (int c=0;c<MARKER_WIDTH;++c) {
    int k=r*stride+c/8;
    unsigned mask=0x80u>>(c%8);
    if (plate[k]&mask) breeze_graph_pixel(x+c,y+r,left,w,h,color);
    if (symbol[k]&mask) breeze_graph_pixel(x+c,y+r,left,w,h,ink);
  }
}
