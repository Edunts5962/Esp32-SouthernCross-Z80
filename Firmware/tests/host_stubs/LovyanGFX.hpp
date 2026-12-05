#pragma once
#include "Arduino.h"
#define SPI2_HOST 2
#define TFT_BLACK 0x0000
#define TFT_WHITE 0xFFFF
#define TFT_YELLOW 0xFFE0
#define TFT_RED 0xF800
#define TFT_GREEN 0x07E0
#define TFT_BLUE 0x001F
namespace fonts {inline int Font0=0;}
namespace lgfx {
enum class textdatum_t {middle_center,top_left};
struct Bus_SPI {struct Config {int spi_host,spi_mode,freq_write,freq_read,pin_sclk,pin_mosi,pin_miso,pin_dc;}; Config config(){return{};}void config(Config){} };
struct Light_PWM {struct Config {int pin_bl,invert,freq,pwm_channel;};Config config(){return{};}void config(Config){} };
struct Panel_ILI9341 {struct Config {int pin_cs,pin_rst,panel_width,panel_height,memory_width,memory_height;bool invert,rgb_order;};Config config(){return{};}void config(Config){}void setBus(Bus_SPI*){}void setLight(Light_PWM*){} };
struct LGFX_Device {
    // Optional geometric audit. Not a real font or LCD pixel simulation.
    unsigned boundsErrors=0;
    int textSize=1; textdatum_t datum=textdatum_t::top_left;
    bool clipped=false;
    // Optional ordered drawing log for the host-only TFT preview.
    // Captures geometry, RGB565 and text placement, not hardware font pixels.
    FILE *capture=nullptr;
    uint16_t textInk=TFT_WHITE;
    void recordRect(const char *kind,int x,int y,int w,int h,int radius,uint16_t c){
        if(capture)std::fprintf(capture,"%s\t%d\t%d\t%d\t%d\t%d\t%u\n",kind,x,y,w,h,radius,unsigned(c));
    }
    void recordText(const char *s,int x,int y){
        if(!capture)return;
        std::fprintf(capture,"text\t%d\t%d\t%d\t%d\t%u\t",x,y,textSize,datum==textdatum_t::middle_center,unsigned(textInk));
        for(;*s;++s)std::fprintf(capture,"%02x",unsigned(static_cast<unsigned char>(*s)));
        std::fputc('\n',capture);
    }
    void checkBounds(int x,int y,int w,int h,const char *kind){
#ifdef SC_HOST_LAYOUT_AUDIT
        if(!clipped && (x<0||y<0||w<0||h<0||x+w>320||y+h>240)){
            ++boundsErrors;
            std::fprintf(stderr,"bounds %s (%d,%d %dx%d)\n",kind,x,y,w,h);
        }
#else
        (void)x;(void)y;(void)w;(void)h;(void)kind;
#endif
    }
    void checkText(const char *text,int x,int y){
#ifdef SC_HOST_LAYOUT_TEXT
        std::fprintf(stderr,"TEXT %s\n",text);
#endif
        int glyphs=0;
        for(;*text;++text)if((static_cast<unsigned char>(*text)&0xc0)!=0x80)++glyphs;
        int w=glyphs*6*textSize,h=8*textSize;
        if(datum==textdatum_t::middle_center){x-=w/2;y-=h/2;}
        checkBounds(x,y,w,h,"text");
    }
    unsigned fullClears=0, drawOps=0, rects=0, circles=0, roundedRects=0, textOps=0;
    int lastRectX=0,lastRectY=0,lastRectW=0,lastRectH=0;
    void resetDrawCounts(){fullClears=drawOps=rects=circles=roundedRects=textOps=0;}
    void setPanel(Panel_ILI9341*){}void init(){}void setRotation(int){}void setBrightness(int){}void fillScreen(uint16_t c){recordRect("rect",0,0,320,240,0,c);++fullClears;++drawOps;}template<class T> void setFont(const T*){}void setTextSize(int n){textSize=n;}void setTextColor(uint16_t c){textInk=c;}void setTextColor(uint16_t c,uint16_t){textInk=c;}void setClipRect(int x,int y,int w,int h){checkBounds(x,y,w,h,"clip");if(capture)std::fprintf(capture,"clip\t%d\t%d\t%d\t%d\n",x,y,w,h);clipped=true;}void clearClipRect(){if(capture)std::fputs("unclip\n",capture);clipped=false;}void setTextDatum(textdatum_t d){datum=d;}void setCursor(int,int){}void print(const char*){++textOps;++drawOps;}void drawString(const char*s,int x,int y){checkText(s,x,y);recordText(s,x,y);++textOps;++drawOps;}void drawLine(int x,int y,int x2,int y2,uint16_t c){if(capture)std::fprintf(capture,"line\t%d\t%d\t%d\t%d\t%u\n",x,y,x2,y2,unsigned(c));++drawOps;}void fillRoundRect(int x,int y,int w,int h,int radius,uint16_t c){recordRect("round",x,y,w,h,radius,c);checkBounds(x,y,w,h,"rounded rect");++roundedRects;++drawOps;}void fillCircle(int x,int y,int r,uint16_t){checkBounds(x-r,y-r,2*r+1,2*r+1,"circle");++circles;++drawOps;}void fillRect(int x,int y,int w,int h,uint16_t c){recordRect("rect",x,y,w,h,0,c);checkBounds(x,y,w,h,"rect");++rects;++drawOps;lastRectX=x;lastRectY=y;lastRectW=w;lastRectH=h;}void setSwapBytes(bool){}void pushImage(int x,int y,int w,int h,const uint16_t*){checkBounds(x,y,w,h,"image");++drawOps;}void startWrite(){}void endWrite(){} };
}
