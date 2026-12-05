#define SC_TEST_NO_LEGACY_SNAPSHOT 1
#include "Studio.cpp"
#include <cassert>
#include <string>
int main(){
    lockCPU=xSemaphoreCreateMutex();touchOK=sdOK=true;
#if SC_WIFI_ENABLED
    webBegin();go(LAB_ASM);
    char src[6000]="ORG 2100h\nLD A,05h\n; quote \" slash \\ tab\t\n";
    for(int i=0;i<70;++i)strcat(src,"; Source commentary for measuring repeated ASM transfers\n");
    strcat(src,"HALT\n");
    assert(importEditableSource(src,strlen(src),"latency.asm"));
    assert(web.request("/state",HTTP_GET)==200);
    const std::string full=web.body;
    assert(full.find("\"asmSource\":")!=std::string::npos);
    assert(full.find("quote \\\" slash \\\\")!=std::string::npos);
    assert(web.responseHeaders.count("X-SC-Build-Us")&&web.responseHeaders.count("X-SC-State-Bytes"));
    assert(std::stoul(web.responseHeaders["X-SC-State-Bytes"])==full.size());
    web.requestHeaders["X-SC-ASM-Stamp"]=std::to_string(tftSourceStamp());
    assert(web.request("/state",HTTP_GET)==200);
    const auto reduced=web.body;
    assert(reduced.find("\"asmSourceUnchanged\":true")!=std::string::npos);
    assert(reduced.find("\"asmSource\":")==std::string::npos);
    assert(reduced.size()<full.size());
    char changed[]="ORG 2100h\nLD A,06h\nHALT\n";
    assert(importEditableSource(changed,strlen(changed),"latency.asm"));
    assert(web.request("/state",HTTP_GET)==200&&web.body.find("\"asmSource\":")!=std::string::npos);
    web.requestHeaders.erase("X-SC-ASM-Stamp");
    for(int i=0;i<60;++i){assert(web.request("/state",HTTP_GET)==200);assert(web.body.front()=='{'&&web.body.back()=='}');}
    web.requestHeaders["Accept-Encoding"]="gzip";assert(web.request("/",HTTP_GET)==200);
    auto tag=web.responseHeaders["ETag"];assert(tag.find("sc-public")!=std::string::npos);web.requestHeaders["If-None-Match"]=tag;
    assert(web.request("/",HTTP_GET)==304);
    printf("PASS full=%zu B reduced=%zu B, source change, JSON escaping, 60 polls, timing headers and versioned cache\n",full.size(),reduced.size());
#else
    puts("PASS no Wi-Fi build");
#endif
}
