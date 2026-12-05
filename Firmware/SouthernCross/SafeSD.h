#pragma once
#include <SD_MMC.h>
#include <stdint.h>
#include <stdio.h>
#include <string.h>
#include <stdlib.h>
#include <ctype.h>
#include <strings.h>

static constexpr char saveIntentPath[]="/SouthernCross/PROGRAMS/.sc-save.txn";
static constexpr char saveDonePath[]="/SouthernCross/PROGRAMS/.sc-save.done";
static bool sdTransactionPending() {
    return SD_MMC.exists(saveIntentPath) || SD_MMC.exists(saveDonePath);
}

// All callers run on the Arduino loop task (including WebServer handlers).
// Never perform SD I/O while holding the CPU mutex.
static bool writeVerifiedSD(const char *path, const uint8_t *data, size_t length) {
    File file = SD_MMC.open(path, FILE_WRITE);
    if (!file) return false;
    bool ok = file.write(data, length) == length;
    file.close();
    if (!ok) return false;
    File check = SD_MMC.open(path, FILE_READ);
    uint8_t block[128];
    ok = check && !check.isDirectory() && check.size() == length;
    for (size_t offset = 0; ok && offset < length;) {
        size_t count = length - offset;
        if (count > sizeof(block)) count = sizeof(block);
        ok = check.read(block, count) == count && memcmp(block, data + offset, count) == 0;
        offset += count;
    }
    if (check) check.close();
    return ok;
}

static bool newSDPathAvailable(const char *path) {
    char temp[128], backup[128], ready[128];
    int a = snprintf(temp, sizeof(temp), "%s.tmp", path);
    int b = snprintf(backup, sizeof(backup), "%s.bak", path);
    int c = snprintf(ready, sizeof(ready), "%s.ready", path);
    return a > 0 && b > 0 && c > 0 && a < int(sizeof(temp)) && b < int(sizeof(backup)) && c < int(sizeof(ready)) &&
        !SD_MMC.exists(path) && !SD_MMC.exists(temp) && !SD_MMC.exists(backup) && !SD_MMC.exists(ready);
}

// A destination with transaction debris must not be loaded as a clean image.
static bool readableSDPath(const char *path) {
    if(!path || sdTransactionPending())return false;
    char side[160];
    // An orphan .tmp alone is never published; a pre-existing target stays readable.
    const char *suffixes[]={".bak",".ready"};
    for(const char *suffix:suffixes){
        int n=snprintf(side,sizeof(side),"%s%s",path,suffix);
        if(n<0 || size_t(n)>=sizeof(side) || SD_MMC.exists(side))return false;
    }
    return true;
}

