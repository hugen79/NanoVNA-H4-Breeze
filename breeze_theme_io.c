/* Breeze themes v1: only one palette is loaded, using two streaming passes.
 * First pass resolves active=, second pass reads its section. Unknown keys
 * are ignored; missing known keys inherit the compiled Breeze palette. */
#include "breeze_theme_io.h"
#include <string.h>
#pragma GCC optimize ("Os")

/* Match nanovna.h's H4 LCD byte order, not host-endian RGB565. */
#define RGB565(r,g,b) ((((g)&0x1c)<<11)|(((b)&0xf8)<<5)|((r)&0xf8)|(((g)&0xe0)>>5))
static const breeze_theme_t defaults = BREEZE_THEME_DEFAULT;
typedef struct { const char *key; uint8_t offset, r, g, b; } theme_field_t;
static const theme_field_t fields[] = {
#define FIELD(name,r,g,b) {#name, offsetof(breeze_theme_t,name), r,g,b},
  BREEZE_THEME_COLORS(FIELD)
#undef FIELD
};
void breeze_theme_reset(breeze_theme_t *out, char name[BREEZE_THEME_NAME]) {
  *out=defaults;
  memset(name,0,BREEZE_THEME_NAME);
  memcpy(name,"Breeze",sizeof("Breeze"));
}
static char *trim(char *s) {
  while (*s==' ' || *s=='\t' || *s=='\r') ++s;
  char *end=s+strlen(s);
  while (end>s && (end[-1]==' ' || end[-1]=='\t' || end[-1]=='\r')) *--end=0;
  return s;
}
static unsigned lower(unsigned c) { return c>='A' && c<='Z' ? c+32u : c; }
static bool equal_key(const char *a,const char *b) {
  while (*a && lower((unsigned char)*a)==lower((unsigned char)*b)) {++a;++b;}
  return !*a && !*b;
}
static bool alnum_ascii(unsigned c) {
  c=lower(c); return (c>='a' && c<='z') || (c>='0' && c<='9');
}
static bool valid_name(const char *s) {
  if (!alnum_ascii((unsigned char)*s) || equal_key(s,"settings") || equal_key(s,"DEFAULT")) return false;
  unsigned n=0;
  for (;*s;++s,++n) if (n>=BREEZE_THEME_NAME-1 || (!alnum_ascii((unsigned char)*s) && *s!=' ' && *s!='_' && *s!='-')) return false;
  return true;
}
static int hex(unsigned c) {
  c=lower(c);
  if (c>='0' && c<='9') return (int)(c-'0');
  if (c>='a' && c<='f') return (int)(c-'a'+10u);
  return -1;
}
static bool set_field(breeze_theme_t *out,const char *key,const char *value) {
  if (equal_key(key,"overlay_opacity")) {
    unsigned n=0;
    if (!*value) return false;
    for (;*value;++value) {
      if (*value<'0' || *value>'9') return false;
      n=n*10u+(unsigned)(*value-'0');
      if (n>100u) return false;
    }
    out->overlay_opacity=(uint8_t)n; return true;
  }
  for (unsigned i=0;i<sizeof(fields)/sizeof(fields[0]);++i) if (equal_key(key,fields[i].key)) {
    if (strlen(value)!=7 || *value!='#') return false;
    unsigned rgb=0;
    for (unsigned j=1;j<7;++j) {int d=hex((unsigned char)value[j]); if (d<0) return false; rgb=(rgb<<4)|(unsigned)d;}
    uint16_t color=RGB565(rgb>>16,rgb>>8,rgb);
    memcpy((char *)out+fields[i].offset,&color,sizeof(color));
    return true;
  }
  return true;
}
/* Distinguish an explicit unsupported version from malformed user content.
 * Only an explicit unsupported version may be replaced automatically. */
