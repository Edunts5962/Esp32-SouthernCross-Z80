#pragma once
// Runs on the loop task, never while holding the CPU mutex.
#include "SDProtectedPrograms.h"
static constexpr char sdProgramRoot[]="/SouthernCross/PROGRAMS";
static constexpr size_t sdWebLimit=16384;
static bool protectedProgram(const char *path){
    return linkedSourceProtected(path);
}
static bool sdWebReady(){
    takeCPU();const bool transfer=machine.hw.advanced.transfer;giveCPU();
    if(!sdOK||transfer||sdTransactionPending()){
        web.send(409,"text/plain",tr("SD indisponible, transfert CF ou journal actif","SD unavailable, CF transfer or journal active"));return false;
    }
    return true;
}
static bool sdWebAction(){return authorized()&&web.header("X-SC-Action")=="1";}
static bool sdWebGuard(){
    if(!sdWebAction()){web.send(403,"text/plain","Refused");return false;}
    return sdWebReady();
}
static uint32_t tftSourceStamp(){
    uint32_t h=sdHash(reinterpret_cast<const uint8_t*>(labSource),strlen(labSource));
    h=sdHash(reinterpret_cast<const uint8_t*>(sourceName),strlen(sourceName),h);
    h=sdHash(reinterpret_cast<const uint8_t*>(sourceSDPath),strlen(sourceSDPath),h);
    h=sdHash(reinterpret_cast<const uint8_t*>(&labAsmPC),sizeof(labAsmPC),h);
    if(sourceSDPath[0]&&sourceDiskKnown){
        h=sdHash(reinterpret_cast<const uint8_t*>(&sourceDiskLength),sizeof(sourceDiskLength),h);
        h=sdHash(reinterpret_cast<const uint8_t*>(&sourceDiskHash),sizeof(sourceDiskHash),h);
    }
    return h;
}
static bool tftSourceDirty(){
    return labSource[0]&&(!sourceSDPath[0]||sourceSDOrigin!=labAsmPC||sourceSDHash!=sdHash(reinterpret_cast<const uint8_t*>(labSource),strlen(labSource)));
}
static bool sdWebSideClear(const char *path){
    if(!readableSDPath(path))return false;
    char side[128];snprintf(side,sizeof(side),"%s.tmp",path);
    return !SD_MMC.exists(side);
}
static bool sdWebParent(const char *path){
    char parent[112];snprintf(parent,sizeof(parent),"%s",path);
    char *slash=strrchr(parent,'/');if(!slash)return false;*slash=0;
    File dir=SD_MMC.open(parent,FILE_READ);bool ok=dir&&dir.isDirectory();if(dir)dir.close();return ok;
}
static bool sdWebRead(const char *path,uint8_t *data,size_t capacity,size_t &n){
    if(!managedProgramPath(path)||!readableSDPath(path))return false;
    File f=SD_MMC.open(path,FILE_READ);
    bool ok=f&&!f.isDirectory()&&f.size()<=capacity;
    n=ok?f.size():0;
    if(ok)ok=f.read(data,n)==n&&f.size()==n;
    if(f)f.close();return ok;
}
static void webSDList(){
    if(!authorized()||!sdWebReady())return;
    String dir=web.arg("dir"),query=web.arg("q"),kind=web.arg("kind");uint32_t offset=0;
    if(!managedProgramPath(dir.c_str(),true)||query.length()>63||!webUnsigned(web.arg("offset").c_str(),100000,offset)){web.send(400,"text/plain","Invalid folder / filter");return;}
    File folder=SD_MMC.open(dir.c_str(),FILE_READ);
    if(!folder||!folder.isDirectory()){if(folder)folder.close();web.send(404,"text/plain",tr("Dossier absent","Folder not found"));return;}
    constexpr size_t cap=20000;auto out=makeScratch<char>(cap);
    if(!out){folder.close();web.send(503,"text/plain","RAM");return;}
    size_t pos=0;auto add=[&](const char *fmt,auto... args){if(pos<cap)pos+=snprintf(out.get()+pos,cap-pos,fmt,args...);};
    add("{\"dir\":\"%s\",\"total\":%llu,\"used\":%llu,\"rows\":[",dir.c_str(),(unsigned long long)SD_MMC.totalBytes(),(unsigned long long)SD_MMC.usedBytes());
    unsigned skipped=0,count=0,hidden=0;bool more=false;
    for(File f=folder.openNextFile();f;f=folder.openNextFile()){
        const char *leaf=strrchr(f.name(),'/');leaf=leaf?leaf+1:f.name();
        char path[112];int len=snprintf(path,sizeof(path),"%s/%s",dir.c_str(),leaf);
        bool isDir=f.isDirectory();size_t size=f.size();f.close();
        if(len<=0||len>=int(sizeof(path))||!managedProgramPath(path,isDir)){++hidden;continue;}
        leaf=strrchr(path,'/')+1;
        if(!isDir){
            const char *ext=strrchr(leaf,'.');
            if((kind=="asm"&&strcasecmp(ext,".asm"))||(kind=="bin"&&strcasecmp(ext,".bin"))||
               (kind=="hex"&&strcasecmp(ext,".hex"))||(kind=="txt"&&strcasecmp(ext,".txt")))continue;
        }
        if(query.length()){
            bool found=false;for(const char *p=leaf;*p;++p)if(!strncasecmp(p,query.c_str(),query.length())){found=true;break;}
            if(!found&&!isDir)continue;
        }
        if(skipped<offset){++skipped;continue;}
        if(count==50){more=true;break;}
        add("%s{\"path\":\"%s\",\"name\":\"%s\",\"dir\":%s,\"size\":%lu,\"protected\":%s}",count?",":"",path,leaf,isDir?"true":"false",(unsigned long)size,!isDir&&protectedProgram(path)?"true":"false");++count;
    }
    folder.close();add("],\"next\":%ld,\"hidden\":%u}",more?long(offset+count):-1L,hidden);
    if(pos>=cap){web.send(500,"text/plain","List too large");return;}
    web.sendHeader("Cache-Control","no-store");web.send(200,"application/json",out.get());
}
static void webSDOpen(){
    if(!sdWebGuard())return;
    uint32_t stamp,expected;
    if(!webUnsigned(web.arg("page").c_str(),IRQ_LAB,expected)||expected!=unsigned(page)||(page!=FILES&&page!=LAB_ASM&&page!=IRQ_LAB)||guideActive||academyActive||labAsmLine[0]||labEdit||drawerOpen||physicalTouchHeld||fileFilterEdit||(page==LAB_ASM&&!asmSourceScreen())){web.send(409,"text/plain",tr("Terminer la saisie TFT ou ouvrir les fichiers SD","Finish TFT editing or open SD files"));return;}
    if(!webUnsigned(web.arg("stamp").c_str(),UINT32_MAX,stamp)||stamp!=tftSourceStamp()){web.send(409,"text/plain",tr("Source TFT modifiee : recommencer","TFT source changed: retry"));return;}
    if(tftSourceDirty()&&web.arg("confirm")!="1"){web.send(409,"text/plain",tr("Confirmer remplacement du brouillon TFT","Confirm replacement of TFT draft"));return;}
    if(running&&web.arg("stop")!="1"){web.send(409,"text/plain",tr("Confirmer arret Z80 avant ouverture ASM","Confirm stopping Z80 before opening ASM"));return;}
    String path=web.arg("path");const char *p=path.c_str();
    if(!managedProgramPath(p)||strcasecmp(strrchr(p,'.'),".asm")){web.send(400,"text/plain","Invalid ASM path");return;}
    if(web.hasArg("index")){
        uint32_t rev,index;
        if(page!=FILES||!asmFiles||!webUnsigned(web.arg("revision").c_str(),UINT32_MAX,rev)||rev!=fileIndexRevision||!webUnsigned(web.arg("index").c_str(),UINT32_MAX,index)||index!=uint32_t(fileSelection)||strcmp(p,filePath)){web.send(409,"text/plain","File selection changed");return;}
    }
    allocateSourceEditor();auto raw=makeScratch<uint8_t>(sourceScratchCapacity);
    size_t n=0;if(!raw||!sdWebRead(p,raw.get(),sourceScratchCapacity-1,n)||!n||memchr(raw.get(),0,n)){web.send(400,"text/plain",tr("Lecture ASM impossible / taille","Cannot read ASM / size"));return;}
    raw[n]=0;
    // Use the very same importer as physical TFT SD opening. No CPU writes.
    if(!openWorkshopSource(p)){web.send(400,"text/plain",sourceImportError);return;}
    go(LAB_ASM);labSourceView=true;labSourceFiles=asmBrowse=exampleBrowse=labLineMenu=labSourcePreview=false;labSelected=-1;
    labStatus(tr("Source SD ouverte - RAM intacte","SD source opened - RAM unchanged"));
    char stampText[16];snprintf(stampText,sizeof(stampText),"%lu",(unsigned long)tftSourceStamp());
    web.sendHeader("X-SC-Source-Stamp",stampText);
    char revision[64];snprintf(revision,sizeof(revision),"EXISTS:%lu:%lu",(unsigned long)sourceDiskLength,(unsigned long)sourceDiskHash);
    web.sendHeader("X-SC-SD-Revision",revision);
    web.send(200,"text/plain; charset=utf-8",reinterpret_cast<const char*>(raw.get()));
}
static void webSDDownload(){
    if(!sdWebGuard())return;
    String path=web.arg("path");auto raw=makeScratch<uint8_t>(sdWebLimit);size_t n=0;
    if(!raw||!sdWebRead(path.c_str(),raw.get(),sdWebLimit,n)){web.send(400,"text/plain",tr("Lecture impossible ou fichier > 16 Kio","Cannot read or file > 16 KiB"));return;}
    auto hex=makeScratch<char>(2*n+1);if(!hex){web.send(503,"text/plain","RAM");return;}
    const char digits[]="0123456789ABCDEF";for(size_t i=0;i<n;++i){hex[2*i]=digits[raw[i]>>4];hex[2*i+1]=digits[raw[i]&15];}hex[2*n]=0;
    web.send(200,"text/plain",hex.get());
}
static void sdWebIndexChanged(){if(page==FILES){scanFiles();if(fileSelection<0&&fileCount)selectIndexedFile(0);dirty=true;}}
static void webSDManage(){
    if(!sdWebGuard())return;
    String action=web.arg("action"),path=web.arg("path"),dest=web.arg("dest");const char *p=path.c_str(),*d=dest.c_str();
    if(action=="mkdir"){
        if(!managedProgramPath(p,true)||!strcmp(p,sdProgramRoot)||!sdWebParent(p)||SD_MMC.exists(p)||!SD_MMC.mkdir(p)){web.send(400,"text/plain",tr("Creation dossier impossible","Cannot create folder"));return;}
        sdWebIndexChanged();web.send(200,"text/plain","OK");return;
    }
    if(!managedProgramPath(p)){web.send(400,"text/plain","Invalid program path");return;}
    if(action=="upload"){
        String hex=web.arg("data");size_t n=hex.length()/2;
        if(protectedProgram(p)||!sdWebParent(p)||!n||hex.length()%2||n>sdWebLimit||!newSDPathAvailable(p)){web.send(409,"text/plain",tr("Nom protege, existe, ou taille invalide (16 Kio)","Protected name, exists, or invalid size (16 KiB)"));return;}
        auto bytes=makeScratch<uint8_t>(n);if(!bytes){web.send(503,"text/plain","RAM");return;}
        auto nib=[](char c)->int{if(c>='0'&&c<='9')return c-'0';c=toupper((unsigned char)c);return c>='A'&&c<='F'?c-'A'+10:-1;};
        for(size_t i=0;i<n;++i){int hi=nib(hex.c_str()[2*i]),lo=nib(hex.c_str()[2*i+1]);if(hi<0||lo<0){web.send(400,"text/plain","Invalid hex");return;}bytes[i]=(hi<<4)|lo;}
        bool ok=saveNewVerifiedSD(p,bytes.get(),n);if(ok)sdWebIndexChanged();web.send(ok?200:500,"text/plain",ok?"OK":tr("Echec ecriture verifiee","Verified write failed"));return;
    }
    if(action!="copy"&&action!="rename"&&action!="delete"){web.send(400,"text/plain","Unknown action");return;}
    if((action!="copy"&&protectedProgram(p))||!sdWebSideClear(p)){web.send(403,"text/plain",tr("Fichier protege ou journal a recuperer","Protected file or pending recovery"));return;}
    uint32_t len,hash;if(!digestSDFile(p,len,hash)){web.send(404,"text/plain","File unavailable");return;}
    char token[64];snprintf(token,sizeof(token),"EXISTS:%lu:%lu",(unsigned long)len,(unsigned long)hash);
    if(web.arg("confirm")!=token){web.send(409,"text/plain",token);return;}
    if(action=="delete"){
        bool ok=SD_MMC.remove(p);if(ok&&!strcasecmp(sourceSDPath,p))sourceSDPath[0]=0;
        if(ok)sdWebIndexChanged();web.send(ok?200:500,"text/plain",ok?"OK":"Delete failed");return;
    }
    if(!managedProgramPath(d)||strcasecmp(strrchr(p,'.'),strrchr(d,'.'))||protectedProgram(d)||!sdWebParent(d)||!newSDPathAvailable(d)||!len||len>sdWebLimit){web.send(409,"text/plain",tr("Destination invalide, existe ou taille > 16 Kio","Invalid destination, exists, or size > 16 KiB"));return;}
    auto data=makeScratch<uint8_t>(len);size_t n=0;
    if(!data||!sdWebRead(p,data.get(),len,n)||n!=len||sdHash(data.get(),n)!=hash||!saveNewVerifiedSD(d,data.get(),n)){web.send(500,"text/plain",tr("Copie non verifiee - original conserve","Copy not verified - original kept"));return;}
    if(action=="rename"){
        if(!SD_MMC.remove(p)){sdWebIndexChanged();web.send(500,"text/plain",tr("Copie creee, original non supprime","Copy created, original not removed"));return;}
        if(!strcasecmp(sourceSDPath,p)){snprintf(sourceSDPath,sizeof(sourceSDPath),"%s",d);snprintf(sourceName,sizeof(sourceName),"%s",strrchr(d,'/')+1);}
    }
    sdWebIndexChanged();web.send(200,"text/plain","OK");
}
