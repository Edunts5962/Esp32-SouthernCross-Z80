#pragma once
// Journal for the named ASM/BIN/HEX workshop transaction. Included after
// ProgramSaveItem and prepareSaveItem, on the single SD owner task.
struct SaveIntent {
    char magic[4], name[29];
    uint8_t formats, existed, checksum[4];
};
static_assert(sizeof(SaveIntent)==39,"Stable journal layout");
static uint8_t sdRecoveryState=0;
static const char *recoveryLabel() {
    switch(sdRecoveryState) {
        case 1:return tr("SD : anciens fichiers restaures","SD: old files restored");
        case 2:return tr("SD : sauvegarde finalisee","SD: save finalized");
        case 3:return tr("SD : recuperation PC requise","SD: PC recovery required");
        default:return tr("SD : aucune transaction en attente","SD: no pending transaction");
    }
}
static void sealIntent(SaveIntent &intent) {
    uint32_t hash=2166136261u;
    const auto *raw=reinterpret_cast<const uint8_t*>(&intent);
    for(size_t i=0;i<sizeof(intent)-4;++i)hash=(hash^raw[i])*16777619u;
    for(unsigned i=0;i<4;++i)intent.checksum[i]=uint8_t(hash>>(8*i));
}
static bool readIntent(const char *path,SaveIntent &intent) {
    File f=SD_MMC.open(path,FILE_READ);
    bool ok=f && !f.isDirectory() && f.size()==sizeof(intent) &&
        f.read(reinterpret_cast<uint8_t*>(&intent),sizeof(intent))==sizeof(intent);
    if(f)f.close();
    if(!ok || memcmp(intent.magic,"SC25",4) || intent.name[28]!=0 ||
       !validSaveName(intent.name) || !(intent.formats&1) || (intent.formats&~7) ||
       (intent.existed&~intent.formats))return false;
    SaveIntent sealed=intent;sealIntent(sealed);
    return memcmp(sealed.checksum,intent.checksum,4)==0;
}
static bool removeIfPresent(const char *path) {
    return !SD_MMC.exists(path) || SD_MMC.remove(path);
}
static unsigned intentItems(const SaveIntent &intent,ProgramSaveItem *items,uint8_t *bits) {
    unsigned count=0;
    for(uint8_t bit=1;bit<=4;bit<<=1) {
        if(!(intent.formats&bit))continue;
        char path[112];
        const char *dir=bit==1?"/SouthernCross/PROGRAMS":bit==2?binDir:hexDir;
        const char *ext=bit==1?"ASM":bit==2?"BIN":"HEX";
        snprintf(path,sizeof(path),"%s/%s.%s",dir,intent.name,ext);
        prepareSaveItem(items[count],path);
        bits[count++]=bit;
    }
    return count;
}
// Idempotent recovery. Unknown or invalid journals remain untouched.
// A rename from .txn to .done is the commit point.
static uint8_t recoverNamedSave() {
    bool pending=SD_MMC.exists(saveIntentPath), done=SD_MMC.exists(saveDonePath);
    if(!pending && !done)return 0;
    if(pending && done)return 3;
    const char *journal=done?saveDonePath:saveIntentPath;
    SaveIntent intent{};
    if(!readIntent(journal,intent))return 3;
    ProgramSaveItem items[3];uint8_t bits[3]{};
    unsigned count=intentItems(intent,items,bits);
    // Preflight all formats before changing anything.
    for(unsigned i=0;i<count;++i) {
        const auto &item=items[i];
        bool old=intent.existed&bits[i];
        bool target=SD_MMC.exists(item.target), backup=SD_MMC.exists(item.backup);
        if((done&&!target) || (!old&&backup) || (!done&&old&&!target&&!backup))return 3;
    }
    for(unsigned i=0;i<count;++i) {
        auto &item=items[i];
        if(done) {
            if(!removeIfPresent(item.backup))return 3;
        } else if(intent.existed&bits[i]) {
            if(SD_MMC.exists(item.backup)) {
                if(!removeIfPresent(item.target) || !SD_MMC.rename(item.backup,item.target))return 3;
            }
        } else if(!removeIfPresent(item.target))return 3;
        if(!removeIfPresent(item.temp))return 3;
    }
    return SD_MMC.remove(journal)?(done?2:1):3;
}
