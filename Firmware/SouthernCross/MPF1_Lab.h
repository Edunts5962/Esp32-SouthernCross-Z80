#pragma once
// MPF-I laboratoire Z80 : outils autonomes, sans appels Arduino.
#include <stdint.h>
#include <stddef.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <ctype.h>

static inline void labTrim(char *s){size_t n=strlen(s);while(n && (unsigned char)s[n-1]<=32)s[--n]=0;size_t i=0;while(s[i] && (unsigned char)s[i]<=32)i++;if(i)memmove(s,s+i,strlen(s+i)+1);}
static inline void labUpper(char*s){for(;*s;s++)*s=(char)toupper((unsigned char)*s);}
static inline bool labNumber(const char*src,int32_t &v){
 char tmp[40];snprintf(tmp,sizeof(tmp),"%s",src);labTrim(tmp);if(!tmp[0])return false;
 bool neg=false;char *p=tmp;if(*p=='-'){neg=true;p++;}else if(*p=='+')p++;
 int base=10;size_t n=strlen(p);
 if(*p=='$'){base=16;p++;}else if(p[0]=='0' && p[1]=='X'){base=16;p+=2;}
 else if(n>1 && (p[n-1]=='H')){base=16;p[n-1]=0;}
 if(!*p)return false;char*end=nullptr;long val=strtol(p,&end,base);
 if(!end||*end||end==p||val<0||val>65535)return false;v=neg?-val:val;return true;
}

