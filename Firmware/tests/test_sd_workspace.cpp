#include "Studio.cpp"
#include <cassert>
#include <string>
static const std::string root="/SouthernCross/PROGRAMS";
static void put(const std::string& path,const std::string& bytes){SD_MMC.files[path]={bytes.begin(),bytes.end()};}
int main(){
    lockCPU=xSemaphoreCreateMutex();touchOK=sdOK=true;allocateSourceEditor();
    SD_MMC.mkdir(root.c_str());SD_MMC.mkdir((root+"/A").c_str());SD_MMC.mkdir((root+"/B").c_str());
    put(root+"/A/TEST.bin","abc");put(root+"/B/TEST.bin","xyz");put(root+"/A/TEST.asm","ORG 2100H\nHALT\n");put(root+"/A/TEST.hex",":00000001FF\n");put(root+"/A/Readme.txt","Read me");
    go(FILES);chooseFileFormat(2);takeCPU();machine.cpu.pc=0x2345;machine.cpu.sp=0x3E00;machine.hw.write(0x2100,0xA5);running=false;giveCPU();
    for(int lang=0;lang<2;++lang){english=lang;lcd.boundsErrors=0;View v{};captureView(v);render(v);assert(lcd.boundsErrors==0);}
#if SC_WIFI_ENABLED
    webBegin();
    assert(web.request("/state",HTTP_GET)==200);
    assert(web.body.find("programTitles")!=std::string::npos);
    assert(web.request("/asmexample",HTTP_GET,{{"index","0"}})==200);
    const auto source=web.body;assert(source.find("ORG 2100h")!=std::string::npos);
    assert(web.request("/asmexample",HTTP_GET,{{"index","999"}})==400);
    assert(page==FILES&&machine.cpu.pc==0x2345&&machine.cpu.sp==0x3E00&&machine.hw.read(0x2100)==0xA5);
    go(EXT_HUB);assert(web.request("/state",HTTP_GET)==200);
    assert(web.request("/photo169",HTTP_GET,{{"id","4"}})==200);
    go(EXT_CATALOG);assert(web.request("/state",HTTP_GET)==200);
    go(FILES);
    for(auto kind:{"asm","bin","hex","txt"}){
        assert(web.request("/sdlist",HTTP_GET,{{"dir",root+"/A"},{"q",""},{"kind",kind},{"offset","0"}})==200);
        assert(web.body.find(std::string(".")+kind+"\"")!=std::string::npos);
        for(auto other:{"asm","bin","hex","txt"})if(std::string(kind)!=other)assert(web.body.find(std::string(".")+other+"\"")==std::string::npos);
    }
    assert(web.request("/sdinspect",HTTP_POST,{{"path",root+"/../ROM/X.bin"}})==400);
    assert(web.request("/sdinspect",HTTP_POST,{{"path",root+"/A/TEST.asm"}})==400);
    assert(web.request("/sdinspect",HTTP_POST,{{"path",root+"/B/TEST.bin"}})==200);
    assert(fileDetails&&!asmFiles&&!hexFiles&&std::string(filePath)==root+"/B/TEST.bin");
    assert(web.request("/state",HTTP_GET)==200);
    assert(web.request("/sdprepare",HTTP_POST,{{"revision",std::to_string(fileIndexRevision)},{"index",std::to_string(fileSelection)},{"back","1"}})==200&&!fileDetails);
    assert(web.request("/sdinspect",HTTP_POST,{{"path",root+"/A/TEST.hex"}})==200&&hexFiles&&fileDetails);
    fileDetails=false;
    assert(web.request("/sdinspect",HTTP_POST,{{"path",root+"/A/absent.bin"}})==409);
    assert(web.request("/sdopen",HTTP_POST,{{"path",root+"/A/TEST.asm"},{"page","12"},{"stamp",std::to_string(tftSourceStamp())},{"confirm","1"}})==200);
    assert(web.request("/state",HTTP_GET)==200);
#endif
    assert(machine.cpu.pc==0x2345&&machine.cpu.sp==0x3E00&&!running&&machine.hw.read(0x2100)==0xA5);
    puts("PASS SD filters, exact BIN/HEX path preparation, no writes, TFT bounds FR/EN");
}