// A ready marker is written only after the temporary file was read back.
// It binds the length and FNV-1a checksum to the exact destination path.
// This detects accidental damage; it is not cryptographic authentication.
static constexpr size_t singleSaveLimit = 1024 * 1024;
static constexpr const char *singleSaveDirs[] = {
    "/SouthernCross/PROGRAMS", "/SouthernCross/PROGRAMS/BIN",
    "/SouthernCross/LOGS", "/SouthernCross/MEDIA"
};
static uint32_t sdHash(const uint8_t *data, size_t length, uint32_t h=2166136261u) {
    for(size_t i=0;i<length;++i) h=(h^data[i])*16777619u;
    return h;
}
// FAT is case-insensitive; do not make recovery depend on display casing.
static uint32_t sdPathHash(const char *path) {
    uint32_t h=2166136261u;
    for(;*path;++path) {
        uint8_t c=uint8_t(*path);
        if(c>='A'&&c<='Z') c=uint8_t(c+32);
        h=(h^c)*16777619u;
    }
    return h;
}
static bool readySuffix(const char *name,size_t length) {
    if(length<=6) return false;
    const char *suffix=name+length-6;
    if(*suffix++!='.') return false;
    for(const char *expected="ready";*expected;++expected,++suffix)
        if((*suffix|32)!=*expected) return false;
    return true;
}
static void putSD32(uint8_t *p, uint32_t n) {
    for(unsigned i=0;i<4;++i) p[i]=uint8_t(n>>(8*i));
}
static uint32_t getSD32(const uint8_t *p) {
    return uint32_t(p[0])|(uint32_t(p[1])<<8)|(uint32_t(p[2])<<16)|(uint32_t(p[3])<<24);
}
// Program paths are confined to the SD program tree. No traversal, hidden
// transaction files, alternate separators or FAT trailing-dot aliases.
static bool managedProgramPath(const char *path, bool directory=false) {
    constexpr char root[]="/SouthernCross/PROGRAMS";
    if(!path || strlen(path)>111 || strncmp(path,root,sizeof(root)-1))return false;
    const char *p=path+sizeof(root)-1;
    if(!*p)return directory;
    if(*p++!='/')return false;
    unsigned depth=0;
    while(*p){
        const char *start=p;
        while(*p && *p!='/'){
            unsigned char c=*p++;
            if(!((c>='a'&&c<='z')||(c>='A'&&c<='Z')||(c>='0'&&c<='9')||c=='_'||c=='-'||c=='.'||c==' '))return false;
        }
        size_t n=p-start;
        if(!n||n>63||start[0]=='.'||start[0]==' '||start[n-1]=='.'||start[n-1]==' '||++depth>5)return false;
        // Reject reserved DOS names, even with an extension.
        char stem[64];size_t k=0;while(k<n&&start[k]!='.'){stem[k]=toupper((unsigned char)start[k]);++k;}stem[k]=0;
        if(!strcmp(stem,"CON")||!strcmp(stem,"PRN")||!strcmp(stem,"AUX")||!strcmp(stem,"NUL")||((!strncmp(stem,"COM",3)||!strncmp(stem,"LPT",3))&&k==4&&stem[3]>='1'&&stem[3]<='9'))return false;
        if((directory||*p)&&memchr(start,'.',n))return false;
        if(!*p){if(directory)return true;const char *ext=strrchr(start,'.');return ext&&(!strcasecmp(ext,".asm")||!strcasecmp(ext,".bin")||!strcasecmp(ext,".hex")||!strcasecmp(ext,".txt"));}
        if(!*++p)return false;
    }
    return false;
}
#include "SDProtectedPrograms.h"
static bool bundledProgram(const char *path){
    if(!managedProgramPath(path))return false;
    const char *relative=path+sizeof("/SouthernCross/PROGRAMS");
    for(const char *p:sdProtectedPrograms)if(!strcasecmp(p,relative))return true;
    return false;
}
static bool singleSavePathAllowed(const char *path) {
    if(managedProgramPath(path))return true;
    const char *slash=strrchr(path,'/');
    if(!slash) return false;
    size_t dirLen=size_t(slash-path);
    int dir=-1;
    for(unsigned i=0;i<sizeof(singleSaveDirs)/sizeof(singleSaveDirs[0]);++i)
        if(strlen(singleSaveDirs[i])==dirLen && !strncmp(path,singleSaveDirs[i],dirLen)) dir=int(i);
    if(dir<0) return false;
    const char *name=slash+1; size_t len=strlen(name);
    if(len<5 || len>32 || name[len-4]!='.') return false;
    for(size_t i=0;i<len-4;++i) {
        char c=name[i];
        if(!((c>='a'&&c<='z')||(c>='A'&&c<='Z')||(c>='0'&&c<='9')||c=='_'||c=='-')) return false;
    }
    char ext[4]={};
    for(unsigned i=0;i<3;++i) ext[i]=name[len-3+i]|32;
    return (dir==0 && (!strcmp(ext,"asm")||!strcmp(ext,"bin"))) ||
           (dir==1 && !strcmp(ext,"bin")) || (dir==2 && !strcmp(ext,"txt")) ||
           (dir==3 && !strcmp(ext,"img"));
}
static void singleSaveMarker(uint8_t (&marker)[20],const char *path,const uint8_t *data,size_t length) {
    memcpy(marker,"SC26",4);
    putSD32(marker+4,uint32_t(length));
    putSD32(marker+8,sdHash(data,length));
    putSD32(marker+12,sdPathHash(path));
    putSD32(marker+16,sdHash(marker,16));
}
// Digest the staged file before renaming, then verify the published bytes.
static bool digestSDFile(const char *path,uint32_t &length,uint32_t &hash) {
    File f=SD_MMC.open(path,FILE_READ);
    bool ok=f && !f.isDirectory() && f.size()<=singleSaveLimit;
    length=ok?uint32_t(f.size()):0;hash=2166136261u;
    uint8_t block[256];
    for(size_t offset=0;ok && offset<length;){
        size_t count=length-offset;if(count>sizeof(block))count=sizeof(block);
        ok=f.read(block,count)==count;
        if(ok)hash=sdHash(block,count,hash);
        offset+=count;
    }
    if(f){ok=ok && f.size()==length;f.close();}
    return ok;
}
static bool verifySingleFile(const char *path,uint32_t length,uint32_t expected) {
    if(length>singleSaveLimit) return false;
    File f=SD_MMC.open(path,FILE_READ);
    bool ok=f && !f.isDirectory() && f.size()==length;
    uint8_t block[256]; uint32_t hash=2166136261u;
    for(size_t offset=0;ok && offset<length;) {
        size_t count=length-offset;
        if(count>sizeof(block)) count=sizeof(block);
        ok=f.read(block,count)==count;
        if(ok) hash=sdHash(block,count,hash);
        offset+=count;
    }
    if(f) f.close();
    return ok && hash==expected;
}
// Do not overwrite any target, interpret unknown legacy .tmp files, or delete
// a damaged marker. Publication and cleanup may be retried after interruption.
static bool recoverSingleSave(const char *path) {
    if(!singleSavePathAllowed(path)) return false;
    char temp[128],ready[128],backup[128];
    snprintf(temp,sizeof(temp),"%s.tmp",path);
    snprintf(ready,sizeof(ready),"%s.ready",path);
    snprintf(backup,sizeof(backup),"%s.bak",path);
    uint8_t marker[20]{};
    File f=SD_MMC.open(ready,FILE_READ);
    bool ok=f && !f.isDirectory() && f.size()==sizeof(marker) && f.read(marker,sizeof(marker))==sizeof(marker);
    if(f) f.close();
    if(!ok || memcmp(marker,"SC26",4) || getSD32(marker+16)!=sdHash(marker,16) ||
       getSD32(marker+12)!=sdPathHash(path) || SD_MMC.exists(backup)) return false;
    bool target=SD_MMC.exists(path), staged=SD_MMC.exists(temp);
    if(target==staged) return false;
    if(!verifySingleFile(target?path:temp,getSD32(marker+4),getSD32(marker+8))) return false;
    if(staged && (SD_MMC.exists(path)||!SD_MMC.rename(temp,path))) return false;
    if(!verifySingleFile(path,getSD32(marker+4),getSD32(marker+8))) return false;
    return SD_MMC.remove(ready);
}
// Scan only known save directories, with bounded heap and no directory mutation
// while an iterator is open. If the bound is exceeded, report PC recovery.
static uint8_t recoverSingleSaves() {
    constexpr unsigned maxMarkers=32;
    auto paths=static_cast<char (*)[128]>(malloc(maxMarkers*128));
    if(!paths) return 3;
    unsigned count=0; bool failed=false;
    // Include nested personal folders. Collect first, mutate only after closing
    // iterators. Bounds keep boot recovery predictable on very large cards.
    unsigned visited=0;
    auto collect=[&](auto &&self,const char *dir,unsigned depth,bool recursive)->void {
        if(++visited>128){failed=true;return;}
        File folder=SD_MMC.open(dir,FILE_READ);
        if(!folder||!folder.isDirectory()){if(folder)folder.close();return;}
        for(File f=folder.openNextFile();f;f=folder.openNextFile()){
            const char *name=f.name();const char *slash=strrchr(name,'/');if(slash)name=slash+1;
            size_t len=strlen(name);bool isDir=f.isDirectory();bool ready=readySuffix(name,len);
            char sub[128];int n=snprintf(sub,sizeof(sub),"%s/%s",dir,name);f.close();
            if(isDir){if(recursive&&n>0&&n<int(sizeof(sub))&&managedProgramPath(sub,true)){if(depth<4)self(self,sub,depth+1,true);else failed=true;}continue;}
            if(!ready)continue;
            if(count>=maxMarkers){failed=true;continue;}
            // File::name() storage may be invalid after close; use the copy.
            if(n<7||n>=int(sizeof(sub))){failed=true;continue;}
            sub[n-6]=0;
            if(!singleSavePathAllowed(sub)){failed=true;continue;}
            snprintf(paths[count++],128,"%s",sub);
        }
        folder.close();
    };
    collect(collect,"/SouthernCross/PROGRAMS",0,true);
    collect(collect,"/SouthernCross/LOGS",0,false);
    collect(collect,"/SouthernCross/MEDIA",0,false);
    for(unsigned i=0;i<count;++i) if(!recoverSingleSave(paths[i])) failed=true;
    free(paths);
    return failed?3:count?2:0;
}