#include "MPF1_OpcodeTables.h"
#include "MPF1_OpcodeInfo.h"
struct LabLabel {char name[24];int32_t value;};
struct LabAsmResult {bool ok;uint16_t address;uint16_t length;uint8_t bytes[2048];uint16_t errorLine;char error[100];};
static inline bool labSymbol(const char*s){if(!isalpha((unsigned char)*s)&&*s!='_')return false;for(;*s;s++)if(!isalnum((unsigned char)*s)&&*s!='_')return false;return true;}
static inline bool labReserved(const char*s){const char*names[]={"A","B","C","D","E","F","H","L","I","R","AF","BC","DE","HL","SP","IX","IY","IXH","IXL","IYH","IYL","NZ","Z","NC","PO","PE","P","M"};for(auto n:names)if(!strcmp(s,n))return true;return false;}
static inline bool labOperand(const char*text,const LabLabel*labels,int count,int pass,int32_t&v){
 if(labNumber(text,v))return true;
 for(int i=0;i<count;i++)if(!strcmp(labels[i].name,text)){v=labels[i].value;return true;}
 if(pass==0&&labSymbol(text)&&!labReserved(text)){v=0;return true;}return false;
}
static inline void labCompact(const char* s, char* out, size_t cap) {
    size_t n = 0;
    bool pending = false;
    while (*s && n + 1 < cap) {
        unsigned char c = *s++;
        if (isspace(c)) { pending = n != 0; continue; }
        if (pending && n && out[n-1] != ',' && c != ',' && n+2 < cap) out[n++] = ' ';
        pending = false;
        out[n++] = toupper(c);
    }
    out[n] = 0;
}
static inline bool labMatch(const char*pat,const char*text,const LabLabel*labels,int count,int pass,uint16_t pc,int prefix,uint8_t*args,int &n){
 n=0;
 while(*pat){char c=*pat++;
  if(c=='@'||c=='%'||c=='~'||c=='^'){
   char val[44];int k=0;char delim=*pat;while(delim==' '){++pat;delim=*pat;}
   while(*text&&(!delim||*text!=delim)){if(k>=43)return false;val[k++]=*text++;}val[k]=0;
   int32_t v;if(!k||!labOperand(val,labels,count,pass,v))return false;
   if(c=='^'){if(val[0]!='+'&&val[0]!='-')return false;if(v< -128||v>127)return false;}
   else if(c=='~'){if(v<0||v>65535)return false;v=(int32_t)(int16_t)(uint16_t)(v-(pc+prefix+1));if(pass&& (v< -128||v>127))return false;}
   else if(c=='@'){if(v< -128||v>255)return false;}
   else if(v< -32768||v>65535)return false;
   args[n++]=(uint8_t)v;if(c=='%')args[n++]=(uint8_t)(v>>8);
  }else {if(!*text||*text!=c)return false;text++;}
 }
 return !*text;
}
static inline int labEncode(const char*line,uint16_t pc,const LabLabel*labels,int count,int pass,uint8_t*out){
 char text[160];
 // Accept historical sources using JR NZ label (without a comma).
 char normalized[160];snprintf(normalized,sizeof(normalized),"%s",line);if(!strncmp(normalized,"JR ",3)){char*q=normalized+3;while(*q==' ')q++;char*e=q;while(*e&&*e!=' '&&*e!='\t'&&*e!=',')e++;if((*e==' '||*e=='\t')&&((e-q==2&&(!strncmp(q,"NZ",2)||!strncmp(q,"NC",2)))||(e-q==1&&(*q=='Z'||*q=='C')))){char*after=e;while(isspace((unsigned char)*after))after++;if(*after&&*after!=',')*e=',';}}
 labCompact(normalized,text,sizeof(text));
 for(int f=0;f<7;f++)for(int o=0;o<256;o++){
  const char*p=labPatterns[f][o];if(!p)continue;
  if(f>=5&&(o>>6)==1&&(o&7)!=6)continue; // canonical BIT indexed
  if(f==2&&labUndoc[f][o]&&o!=0x70&&o!=0x71)continue;
  uint8_t a[4];int n;int prefix=f==0?1:2;
  if(!labMatch(p,text,labels,count,pass,pc,prefix,a,n))continue;
  int len=0;if(f==1)out[len++]=0xCB;else if(f==2)out[len++]=0xED;else if(f==3||f==5)out[len++]=0xDD;else if(f==4||f==6)out[len++]=0xFD;
  if(f>=5){out[len++]=0xCB;out[len++]=a[0];out[len++]=o;return len;}
  out[len++]=o;for(int k=0;k<n;k++)out[len++]=a[k];return len;
 }
 return 0;
}
// Shared parser: origin-only mode validates the preamble but leaves invalid
// instructions editable. Optional map records only instruction/data starts.
static inline bool labAssemble(const char*source,LabAsmResult &out,
                               uint16_t *lineMap=nullptr, size_t *orgStart=nullptr,
                               size_t *orgEnd=nullptr){
 const bool preamble=orgStart&&orgEnd;
 if(lineMap)memset(lineMap,0,2048*sizeof(uint16_t));
 if(preamble)*orgStart=*orgEnd=0;
 const char *original=source;
 if((uint8_t)source[0]==0xEF&&(uint8_t)source[1]==0xBB&&(uint8_t)source[2]==0xBF)source+=3;
 memset(&out,0,sizeof(out));out.address=0x2100;LabLabel labels[64];int count=0;uint16_t lineNum=0;
 auto fail=[&](const char*why){out.errorLine=lineNum;snprintf(out.error,sizeof(out.error),"%s",why);return false;};
 for(int pass=0;pass<2;pass++){
  uint32_t pc=0x2100;bool began=false;lineNum=0;const char*line=source;
  while(*line){const char *lineStart=line;lineNum++;char s[160];size_t z=0;bool commentLine=false;while(*line&&*line!='\n'&&*line!='\r'){if(*line==';')commentLine=true;if(!commentLine){if(z>=sizeof(s)-1)return fail("Line too long");s[z++]=*line;}line++;}if(*line=='\r')line++;if(*line=='\n')line++;s[z]=0;
   char*comment=strchr(s,';');if(comment)*comment=0;labTrim(s);labUpper(s);if(!*s)continue;
   // Normalize tabs before recognizing EQU, consistent with instruction whitespace.
   for(char *t=s;*t;++t)if(*t=='\t')*t=' ';
   char*colon=strchr(s,':');char*eq=strstr(s," EQU ");char name[24]={};
   if(preamble&&colon){out.address=pc;return true;} // do not move ORG across a location label
   if(colon||eq){char*end=colon?colon:eq;*end=0;labTrim(s);if(strlen(s)>=sizeof(name)||!labSymbol(s)||labReserved(s))return fail("Invalid label");strcpy(name,s);
    int32_t value=pc;if(eq&&!colon){char*e=eq+5;labTrim(e);if(pass==0&&!labOperand(e,labels,count,1,value))return fail("EQU requires a defined value");}
    if(pass==0){if(count>=64)return fail("Too many labels");for(int i=0;i<count;i++)if(!strcmp(labels[i].name,name))return fail("Duplicate label");strcpy(labels[count].name,name);labels[count++].value=value;}
    if(eq&&!colon)continue;memmove(s,colon+1,strlen(colon+1)+1);labTrim(s);if(!*s)continue;
   }
   char*space=s;while(*space&&!isspace((unsigned char)*space))space++;char op[16];size_t oplen=space-s;if(oplen>=sizeof(op))return fail("Invalid mnemonic");memcpy(op,s,oplen);op[oplen]=0;while(isspace((unsigned char)*space))space++;
   if(!strcmp(op,"ORG")){int32_t v;if(!labOperand(space,labels,count,1,v)||v<0x2000||v>=0x4000)return fail("ORG outside RAM 2000-3FFF");if(began&&v!=(int32_t)pc)return fail("Non-contiguous ORG");pc=v;
    if(preamble){out.address=v;*orgStart=lineStart-original;*orgEnd=line-original;return true;}
    continue;}
   if(preamble){out.address=pc;return true;}
   uint8_t data[160];int len=0;
   bool word=!strcmp(op,"DW")||!strcmp(op,"DEFW");if(word||!strcmp(op,"DB")||!strcmp(op,"DEFB")){
    char*q=space;while(true){char*comma=strchr(q,',');if(comma)*comma=0;labTrim(q);int32_t v;if(!labOperand(q,labels,count,pass,v)||v<(word?-32768:-128)||v>(word?65535:255))return fail("Invalid data value");if(len+(word?2:1)>(int)sizeof(data))return fail("Too much data on line");data[len++]=v;if(word)data[len++]=v>>8;if(!comma)break;q=comma+1;}
   }else len=labEncode(s,(uint16_t)pc,labels,count,pass,data);
   if(!len){
    bool known=false;
    for(int f=0;f<7&&!known;++f)for(int o=0;o<256;++o){const char *pattern=labPatterns[f][o];if(pattern&&!strncmp(pattern,op,oplen)&&(pattern[oplen]==' '||pattern[oplen]==0)){known=true;break;}}
    if(!known)return fail("Unknown mnemonic");
    int balance=0;bool unmatched=false;
    for(const char *q=space;*q;++q){if(*q=='(')++balance;else if(*q==')'&&--balance<0){unmatched=true;break;}}
    if(balance||unmatched)return fail("Unbalanced parentheses");
    return fail("Unsupported operand or out of range");
   }
   if(!began){out.address=pc;began=true;}if(pc<0x2000||pc+len>0x4000||pc<out.address)return fail("Code outside RAM 2000-3FFF");
   if(pc+len-out.address>sizeof(out.bytes))return fail("Program exceeds 2048 bytes");
   if(pass){if(lineMap)lineMap[pc-out.address]=lineNum;memcpy(out.bytes+pc-out.address,data,len);out.length=pc+len-out.address;}pc+=len;
  }
 }
 if(preamble){out.address=0x2100;return true;}
 if(!out.length)return fail("Empty program");out.ok=true;return true;
}
// Six accessible bytes required (caller supplies a snapshot). Bound prefix chains to six bytes.
static inline uint8_t labDisasm(const uint8_t*m,uint16_t pc,char*out,size_t cap){
 int pos=0,idx=0,f=0;while(pos<4&&(m[pos]==0xDD||m[pos]==0xFD)){idx=m[pos++]==0xDD?3:4;}
 if(pos>=4){snprintf(out,cap,"DB %02Xh",m[0]);return 1;}
 uint8_t op=m[pos++];int8_t disp=0;
 if(op==0xCB){if(pos+(idx?2:1)>6){snprintf(out,cap,"DB %02Xh",m[0]);return 1;}if(idx){f=idx+2;disp=(int8_t)m[pos++];}else f=1;op=m[pos++];}
 else if(op==0xED){f=2;op=m[pos++];}
 else if(idx&&labPatterns[idx][op])f=idx;
 const char*p=labPatterns[f][op];if(!p){snprintf(out,cap,"DB EDh,%02Xh",op);return pos;}
 char txt[80];size_t n=0;bool tooLong=false;
 while(*p&&n<sizeof(txt)-1){char c=*p++;char b[24]={};int need=c=='%'?2:(c=='@'||c=='~'||(c=='^'&&f<5)?1:0);if(pos+need>6){tooLong=true;break;}
  if(c=='@'){snprintf(b,sizeof(b),"%02Xh",m[pos++]);}
  else if(c=='%'){unsigned v=m[pos]|(m[pos+1]<<8);pos+=2;snprintf(b,sizeof(b),"%04Xh",v);}
  else if(c=='~'){int8_t d=(int8_t)m[pos++];snprintf(b,sizeof(b),"%04Xh",(uint16_t)(pc+pos+d));}
  else if(c=='^'){int v=f>=5?disp:(int8_t)m[pos++];snprintf(b,sizeof(b),"%c%02Xh",v<0?'-':'+',v<0?-v:v);}
  else{txt[n++]=c;continue;}
  for(size_t i=0;b[i]&&n<sizeof(txt)-1;i++)txt[n++]=b[i];
 }
 if(tooLong){snprintf(out,cap,"DB %02Xh",m[0]);return 1;}txt[n]=0;
 snprintf(out,cap,"%s%s",txt,(labUndoc[f][op]||(idx&&f==0)||(idx&&f==2))?" ;U":"");return pos;
}

static inline const LabOpInfo* labInfo(const uint8_t*m){int p=0,idx=0,f=0;while(p<4&&(m[p]==0xdd||m[p]==0xfd))idx=m[p++]==0xdd?3:4;if(p>=4)return nullptr;uint8_t op=m[p++];if(op==0xcb){if(idx){if(p+2>6)return nullptr;f=idx+2;p++;}else f=1;op=m[p++];}else if(op==0xed){f=2;op=m[p++];}else if(idx)f=idx;return &labOpInfo[f][op];}