static breeze_theme_result_t check_header(char *line) {
  if (strlen(line)>=3 && (unsigned char)line[0]==0xef && (unsigned char)line[1]==0xbb && (unsigned char)line[2]==0xbf) line+=3;
  line=trim(line);
  if (!strcmp(line,BREEZE_THEME_HEADER)) return THEME_OK;
  const char prefix[]="# Breeze themes v";
  if (strncmp(line,prefix,sizeof(prefix)-1)) return THEME_INVALID;
  line+=sizeof(prefix)-1;
  if (!*line) return THEME_INVALID;
  for (;*line;++line) if (*line<'0' || *line>'9') return THEME_INVALID;
  return THEME_VERSION;
}
typedef struct {
  breeze_theme_t *out;
  char *name;
  bool palette, first, settings_seen, active_seen, found;
  breeze_theme_page_t *list;
  unsigned skip;
  unsigned section; // 0=other, 1=settings, 2=selected palette
  breeze_theme_result_t result;
} parser_t;
static void parse_line(parser_t *p,char *line) {
  if (p->first) {p->first=false; p->result=check_header(line); return;}
  if (p->result!=THEME_OK) return;
  char *s=trim(line);
  if (!*s || *s=='#' || *s==';') return;
  if (*s=='[') {
    size_t n=strlen(s);
    if (n<3 || s[n-1]!=']') {p->result=THEME_INVALID; return;}
    s[n-1]=0; ++s;
    p->section=0;
    if (!strcmp(s,"settings")) {
      if (p->settings_seen) {p->result=THEME_INVALID; return;}
      p->settings_seen=true; p->section=1;
    } else if (!valid_name(s)) p->result=THEME_INVALID;
    else if (p->list) {
      unsigned i=p->list->total++;
      if (i>=p->skip && i-p->skip<BREEZE_THEME_PAGE) strcpy(p->list->names[i-p->skip],s);
    } else if (p->palette && !strcmp(s,p->name)) {
      if (p->found) {p->result=THEME_INVALID; return;}
      p->found=true; p->section=2;
    }
    return;
  }
  char *eq=strchr(s,'=');
  if (!eq) {p->result=THEME_INVALID; return;}
  *eq=0; char *key=trim(s), *value=trim(eq+1);
  if (!*key) {p->result=THEME_INVALID; return;}
  if (p->section==1 && equal_key(key,"active") && !p->palette) {
    if (p->active_seen || !valid_name(value)) {p->result=THEME_INVALID; return;}
    p->active_seen=true; strcpy(p->name,value);
  } else if (p->section==2 && !set_field(p->out,key,value)) p->result=THEME_INVALID;
}
static breeze_theme_result_t parse_pass(parser_t *p,breeze_theme_read_fn read,void *ctx,char *chunk) {
  char line[BREEZE_THEME_LINE];
  unsigned len=0,total=0; bool overflow=false;
  p->first=true; p->result=THEME_OK;
  for (;;) {
    int n=read(ctx,chunk,BREEZE_THEME_CHUNK);
    if (n<0 || n>(int)BREEZE_THEME_CHUNK) return THEME_IO;
    if (!n) break;
    total+=(unsigned)n;
    if (total>BREEZE_THEME_MAX_FILE) return THEME_INVALID;
    for (int i=0;i<n;++i) {
      char c=chunk[i];
      if (c=='\n') {
        if (!overflow) {line[len]=0; parse_line(p,line);}
        else if (p->result!=THEME_VERSION) {p->first=false;p->result=THEME_INVALID;}
        len=0;overflow=false;
      } else if (!c || len>=sizeof(line)-1) overflow=true;
      else if (!overflow) line[len++]=c;
    }
  }
  if (overflow) {if (p->result!=THEME_VERSION) p->result=THEME_INVALID;}
  else if (len) {line[len]=0;parse_line(p,line);}
  if (p->first) return THEME_INVALID;
  return p->result;
}
breeze_theme_result_t breeze_theme_read(breeze_theme_read_fn read,breeze_theme_rewind_fn rewind,
    void *ctx,char chunk[BREEZE_THEME_CHUNK],breeze_theme_t *out,char name[BREEZE_THEME_NAME]) {
  breeze_theme_reset(out,name);
  parser_t p={.out=out,.name=name};
  breeze_theme_result_t result=parse_pass(&p,read,ctx,chunk);
  if (result==THEME_OK) {
    if (!rewind(ctx)) result=THEME_IO;
    else {
      p=(parser_t){.out=out,.name=name,.palette=true};
      result=parse_pass(&p,read,ctx,chunk);
      if (result==THEME_OK && !p.found) result=THEME_NOT_FOUND;
      // A file that changes between passes is not eligible for replacement.
      if (result==THEME_VERSION) result=THEME_INVALID;
    }
  }
  if (result!=THEME_OK) breeze_theme_reset(out,name);
  return result;
}