static bool saveNewVerifiedSD(const char *path, const uint8_t *data, size_t length) {
    if (!data || !length || sdTransactionPending() || !singleSavePathAllowed(path) || length>singleSaveLimit || !newSDPathAvailable(path)) return false;
    char temp[128],ready[128];
    snprintf(temp, sizeof(temp), "%s.tmp", path);
    snprintf(ready, sizeof(ready), "%s.ready", path);
    if (!writeVerifiedSD(temp, data, length)) {
        if (SD_MMC.exists(temp)) SD_MMC.remove(temp);
        return false;
    }
    uint8_t marker[20]{};
    singleSaveMarker(marker,path,data,length);
    if(!writeVerifiedSD(ready,marker,sizeof(marker))) return false;
    return recoverSingleSave(path);
}

// Explicitly confirmed replacement of a personal ASM file. The old file is
// retained as .bak until publication is verified. Interrupted replacements
// with residual .bak/.tmp require recovery; never overwrite these remnants.
static bool replaceVerifiedAsm(const char *path,const uint8_t *data,size_t length,
                               uint32_t expectedLength,uint32_t expectedHash){
    if(!singleSavePathAllowed(path)||sdTransactionPending()||!length||length>singleSaveLimit)return false;
    const char *suffix=strrchr(path,'.');if(!suffix||strcasecmp(suffix,".asm"))return false;
    char temp[128],backup[128],ready[128];
    snprintf(temp,sizeof(temp),"%s.tmp",path);snprintf(backup,sizeof(backup),"%s.bak",path);snprintf(ready,sizeof(ready),"%s.ready",path);
    if(SD_MMC.exists(temp)||SD_MMC.exists(backup)||SD_MMC.exists(ready))return false;
    if(!verifySingleFile(path,expectedLength,expectedHash))return false;
    if(!writeVerifiedSD(temp,data,length))return false;
    if(!verifySingleFile(temp,length,sdHash(data,length)))return false;
    if(!SD_MMC.rename(path,backup))return false;
    if(!SD_MMC.rename(temp,path)) {SD_MMC.rename(backup,path);return false;}
    if(!verifySingleFile(path,length,sdHash(data,length))){
        if(SD_MMC.remove(path))SD_MMC.rename(backup,path);
        return false;
    }
    return SD_MMC.remove(backup);
}
