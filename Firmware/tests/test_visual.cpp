#define SC_TEST_NO_LEGACY_SNAPSHOT 1
#include "Studio.cpp"
#include <cassert>
#include <string>
int main(){
    lockCPU=xSemaphoreCreateMutex();touchOK=sdOK=true;
    for(int bits=0;bits<256;++bits){
        lcd.boundsErrors=0;
        for(int i=0;i<6;++i)drawDigit(i,bits);
        View v{};for(auto &d:v.digits)d=bits;homeDigits(v);
        irqDigit(5,5,bits);breakoutDigit(2,bits);
        assert(lcd.boundsErrors==0);
    }
    LabAsmResult a{};
    assert(!labAssemble("ORG 2100h\nLD A,81h\nRLCA\nLD (21F0h),AFG\nHALT\n",a));assert(a.errorLine==4);
    assert(!labAssemble("ORG 2100h\nLDDX A\n",a));assert(strstr(a.error,"Unknown mnemonic"));
    assert(!labAssemble("ORG 2100h\nLD (2100h,A\n",a));assert(strstr(a.error,"Unbalanced parentheses"));
    assert(labAssemble("ORG 2100h\nLD A,81h\nRLCA\nLD (21F0h),A\nHALT\n",a));assert(a.length==7);
#if SC_WIFI_ENABLED
    webBegin();
    web.requestHeaders["Accept-Encoding"]="gzip";assert(web.request("/",HTTP_GET)==200);
    auto tag=web.responseHeaders["ETag"];assert(!tag.empty());web.requestHeaders["If-None-Match"]=tag;
    assert(web.request("/",HTTP_GET)==304&&web.body.empty());
    web.requestHeaders["Accept-Encoding"]="";assert(web.request("/",HTTP_GET)==200);
    for(unsigned i=0;i<15;++i){assert(web.request("/thumb173",HTTP_GET,{{"id",std::to_string(i)}})==200);assert(web.body.size()==scWebThumbs[i].length);assert(web.body.size()<scWebPhotos[i].length);assert(!memcmp(web.body.data(),scWebThumbs[i].data,web.body.size()));}
    assert(web.request("/thumb173",HTTP_GET,{{"id","15"}})==404);
    go(EXT_HUB);assert(web.request("/state",HTTP_GET)==200);assert(web.body.front()=='{'&&web.body.back()=='}');
#endif
    puts("PASS all 256 digit masks (TFT bounds), ASM diagnostics, thumbnails and conditional HTML cache");
}