breeze_theme_result_t breeze_theme_list(breeze_theme_read_fn read,void *ctx,char chunk[BREEZE_THEME_CHUNK],
    unsigned page,breeze_theme_page_t *out) {
  char name[BREEZE_THEME_NAME]="Breeze";
  memset(out,0,sizeof(*out));
  if (page>BREEZE_THEME_MAX_FILE/BREEZE_THEME_PAGE) return THEME_INVALID;
  parser_t p={.name=name,.list=out,.skip=page*BREEZE_THEME_PAGE};
  breeze_theme_result_t r=parse_pass(&p,read,ctx,chunk);
  if (r!=THEME_OK) memset(out,0,sizeof(*out));
  return r;
}
breeze_theme_result_t breeze_theme_read_named(breeze_theme_read_fn read,breeze_theme_rewind_fn rewind,
    void *ctx,char chunk[BREEZE_THEME_CHUNK],breeze_theme_t *out,const char *selected) {
  char name[BREEZE_THEME_NAME]="Breeze";
  *out=defaults;
  if (!valid_name(selected)) return THEME_INVALID;
  parser_t p={.out=out,.name=name};
  breeze_theme_result_t r=parse_pass(&p,read,ctx,chunk);
  if (r==THEME_OK) {
    if (!rewind(ctx)) r=THEME_IO;
    else {
      strcpy(name,selected);
      p=(parser_t){.out=out,.name=name,.palette=true};
      r=parse_pass(&p,read,ctx,chunk);
      if (r==THEME_OK && !p.found) r=THEME_NOT_FOUND;
      if (r==THEME_VERSION) r=THEME_INVALID;
    }
  }
  if (r!=THEME_OK) *out=defaults;
  return r;
}
/* Copy the text without reserializing user palettes or comments. The first
 * pass validates the file and determines whether an active line exists. */
static bool write_active(breeze_theme_write_fn write,void *dst,const char *name) {
  return write(dst,"active=",7) && write(dst,name,strlen(name)) && write(dst,"\r\n",2);
}
bool breeze_theme_copy_active(breeze_theme_read_fn read,breeze_theme_rewind_fn rewind,void *ctx,
    char chunk[3*BREEZE_THEME_CHUNK],breeze_theme_write_fn write,void *dst,const char *selected) {
  if (!valid_name(selected)) return false;
  char name[BREEZE_THEME_NAME]="Breeze";
  parser_t p={.name=name};
  if (parse_pass(&p,read,ctx,chunk)!=THEME_OK || !rewind(ctx)) return false;
  bool has_active=p.active_seen, has_settings=p.settings_seen;
  bool settings=false, first=true, replaced=false;
  unsigned len=0,total=0;
  char *raw=chunk+BREEZE_THEME_CHUNK, *line=raw+BREEZE_THEME_LINE;
  for (;;) {
    int n=read(ctx,chunk,BREEZE_THEME_CHUNK);
    if (n<0 || n>(int)BREEZE_THEME_CHUNK) return false;
    total+=(unsigned)n;
    if (total>BREEZE_THEME_MAX_FILE) return false;
    for (int i=0;i<n || (!n && len);++i) {
      bool newline=i<n && chunk[i]=='\n';
      if (i<n && !newline) {
        if (!chunk[i] || len>=BREEZE_THEME_LINE-1) return false;
        raw[len++]=chunk[i]; continue;
      }
      memcpy(line,raw,len);line[len]=0;
      char *s=trim(line);
      bool replace=false, insert=false;
      if (first) {
        if (check_header(line)!=THEME_OK) return false;
        first=false;
      } else if (*s=='[') {
        settings=!strcmp(s,"[settings]");
        insert=settings && !has_active;
      } else if (settings && *s && *s!='#' && *s!=';') {
        char *eq=strchr(s,'=');
        if (!eq) return false;
        *eq=0; replace=equal_key(trim(s),"active");
      }
      if (replace) {
        if (replaced || !write_active(write,dst,selected)) return false;
        replaced=true;
      } else {
        if ((len && !write(dst,raw,len)) || (newline && !write(dst,"\n",1))) return false;
        if (insert) {
          if ((!newline && !write(dst,"\r\n",2)) || !write_active(write,dst,selected)) return false;
          replaced=true;
        }
      }
      len=0;
    }
    if (!n) break;
  }
  if (!has_settings) return write(dst,"\r\n[settings]\r\n",14) && write_active(write,dst,selected);
  return replaced;
}

bool breeze_theme_write_default(breeze_theme_write_fn write,void *ctx) {
  const char header[]=BREEZE_THEME_HEADER "\r\n\r\n[settings]\r\nactive=Breeze\r\n\r\n[Breeze]\r\n";
  if (!write(ctx,header,sizeof(header)-1)) return false;
  const char digits[]="0123456789ABCDEF";
  for (unsigned i=0;i<sizeof(fields)/sizeof(fields[0]);++i) {
    const theme_field_t *f=&fields[i];
    char line[40]; unsigned n=(unsigned)strlen(f->key);
    memcpy(line,f->key,n); line[n++]='=';line[n++]='#';
    const uint8_t rgb[]={f->r,f->g,f->b};
    for (unsigned j=0;j<3;++j) {line[n++]=digits[rgb[j]>>4];line[n++]=digits[rgb[j]&15];}
    line[n++]='\r';line[n++]='\n';
    if (!write(ctx,line,n)) return false;
  }
  const char opacity[]="overlay_opacity=70\r\n";
  return write(ctx,opacity,sizeof(opacity)-1);
}
