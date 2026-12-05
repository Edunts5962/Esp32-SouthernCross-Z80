#pragma once
#include "WifiConfig.h"
#if SC_WIFI_ENABLED
#include <WiFi.h>
#include <WebServer.h>

// Browser and TFT share the same command dispatcher. All HTTP handling runs
// in the Arduino loop, never concurrently with touch handlers.
static WebServer web(80);
static bool webStarted=false;
// Reject malformed numeric parameters rather than treating them as zero.
static bool webUnsigned(const char *text, uint32_t limit, uint32_t &value) {
    if(!text || !*text)return false;
    uint32_t n=0;
    for(;*text;++text) {
        if(*text<'0'||*text>'9')return false;
        const uint32_t digit=uint32_t(*text-'0');
        if(digit>limit || n>(limit-digit)/10)return false;
        n=n*10+digit;
    }
    value=n;
    return true;
}

#include "WebPhotos.h"
#include "WebThumbnails.h"
static const char webHTML[] PROGMEM=R"SCWEB(<!doctype html>
<html lang="fr"><meta charset="utf-8"><meta name="viewport" content="width=device-width,initial-scale=1"><title>Southern Cross Studio</title>
<style>body{font:16px system-ui;background:#111b25;color:#eff4f8;max-width:1320px;margin:auto;padding:16px}h1{font-size:24px}button{background:#263e51;color:white;border:1px solid #536a7d;border-radius:8px;font:inherit;padding:7px 12px;cursor:pointer;min-height:34px}button:hover{background:#3a5972}button:disabled{opacity:.55}.nav,.grid{display:grid;grid-template-columns:repeat(auto-fit,minmax(125px,1fr));gap:8px}.panel{background:#1b2936;border-radius:12px;padding:16px;margin:12px 0}.keygrid{display:grid;grid-template-columns:repeat(5,1fr);gap:8px}.keygrid button{font:700 18px monospace;background:#ebdba8;color:#111}.keygrid button:nth-child(5n+1){background:#87aecd}.keygrid button.target,.keygrid button.active{background:#f4cd54;color:#182029}.active{background:#245c48}.display{font:700 clamp(28px,6vw,48px) monospace;letter-spacing:5px;background:#1e0e0e;color:#ff6666;padding:12px;text-align:center;border-radius:8px}.muted{color:#b4c5d3}pre{white-space:pre-wrap;line-height:1.55}.error{color:#ffb5a9}.matrix{display:grid;grid-template-columns:repeat(8,22px);gap:4px}.led{width:20px;height:20px;border-radius:50%;background:#56272c}.on{background:#ff4d55}.relay{display:inline-block;padding:8px;margin:4px;background:#344351;border-radius:5px}.relay.on{background:#28734f}.toolbar{display:flex;flex-wrap:wrap;gap:8px;margin-top:12px}.studioGrid{display:grid;grid-template-columns:minmax(0,1.4fr) minmax(0,1fr);gap:14px}.studioGrid>section{border:1px solid #536a7d;border-radius:6px;padding:12px;min-width:0}table{border-collapse:collapse;width:100%;font:15px monospace}td,th{text-align:left;padding:7px;border-bottom:1px solid #33475a}tr.current{background:#215d58}td button{font:inherit;padding:5px 8px;min-height:28px}.toolbar{margin:8px 0}.regGrid{display:grid;grid-template-columns:1fr 1fr;gap:4px}.regGrid button{text-align:left;font:15px monospace}.subnav button{font-size:14px}.nav button{background:#243647}.stop{background:#8c3838}.run{background:#28604d} @media(max-width:720px){.studioGrid{grid-template-columns:1fr}td,th{padding:4px}table{font-size:12px}}#webDrawer{position:fixed;right:12px;top:12px;z-index:20}#webDrawer summary{cursor:pointer;background:#263e51;color:white;padding:12px 18px;border-radius:8px;list-style:none}#webDrawer[open] nav{display:flex;flex-direction:column;background:#172b3b;padding:12px;width:min(280px,80vw);max-height:75vh;overflow:auto;box-shadow:0 6px 20px #0008}#webDrawer nav button{min-height:44px}h1{padding-right:100px}
[hidden]{display:none!important}body{max-width:1500px;padding:24px;line-height:1.5}h1{padding:0;margin:0;font-size:26px}h2{font-size:23px;margin:0 0 16px}#nav{display:flex;flex-wrap:wrap;gap:8px;position:sticky;top:0;background:#111b25;padding:12px 0;z-index:10;border-bottom:1px solid #536a7d}button{min-height:44px;padding:10px 15px;font-size:16px}#nav button{flex:1;min-width:120px}.panel{padding:24px}.primary{background:#28669b}.subnav button{font-size:16px}.toolbar{gap:10px}.keygrid button{min-height:46px}.minuskey{display:flex;align-items:center;gap:4px}.minuskey button:last-child{flex:1}.keygrid .resetround{border-radius:50%;width:30px;height:30px;min-height:30px;padding:0;background:#aaa;color:#111;font-size:13px}.keygrid .resetround:active{background:#777}#source{min-height:280px;padding:12px;box-sizing:border-box;line-height:1.6}#serialLog{min-height:350px;padding:12px;font:16px monospace}#error:not(:empty){position:sticky;bottom:0;background:#263e51;padding:12px;border-radius:6px} @media(max-width:720px){body{padding:10px}.panel{padding:12px}#nav button{min-width:90px;font-size:14px}}
.keygrid{padding:6px;border-radius:6px}.keygrid.skin0{background:#37423b}.keygrid.skin1{background:#1c5c44}.keygrid.skin2{background:#205f41}.keygrid.skin3{background:#c23b27;gap:3px}
.keygrid.skin0 button{background:#439c62;border:1px solid #214c31;border-radius:22px}.keygrid.skin0 button:nth-child(5n+1){background:#c14c3a}.keygrid.skin0 button:nth-child(16){background:#e0c33d}
.keygrid.skin1 button{background:#e9dcae;border:2px solid #656b5e;border-radius:4px}.keygrid.skin1 button:nth-child(5n+1){background:#e6e1d1;border-color:#355b95}
.keygrid.skin2 button{background:#e7e7d3;border:1px solid #305740}.keygrid.skin2 button:nth-child(5n+1){background:#bf5548}.keygrid.skin2 button:nth-child(1){background:#e8c746}
.keygrid.skin3 button{background:#ebdec1;border:3px solid #c23b27;border-radius:4px}.keygrid.skin3 button:nth-child(5n+1){background:#b9442e}.keygrid.skin3 button:nth-child(1){background:#639155}.keygrid.skin3 button:nth-child(6){background:#e6c251}
.keygrid button.target,.keygrid button.active{outline:3px solid #f4cd54;outline-offset:-3px;}.resetround{width:30px;height:30px;min-height:30px;padding:0;margin-left:56%;border:2px solid #111}.resetround.skin0{background:#e0c33d;border-radius:50%}.resetround.skin1{background:#2b72b5;border-radius:4px}.resetround.skin2{background:#e8c746;border-radius:4px}.resetround.skin3{background:#b44539;border-radius:50%}button:focus-visible,select:focus-visible,input:focus-visible,textarea:focus-visible{outline:2px solid #efc76e;outline-offset:2px} .toolbar button,.subnav button,#nav button{min-height:40px} .toolbar{align-items:center} @media(max-width:600px){body{padding:10px}#nav{position:static} .toolbar button,.subnav button,#nav button{min-height:44px} .studioGrid{grid-template-columns:1fr} h2{font-size:20px}}
/* Responsive controls, legible focus, scrollable wide tables. */
*,*::before,*::after{box-sizing:border-box} .panel,section,.toolbar,.grid{min-width:0} input,textarea,select{max-width:100%;font:inherit;color:#eff4f8;background:#182b3a;border:1px solid #7990a4;border-radius:5px;padding:8px} button:focus-visible,input:focus-visible,select:focus-visible,textarea:focus-visible{outline:3px solid #f4cd54;outline-offset:2px} .panel{overflow-wrap:anywhere} table{display:block;overflow-x:auto;max-width:100%} .keygrid{grid-template-columns:repeat(5,minmax(0,1fr))} .keygrid button{min-width:0;padding:5px 2px;color:#111} .keygrid button.active,.keygrid button.target{color:#111} .resetround{margin-left:0} #asmTemplateChoice{max-width:100%;flex:1;min-width:0} #asmTemplateInfo{white-space:pre-wrap} .regChanged{color:#f4cd54} @media(max-width:420px){.display{letter-spacing:1px;padding:8px}.panel{padding:10px}#nav{position:static} .matrix{max-width:100%;grid-template-columns:repeat(8,minmax(0,22px))}}
.keygrid .minuskey{position:relative;display:flex;gap:2px;min-width:0}.keygrid .minuskey button:last-child{flex:1;background:#e0c33d;min-width:0}.keygrid.skin1 .minuskey button:last-child{background:#e6e1d1;border-color:#355b95}.keygrid.skin2 .minuskey button:last-child,.keygrid.skin3 .minuskey button:last-child{background:#bf5548}.keygrid .minuskey .resetround{flex:0 0 16px;width:16px;height:16px;min-height:16px;border-radius:50%;border:1px solid #111;padding:0;align-self:center}.keygrid .minuskey .resetround.skin0{background:#e0c33d}.keygrid .minuskey .resetround.skin1{background:#2b72b5}.keygrid .minuskey .resetround.skin2{background:#e8c746}.keygrid .minuskey .resetround.skin3{background:#b44539}

@media(max-width:600px){#nav{display:grid;grid-template-columns:repeat(2,minmax(0,1fr))}#nav button{min-width:0;white-space:normal;overflow-wrap:anywhere}}
/* Numbered ASM source: fixed line metrics, no wrapping. */
.asm-editor{display:flex;min-width:0;background:#101722;border:1px solid #7990a4;border-radius:6px;overflow:hidden;height:340px}
#asmLines{flex:0 0 3.8em;margin:0;padding:8px 6px;font:16px/24px monospace;text-align:right;color:#9fb7cc;background:#1c2c3c;overflow:hidden;white-space:pre;user-select:none;border:0;border-radius:0;height:100%}
#source{flex:1;min-width:0;width:100%;margin:0;padding:8px;border:0;border-radius:0;resize:none;font:16px/24px monospace;white-space:pre;overflow:auto;tab-size:4;height:100%;box-sizing:border-box}
#asmDocument{display:flex;gap:8px;align-items:center;flex-wrap:wrap;margin:8px 0}#asmDocument input{flex:1;min-width:0}#asmResult{white-space:pre-wrap;overflow-wrap:anywhere}#asmResult[data-error="1"]{color:#ffb4a9}#asmDocStatus{color:#c1d9e8}
@media(max-width:600px){#source,#asmLines{font-size:13px;line-height:20px}.asm-editor{height:300px}#asmLines{flex-basis:3em}}
/* Desktop hex explorer: shared 56-byte window, independent browser selection. */
.mem-head{display:flex;align-items:center;justify-content:space-between;gap:12px;flex-wrap:wrap}.mem-head h2{margin:0}.mem-meta{font-size:13px;color:#b4c5d3}.mem-nav{border-top:1px solid #35495b;padding-top:12px;margin:12px 0}.mem-nav label{display:flex;align-items:center;gap:8px;flex-wrap:wrap}.mem-nav input:not([type=range]){font:16px monospace;width:6ch;box-sizing:content-box}.mem-layout{display:grid;grid-template-columns:minmax(0,2.4fr) minmax(0,1fr);gap:16px;margin-top:16px;align-items:start}.mem-dump{border:1px solid #415a70;border-radius:9px;background:#111b26;min-width:0;overflow:hidden}.mem-caption{padding:10px 14px;background:#203344;display:flex;justify-content:space-between;gap:8px;flex-wrap:wrap;font-size:13px}.mem-scroll{overflow:auto;max-width:100%;padding:4px 8px 8px}.mem-table{display:table;min-width:405px;width:100%;border-collapse:separate;border-spacing:0;font:15px/1.35 ui-monospace,Consolas,monospace;table-layout:fixed}.mem-table th,.mem-table td{padding:4px 1px;text-align:center;border:0}.mem-table thead th{padding:10px 1px;color:#9eb9ce;font-size:12px;border-bottom:1px solid #3c5265}.mem-table th:first-child{width:15%}.mem-table th:last-child{width:24%;text-align:left;padding-left:9px}.mem-table tbody th{color:#8fbbdf;font-weight:600}.mem-table tbody tr:nth-child(even){background:#172634}.mem-table td:nth-child(6){border-left:1px solid #33495b}.mem-table td:last-child{text-align:left;padding-left:9px;border-left:1px solid #33495b;white-space:nowrap;letter-spacing:.08em;color:#b6cadd}.mem-table .mem-byte{border:1px solid transparent;background:transparent;border-radius:4px;min-height:34px;width:100%;padding:5px 0;font:inherit;color:#e5edf5}.mem-table .mem-byte.zero{color:#8d9eb0}.mem-table .mem-byte:hover{background:#304c62}.mem-table .mem-byte.recent{color:#9eebc1;background:#164632}.mem-table .mem-byte.changed{color:#ffd27a;background:#45381c}.mem-table .mem-byte.pc{box-shadow:inset 0 -3px #68b7ff}.mem-table .mem-byte.sp{border-top:2px solid #d5a5ff}.mem-table .mem-byte.selected{outline:2px solid #8cc9ff;outline-offset:-2px;background:#24445f;color:#fff}.mem-table .mem-byte.selected.changed{color:#ffd27a}.mem-table .mem-byte.selected.recent:not(.changed){color:#9eebc1}.mem-table .mem-empty{color:#677b8b}.mem-inspector{background:#15232f;border:1px solid #415a70;border-radius:9px;padding:14px;min-width:0}.mem-inspector h3{margin:0 0 10px;font-size:17px}.mem-values{display:grid;grid-template-columns:1fr 1fr;gap:10px;margin:12px 0}.mem-values div{background:#1e3040;border-radius:5px;padding:8px;min-width:0}.mem-values small{display:block;color:#a8bed0;font-size:12px}.mem-values strong{font:700 19px monospace;overflow-wrap:anywhere}.mem-bits{display:grid;grid-template-columns:repeat(8,1fr);gap:3px;margin:10px 0}.mem-bits span{padding:6px 0;text-align:center;background:#263947;color:#b4c5d3;border-radius:3px;font:15px monospace}.mem-bits span.one{background:#215d58;color:#eafff6}.mem-legend{display:flex;gap:12px;flex-wrap:wrap;font-size:12px;color:#b4c5d3;padding:10px 14px;border-top:1px solid #35495b}.mem-legend .changed{color:#ffd27a}.mem-legend .recent{color:#9eebc1}.mem-legend .pc{color:#68b7ff}.mem-legend .sp{color:#d5a5ff}.mem-paging{display:flex;align-items:center;gap:10px;flex-wrap:wrap;margin-top:12px}.mem-paging input{flex:1;min-width:90px;padding:0;accent-color:#69b8ff}.mem-paging label{font-size:13px;color:#b4c5d3}.mem-edit{display:flex;gap:6px;align-items:center;flex-wrap:wrap}.mem-edit input{width:6ch;font:16px monospace}.mem-edit button{flex:1;min-width:0}.mem-status{font-size:13px;color:#b4c5d3;margin:8px 0}.mem-notice{color:#ffd27a}
@media(max-width:900px){.mem-layout{grid-template-columns:minmax(0,1fr)}}@media(max-width:600px){.mem-table{font-size:13px}.mem-table .mem-byte{min-height:38px}.mem-caption{padding:8px}.mem-nav button,.mem-paging button{font-size:13px;padding:8px}.mem-values strong{font-size:17px}}
.ext-program{display:flex;flex-wrap:wrap;justify-content:space-between;gap:8px;padding:12px;background:#203d4b;border-left:4px solid #63bca0;border-radius:6px;margin-bottom:12px}.ext-actions{margin-top:16px;display:flex;flex-wrap:wrap;gap:8px}.ext-actions button{flex:1;min-width:120px}.ext-rgb-grid{display:grid;grid-template-columns:repeat(auto-fit,minmax(110px,1fr));gap:10px;padding:12px;background:#121c27;border-radius:8px}.ext-rgb{display:flex;flex-direction:column;align-items:center;gap:8px;font-family:monospace;font-size:12px}.ext-rgb i{display:block;width:52px;height:52px;border:2px solid #758b99;border-radius:50%}.ext-lcd{background:#a6cd6a;color:#243f1d;border:12px solid #205d43;border-radius:9px;font-size:clamp(12px,3vw,24px);line-height:1.55;white-space:pre;overflow:auto;text-align:center;padding:16px 8px}
.studyGrid{display:grid;grid-template-columns:minmax(0,1.3fr) minmax(0,1fr);gap:14px}.studyLines{height:310px;overflow:auto;background:#111b26;border:1px solid #496375;border-radius:6px}.studyLine{display:block;width:100%;text-align:left;white-space:pre;font:13px monospace;border:0;border-radius:0;background:transparent;padding:5px 8px;min-height:26px;margin:0;color:#dce7f1}.studyLine.current{background:#215a48;color:#fff}.studyLine.bp{box-shadow:inset 4px 0 #ff766b}.studyGrid pre{overflow:auto;max-width:100%;white-space:pre-wrap}@media(max-width:720px){.studyGrid{grid-template-columns:minmax(0,1fr)}}
.irqStack{display:grid;grid-template-columns:repeat(auto-fit,minmax(125px,1fr));gap:4px;font:14px monospace}.irqStack span{padding:7px;border:1px solid #536a7d;border-radius:4px}.irqStack .active{background:#21684e}.irqStack+pre{white-space:pre-wrap}#ramIdentity{position:relative;overflow-wrap:anywhere;margin:6px 0}
.sdManagedRows{display:grid;gap:4px;max-height:350px;overflow:auto}.sdManagedRow{display:flex;align-items:center;justify-content:space-between;text-align:left;gap:10px;width:100%;margin:0;overflow-wrap:anywhere}.sdManagedRow span{min-width:0}.sdManagedRow small{flex-shrink:0;color:#b8cbd8}#asmSDLocation{overflow-wrap:anywhere}#sdBrowser[hidden]{display:none}

/* stable workspace navigation and focused file picker. */
body{max-width:1800px;padding:12px 20px}#workspaceNav{position:sticky;top:0;z-index:15;background:#111b25}#nav{position:static;padding:6px 0;display:flex;flex-wrap:wrap}#nav button{min-width:0;flex:1;padding:7px 10px}#studioNav{display:flex;gap:8px;align-items:center;padding:6px 0;background:#111b25}#studioNav>button{flex:1}details summary{cursor:pointer;padding:9px;color:#dceaf5}details[open]>summary{margin-bottom:5px}.compactMenu{position:relative}.compactMenu[open]>div{position:absolute;z-index:18;background:#203344;border:1px solid #536a7d;border-radius:8px;padding:8px;display:grid;gap:5px;min-width:180px;right:0}.asm-editor{height:clamp(340px,60vh,850px)}#source{min-height:0;line-height:24px;padding:8px}#sourcePanel h2{margin-bottom:6px}#sourcePanel>p{margin:6px 0}#sdPicker{color:#eff4f8;background:#1b2936;border:1px solid #7990a4;border-radius:12px;width:min(680px,94vw);max-height:85vh;padding:18px}#sdPicker::backdrop{background:#0009}#sdTree{max-height:55vh;overflow:auto;min-height:120px}#sdTree button{display:block;width:100%;text-align:left;background:transparent;border:0;min-height:38px}#sdTree button:hover,#sdTree button:focus{background:#285e8b}#sdTree details{margin-left:12px}#sdTree .treeFiles{padding-left:12px}#sdPickerStatus{white-space:pre-wrap} @media(max-width:600px){body{padding:8px}#nav button{font-size:13px}#studioNav{flex-wrap:wrap}#studioNav button{font-size:13px;padding:6px;min-width:0}#studioNav>button{flex:1 1 25%}#studioNav details{flex:0 0 auto}#source,#asmLines{line-height:20px}.asm-editor{height:55vh}}

.debugHead h2{margin:0 0 6px}.debugHead p{margin:6px 0}.debugGrid{grid-template-columns:minmax(0,1.3fr) minmax(0,1fr)}.debugListing{max-height:58vh;overflow:auto}.debugListing table{width:100%;font-size:14px}.debugListing th{position:sticky;top:0;background:#203746}.debugListing td{padding:4px 8px}.debugOutputs .panel{margin:0;padding:8px}.debugGrid h3{margin:8px 0}@media(max-width:800px){.debugGrid{grid-template-columns:1fr}}

.debugListing table{display:table;width:100%;font:17px/1.5 monospace;table-layout:auto}.debugListing th,.debugListing td{padding:7px 10px;text-align:left;white-space:nowrap}.debugListing td:nth-child(2){color:#9ed4ff}.debugListing td:nth-child(3){color:#c0cdd8}.debugListing td:nth-child(4){color:#8ce0b5;font-weight:bold}.debugListing tr.hasBP td:nth-child(2){color:#ff8585}.bpDot{color:#ff5757;font-size:23px;min-width:34px;padding:0;background:transparent;border:0}.bpDot.off{color:#8193a3}.directReg{display:flex;align-items:center;justify-content:space-between;gap:8px;background:#203746;padding:5px 9px;border-radius:6px;font:17px monospace}.directReg input,.directByte{font:18px monospace;color:#eaf5ff;background:#101923;border:1px solid #58758b;border-radius:4px;padding:5px;text-align:center;width:5ch}.directByte{width:3ch;padding:5px 2px}.directReg input:focus,.directByte:focus{outline:2px solid #8ecbff}.directReg.changed input{color:#ffd080}.debugListing tr.current{outline:2px solid #65cba6;outline-offset:-2px}.mem-table{font-size:16px}.directHint{color:#b9cddd;font-size:14px}.debugGrid{grid-template-columns:minmax(0,1.35fr) minmax(0,1fr)}@media(max-width:900px){.debugGrid{grid-template-columns:1fr}.debugListing table{font-size:14px}}

/* readable, responsive workspaces. Independent of TFT dimensions. */
:root { --work-font: 19px; --work-line: 28px; }
body { width:100%; max-width:none; padding:12px clamp(10px,2vw,32px); font-size:17px; }
#workspaceNav { z-index:20; }
#nav button,#studioNav button { font-size:16px; }
.panel { padding:clamp(12px,1.3vw,24px); }
#sourcePanel .asmWorkspace { display:grid; grid-template-columns:minmax(0,3fr) minmax(250px,1fr); gap:16px; align-items:start; }
#sourcePanel.examplesClosed .asmWorkspace { grid-template-columns:minmax(0,1fr); }
.asmMain,.asmLibrary { min-width:0; }
.asmLibrary { background:#15232f; border:1px solid #536a7d; border-radius:8px; padding:14px; }
.asmLibrary h3 { margin:0 0 8px; font-size:20px; }
.asmLibrary input { width:100%; font-size:16px; margin:4px 0 8px; }
#asmLibraryList { max-height:60vh; overflow:auto; }
#asmLibraryList details { border-bottom:1px solid #385062; }
#asmLibraryList summary { font-size:16px; font-weight:600; padding:8px 3px; }
#asmLibraryList button { width:100%; text-align:left; font-size:16px; min-height:40px; margin:3px 0; white-space:normal; }
#asmLibraryList .exampleEmpty { color:#b4c5d3; }
#source,#asmLines { font:var(--work-font)/var(--work-line) Consolas,"Liberation Mono",monospace; }
.asm-editor { height:clamp(320px,58vh,800px); }
#asmDocument input { font:17px Consolas,monospace; min-width:12ch; }
#asmCursor,#sourceSyncInfo,#asmSDLocation,#asmDocStatus { font-size:15px; }
#workFont { width:7ch; padding:5px; }
#workFontLabel { display:flex; align-items:center; gap:6px; font-size:15px; }
#studioNav #workFontLabel { flex:0 0 auto; }
.debugGrid { grid-template-columns:minmax(0,1.45fr) minmax(310px,1fr); align-items:start; }
.debugListing { max-height:65vh; }
.debugListing table { font:var(--work-font)/1.45 Consolas,"Liberation Mono",monospace; }
.debugListing th { font-size:15px; z-index:1; }
.debugListing th,.debugListing td { padding:7px 10px; }
.debugListing td:first-child { width:3.2em; }
.debugListing td:nth-child(2) { width:6em; }
.debugListing td:nth-child(3) { width:9em; }
.debugListing .operand { color:#f0d09a; font-weight:normal; }
.debugListing .bpDot { min-width:34px; font-size:24px; }
.debugListing tr.hasBP td:nth-child(2) { color:#ff8585; }
.debugHead strong { font:600 var(--work-font)/1.5 Consolas,monospace; }
.regGrid { grid-template-columns:repeat(2,minmax(0,1fr)); }
.directReg { display:grid; grid-template-columns:minmax(2.4em,auto) minmax(0,1fr); gap:8px; font:var(--work-font) Consolas,monospace; padding:7px; }
.directReg input { width:100%; min-width:0; min-height:42px; font:700 calc(var(--work-font) + 2px)/1.25 Consolas,monospace; padding:6px 5px; text-align:center; }
.directReg span { color:#a9d2ee; }
.directReg.changed input { color:#ffd080; border-color:#d6a64b; }
.directFlags { display:grid; grid-template-columns:repeat(8,minmax(0,1fr)); gap:5px; }
.directFlags button { font:600 16px Consolas,monospace; padding:8px 3px; min-width:0; }
.directHint,.mem-status,.mem-meta,.mem-caption,.mem-legend { font-size:15px; }
.debugGrid pre { font:var(--work-font)/1.5 Consolas,monospace; }
.mem-layout { grid-template-columns:minmax(0,3fr) minmax(270px,1fr); }
.mem-scroll { max-height:65vh; }
.mem-table { font:var(--work-font)/1.4 Consolas,"Liberation Mono",monospace; min-width:calc(90px + var(--mem-cols) * (var(--work-font) * 2.15 + 4px)); }
.mem-table th:first-child { width:88px; white-space:nowrap; overflow-wrap:normal; }
.mem-table tbody th { white-space:nowrap; overflow-wrap:normal; }
.mem-table th:last-child { width:calc(var(--mem-cols) * var(--work-font) * .63 + 20px); white-space:nowrap; }
.mem-table thead th { position:sticky; top:0; z-index:1; background:#172634; font-size:14px; }
.mem-table td:nth-child(6) { border-left:0; }
.mem-table .mem-byte { min-height:38px; width:100%; min-width:2ch; font:inherit; }
.mem-table td:last-child { letter-spacing:0; overflow-wrap:normal; }
.mem-values strong { font:700 calc(var(--work-font) + 3px) Consolas,monospace; }
.mem-values small { font-size:15px; }
.mem-bits span,.mem-nav input:not([type=range]),.mem-edit input { font:var(--work-font) Consolas,monospace; }
.mem-inspector h3 { font-size:20px; }
.memViewOptions { display:flex; gap:8px; align-items:center; flex-wrap:wrap; }
.memViewOptions label { display:flex; gap:6px; align-items:center; }
@media(max-width:1100px) {
  .debugGrid,.mem-layout { grid-template-columns:minmax(0,1fr); }
  #sourcePanel .asmWorkspace { grid-template-columns:minmax(0,2fr) minmax(220px,1fr); }
}
@media(max-width:760px) {
  #sourcePanel .asmWorkspace { grid-template-columns:minmax(0,1fr); }
  #asmLibraryList { max-height:45vh; }
  #nav button,#studioNav button { font-size:14px; }
  #workspaceNav { position:static; }
  #studioNav { flex-wrap:wrap; }
  .directFlags { grid-template-columns:repeat(4,minmax(0,1fr)); }
  .debugListing th,.debugListing td { padding:5px 7px; }
  #source,#asmLines { font:var(--work-font)/var(--work-line) Consolas,monospace; }
}


/* compact adjustable workspaces. */
:root { --work-font:22px; --work-line:33px; --asm-share:64%; --debug-share:58%; }
body { box-sizing:border-box; max-width:1540px; margin-inline:auto; }
#sourcePanel .asmWorkspace { grid-template-columns:minmax(0,calc(var(--asm-share) - 16px)) 12px minmax(0,1fr); gap:8px; }
#sourcePanel.examplesClosed .asmWorkspace { grid-template-columns:minmax(0,1fr); }
#sourcePanel.examplesClosed .splitHandle { display:none; }
.debugGrid { grid-template-columns:minmax(0,calc(var(--debug-share) - 16px)) 12px minmax(0,1fr); gap:8px; }
.splitHandle { align-self:stretch; min-height:48px; border-radius:5px; background:#344c60; cursor:col-resize; touch-action:none; position:relative; }
.splitHandle::after { content:''; position:absolute; top:50%; left:4px; width:4px; height:36px; border-radius:3px; background:#92b6d2; transform:translateY(-50%); }
.splitHandle:hover,.splitHandle:focus-visible { background:#467da5; outline:2px solid #91c5ee; }
html.splitDragging { cursor:col-resize; user-select:none; }
#source,#asmLines { font-size:var(--work-font); line-height:var(--work-line); }
#asmDocument input { font-size:var(--work-font); }
.asmLibrary h3 { font-size:22px; }
#asmLibraryList summary,#asmLibraryList button,.asmLibrary input { font-size:18px; }
.debugListing table { font-size:var(--work-font); width:100%; table-layout:auto; }
.debugListing th { font-size:16px; }
.debugListing th,.debugListing td { padding:6px 8px; }
.debugListing td:first-child { width:2.2em; }
.debugListing td:nth-child(2) { width:4.2em; }
.debugListing td:nth-child(3) { width:6.5em; }
.debugListing tr.outsideProgram:not(.current):not(.hasBP) td { color:#9eafbf; }
.debugListing tr.outsideProgram:not(.current):not(.hasBP) .operand { color:#b8a98f; }
.debugListing tr.outsideProgram:not(.current):not(.hasBP) td:nth-child(4) { font-weight:normal; }
.debugListing tr.outsideProgram td:nth-child(2) { border-left:2px dashed #7d8fa0; }
.debugRangeHint { font-size:15px; color:#b9c9d6; margin:4px 0 8px; }
.regGrid { grid-template-columns:repeat(2,minmax(0,1fr)); gap:6px; }
.directReg { grid-template-columns:3ch minmax(0,1fr); gap:6px; padding:5px 7px; font-size:var(--work-font); }
.directReg input { width:100%; max-width:8ch; justify-self:end; min-width:0; min-height:44px; font-size:calc(var(--work-font) + 4px); font-weight:700; }
.directReg input[aria-label="PC"],.directReg input[aria-label="SP"] { font-size:calc(var(--work-font) + 6px); color:#a5dbff; }
.directReg.changed input { color:#ffd080; }
.directFlags { grid-template-columns:repeat(4,minmax(0,1fr)); }
.directFlags button { font-size:clamp(18px,var(--work-font),26px); }
.mem-table { font-size:var(--work-font); }
.mem-table thead th { font-size:16px; }
.mem-scroll,.debugListing { min-width:0; max-width:100%; overflow:auto; }
.mem-values strong { font-size:calc(var(--work-font) + 4px); }
#webTiming { font-size:14px; color:#b7c9d8; margin:4px 0 8px; }
#webTimingText { display:block; font:14px/1.5 Consolas,monospace; white-space:pre-wrap; }
@media(max-width:1100px) {
 .debugGrid { grid-template-columns:minmax(0,1fr); }
 .debugGrid .splitHandle { display:none; }
}
@media(max-width:760px) {
 #sourcePanel .asmWorkspace { grid-template-columns:minmax(0,1fr); }
 #sourcePanel .splitHandle { display:none; }
 .directReg { grid-template-columns:minmax(0,1fr); }
 .directReg input { justify-self:stretch; max-width:none; }
 .debugListing th,.debugListing td { padding:4px 6px; }
}


/* one file workspace; do not scale short names to the full window. */
#sdBrowser{max-width:1180px;margin:12px auto;font-size:17px}
.sdHead,.sdPath,.sdColumnHead{display:flex;align-items:center;justify-content:space-between;gap:12px;flex-wrap:wrap}
.sdHead h2{margin:0}.sdLayout{display:grid;grid-template-columns:210px minmax(0,1fr);gap:18px;margin-top:18px}
.sdPlaces{padding:10px;border-right:1px solid #405363}.sdPlaces h3{margin:0 0 10px}.sdPlaces button{display:block;width:100%;text-align:left;margin:6px 0;padding:12px;font-size:16px}
.sdPlaces details{margin-top:18px}.sdWork{min-width:0}.sdPath{justify-content:flex-start}.sdPath #sdFolder{flex:1;min-width:0;display:flex;flex-wrap:wrap;align-items:center;gap:4px;overflow-wrap:anywhere}.sdPath #sdFolder button{border:0;background:transparent;color:#a6d4ff;padding:6px;font-size:17px}.sdActions input{flex:1;min-width:120px}.sdActions button,.sdActions select,.sdSelection button{font-size:16px;min-height:40px}
.sdColumnHead{font-size:14px;color:#a8bdce;border-bottom:1px solid #405363;padding:8px 12px}.sdManagedRows{max-height:52vh;min-height:150px;gap:2px}.sdManagedRow{border:0;border-bottom:1px solid #314353;border-radius:4px;background:#1a2936;padding:12px;min-height:45px;font-size:var(--work-font,22px);font-family:inherit}.sdManagedRow:nth-child(even){background:#203342}.sdManagedRow.active{background:#245d50}.sdManagedRow small{font-size:14px}.sdPaging[hidden]{display:none}.sdSelection{border-top:1px solid #405363;padding-top:8px;margin-top:8px}.sdSelection p{overflow-wrap:anywhere;font-weight:600}.sdSelection details{font-size:16px}.sdSelection details .toolbar{margin-top:8px}
#sdBrowser button:focus-visible{outline:2px solid #9ed4ff;outline-offset:1px}
@media(max-width:760px){.sdLayout{grid-template-columns:minmax(0,1fr);gap:8px}.sdPlaces{border:0;padding:0;display:flex;gap:5px;flex-wrap:wrap;align-items:center}.sdPlaces h3{width:100%;margin:0}.sdPlaces button{width:auto;min-width:0;margin:0;padding:8px}.sdPlaces details{margin:0}.sdManagedRow{font-size:18px}.sdManagedRow small{font-size:12px}.sdHead{align-items:flex-start}.sdActions input{max-width:100%}}

.sdCapacity{min-width:210px;font-size:15px}.sdCapacity progress{width:100%;height:9px;display:block;margin:5px 0}.sdCapacity small{display:block;color:#a8bdce}.sdVirtualCard{padding:14px;border:1px solid #405363;border-radius:6px;margin:8px 0}.sdVirtualCard h3{margin:0 0 8px}.sdVirtualCard button{font-size:16px}.sdVirtualCard .toolbar{margin:6px 0}.sdVirtualCard p{overflow-wrap:anywhere}.sdVirtualCard summary{cursor:pointer;padding:7px}.sdVirtualCard .catalogRow{display:flex;align-items:center;gap:6px;flex-wrap:wrap;margin:5px 0}.catalogRow button:first-child{flex:1;text-align:left}.catalogRow button{min-height:38px}.sdPlaces button[aria-current="true"]{background:#245d50}.sdVirtualCard input{max-width:100%}

.display {padding:8px;line-height:1;letter-spacing:normal;background:#242124;border:1px solid #5b4b50;box-shadow:inset 0 1px 5px #09090b;}
.sevenSegment{display:block;width:100%;max-width:560px;height:auto;margin:auto;}
.rackThumb,.rackPlaceholder{width:100%;height:100px;object-fit:contain;display:flex;margin:auto;align-items:center;justify-content:center;}
.rackThumb:not([src]){opacity:0}.rackPlaceholder{font-size:13px;color:#b6c8d6;text-align:center}.rackName{display:block;margin-top:8px;}
#asmResult{scroll-margin-top:145px;margin:6px 0;padding:9px 12px;border-radius:6px;background:#1a303d;font-size:16px;}
#asmResult:empty{display:none}#asmResult[data-error="1"]{color:#ffd4d0;background:#4f252d;border:1px solid #e66f70;font-weight:650;}
.asmTextWrap{position:relative;flex:1;min-width:0;height:100%;overflow:hidden;background:#101722;}
#source{position:relative;z-index:2;width:100%;height:100%;background:transparent!important;display:block;color:transparent!important;caret-color:#fff;}
#source::selection{background:#285c90;color:white}#asmColor{position:absolute;z-index:1;top:0;left:0;margin:0;padding:8px;font:var(--work-font)/var(--work-line) Consolas,"Liberation Mono",monospace;white-space:pre;tab-size:4;pointer-events:none;color:#edf3fb;border:0;background:transparent;overflow:visible;max-width:none;min-width:100%;}
#asmColor .asmComment{color:#8fbb97}#asmColor .asmMnemonic{color:#91dcb6}#asmColor .asmDirective{color:#e5b977}#asmColor .asmNumber{color:#a5cfff}#asmColor .asmLabel{color:#ebc88e}#asmColor .asmRegister{color:#d8b7f4}
@media(forced-colors:active){#asmColor{display:none}#source{color:CanvasText!important;caret-color:CanvasText}}
#asmErrorLine{position:absolute;left:0;right:0;background:#66313a;border-left:4px solid #ff5e65;pointer-events:none;z-index:0;}
#asmLines span{display:block;height:var(--work-line);line-height:inherit;}.asmBadNumber{color:#ff8585;background:#66313a;font-weight:bold;}
@keyframes asmAlert{0%,100%{background:#66313a}50%{background:#a9434d}}.asmPulse{animation:asmAlert .65s ease-in-out 3;}
@media(prefers-reduced-motion:reduce){.asmPulse{animation:none}}

/* visible lessons and compact hardware workspaces */
.lessonWorkspace{display:grid;grid-template-columns:minmax(0,1.3fr) minmax(0,1fr);gap:18px;align-items:start;max-width:1180px;margin:auto}
.lessonList{max-height:65vh;overflow:auto;display:flex;flex-direction:column;gap:5px;padding-right:6px;min-height:180px}
.lessonList h3{margin:12px 0 5px;color:#a6cfee;font-size:16px}.lessonList button{text-align:left;font-size:16px;min-height:42px;width:100%}.lessonPreview,.hardwareIntro,.hardwareInstrument{background:#121f2b;border:1px solid #3c5262;border-radius:8px;padding:14px;min-width:0}.lessonPreview h3{margin-top:0}.lessonPreview p,.hardwareIntro p{line-height:1.55}.lessonPreview button{font-size:17px}.lessonGoal{background:#243c4c;padding:12px;border-left:4px solid #7eb8e6;border-radius:5px;font-size:18px;margin:10px 0}.hardwareTop{display:flex;gap:8px;align-items:center;flex-wrap:wrap;margin-bottom:12px}.hardwareIntro{display:grid;grid-template-columns:150px minmax(0,1fr);gap:16px;align-items:center;margin-bottom:14px}.hardwareIntro p{margin:4px 0}.hardwareIntro img,.hardwareIntro svg{width:100%;height:100px;object-fit:contain}.hardwareIntro .rackPlaceholder{height:auto;min-height:100px}.hardwareCaption{font-size:12px;color:#b1c7d8;text-align:center;display:block}.hardwareInstrument{margin:12px 0}.rtcTime{font:700 clamp(25px,5vw,56px)/1.2 monospace;letter-spacing:2px;color:#ff6e5f;background:#1a1011;padding:12px 16px;border:2px solid #50383c;border-radius:6px;display:inline-block}.rtcMeta{display:flex;gap:12px;flex-wrap:wrap;align-items:center;margin:10px 0}.hwValues{display:flex;gap:6px;flex-wrap:wrap;margin:8px 0}.hwValues span{background:#213747;padding:8px 10px;border-radius:4px;font:16px monospace}.rgbBoard{display:grid;grid-template-columns:repeat(8,minmax(0,1fr));gap:7px;background:#1d382f;border:2px solid #66877a;border-radius:8px;padding:14px;margin:10px 0}.rgbUnit{text-align:center;min-width:0;font:13px monospace;color:#e3eff5}.rgbPackage{display:flex;align-items:center;justify-content:center;position:relative;width:min(64px,95%);aspect-ratio:1;margin:0 auto 6px;background:#e0e0d4;border:2px solid #acb1a7;border-radius:6px;box-shadow:0 2px 3px #0008}.rgbPackage i{width:66%;height:66%;border:2px solid #58616a;border-radius:50%;display:block}.rgbUnit small{display:block;font-size:11px;overflow-wrap:anywhere}.relayBoard{display:grid;grid-template-columns:repeat(4,minmax(0,1fr));gap:8px;background:#203d30;border:2px solid #5b7d69;border-radius:8px;padding:10px}.relayPackage{background:#32496b;border:1px solid #7895bb;border-radius:4px;text-align:center;padding:8px 3px;color:#e7f2ff;font:14px monospace}.relayPackage.on{border-color:#ff8171}.relayPackage small{display:block;color:#ecf0e9;font-size:11px}.relayPackage .terminalBlock{display:block;background:#537e59;border-radius:3px;margin:5px 0 0;color:#d9e3ce;letter-spacing:3px}.rackDiagram{width:100%;height:80px;max-width:160px;display:block;margin:auto}.rackName{font-weight:600}.rackSub{display:block;font-size:11px;color:#bed0dc;margin-top:3px}.hardwareNote{font-size:13px;color:#b8cbd8}.hardwareMore{margin-top:10px}.hardwareMore summary{cursor:pointer;padding:9px 0}.ext-actions button{flex:0 1 auto!important;min-width:0}.hardwareInstrument .matrix{max-width:280px}.hardwareInstrument .ext-lcd{font-size:clamp(16px,3vw,26px)}
@media(max-width:720px){.lessonWorkspace{grid-template-columns:1fr}.lessonList{max-height:45vh}.hardwareIntro{grid-template-columns:100px minmax(0,1fr);gap:10px}.rgbBoard{grid-template-columns:repeat(4,minmax(0,1fr))}.relayBoard{grid-template-columns:repeat(2,minmax(0,1fr))}.hardwareTop button{min-height:38px}.lessonGoal{font-size:16px}}

</style>
<h1>Southern Cross Z80 Studio</h1><p id="status" class="muted" role="status">Connexion à la carte… / Connecting…</p><details id="webTiming"><summary>Temps Web / Web timings</summary><output id="webTimingText">—</output></details><div id="ramIdentity" class="ext-program" aria-live="polite"></div>
<header id="workspaceNav"><nav id="nav" aria-label="Navigation principale"><button disabled>Accueil</button><button disabled>Matériel / profils</button><button disabled>Programmation</button><button disabled>Terminal</button><button disabled>Extensions</button><button disabled>Académie</button><button disabled>Fichiers SD</button><button disabled>Réglages</button></nav><nav id="studioNav" aria-label="Programmation" hidden></nav></header><section id="sourcePanel" class="panel" hidden><h2 data-en="Z80 assembler — full source" data-fr="Assembleur Z80 — source complete">Assembleur Z80 — source complete</h2><p data-en="Edit and save the source. Then assemble and choose debug, run or display. ORG: 2000h–3FFFh (SCNEO: 2000h–37FFh)." data-fr="Modifie et enregistre le source. Puis assemble pour déboguer, exécuter ou voir les afficheurs. ORG : 2000h–3FFFh.">Modifie et enregistre le source. Puis assemble pour déboguer, exécuter ou voir les afficheurs. ORG : 2000h–3FFFh.</p><div class="toolbar"><button onclick="newWebASM()" data-en="New program" data-fr="Nouveau programme">Nouveau programme</button><button onclick="openSDPicker()" data-en="Open from SD" data-fr="Ouvrir depuis SD">Ouvrir depuis SD</button><button onclick="saveSourceSD()" data-en="Save to SD" data-fr="Enregistrer sur SD">Enregistrer sur SD</button><details class="compactMenu"><summary data-en="Other file actions" data-fr="Autres actions fichier">Autres actions fichier</summary><div><button onclick="openSource()" data-en="Open from PC" data-fr="Ouvrir depuis PC">Ouvrir depuis PC</button><button onclick="saveSource()" data-en="Save to computer" data-fr="Enregistrer sur PC">Enregistrer sur PC</button><button onclick="saveSourceSD(true)" data-en="Save as on SD" data-fr="Enregistrer sous… (SD)">Enregistrer sous… (SD)</button></div></details><button onclick="toggleEditorSize()" data-en="Expand editor" data-fr="Agrandir éditeur">Agrandir éditeur</button><button id="asmLibraryToggle" onclick="toggleASMExamples()" data-en="Examples" data-fr="Exemples">Exemples</button></div><div class="toolbar"><button class="primary" onclick="assembleSource()" data-en="Assemble and debug" data-fr="Assembler + déboguer">Assembler + déboguer</button><button onclick="assembleSource('run')" data-en="Assemble and run" data-fr="Assembler + exécuter">Assembler + exécuter</button><button onclick="assembleSource('keypad')" data-en="Assemble and show display" data-fr="Assembler + voir les afficheurs">Assembler + voir les afficheurs</button><button id="asmReturn" hidden onclick="assembleSource('extension')" data-en="Assemble, run and return to extension" data-fr="Assembler, exécuter et revenir à l’extension">Assembler, exécuter et revenir à l’extension</button><input id="asmFile" type="file" accept=".asm,.txt" hidden onchange="readSource(this)"></div><div class="asmWorkspace"><div class="asmMain"><div id="asmDocument"><label for="asmDocName" data-en="File name" data-fr="Nom du fichier">Nom du fichier</label><input id="asmDocName" value="programme.asm" maxlength="63" autocomplete="off"><span id="asmDocStatus" role="status"></span></div><p id="asmSDLocation" class="muted"></p><p id="asmResult" role="status" aria-live="polite"></p><div class="asm-editor"><pre id="asmLines" aria-hidden="true">1</pre><div class="asmTextWrap"><div id="asmErrorLine" hidden aria-hidden="true"></div><pre id="asmColor" aria-hidden="true"></pre><textarea id="source" rows="12" wrap="off" style="background:#101722;color:white" aria-label="Source ASM" spellcheck="false">ORG 2100h
</textarea></div></div><div id="asmCursor" class="muted"></div><details><summary data-en="Z80 instruction help" data-fr="Aide instructions Z80">Aide instructions Z80</summary><div class="toolbar"><input id="asmMnemonicInput" maxlength="10" placeholder="LD" aria-label="Mnemonic"><button onclick="findAsmTemplates()" data-en="Find operands" data-fr="Chercher opérandes">Chercher opérandes</button><select id="asmTemplateChoice" aria-label="Instruction template" onchange="showAsmTemplateInfo()"></select><span id="asmTemplateInfo" class="muted" aria-live="polite"></span><button onclick="insertAsmTemplate()" data-en="Insert instruction" data-fr="Insérer instruction">Insérer instruction</button></div></details><p id="sourceSyncInfo" role="status"></p><details id="syncTools"><summary data-en="TFT source tools" data-fr="Outils source TFT">Outils source TFT</summary><button onclick="sendTFTSource()" data-en="Send draft to TFT (no RAM write)" data-fr="Envoyer le brouillon au TFT (sans modifier la RAM)">Envoyer le brouillon au TFT (sans modifier la RAM)</button><button onclick="restoreTFTSource()" data-en="Use TFT source" data-fr="Reprendre source TFT">Reprendre source TFT</button></details></div><div class="splitHandle" data-split="asm" role="separator" tabindex="0" aria-orientation="vertical" aria-label="Largeur éditeur / Editor width" aria-valuemin="45" aria-valuemax="75" aria-valuenow="64"></div><aside id="asmLibrary" class="asmLibrary"><h3 data-en="Example library" data-fr="Bibliothèque d’exemples">Bibliothèque d’exemples</h3><input id="asmLibrarySearch" aria-label="Search examples / Rechercher des exemples" type="search" placeholder="Rechercher…" oninput="renderExampleLibrary(state,true)"><div id="asmLibraryList"></div><p class="muted" data-en="Choose an example to open its source. RAM is unchanged until assembly." data-fr="Choisir un exemple pour ouvrir son source. RAM inchangée avant assemblage.">Choisir un exemple pour ouvrir son source. RAM inchangée avant assemblage.</p></aside></div></section><dialog id="sdPicker"><div class="toolbar"><h2 data-en="Open ASM from SD" data-fr="Ouvrir un ASM sur SD">Ouvrir un ASM sur SD</h2><button onclick="closeSDPicker()" data-en="Cancel" data-fr="Annuler">Annuler</button></div><p class="muted" data-en="Expand folders; double-click a file (or press Enter)." data-fr="Déplier les dossiers ; double-cliquer sur un fichier (ou Entrée).">Déplier les dossiers ; double-cliquer sur un fichier (ou Entrée).</p><div id="sdTree"></div><p id="sdPickerStatus" role="status"></p></dialog><section id="sdBrowser" class="panel" hidden>
<div class="sdHead"><h2 data-en="SD file explorer" data-fr="Explorateur de fichiers SD">Explorateur de fichiers SD</h2><div id="sdSpace" class="muted" aria-live="polite"></div></div>
<div class="sdLayout">
<aside class="sdPlaces"><h3 data-en="Locations" data-fr="Emplacements">Emplacements</h3>
<button onclick="sdShowPlace('places')" data-en="All locations" data-fr="Tous les emplacements">Tous les emplacements</button>
<button onclick="sdShortcut(sdRoot)" data-en="SD card" data-fr="Carte SD">Carte SD</button>
<button onclick="sdShortcut(sdRoot+'/ASM')">ASM</button><button onclick="sdShortcut(sdRoot+'/BIN')">BIN</button><button onclick="sdShortcut(sdRoot+'/HEX')">HEX</button>
<button onclick="sdShowPlace('flash')" data-en="Built-in examples" data-fr="Programmes intégrés">Programmes intégrés</button>
<button onclick="sdShowPlace('rom')">ROMs</button>
<button onclick="sdShowPlace('ram')" data-en="Z80 RAM" data-fr="RAM Z80">RAM Z80</button>
<button onclick="sdShowPlace('draft')" data-en="ASM draft" data-fr="Brouillon ASM">Brouillon ASM</button>
<details><summary data-en="RAM tools" data-fr="Outils RAM">Outils RAM</summary><button onclick="sdTool('save')" data-en="Save RAM as BIN" data-fr="Sauvegarder RAM en BIN">Sauvegarder RAM en BIN</button><button onclick="sdTool('address')" id="sdLoadAddress" data-en="BIN load address" data-fr="Adresse de chargement BIN">Adresse de chargement BIN</button><button onclick="navigate(17)" data-en="Back to assembler" data-fr="Retour assembleur">Retour assembleur</button></details>
</aside>
<div class="sdWork"><div class="toolbar sdPath"><button id="sdUp" onclick="sdGoUp()" data-en="↑ Parent folder" data-fr="↑ Dossier parent" title="Parent / Dossier parent">↑ Dossier parent</button><div id="sdFolder"></div><button onclick="sdRefreshPlace()" data-en="Refresh" data-fr="Actualiser">Actualiser</button></div>
<div id="sdFilePane"><div class="toolbar sdActions"><button onclick="sdManage('mkdir')" data-en="New folder" data-fr="Nouveau dossier">Nouveau dossier</button><button onclick="$('sdUploadFile').click()" data-en="Upload from PC" data-fr="Importer du PC">Importer du PC</button><input id="sdUploadFile" hidden type="file" accept=".asm,.bin,.hex,.txt" onchange="sdUpload(this)"><input id="sdSearch" maxlength="63" aria-label="Search / Recherche" placeholder="Recherche / Search" onkeydown="if(event.key==='Enter')refreshSDBrowser()"><button onclick="refreshSDBrowser()" data-en="Search" data-fr="Chercher">Chercher</button><select id="sdKind" onchange="refreshSDBrowser()" aria-label="Format"><option value="all" data-en="All formats" data-fr="Tous formats">Tous formats</option><option value="asm">ASM</option><option value="bin">BIN</option><option value="hex">HEX</option><option value="txt">TXT</option></select></div>
<div class="sdColumnHead"><span data-en="Name" data-fr="Nom">Nom</span><span data-en="Type / size" data-fr="Type / taille">Type / taille</span></div><div id="sdManagedRows" class="sdManagedRows" role="group"></div><div class="toolbar sdPaging"><button id="sdPrev" onclick="refreshSDBrowser(sdBrowseDir,Math.max(0,sdBrowseOffset-50))" data-en="Previous" data-fr="Précédent">Précédent</button><button id="sdNext" onclick="refreshSDBrowser(sdBrowseDir,sdBrowseNext)" data-en="Next" data-fr="Suivant">Suivant</button></div>
<div class="sdSelection"><p id="sdSelected"></p><div class="toolbar"><button id="sdOpenSelected" class="primary" onclick="activateSDFile()" data-en="Open" data-fr="Ouvrir">Ouvrir</button><button id="sdDownloadSelected" onclick="sdDownload()" data-en="Download" data-fr="Télécharger">Télécharger</button><details id="sdMore"><summary data-en="Manage file" data-fr="Gérer le fichier">Gérer le fichier</summary><div class="toolbar"><button id="sdCopySelected" onclick="sdManage('copy')" data-en="Copy" data-fr="Copier">Copier</button><button id="sdRenameSelected" onclick="sdManage('rename')" data-en="Rename / move" data-fr="Renommer / déplacer">Renommer / déplacer</button><button id="sdDeleteSelected" onclick="sdManage('delete')" data-en="Delete" data-fr="Supprimer">Supprimer</button></div></details></div></div>
<p class="muted" data-en="Double-click a file to open it. Programs only; transfers up to 16 KiB. Original examples protected." data-fr="Double-cliquez sur un fichier pour l’ouvrir. Programmes uniquement ; transferts jusqu’à 16 Kio. Exemples originaux protégés.">Double-cliquez sur un fichier pour l’ouvrir.</p></div><div id="sdVirtualPane" hidden></div><p id="sdDeviceNotice" class="notice" hidden></p><p id="sdManagerStatus" role="status"></p>
</div></div></section>
<main id="content" class="panel"></main><section id="studyPanel" class="panel" hidden><h2 data-en="Program study — live source" data-fr="Atelier — source en cours">Atelier — source en cours</h2><p id="studyInfo" role="status"></p><div class="toolbar"><button onclick="studyAction('step')" data-en="Step" data-fr="Pas à pas">Pas à pas</button><button onclick="studyAction('stop')" data-en="Stop" data-fr="Arrêter">Arrêter</button><button onclick="studyAction('run')" data-en="Run" data-fr="Exécuter">Exécuter</button><button onclick="extensionAction('source')" data-en="Edit loaded source" data-fr="Modifier le source chargé">Modifier le source chargé</button><button onclick="closeStudy()" data-en="Close" data-fr="Fermer">Fermer</button></div><div class="studyGrid"><div><h3 data-en="ASM — click line for breakpoint" data-fr="ASM — cliquer sur une ligne pour un point d’arrêt">ASM — cliquer sur une ligne pour un point d’arrêt</h3><div id="studyLines" class="studyLines"></div></div><div><h3 data-en="CPU / actual instructions" data-fr="CPU / instructions réelles">CPU / instructions réelles</h3><pre id="studyCPU"></pre><p id="studyHelp"></p></div></div><p id="studyError" role="status"></p></section><section id="serialPanel" class="panel" hidden><h2 data-en="Serial console" data-fr="Console SCBUG">Console SCBUG</h2><pre id="serialLog" style="background:#000;color:#80e090;height:300px;overflow:auto;white-space:pre-wrap"></pre><p data-en="START, wait for the prompt, then H. D/G: enter four hex digits and Enter. ESC: cancel. Do not enter I before the HEX transfer." data-fr="DEMARRER, attendre PRET, puis H sans Entree. D/G : quatre chiffres et Entree. ESC : quitter la saisie. Ne pas saisir I avant le transfert HEX.">DEMARRER, attendre PRET, puis H sans Entree. D/G : quatre chiffres et Entree. ESC : quitter la saisie. Ne pas saisir I avant le transfert HEX.</p><input id="serialText" style="width:65%;font:inherit" placeholder="D2100" autocomplete="off"><button onclick="recallTerminal(-1)" data-en="History ↑" data-fr="Historique ↑">Historique &uarr;</button><button onclick="recallTerminal(1)">&darr;</button><button onclick="sendTerminal(false)" data-en="Send without Enter" data-fr="Envoyer sans Entree">Envoyer sans Entree</button><button onclick="sendTerminal(false,true)" data-en="Send + Enter" data-fr="Envoyer + Entree">Envoyer + Entree</button><p data-en="Intel HEX: user area 2000h–37FFh, max. 4096 transmitted characters. Prompt required." data-fr="Intel HEX : zone utilisateur 2000h–37FFh, 4096 caracteres transmis max. Invite &gt; obligatoire.">Intel HEX : zone utilisateur 2000h–37FFh, 4096 caracteres transmis max. Invite &gt; obligatoire.</p><textarea id="serialHex" rows="4" style="width:98%;font:inherit">:082100003E05C607321021C99B
:00000001FF</textarea><input type="file" accept=".hex,.ihx,text/plain" onchange="readHexFile(this)"><button onclick="sendTerminal(true)" data-en="Validate and transfer HEX" data-fr="Valider puis transferer HEX">Valider puis transferer HEX</button></section><section id="academyLogPanel" class="panel" hidden><h3 data-en="Actual Z80 response" data-fr="Reponse reelle du Z80">Reponse reelle du Z80</h3><pre id="academyLog" style="background:#000;color:#80e090;height:220px;overflow:auto;white-space:pre-wrap"></pre></section><p id="error" class="error" role="status"></p><p class="muted" data-en="Local interface shared with TFT. Leaving a lesson restores RAM and restarts the monitor. Do not expose this server to the Internet." data-fr="Interface locale partagee avec le TFT. Quitter un exercice restaure la RAM et redemarre le moniteur. Ne pas exposer ce serveur a Internet.">Interface locale partagee avec le TFT. Quitter un exercice restaure la RAM et redemarre le moniteur. Ne pas exposer ce serveur a Internet.</p>
<section id="demoLab" class="panel" hidden><h2 data-en="Demonstration program" data-fr="Programme de la démonstration">Programme de la démonstration</h2><p id="demoInfo"></p><textarea id="demoSource" spellcheck="false" style="width:100%;min-height:180px;font:16px monospace"></textarea><div class="toolbar"><button onclick="demoAction('assemble')" data-en="Assemble and load" data-fr="Assembler et charger">Assembler et charger</button><button onclick="demoAction('step')" data-en="Step" data-fr="Pas à pas">Pas à pas</button><button onclick="demoAction('run')" data-en="Run" data-fr="Exécuter">Exécuter</button><button onclick="demoAction('stop')" data-en="Stop" data-fr="Arrêter">Arrêter</button><button onclick="demoAction('restart')" data-en="Restart program" data-fr="Revenir au début">Revenir au début</button></div><p id="demoMessage"></p><div class="studioGrid"><section><h3 data-en="Actual instructions at PC" data-fr="Instructions réelles au PC">Instructions réelles au PC</h3><pre id="demoDis"></pre></section><section><h3 data-en="RAM — load address" data-fr="RAM — adresse de chargement">RAM — adresse de chargement</h3><pre id="demoDump"></pre><p id="demoRegs"></p></section></div></section>
<script>
let demoKey='';
async function demoAction(action){
 if(busy||!state)return;
 if(action==='assemble'&&!confirm(state.english?'Replace program in RAM?':'Remplacer le programme en RAM ?'))return;
 busy=true;try{const r=await scFetch('/demolab',{method:'POST',headers:{'X-SC-Action':'1','Content-Type':'application/x-www-form-urlencoded'},body:new URLSearchParams({action,source:$('demoSource').value,page:state.page,revision:state.demoRevision})});$('demoMessage').textContent=await r.text();await refresh(true);}catch(e){$('demoMessage').textContent=e.message;}finally{busy=false;}
}
async function chooseDemo(index){
 if(busy||!state||renderedPage!==state.page)return;
 busy=true;try{const r=await scFetch('/demoselect',{method:'POST',headers:{'X-SC-Action':'1','Content-Type':'application/x-www-form-urlencoded'},body:new URLSearchParams({index,page:state.page,revision:state.demoRevision,selected:state.page===25?state.matrixDemo:state.relayDemo})});if(!r.ok)throw Error(await r.text());await refresh(true);}catch(e){$('error').textContent=e.message;}finally{busy=false;}
}
async function chooseAcademyGroup(group){if(busy||!state||state.page!==22||state.academyActive)return;busy=true;try{const r=await scFetch('/academygroup',{method:'POST',headers:{'X-SC-Action':'1','Content-Type':'application/x-www-form-urlencoded'},body:new URLSearchParams({group,expected:state.academyGroup})});if(!r.ok)throw Error(await r.text());await refresh(true);}catch(e){$('error').textContent=e.message;}finally{busy=false;}}
function demoPicker(s){const names=s.page===25?(s.english?['Patterns','Pong','Chaser','Heart','SC Z80 text','Breakout','64 LED test','Maze','Game of Life']:['Motifs','Pong','Chenillard','Coeur','Texte SC Z80','Breakout','Test 64 LED','Labyrinthe','Game of Life']):(s.english?['Keypad','Direct','Invert','Shift','8 relay test']:['Clavier','Direct','Inversion','Décalage','Test 8 relais']);const current=s.page===25?s.matrixDemo:s.relayDemo;return '<h3>'+(s.english?'Select a demo (does not load)':'Choisir une démo (sans charger)')+'</h3><div class="grid">'+names.map((n,i)=>'<button style="min-height:44px" class="'+(i===current?'primary':'')+'" onclick="chooseDemo('+i+')">'+esc(n)+'</button>').join('')+'</div>';}

function drawDemo(s){
 const show=s.demoPage===s.page&&s.demoSource&&s.demoLength&&extensionToolsOpen&&studyRevision!==s.demoRevision;
 $('demoLab').hidden=!show;if(!show)return;
 const key=s.demoPage+':'+s.demoSource;
 if(key!==demoKey){if(!demoKey||$('demoSource').value===$('demoSource').defaultValue||$('demoSource').value===s.demoSource||confirm(s.english?'Replace the modified Web source?':'Remplacer le source modifié dans le navigateur ?')){$('demoSource').value=s.demoSource;$('demoSource').defaultValue=s.demoSource;}demoKey=key;}
 $('demoInfo').textContent=(s.english?'Entry ':'Entrée ')+hex(s.demoAddress,4)+'h · '+s.demoLength+(s.english?' bytes · ':' octets · ')+(s.run?'RUN':s.halted?'HALT':'STOP')+' · '+(s.english?'Demo source (original or reconstructed)':'Source de démo (original ou reconstruit)');
 $('demoDis').textContent=s.debugRows.map((r,i)=>(i===0?'▶ ':'  ')+hex(r[0],4)+'  '+r[1]+'  '+r[2]).join('\n');
 $('demoDump').innerHTML=s.demoRAM.reduce((rows,v,i)=>{if(i%8===0)rows.push(hex(s.demoAddress+i,4)+' :');rows[rows.length-1]+=' '+(s.demoAddress+i===s.pc?'<mark>'+hex(v)+'</mark>':hex(v));return rows;},[]).join('\n');
 $('demoRegs').textContent='PC '+hex(s.pc,4)+' | AF '+hex(s.af,4)+' | BC '+hex(s.bc,4)+' | DE '+hex(s.de,4)+' | HL '+hex(s.hl,4);
}

const $=id=>document.getElementById(id);
async function scFetch(url, options={}) {
 if(options.method==='POST'&&rackPhotoController)rackPhotoController.abort();
 const controller=new AbortController();const timer=setTimeout(()=>controller.abort(),15000);
 try{return await fetch(url,{...options,signal:controller.signal});}finally{clearTimeout(timer);}
}
let previousRegisters=null, changedRegisters=[], connectionFailures=0;
let sdToolsVisible=false;
function toggleSDTools(){sdToolsVisible=!sdToolsVisible;draw(state,true);}
let state=null,renderedState=null,busy=false,last='',fetching=false,assemblyNotice='',renderedPage=-1;const buttons=['Accueil','Matériel / profils','Programmation','Terminal','Extensions','Académie','Fichiers SD','Réglages'];const destinations=[0,24,17,19,21,6,12,9];
const keyNames=[['Fn','0','1','2','3'],['AD','4','5','6','7'],['+','8','9','A','B'],['-','C','D','E','F']],codes=[[16,0,1,2,3],[17,4,5,6,7],[18,8,9,10,11],[19,12,13,14,15]];
const lessons=['Premier contact','Lire une adresse','Ecrire A5','Ecrire 3C','Adresse suivante','Adresse precedente','Deux octets','Modifier un octet','Choisir la RAM','Ecrire a distance','Bits a 1','Remettre a zero','Relais','Matrice LED','Executer du Z80'];
const historicalBoardPhotos=["/photo169?id=0","/photo169?id=1","/photo169?id=2","/photo169?id=3"];
const cardPhotos=Array(15).fill(null);
let extensionRackPhotos=true,rackPhotoLoading=false,rackPhotoController=null;
const rackPhotoCache=new Map(),rackPhotoFailed=new Set(),rackPhotoRetry=new Map();
function toggleRackPhotos(){extensionRackPhotos=!extensionRackPhotos;rackPhotoFailed.clear();rackPhotoRetry.clear();if(!extensionRackPhotos&&rackPhotoController)rackPhotoController.abort();if(state)draw(state,true);}
// Do not dispatch a burst of simultaneous image GETs to the single ESP32 HTTP task.
async function loadRackPhotos(){
 if(document.hidden||!extensionRackPhotos||!([21,30].includes(state?.page)||extensionWorkspace(state?.page))||rackPhotoLoading||busy||fetching)return;
 const images=Array.from(document.querySelectorAll('#content img[data-sc-photo]'));
 for(const img of images){const cached=rackPhotoCache.get(img.dataset.scPhoto);if(cached&&img.getAttribute('src')!==cached)img.src=cached;}
 const img=images.find(x=>!rackPhotoCache.has(x.dataset.scPhoto)&&!rackPhotoFailed.has(x.dataset.scPhoto)&&(rackPhotoRetry.get(x.dataset.scPhoto)?.after||0)<=Date.now());if(!img)return;
 const url=img.dataset.scPhoto;rackPhotoLoading=true;const controller=new AbortController();rackPhotoController=controller;
 const timeout=setTimeout(()=>controller.abort(),8000);
 try{const response=await fetch(url,{signal:controller.signal,cache:'force-cache'});if(response.status===503){const attempts=(rackPhotoRetry.get(url)?.attempts||0)+1;if(attempts<4)rackPhotoRetry.set(url,{attempts,after:Date.now()+1500*attempts});else rackPhotoFailed.add(url);return;}if(!response.ok)throw Error('Photo HTTP '+response.status);const blob=await response.blob();if(!blob.size)throw Error('Empty photo');const objectURL=URL.createObjectURL(blob);rackPhotoCache.set(url,objectURL);for(const node of document.querySelectorAll('#content img[data-sc-photo]'))if(node.dataset.scPhoto===url)node.src=objectURL;}
 catch(e){if(!controller.signal.aborted)rackPhotoFailed.add(url);}
 finally{clearTimeout(timeout);rackPhotoController=null;rackPhotoLoading=false;setTimeout(loadRackPhotos,100);}
}

const hardwareInfo175={"25": {"name": "SC4 - 8x8", "source": "https://www.kitsrus.com/pdf/sc4.pdf", "fr": ["Presentee avec les relais en decembre 1993 dans Silicon Chip. Extension Kitsrus du kit pedagogique Southern Cross.", "Deux verrous 74HC273 pilotent lignes et colonnes. Le Z80 balaie les LED pour dessiner lettres et animations. Une seconde carte peut partager CN1.", "Ports confirmes : 80h/82h, ou 81h/83h pour la seconde matrice. Persistance visuelle simplifiee. Le mode double remplace les relais."], "en": ["Published with the relay board in Silicon Chip in December 1993. Kitsrus add-on for the Southern Cross trainer.", "Two 74HC273 latches drive rows and columns. Z80 scanning draws letters and animations. A second board can share CN1.", "Verified ports: 80h/82h, or 81h/83h for the second matrix. Simplified visual persistence. Dual mode replaces relays."]}, "26": {"name": "SC3/13/21 - RELAIS", "source": "https://quasarelectronics.co.uk/kit-files/sx/sc03.pdf", "fr": ["Carte Kitsrus de 1993 pour relier le micro-ordinateur au monde exterieur. SC3: un relais; SC13: complement de sept relais.", "Un verrou memorise les huit bits D0-D7. Chaque bit actif commande un relais, pour des charges telles que lampes ou moteurs.", "Cavaliers originaux: 80h a 83h. Le modele fixe OUT 81h; IN 83h est une entree virtuelle du labo. Ne simule pas la puissance electrique."], "en": ["1993 Kitsrus board connecting the computer to the outside world. SC3: one relay; SC13: seven-relay expansion.", "A latch stores eight bits D0-D7. Each active bit drives a relay for loads such as lamps or motors.", "Original jumpers: 80h to 83h. The model fixes OUT 81h; IN 83h is a virtual lab input. No electrical power simulation."]}, "27": {"name": "DS1216B - RTC", "source": "https://www.siliconchip.com.au/Issue/1993/August/The%2BSouthern%2BCross%2BComputer", "fr": ["Option SmartWatch Dallas proposee avec le kit original. Elle permettait de dater les donnees et de conserver le temps.", "Le support intelligent contient une horloge calendrier et une pile. Une sequence sur les acces memoire permet de lire ou regler la date et l heure.", "Modele logique du protocole et du calendrier; demo ROM 1.8. Temps CPU ou temps reel sous tension. Pas une simulation de la pile physique."], "en": ["Dallas SmartWatch option offered with the original kit. It provided date/time keeping.", "The smart socket includes a calendar clock and battery. A memory-access sequence enables reading or setting date and time.", "Logical protocol and calendar; ROM 1.8 demo. CPU time or powered wall time. No physical battery simulation."]}, "28": {"name": "DS1213B - RAM", "source": "https://www.siliconchip.com.au/Issue/1993/August/The%2BSouthern%2BCross%2BComputer", "fr": ["SmartSocket Dallas propose en option sur le kit original: sauvegarder les travaux en RAM apres coupure secteur.", "Le support maintient une SRAM compatible alimentee par une pile et protege les ecritures lors de la coupure.", "Sauvegarde des 8 Kio de RAM principale dans NVS avec CRC32. Restauration explicite a l arret; pas une emulation des signaux du support."], "en": ["Dallas SmartSocket option for the original kit: retain RAM work when mains power is removed.", "The socket provides battery backup to compatible SRAM and protects against writes during power loss.", "Saves 8 KiB base RAM to NVS with CRC32. Explicit restore while stopped; socket signals are not emulated."]}, "29": {"name": "SC-6850 - SERIE", "source": "https://github.com/crsjones/Southern-Cross-Computer-z80", "fr": ["Carte du depot Craig Jones, inspiree du Minimum System Z80 de Grant Searle. Date de cette revision non etablie.", "Le MC6850 ACIA transforme les octets du bus en trames serie et inversement. Controle, statut, donnees et interruption facilitent terminal et transferts.", "Extended: 80h/81h; SCNEO: 4Eh/4Fh. Adresses du modele/ROM, non certifiees PCB. Temporisation serie et IRQ logiques, pas de signal electrique."], "en": ["Craig Jones repository board based on Grant Searle Minimum System Z80. Revision date not established.", "The MC6850 ACIA converts bus bytes to serial frames and back. Control, status, data and interrupt support terminal and transfers.", "Extended: 80h/81h; SCNEO: 4Eh/4Fh. Model/ROM addresses, not PCB certified. Logical serial timing and IRQ, not electrical signals."]}, "31": {"name": "SC-APU - AM9511A", "source": "https://github.com/crsjones/Southern-Cross-Computer-z80", "fr": ["Carte du depot Craig Jones pour le coprocesseur arithmetique AMD AM9511A. Manuel AMD de 1980; date de la carte non etablie.", "Le Z80 empile des operandes et envoie un code. Le composant calcule en entier ou flottant: produits, divisions, racines et fonctions scientifiques.", "Ports virtuels 40h donnees et 41h commande/statut. Format AMD, pile bornee. Mode cadence optionnel: BUSY et attente logiques, non microcode exact."], "en": ["Craig Jones repository board for the AMD AM9511A arithmetic coprocessor. AMD manual from 1980; board date unverified.", "Z80 pushes operands and sends an opcode. The chip performs integer and floating-point products, divisions, roots and scientific functions.", "Virtual ports 40h data and 41h command/status. AMD format, bounded stack. Optional timed mode: logical BUSY and wait, not exact microcode."]}, "32": {"name": "SC-MEM", "source": "https://github.com/crsjones/Southern-Cross-Computer-z80", "fr": ["Carte expansion memoire du depot Craig Jones. Deux supports 28 broches acceptent des composants 8Kx8 ou 32Kx8. Date non etablie.", "Elle augmente la memoire accessible au Z80, pour des programmes et donnees plus volumineux. Le decodage physique depend du montage.", "Modele: RAM 4000h-5FFFh (8 Kio) et 8000h-FFFFh (32 Kio), protection par zone. Cartographie virtuelle, non verifiee sur PCB."], "en": ["Craig Jones memory expansion board. Two 28-pin sockets accept 8Kx8 or 32Kx8 devices. Date unverified.", "It expands Z80 memory for larger programs and data. Physical address decoding depends on board configuration.", "Model: RAM 4000h-5FFFh (8 KiB) and 8000h-FFFFh (32 KiB), per-region protection. Virtual mapping, not PCB verified."]}, "33": {"name": "SC-ALED - RGB", "source": "https://github.com/crsjones/Southern-Cross-Computer-z80", "fr": ["Carte du depot Craig Jones pour LED RGB adressables WS2812B. Extension ulterieure; date de conception non etablie.", "Le circuit transforme les donnees paralleles du Z80 en flux serie module pour choisir individuellement la couleur des LED.", "Modele virtuel: 42h octets GRB, 43h validation; huit LED. Pas de reproduction des impulsions PWM ni des adresses PCB."], "en": ["Craig Jones repository board for addressable WS2812B RGB LEDs. Later add-on; design date unverified.", "The circuit converts Z80 parallel data into a modulated serial stream for individually selecting LED colors.", "Virtual model: 42h GRB bytes, 43h commit; eight LEDs. No PWM waveform or verified PCB addressing."]}, "34": {"name": "SC-LATCH-LCD", "source": "https://github.com/crsjones/Southern-Cross-Computer-z80", "fr": ["Carte SC-LATCH-LCD repertoriee par Craig Jones. Notice detaillee et date de cette carte non confirmees.", "Un afficheur alphanumerique de ce type permet de presenter du texte et des valeurs, au lieu des seuls chiffres du moniteur.", "Modele de caracteres type HD44780: commandes 44h, donnees 45h, 16x2 ou 20x4. Ports et temporisations virtuels; pas de certification PCB."], "en": ["SC-LATCH-LCD board listed by Craig Jones. Detailed manual and date of this board unverified.", "An alphanumeric display of this type presents text and values beyond the numeric monitor display.", "HD44780-style character model: 44h commands, 45h data, 16x2 or 20x4. Virtual ports and timing; not PCB certified."]}, "35": {"name": "SC-CF - COMPACTFLASH", "source": "https://github.com/crsjones/Southern-Cross-Computer-z80", "fr": ["Carte SC-CF repertoriee dans le depot Craig Jones. Date et schema de cette revision non confirmes.", "Le stockage CompactFlash de type ATA permet de lire et ecrire des blocs de donnees par des registres de commande, statut et adresse.", "Modele laboratoire: ports 48h-4Fh, image 4 Kio, secteurs 512 octets et commandes ATA partielles. FLUSH ne remplace pas la sauvegarde SD."], "en": ["SC-CF board listed in Craig Jones repository. Revision date and schematic unverified.", "ATA-style CompactFlash storage reads and writes blocks through command, status and address registers.", "Lab model: ports 48h-4Fh, 4 KiB image, 512-byte sectors and partial ATA commands. FLUSH does not replace SD saving."]}, "36": {"name": "SC-GBCART", "source": "https://github.com/crsjones/Southern-Cross-Computer-z80", "fr": ["Carte du depot Craig Jones concue pour relier une cartouche FLASH Game Boy au Southern Cross. Date non etablie.", "Elle rend une memoire de cartouche accessible au Z80. La commutation de banques permet de changer le bloc visible sans changer toute la carte.", "Modele brut en lecture seule: 6000h-7FFFh, 8 Kio par banque, 2 a 32 banques, 50h/51h. Pas de MBC Game Boy ni de programmation FLASH."], "en": ["Craig Jones repository board designed to connect a Game Boy FLASH cartridge to the Southern Cross. Date unverified.", "It provides cartridge memory to the Z80. Bank switching changes the visible block without replacing the board.", "Raw read-only model: 6000h-7FFFh, 8 KiB per bank, 2 to 32 banks, 50h/51h. No Game Boy MBC or FLASH programming."]}, "37": {"name": "SC-DEBUG", "source": "https://github.com/crsjones/Southern-Cross-Computer-z80", "fr": ["Carte SC-DEBUG repertoriee dans le depot Craig Jones. Documentation fonctionnelle detaillee non confirmee.", "Un outil de diagnostic de bus aide a suivre les acces memoire et I/O du processeur. C est le principe pedagogique illustre ici.", "Trace logicielle des 64 derniers acces, filtrage I/O, visualisation memoire. Pas de reproduction des sondes ni des signaux exacts du PCB."], "en": ["SC-DEBUG board listed in Craig Jones repository. Detailed functional documentation unverified.", "A bus diagnostic tool helps follow CPU memory and I/O accesses. This is the teaching principle illustrated here.", "Software trace of the last 64 accesses, I/O filtering, memory view. No reproduction of physical probes or exact PCB signals."]}, "38": {"name": "SC-CPU", "source": "https://github.com/crsjones/Southern-Cross-Computer-z80", "fr": ["Carte CPU du depot Craig Jones, alternative au SBC pour connecter les cartes d extension. Date non etablie.", "Elle sert de base processeur au montage modulaire, pour utiliser les cartes d extension sans le kit complet.", "Le laboratoire visualise PC, registres et cycles du meme coeur Z80. Ne simule pas un second processeur ni le cablage exact."], "en": ["Craig Jones repository CPU board, an alternative to the SBC for attaching expansion cards. Date unverified.", "It acts as the processor base of a modular assembly, allowing add-ons without the complete trainer.", "Lab displays PC, registers and cycles of the same Z80 core. No second CPU or exact wiring simulation."]}, "39": {"name": "SC-BP - BACKPLANE", "source": "https://github.com/crsjones/Southern-Cross-Computer-z80", "fr": ["Fond de panier extensible a six emplacements documente dans le depot Craig Jones. Date de revision non etablie.", "Il relie le connecteur d extension du Southern Cross a plusieurs cartes partageant le bus. Le choix des adresses evite les conflits.", "Rack virtuel de six emplacements, affectation automatique et controles de conflits. Pas de simulation des charges, broches ou niveaux electriques."], "en": ["Expandable six-slot backplane documented in Craig Jones repository. Revision date unverified.", "It connects the Southern Cross expansion connector to multiple cards sharing the bus. Address selection prevents conflicts.", "Virtual six-slot rack, automatic assignment and conflict checks. No electrical loading, pin or level simulation."]}, "45": {"name": "SC5/SC6 - EPROM", "source": "https://www.siliconchip.com.au/Issue/1993/August/The%2BSouthern%2BCross%2BComputer", "fr": ["Emulateur EPROM intelligent propose a l epoque du kit, SC5 en kit et SC6 assemble. Voir article de 1993 et catalogue 1994.", "Un PC transfere une image binaire ou Intel HEX par port parallele; un 8748 pilote l interface pour remplacer une EPROM 8, 16 ou 32 Kio.", "Outil PC BIN/HEX et test cible virtuel de 8 Kio. Pas d emulation du 8748, du port parallele ou du cablage physique."], "en": ["Intelligent EPROM emulator offered with the original kit, SC5 kit and SC6 assembled. See 1993 article and 1994 catalog.", "A PC transfers binary or Intel HEX over the parallel port; an 8748 controls the interface replacing an 8, 16 or 32 KiB EPROM.", "PC BIN/HEX tool and 8 KiB virtual target test. No 8748, parallel port or physical wiring emulation."]}};
const hardwarePhotoIds175={25:0,26:1,27:2,28:3,29:4,31:6,32:7,33:8,34:9,35:10,36:11,37:12,38:13,39:14,45:-1};
// Functional diagrams, deliberately not presented as photographs or original PCB layouts.
function schematic175(i){
 const chip=(name)=>`<rect x="28" y="23" width="104" height="42" rx="4" fill="#182125" stroke="#b6c1c5"/>${Array.from({length:14},(_,n)=>`<path d="M${32+n*7} 16v8m0 41v8" stroke="#bcc8cd" stroke-width="3"/>`).join('')}<text x="80" y="48" text-anchor="middle" fill="#e6edf2" font-size="13">${name}</text>`;
 let inner=i===1?Array.from({length:8},(_,n)=>`<rect x="${7+n%4*38}" y="${9+Math.floor(n/4)*34}" width="32" height="27" rx="3" fill="#32496b" stroke="#9ab4cc"/><text x="${23+n%4*38}" y="${26+Math.floor(n/4)*34}" text-anchor="middle" fill="white" font-size="10">K${n+1}</text>`).join(''):i===2?chip('DS1216B'):i===3?chip('DS1213B'):i===12?chip('BUS / I/O'):chip('EPROM');
 return `<svg class="rackDiagram" viewBox="0 0 160 85" role="img" aria-label="${state?.english?'Functional diagram':'Schéma fonctionnel'}">${inner}</svg>`;
}
function hardwarePhoto175(i,en){
 const photo=cardPhotos[i];
 if(photo&&extensionRackPhotos)return `<img decoding="async" alt="${en?'Mounted hardware':'Matériel monté'}" data-sc-photo="${photo}" class="rackThumb"><span class="hardwareCaption">${i===0?(en?'LED module photo':'Photo du module LED'):i===8?(en?'Controller + matrix photo':'Photo contrôleur + matrice'):i===9?(en?'Prototype photo':'Photo du prototype'):(en?'Hardware photo':'Photo du matériel')}</span>`;
 if(photo)return `<span class="rackPlaceholder">${en?'Photo hidden':'Photo masquée'}</span>`;
 return schematic175(i)+`<span class="hardwareCaption">${en?'Diagram · photo unavailable':'Schéma · photo indisponible'}</span>`;
}
function hardwareIntro175(s){
 const en=s.english,info=hardwareInfo175[s.page];if(!info)return '';
 const texts=en?info.en:info.fr,i=hardwarePhotoIds175[s.page];
 return `<div class="hardwareTop"><button onclick="navigate(21)">← ${en?'All extensions':'Toutes les extensions'}</button>${s.page>=31?`<button onclick="navigate(30)">${en?'Craig Jones cards':'Cartes Craig Jones'}</button>`:''}${s.extensionExamples?`<button onclick="openExtensionTool('examples')">${en?'ASM examples':'Exemples ASM'}</button>`:''}${s.extensionAbout?`<button onclick="openExtensionTool('about')">${en?'Full card guide':'Fiche complète'}</button>`:''}</div><div class="hardwareIntro"><div>${hardwarePhoto175(i,en)}</div><div><h3 style="margin:0 0 6px">${esc(info.name)} — ${en?'Purpose':'Fonction'}</h3><p>${esc(texts[1])}</p><p class="hardwareNote">${esc(texts[2])}</p><a style="color:#a7d5ff" href="${esc(info.source)}" target="_blank" rel="noopener">${en?'Historical documentation':'Documentation historique'}</a></div></div>`;
}
let rtcManualOpen175=false,rtcManual175='';
function toggleRTCManual175(){rtcManualOpen175=!rtcManualOpen175;if(state)draw(state,true);}
async function applyRTCManual175(){
 if(busy||state?.page!==27)return;
 const input=$('rtcManual175');if(!input||!input.value||!input.checkValidity()){if(input)input.reportValidity();return;}
 const m=input.value.match(/^(\d{4})-(\d{2})-(\d{2})T(\d{2}):(\d{2})(?::(\d{2}))?$/);if(!m)return;
 busy=true;try{while(fetching)await new Promise(r=>setTimeout(r,25));if(state.page!==27)throw Error('RTC context changed');
 const r=await scFetch('/rtc',{method:'POST',headers:{'X-SC-Action':'1','Content-Type':'application/x-www-form-urlencoded'},body:new URLSearchParams({date:[...m.slice(1,6),m[6]||'00'].join(' ')})});
 if(!r.ok)throw Error(await r.text());rtcManualOpen175=false;rtcManual175='';await refresh(true);
 }catch(e){$('error').textContent=e.message;}finally{busy=false;}
}
function rtcView175(s){
 const en=s.english,r=s.rtcRegs||[],t=(a,b)=>en?b:a;
 const h=r[3]||0,unbcd=v=>((v>>4)*10)+(v&15),pad=v=>String(v).padStart(2,'0');
 const hour=h&0x80?(unbcd(h&0x1f)%12+((h&0x20)?12:0)):unbcd(h);
 const clock=[hour,unbcd(r[2]||0),unbcd(r[1]||0)].map(pad).join(':');
 const date=pad(unbcd(r[5]||0))+'/'+pad(unbcd(r[6]||0))+'/20'+pad(unbcd(r[7]||0));
 return `<h2>DS1216B — ${t('Horloge calendrier','Calendar clock')}</h2><div class="hardwareInstrument"><span class="hardwareNote">${t('Instrument virtuel · valeurs BCD lues dans le modèle','Virtual instrument · BCD values read from the model')}</span><div class="rtcMeta"><div class="rtcTime">${clock}</div><div><strong>${date}</strong><br><strong>${s.rtc?t('Activée','Enabled'):t('Désactivée','Disabled')}</strong><br>${s.rtcWall?t('Temps réel sous tension','Wall time while powered'):t('Temps CPU','CPU time')}</div></div><div class="hwValues">${r.map((v,i)=>`<span>${['1/100 s','SEC','MIN','H','DAY','DATE','MONTH','YEAR'][i]||i}: ${hex(v)}h</span>`).join('')}</div><div class="toolbar">${b(s.rtc?t('Désactiver RTC','Disable RTC'):t('Activer RTC','Enable RTC'),80,112)}${b(s.rtcWall?t('Passer en temps CPU','Switch to CPU time'):t('Passer en temps réel','Switch to wall time'),160,80)}<button onclick="syncRTC()">${t('Synchroniser avec le PC','Synchronize from PC')}</button>${b(t('Clavier · Fn F','Keypad · Fn F'),240,112)}<button onclick="toggleRTCManual175()">${t('Régler date / heure','Set date / time')}</button></div>${rtcManualOpen175?`<div class="toolbar"><input id="rtcManual175" type="datetime-local" step="1" min="2000-01-01T00:00:00" max="2099-12-31T23:59:59" value="${esc(rtcManual175)}" aria-label="${t('Date et heure locales','Local date and time')}" oninput="rtcManual175=this.value"><button onclick="applyRTCManual175()">${t('Appliquer en temps réel','Apply in wall time')}</button></div>`:''}<p>${t('Pour commencer : activer la RTC, choisir le temps réel, synchroniser puis charger la démo si souhaité. Le cadran est virtuel, le support réel ne possède pas d’afficheur.','To begin: enable the RTC, select wall time, synchronize, then load the demo if desired. The readout is virtual; the physical socket has no display.')}</p><p>${esc(s.extensionNotice||'')}</p></div>`;
}
function rgbView175(s){const en=s.english;return `<div class="hardwareInstrument"><p class="hardwareNote">${en?'The photo shows the actual controller with a matrix. The current model represents only 8 RGB pixels; this is not the PCB layout.':'La photo montre le contrôleur avec une matrice. Le modèle actuel ne représente que 8 pixels RGB ; ce n’est pas l’implantation PCB.'}</p><div class="rgbBoard">${s.scRGB.map((c,i)=>`<div class="rgbUnit"><span class="rgbPackage"><i style="background:rgb(${c.join(',')});box-shadow:${c.some(v=>v)?'0 0 12px rgb('+c.join(',')+')':'none'}"></i></span>LED ${i}<small>R ${hex(c[0])} G ${hex(c[1])} B ${hex(c[2])}</small></div>`).join('')}</div><div class="hwValues"><span>42h · GRB</span><span>43h · ${en?'Commit':'Validation'}</span><span>${en?'Frames':'Trames'}: ${s.scFrames}</span><span>${en?'Errors':'Erreurs'}: ${s.scLedError}</span></div><p>${en?'Load the RGB demonstration, then run it. Each package shows its current simulated RGB value.':'Charger la démo RGB puis l’exécuter. Chaque boîtier affiche sa valeur RGB simulée actuelle.'}</p></div>`;}
function relayView175(s){return `<div class="hardwareInstrument"><p class="hardwareNote">${s.english?'Functional diagram of SC3 + SC13 (SC21), not exact PCB layout':'Schéma fonctionnel SC3 + SC13 (SC21), pas l’implantation PCB exacte'}</p><div class="relayBoard">${Array.from({length:8},(_,i)=>{const on=!!(s.relays&(1<<i));return `<div class="relayPackage ${on?'on':''}"><strong>K${i+1} · ${on?'ON':'OFF'}</strong><svg viewBox="0 0 60 24" width="60" aria-hidden="true"><circle cx="7" cy="13" r="3" fill="#ddd"/><circle cx="51" cy="13" r="3" fill="#ddd"/><path d="M10 13 L48 ${on?13:3}" stroke="${on?'#ff8b79':'#ddd'}" stroke-width="2"/></svg><small>D${i} = ${+on}</small><span class="terminalBlock">● ● ●</span></div>`;}).join('')}</div></div>`;}
let lessonSelected175=0,lessonSearch175='';
const lessonGroups175=[[0,1],[2,3,4,5,6,7,8,9],[10,11],[12,13],[14]];
const lessonGroupNames175=[['Découverte','Discovery'],['Mémoire','Memory'],['Bits','Bits'],['Périphériques','Peripherals'],['Programmation','Programming']];
const lessonGoals175=[["Revenir à 2000h.", "Return to 2000h."], ["Afficher 2010h.", "Display 2010h."], ["Écrire A5 en 2000h.", "Write A5 at 2000h."], ["Écrire 3C en 2000h.", "Write 3C at 2000h."], ["Afficher 2001h.", "Display 2001h."], ["Afficher 1FFFh.", "Display 1FFFh."], ["Écrire 34 en 2001h.", "Write 34 at 2001h."], ["Remplacer A5 par 7E.", "Replace A5 with 7E."], ["Afficher 2100h.", "Display 2100h."], ["Écrire 42 en 2100h.", "Write 42 at 2100h."], ["Écrire FF en 2000h.", "Write FF at 2000h."], ["Écrire 00 en 2000h.", "Write 00 at 2000h."], ["Fn D : alternance 55/AA.", "Fn D: alternate 55/AA."], ["Fn E : kaléidoscope.", "Fn E: kaleidoscope."], ["Fn 0 : calculer 5 + 7.", "Fn 0: calculate 5 + 7."]];
function selectLesson175(n){lessonSelected175=n;if(state)draw(state,true);}
function lessonCatalog175(s){const en=s.english,names=en?lessonsEN:lessons;let n=lessonSelected175;const compatible=s.rom==='1.8'&&!s.acia||s.rom==='Monitor 1.8'&&!s.acia;const ioRequired=n===12||n===13;const ready=compatible&&(!ioRequired||s.legacyIO);return `<h2>Southern Cross Academy — ${en?'Guided lessons':'Leçons guidées'}</h2><p>${en?'15 practical exercises. Select a lesson to read its objective, then start.':'15 exercices pratiques. Sélectionne une leçon pour lire son objectif, puis commence.'}</p><div class="lessonWorkspace"><div class="lessonList" id="lessonList175">${lessonGroups175.map((g,j)=>`<h3>${lessonGroupNames175[j][en?1:0]}</h3>${g.map(i=>`<button class="${i===n?'primary':''}" onclick="selectLesson175(${i})" aria-pressed="${i===n}">${i+1}. ${esc(names[i])}</button>`).join('')}`).join('')}</div><section class="lessonPreview"><h3>${n+1}. ${esc(names[n])}</h3><p>${esc(lessonGoals175[n][en?1:0])}</p><p class="hardwareNote">${en?'Uses the original keypad and monitor. Starting a lesson backs up RAM and resets the CPU. ROM 1.8 without ACIA is required.':'Utilise le clavier et le moniteur originaux. Le démarrage sauvegarde la RAM et réinitialise le CPU. ROM 1.8 sans ACIA requise.'}</p><p class="hardwareNote">${ready?(en?'Profile ready':'Profil compatible'):(en?'Required: original ROM 1.8'+(ioRequired?' with Classic Plus I/O':''):'Requis : ROM 1.8 originale'+(ioRequired?' avec les E/S Classic Plus':''))}</p><button class="primary" onclick="startLesson175()">${en?'Start lesson':'Commencer la leçon'}</button><button onclick="navigate(24)">${en?'Hardware profiles':'Profils matériels'}</button></section></div>`;}
function startLesson175(){if(!state||busy)return;if(!confirm(state.english?'Start this lesson? RAM is backed up and CPU reset.':'Commencer cette leçon ? La RAM sera sauvegardée et le CPU réinitialisé.'))return;chooseLesson(lessonSelected175);}
function activeLesson175(s){return `<div class="hardwareTop"><button onclick="navigate(6)">← ${s.english?'Back to lessons':'Retour aux leçons'}</button><strong>${s.lessonIndex+1}. ${esc((s.english?lessonsEN:lessons)[s.lessonIndex]||'')}</strong></div>`;}

function tile(n,x,y,i){
 return b(`${hardwarePhoto175(i,!!state?.english)}<span class="rackName">${esc(n)}</span>`,x,y);
}
const uiEnglish={"Accueil":"Home","Annuler":"Cancel","Valider":"Confirm","Effacer":"Clear","Retour":"Back","Aide":"Help","Refaire":"Retry","Reprise":"Resume","Manuel":"Manual","Demo":"Demo","Voir":"View","Suivant":"Next","Precedent":"Previous","Prec.":"Prev.","Liste":"List","Exercices":"Exercises","Commandes":"Commands","Outils":"Tools","Profils":"Profiles","Profils serie":"Serial profiles","Clavier":"Keypad","Clavier Fn F":"Keypad Fn F","Fichiers SD":"SD files","Carte SD":"SD files","Reglages":"Settings","Programmes":"Programs","Programmation":"Programming","Academie":"Academy","Categorie suivante":"Next category","Charger demo":"Load demo","Charger demo (ecrase code 2100h)":"Load demo (overwrites 2100h)","Charger demo horloge":"Load clock demo","Charger et tester":"Load and test","Classic : carte seule":"Classic: base board","Classic Plus : matrice/relais":"Classic Plus: matrix/relays","Extended : ACIA, IO isolees":"Extended: ACIA, isolated I/O","Couleur LED":"LED color","Demo matrice":"Matrix demo","Demo relais":"Relay demo","Demo suivante":"Next demo","Début désassemblage":"Disassembly address","Début du dump":"Dump address","Effacer trace":"Clear trace","Fiche photo / TEST CARTE":"Photo / CARD TEST","Laboratoire bus":"Bus lab","Monter CART_DEMO.bin":"Mount CART_DEMO.bin","Monter CF_DEMO.img":"Mount CF_DEMO.img","Page precedente":"Previous page","Page suivante":"Next page","Plus ancien":"Older","Plus recent":"Newer","Quitter / restaurer RAM":"Exit / restore RAM","Sauver RAM":"Save RAM","Sauver nouvelle copie SD":"Save new SD copy","Test cible virtuelle":"Virtual target test","Test double (remplace RAM)":"Dual test (overwrites RAM)","TEST CARTE (sans modifier RAM)":"CARD TEST (preserve RAM)","Tester copie SD (option)":"Check SD copy (optional)","0 Rejouer":"0 Replay","4 ← Gauche":"4 ← Left","6 Droite →":"6 Right →","Installer":"Install","Retirer":"Remove","Activer IO":"Enable I/O","Entrées":"Inputs","Sorties":"Outputs","Envoyer":"Send","Saisie hexadecimale":"Hex entry","Masquer clavier":"Hide keypad","Afficher clavier":"Show keypad"};
Object.assign(uiEnglish,{"Sources":"Sources","Guide":"Guide","Guides":"Lessons","Reg bis":"Alternate registers","Reg CPU":"CPU registers","Rechercher":"Search","Charger":"Load","Sauver":"Save","Choisir ROM":"Select ROM","Comparatif ROM":"ROM comparison","Saisie HEX":"HEX entry","PILE":"STACK","Cartes":"Cards","Guide":"Guide","Test carte":"Card test","Retester":"Retest","Catalogue":"Catalog","Zero":"Zero","Tout":"All","Temps reel":"Real time","Temps CPU":"CPU time","Desactiver":"Disable","Activer":"Enable","Restaurer RAM":"Restore RAM","Confirmer restauration":"Confirm restore","Filtre I/O":"I/O filter","Filtre tout":"All accesses","Regler depuis ce PC":"Set from this PC"});
Object.assign(uiEnglish,{"ACIA / double matrice incompatibles.": "ACIA / dual matrix incompatible.", "Activer Classic Plus + charger": "Enable Classic Plus + load", "Annuler : retour exemple": "Cancel: back to example", "Classic Plus requis pour les relais.": "Classic Plus required for relays.", "Le code a 2100h sera remplace.": "Code at 2100h will be replaced.", "Le programme sera arrete dans DEBUG.": "Program stopped in DEBUG.", "RESET CPU, changement ROM / cartes.": "CPU reset, ROM / cards change.", "Retour sans charger": "Back without loading", "Titre : fiche et test | point = dessin": "Title: details and test | dot = drawing", "Aucun PCB de substitution": "No substitute PCB", "Photo Craig Jones / capture fournie": "Craig Jones photo / supplied image", "Photo authentique indisponible": "Original photo unavailable", "< Page": "< Page", "BIN : octets | HEX : adresses + controle": "BIN: bytes | HEX: addresses + check", "Categories": "Categories", "Choisir une famille ASM": "Choose an ASM family", "Page >": "Page >", "Retour atelier": "Back to workshop", "Saisie HEX | Effacer pour recommencer": "HEX entry | Clear to restart", "Choisir une famille d'exercices": "Choose a lesson family", "Retour liste": "Back to list", "Programme demo a 0000h -> 2200h=2A": "Demo at 0000h -> 2200h=2A", "Pile (bas -> sommet)": "Stack (bottom -> top)", "30 exemples : choisir une famille": "30 examples: choose a family", "AD : adresse/donnee | Fn : fonctions": "AD: address/data | Fn: functions", "Actualiser": "Refresh", "Adresse RAM (hex)": "RAM address (hex)", "Adresse fournie par le HEX": "Address supplied by HEX", "Adresse non verifiee": "Unverified address", "Appliquer": "Apply", "Autre nom BIN automatique": "New automatic BIN name", "BIN : adresse choisie par toi": "BIN: address chosen by you", "Carte SD non montee": "SD card not mounted", "Charger place le PC et arrete le Z80": "Load sets PC and stops Z80", "Configuration compatible": "Compatible configuration", "Configurer IO": "Configure I/O", "Dernier": "Last", "Fichiers": "Files", "HEX : adresse contenue dans le fichier": "HEX: address contained in file", "Index partiel": "Partial index", "Memoire : simulation PC": "Memory: PC simulation", "Recherche par nom / dossier": "Search by name / folder", "Retoucher pour confirmer RESET": "Tap again to confirm RESET", "SD indisponible": "SD unavailable", "Suiv.": "Next", "Taille en octets (hex)": "Size in bytes (hex)", "Transfert terminal": "Terminal transfer", "Tri : nom": "Sort: name", "Utiliser adresse": "Use address", "Choisir un exercice": "Choose a lesson", "Choisir une leçon": "Choose a lesson", "Régler depuis ce PC": "Set from this PC", "Illustration provisoire": "Provisional illustration"});
Object.assign(uiEnglish,{"STOP avant verification": "STOP before checking", "Verifier avec TEST avant ECRIRE": "Check with TEST before writing", "RAM modifiee - instruction suivante": "RAM changed - next instruction", "ASM : RAM 2000-3FFF seulement": "ASM: RAM 2000-3FFF only", "Modification OK": "Change applied", "Adapter puis Valider": "Adjust then apply", "EDIT ASM": "Edit ASM", "<PAGE": "< Page", "PAGE>": "Page >", "Modifier puis Valider": "Edit then apply", "Retoucher OUVRIR pour remplacer": "Tap OPEN again to replace", "Source ouverte": "Source opened", "Ligne supprimee": "Line deleted", "Modification annulee": "Edit cancelled", "Limite : 8 points d arret": "Limit: 8 breakpoints", "Choisir nom et formats": "Choose name and formats", "Confirmer nouveau programme": "Confirm new program", "Programme vide": "Empty program", "Ligne validee": "Line accepted", "Ligne vide ou source pleine": "Empty line or source full", "Toucher un octet RAM pour modifier": "Tap a RAM byte to edit", "Trace I/O": "I/O trace", "Tester copie SD (option)": "Test SD copy (optional)", "Début du dump": "Dump start", "Début désassemblage": "Disassembly start", "Page precedente": "Previous page", "SC4 — Matrice LED": "SC4 — LED matrix", "SC3 — Relais": "SC3 — Relays", "SC-6850 — recent": "SC-6850 — recent", "Pause": "Pause", "EDITION ASM": "ASM EDITOR", "OPERANDES": "OPERANDS", "Clavier original": "Original keypad", "Instruction suivante": "Next instruction", "Entree": "Enter", "Taille": "Size", "Registre": "Register", "Valeur": "Value", "Nom": "Name", "Aucun fichier": "No file", "Aucun programme": "No program"});
Object.assign(uiEnglish,{"Photo historique": "Historical photo", "Non installee": "Not installed", "PC : PREPARER PHOTO": "PC: PREPARE PHOTO", "FLASH ou carte SD": "FLASH or SD card", "COMPARATIF ROM": "ROM COMPARISON", "Cartes et tests": "Cards / tests", "Bibliotheque": "Library", "Fichiers / ROM": "Files / ROM", "Systeme / WiFi": "System / Wi-Fi", "HEX (8 OCTETS)": "HEX (8 BYTES)", "Saisie HEX": "HEX entry", "Saisie hexadecimale": "Hexadecimal entry", "PILE": "STACK", "Plus ancien": "Older", "Profils serie": "Serial profiles", "Test double (remplace RAM)": "Dual test (overwrites RAM)", "Simple SC4": "Single SC4", "4 ← Gauche": "4 ← Left", "6 Droite →": "6 Right →", "0 Rejouer": "0 Replay", "Charger demo": "Load demo", "Test cible virtuelle": "Virtual target test", "Quitter / restaurer RAM": "Exit / restore RAM", "Fiche photo / TEST CARTE": "Photo / CARD TEST", "Page suivante": "Next page", "Classic : carte seule": "Classic: board only", "Classic Plus : matrice/relais": "Classic Plus: matrix/relays", "Extended : ACIA, IO isolees": "Extended: ACIA, isolated I/O", "Etapes": "Steps"});
Object.assign(uiEnglish,{"Valeur modifiee": "Value changed", "Erreur de ligne": "Line error", "Valeur finale HEX requise; Modifier": "Final HEX value required; Edit", "Toucher une ligne ou ajouter": "Tap a line or add", "Une instruction (8 octets max)": "One instruction (8 bytes max)", "< PAGE": "< PAGE", "PAGE >": "PAGE >", "EXTENSIONS": "EXTENSIONS", "GUIDES": "LESSONS", "RETOUR SOURCE": "BACK TO SOURCE", "Supprimer": "Delete", "Ajouter": "Add", "Inserer": "Insert", "Choisir CLASSIC PLUS pour demo IO": "Select CLASSIC PLUS for I/O demo", "Web : desactive (WifiConfig.h)": "Web: disabled (WifiConfig.h)", "Web : reconnexion STA": "Web: reconnecting STA", "Clavier historique": "Historical keypad", "SD facultative : non testee": "SD optional: not checked", "Manuel": "Manual", "Originale": "Original", "Etalonnage tactile": "Touch calibration"});
function ui(text){return state&&state.english&&Object.prototype.hasOwnProperty.call(uiEnglish,text)?uiEnglish[text]:text;}
function b(text,x,y,cls=''){text=ui(text);return `<button class="${cls}" onclick="tap(${x},${y})">${text}</button>`}function bar(a,bx,c){if(state&&extensionWorkspace(state.page))return '';return '<div class="toolbar">'+b('Accueil',40,222)+(a?b(a,120,222):'')+(bx?b(bx,200,222):'')+(c?b(c,280,222):'')+'</div>'}
function extensionWorkspace(p){return (p>=25&&p<=29)||(p>=31&&p<=39)||p===45;}
let extensionToolsOpen=false,extensionToolsPage=-1;
async function extensionAction(action){
 if(busy||!state)return false;
 const shown=renderedState||state;
 if(action==='source'&&!confirm(shown.english?'Replace the editor draft with the loaded program? Save your draft first.':'Remplacer le brouillon par le programme chargé ? Sauvegarder le brouillon avant.'))return false;
 if(action==='load'&&shown.debugSize&& !confirm(shown.english?'Load the selected demonstration? This can replace RAM.':'Charger la démonstration sélectionnée ? Le programme RAM peut être remplacé.'))return false;
 busy=true;try{while(fetching)await new Promise(r=>setTimeout(r,25));
 const r=await scFetch('/extensionaction',{method:'POST',headers:{'X-SC-Action':'1','Content-Type':'application/x-www-form-urlencoded'},body:new URLSearchParams({action,page:shown.page,revision:shown.demoRevision,selected:shown.page===25?shown.matrixDemo:shown.page===26?shown.relayDemo:0,run:shown.run?1:0,origin:shown.extensionDebugReturn||0})});
 const msg=await r.text();await refresh(true);if(!r.ok)throw Error(msg);if(action==='source'&&state.page===17){asmSDPath=state.asmPath||'';asmSDRevision=state.asmDiskRevision||'';$('source').value=state.asmSource;$('asmDocName').value=state.asmName||'programme.asm';savedAsmText=null;savedAsmName='';sourceConflict=false;updateAsmEditor();}return true;
 }catch(e){$('error').textContent=e.message;return false;}finally{busy=false;}
}
function toggleExtensionTools(){extensionToolsOpen=!extensionToolsOpen;draw(state,true);}
function extensionActionButtons(s){const en=s.english,load=(s.page===28||s.page===29)?(en?'Examples':'Exemples'):s.page===39?(en?'Configure':'Configurer'):s.page===45?(en?'Isolated test':'Test isolé'):(s.page===27?(en?'Load RTC demo':'Charger la démo RTC'):(en?'Load selected demo':'Charger la démo'));return `<div class="toolbar ext-actions"><button onclick="extensionAction('load')">${load}</button><button class="${s.run?'stop':'run'}" onclick="extensionAction('${s.run?'stop':'run'}')">${s.run?(en?'Stop':'Arrêter'):(en?'Run loaded program':'Exécuter le programme')}</button><button onclick="extensionAction('debug')">${en?'Debug':'Déboguer'}</button></div>`;}
let studyRevision=-1,studyPage=-1,studyText='',studyLastLine=0;
let irqEditing=false,irqEditRevision=-1;
function closeStudy(){studyRevision=-1;studyPage=-1;$('studyPanel').hidden=true;}
async function openStudy(){
 if(busy||!state||!state.debugSize)return;
 const shown=renderedState||state;busy=true;
 try{while(fetching)await new Promise(r=>setTimeout(r,25));const r=await scFetch('/sourceview',{method:'POST',headers:{'X-SC-Action':'1','Content-Type':'application/x-www-form-urlencoded'},body:new URLSearchParams({page:shown.page,revision:shown.demoRevision})});const t=await r.text();if(!r.ok)throw Error(t);
 studyText=t;studyRevision=shown.demoRevision;studyPage=shown.page;studyLastLine=0;
 $('studyLines').replaceChildren();studyText.split(/\r\n|\r|\n/).forEach((line,i)=>{const b=document.createElement('button');b.className='studyLine';b.dataset.line=i+1;b.textContent=String(i+1).padStart(4,' ')+'  '+line;b.onclick=()=>studyAction('bp',i+1);$('studyLines').appendChild(b);});await refresh(true);$('studyPanel').scrollIntoView({block:'nearest'});
 }catch(e){$('error').textContent=e.message;}finally{busy=false;}
}
async function studyAction(action,line=0){
 if(busy||!state||studyRevision!==state.demoRevision||studyPage!==state.page)return;
 busy=true;try{while(fetching)await new Promise(r=>setTimeout(r,25));const r=await scFetch('/studyaction',{method:'POST',headers:{'X-SC-Action':'1','Content-Type':'application/x-www-form-urlencoded'},body:new URLSearchParams({page:studyPage,revision:studyRevision,action,line})});const msg=await r.text();await refresh(true);$('studyError').textContent=r.ok?'':msg;}catch(e){$('studyError').textContent=e.message;}finally{busy=false;}
}
function drawStudy(s){
 if(studyRevision!==s.demoRevision||studyPage!==s.page||!s.debugSize){closeStudy();return;}
 $('studyPanel').hidden=false;const en=s.english;
 $('studyInfo').textContent=(s.loadedSourceOriginal?(en?'Original assembled source':'Source assembleur original'):(en?'Reconstructed from bytes':'Reconstruit depuis les octets'))+(s.debugChanged?(en?' — RAM changed: source mapping disabled':' — RAM modifiée : correspondance désactivée'):'')+' · '+s.debugContext;
 $('studyCPU').textContent='PC '+hex(s.pc,4)+'  SP '+hex(s.sp,4)+'  '+(s.run?'RUN':'STOP')+'\nAF '+hex(s.af,4)+'  BC '+hex(s.bc,4)+'\nDE '+hex(s.de,4)+'  HL '+hex(s.hl,4)+'\n\n'+s.debugRows.map(r=>hex(r[0],4)+'  '+r[1]+'  '+r[2]).join('\n');
 const bp=new Set(s.sourceBreakLines||[]),line=s.loadedPCLine||0;
 for(const row of $('studyLines').children){const n=Number(row.dataset.line);row.classList.toggle('current',n===line);row.classList.toggle('bp',bp.has(n));row.disabled=!!s.run||!!s.debugChanged;}
 if(line&&line!==studyLastLine){const row=$('studyLines').children[line-1];if(row){const box=$('studyLines');box.scrollTop=row.offsetTop-box.offsetTop-box.clientHeight/3;}studyLastLine=line;}
 $('studyHelp').textContent=en?'Step to observe changes on the peripheral above. LD loads, OUT writes a port, IN reads it, JR/DJNZ loop. Save a copy before experimenting.':'Avancez pas à pas pour observer le périphérique au-dessus. LD charge, OUT écrit un port, IN le lit, JR/DJNZ font une boucle. Sauvegardez une copie avant vos essais.';
}
function studyButtons(s){return s.debugSize?`<div class="toolbar"><button onclick="openStudy()">${s.english?'Study loaded ASM':'Étudier le source chargé'}</button><button onclick="extensionAction('source')">${s.english?'Edit loaded ASM':'Modifier le source ASM'}</button></div>`:'';}
function extensionReturnButtons(s){return `<div class="toolbar"><button onclick="extensionAction('back')">${s.extensionDebugReturn===51?(s.english?'Back to laboratory':'Retour laboratoire'):(s.english?'Back to extension':'Retour extension')}</button>${s.page===17?'':`<button class="run" onclick="extensionAction('returnrun')">${s.english?'Run and return':'Exécuter et revenir'}</button>`}</div>`;}
function esc(s){return String(s).replace(/[&<>"']/g,x=>({'&':'&amp;','<':'&lt;','>':'&gt;','"':'&quot;',"'":'&#39;'}[x]))}
function hex(n,w=2){return n.toString(16).toUpperCase().padStart(w,'0')}
const seg=[63,6,91,79,102,109,125,7,127,111,119,124,57,94,121,113];
function digits(a){
 const shape=['9,5 31,5 35,9 31,13 9,13 5,9','33,15 37,11 41,15 41,31 37,35 33,31','33,40 37,36 41,40 41,57 37,61 33,57','9,59 31,59 35,63 31,67 9,67 5,63','1,40 5,36 9,40 9,57 5,61 1,57','1,15 5,11 9,15 9,31 5,35 1,31','9,32 31,32 35,36 31,40 9,40 5,36'];
 const cells=a.map((n,i)=>`<g transform="translate(${i*50+(i>=4?12:0)+4} 5)"><rect x="-2" y="0" width="48" height="74" rx="4" fill="#24191b" stroke="#805253"/><rect x="0" y="2" width="44" height="70" rx="3" fill="#170d12"/>${shape.map((p,j)=>`<polygon points="${p}" fill="${n&(1<<j)?'#ff4537':'#4c2628'}" stroke="${n&(1<<j)?'#ff8e73':'#563033'}" stroke-width=".45"/>`).join('')}<circle cx="42" cy="66" r="2.5" fill="${n&128?'#ff5746':'#4c2628'}"/></g>`).join('');
 const text=a.map(n=>(n&127?seg.indexOf(n&127)>=0?hex(seg.indexOf(n&127),1):'?':'_')+(n&128?'.':'')).join('');
 return `<svg class="sevenSegment" viewBox="0 0 320 84" role="img" aria-label="${esc(text)}"><rect x=".5" y=".5" width="319" height="83" rx="6" fill="#14171a" stroke="#5d5355"/>${cells}</svg>`;
}
async function tap(x,y){if(busy||!state)return false;const shown=renderedState||state,expected=shown.page,sdRevision=shown.fileIndexRevision,sdIndex=shown.fileSelection,exampleView=shown.programView,exampleGroup=shown.programGroup,exampleIndex=shown.programIndex,exampleProfile=shown.profileForExample,academyGroup=shown.academyGroup,diagnosticView=shown.systemHardwareView||0,monitorStatus=shown.stabilityStatus||0,inspectTab=shown.inspectTab||0,inspectFrozen=shown.inspectFrozen||0;busy=true;try{while(fetching)await new Promise(r=>setTimeout(r,25));if(state.page!==expected||renderedPage!==expected)throw Error(state.english?'Screen changed':'Écran modifié');const r=await scFetch('/tap',{method:'POST',headers:{'X-SC-Action':'1','Content-Type':'application/x-www-form-urlencoded'},body:`x=${x}&y=${y}&page=${expected}&sdRevision=${sdRevision}&sdIndex=${sdIndex}&sdConfirm=${shown.sdConfirm?1:0}&exampleView=${exampleView}&exampleGroup=${exampleGroup}&exampleIndex=${exampleIndex}&exampleProfile=${exampleProfile}&academyGroup=${academyGroup}&diagnosticView=${diagnosticView}&monitorStatus=${monitorStatus}&inspectTab=${inspectTab}&inspectFrozen=${inspectFrozen}&inspectExpert=${shown.inspectExpert?1:0}&inspectHelp=${shown.inspectHelp?1:0}&inspectDemo=${shown.inspectDemo?1:0}&aboutTarget=${shown.about?shown.about.target:0}&smartRevision=${shown.smartProfile?shown.smartProfile.revision:0}&bpManager=${shown.bpManager?1:0}&bpClear=${shown.bpClearPending?1:0}&memTop=${shown.memAddr}&memFirst=${shown.memFirst}&memLast=${shown.memLast}&memEdit=${shown.edit}`});if(!r.ok){await refresh(true);throw Error(state.english?'Command refused or screen changed':'Commande refusee ou ecran modifie');}await refresh(true);return true;}catch(e){$('error').textContent=e.message;return false;}finally{busy=false;}}
async function memoryCommand(action,extra={}){
 if(busy||!state||state.page!==15||state.edit)return;
 const shown=renderedState||state;busy=true;
 try{while(fetching)await new Promise(r=>setTimeout(r,25));const r=await scFetch('/memory',{method:'POST',headers:{'X-SC-Action':'1','Content-Type':'application/x-www-form-urlencoded'},body:new URLSearchParams({page:15,top:shown.memAddr,first:shown.memFirst,last:shown.memLast,action,window:memoryWindowWeb(shown),...extra})});if(!r.ok){const message=await r.text();await refresh(true);throw Error(message);}await refresh(true);return true;}catch(e){$('error').textContent=e.message;return false;}finally{busy=false;}
}
function memorySetRange(){const start=$('memFirstInput').value.trim(),end=$('memLastInput').value.trim();if(!/^[0-9a-f]{1,4}$/i.test(start)||!/^[0-9a-f]{1,4}$/i.test(end)||parseInt(start,16)>parseInt(end,16)){$('error').textContent=state.english?'Invalid memory range':'Plage mémoire invalide';return;}memoryCommand('range',{start:parseInt(start,16),end:parseInt(end,16)});}
// Browser selection is an absolute address, never a CPU register or a TFT edit.
let memorySelected=null;
let memoryColumnsWeb=Number(workPreference('memColumns',innerWidth<1000?'8':'16'));
let memoryCountWeb=Number(workPreference('memCount',innerWidth<760?'64':'128'));
if(![8,16].includes(memoryColumnsWeb))memoryColumnsWeb=16;
if(![64,128,256].includes(memoryCountWeb))memoryCountWeb=128;
function memoryWindowWeb(s){return Math.min(memoryCountWeb,s.labMemory.length);}
function setMemoryView(kind,value){const n=Number(value);if(kind==='cols'&&[8,16].includes(n)){memoryColumnsWeb=n;saveWorkPreference('memColumns',n);}if(kind==='count'&&[64,128,256].includes(n)){memoryCountWeb=n;saveWorkPreference('memCount',n);}if(state)draw(state,true);}

function memoryPick(a){
 if(busy||!state||state.page!==15||state.edit)return;
 memorySelected=a;draw(state,true);
}
function memoryParse(text){const t=text.trim();return /^[0-9a-f]{1,4}$/i.test(t)?parseInt(t,16):null;}
async function memoryJump(){
 const a=memoryParse($('memGoto').value);
 if(a===null){$('error').textContent=state.english?'Enter a hex address 0000–FFFF':'Saisir une adresse hexadécimale 0000–FFFF';return;}
 memorySelected=a;await memoryCommand('goto',{address:a});
}
async function memoryWrite(){
 const shown=renderedState||state, a=memorySelected, input=$('memNewValue');
 if(!shown||shown.page!==15||shown.run||shown.edit||!input)return;
 const k=a-shown.memAddr,t=input.value.trim();
 if(k<0||k>=memoryWindowWeb(shown)||a>shown.memLast||!shown.memWritable?.[k])return;
 if(!/^[0-9a-f]{1,2}$/i.test(t)){$('error').textContent=shown.english?'Enter one byte (00–FF)':'Saisir un octet (00–FF)';return;}
 const value=parseInt(t,16), original=shown.labMemory[k];
 if(value===original)return;
 await memoryCommand('write',{address:a,original,value});
}
function memoryExplorer(s){
 const en=s.english,first=s.memFirst??0,last=s.memLast??65535;
 const windowSize=memoryWindowWeb(s),cols=memoryColumnsWeb;
 const count=Math.max(0,Math.min(windowSize,last-s.memAddr+1,65536-s.memAddr));
 const rows=Math.ceil((last-first+1)/8),max=Math.max(0,rows-7),row=Math.min(max,Math.max(0,Math.floor((s.memAddr-first)/8)));
 const t=(fr,eng)=>en?eng:fr;
 if(memorySelected===null||memorySelected<s.memAddr||memorySelected>=s.memAddr+count)memorySelected=s.memAddr;
 const k=memorySelected-s.memAddr,v=s.labMemory[k]??0,writeable=!!s.memWritable?.[k];
 const old=renderedPage===15&&renderedState&&!renderedState.edit&&renderedState.rom===s.rom?renderedState:null;
 const changed=a=>old&&a>=old.memAddr&&a<=old.memLast&&a<old.memAddr+old.labMemory.length&&old.labMemory[a-old.memAddr]!==s.labMemory[a-s.memAddr];
 let out=`<div class="mem-head"><h2>${t('Explorateur mémoire','Memory explorer')}</h2><div class="toolbar"><span class="mem-meta">PC ${hex(s.pc,4)}h · SP ${hex(s.sp,4)}h</span>${b(s.run?'Stop':t('Exécuter','Run'),275,62,s.run?'stop':'run')}</div></div><p class="mem-status">${t('Lecture en direct · Navigation sans modifier PC ou SP. Arrêter le CPU avant toute écriture.','Live view · Navigation does not change PC or SP. Stop CPU before writing.')}</p>`;
 out+=`<div class="toolbar mem-nav"><label>${t('Aller à','Go to')} <input id="memGoto" aria-label="${t('Adresse hexadécimale','Hex address')}" maxlength="4" value="${hex(memorySelected,4)}" onkeydown="if(event.key==='Enter')memoryJump()"></label><button class="primary" onclick="memoryJump()">${t('Aller','Go')}</button><label>${t('Début','Start')} <input id="memFirstInput" maxlength="4" value="${hex(first,4)}"></label><label>${t('Fin','End')} <input id="memLastInput" maxlength="4" value="${hex(last,4)}"></label><button onclick="memorySetRange()">${t('Appliquer la plage','Apply range')}</button></div>`;
 out+=`<div class="toolbar">${[['keypad',t('Dernière saisie clavier','Last keypad entry')],['program',t('Programme chargé','Loaded program')],['pc','PC'],['sp','SP'],['rom','ROM'],['ram','RAM'],['all',t('Tout','All')]].map(([a,label])=>`<button onclick="memoryCommand('${a}')">${label}</button>`).join('')}</div>`;
 out+=`<div class="memViewOptions"><label>${t('Octets par ligne','Bytes per row')} <select aria-label="${t('Octets par ligne','Bytes per row')}" onchange="setMemoryView('cols',this.value)">${[8,16].map(n=>`<option ${n===cols?'selected':''}>${n}</option>`).join('')}</select></label><label>${t('Octets par vue','Bytes per view')} <select aria-label="${t('Octets par vue','Bytes per view')}" onchange="setMemoryView('count',this.value)">${[64,128,256].map(n=>`<option ${n===memoryCountWeb?'selected':''}>${n}</option>`).join('')}</select></label></div>`;
 if(s.memNotice)out+=`<p class="mem-notice" role="status">${esc(s.memNotice)}</p>`;
 out+=`<div class="mem-layout"><section class="mem-dump"><div class="mem-caption"><strong>${t('Vue hexadécimale','Hex view')}</strong><span>${hex(s.memAddr,4)}–${hex(s.memAddr+count-1,4)}h · ${count} ${t('octets','bytes')}</span></div><div class="mem-scroll" id="memScroll"><table class="mem-table" style="--mem-cols:${cols}" aria-label="${t('Dump mémoire','Memory dump')}"><thead><tr><th>${t('Adresse','Address')}</th>${Array.from({length:cols},(_,i)=>`<th scope="col">+${hex(i,1)}</th>`).join('')}<th>ASCII</th></tr></thead><tbody>`;
 for(let r=0;r*cols<count;r++){
  const base=s.memAddr+r*cols;let ascii='';out+=`<tr><th scope="row">${hex(base,4)}</th>`;
  for(let c=0;c<cols;c++){
   const idx=r*cols+c,a=base+c;
   if(idx>=count){out+='<td class="mem-empty">—</td>';ascii+=' ';continue;}
   const val=s.labMemory[idx],cls=['mem-byte',val===0?'zero':'',s.memRecent?.[idx]?'recent':'',changed(a)?'changed':'',a===s.pc?'pc':'',a===s.sp?'sp':'',a===memorySelected?'selected':''].filter(Boolean).join(' ');
   ascii+=val>=32&&val<127?String.fromCharCode(val):'.';
   if(!s.run&&s.memWritable?.[idx]){out+=`<td><input class="directByte ${cls}" aria-label="${hex(a,4)}" maxlength="2" value="${hex(val)}" onfocus="selectMemoryCell(this,${a})" onkeydown="directKey(event)" onchange="directByte(this,${a},${val})"></td>`;continue;}
   out+=`<td><button class="${cls}" aria-pressed="${a===memorySelected}" aria-label="${hex(a,4)}h : ${hex(val)}h" title="${hex(a,4)}h · ${hex(val)}h${a===s.pc?' · PC':''}${a===s.sp?' · SP':''}" onclick="memoryPick(${a})">${hex(val)}</button></td>`;
  }
  out+=`<td>${esc(ascii)}</td></tr>`;
 }
 out+=`</tbody></table></div><div class="mem-legend"><span class="changed">● ${t('Modifié depuis la lecture précédente','Changed since previous read')}</span><span class="recent">● ${t('Saisie clavier','Keypad write')}</span><span class="pc">━ PC</span><span class="sp">━ SP</span></div></section>`;
 out+=memoryInspector(s,memorySelected);
 out+=`</div>`;
 out+=`<div class="mem-paging"><button ${row===0?'disabled':''} onclick="memoryCommand('scroll',{row:${Math.max(0,row-Math.floor(windowSize/8))}})">‹ ${t('Précédent','Previous')}</button><label for="memSlider">${t('Position dans la plage','Position in range')}</label><input id="memSlider" type="range" min="0" max="${max}" value="${row}" ${max?'':'disabled'} onchange="memoryCommand('scroll',{row:this.value})"><button ${row===max?'disabled':''} onclick="memoryCommand('scroll',{row:${Math.min(max,row+Math.floor(windowSize/8))}})">${t('Suivant','Next')} ›</button></div>`;
 return out;
}
function memoryInspector(s,a){
 const t=(fr,en)=>s.english?en:fr,k=a-s.memAddr,v=s.labMemory[k]??0,writeable=!!s.memWritable?.[k];
 const ascii=v>=32&&v<127?esc(String.fromCharCode(v)):'—';
 return `<aside class="mem-inspector"><h3>${t('Octet sélectionné','Selected byte')}</h3><div class="mem-values"><div><small>${t('Adresse','Address')}</small><strong>${hex(memorySelected,4)}h</strong></div><div><small>HEX</small><strong>${hex(v)}h</strong></div><div><small>${t('Décimal','Decimal')}</small><strong>${v}</strong></div><div><small>ASCII</small><strong>${ascii}</strong></div></div><small class="muted">${t('Binaire · bit 7 → bit 0','Binary · bit 7 → bit 0')}</small><div class="mem-bits">${Array.from({length:8},(_,i)=>`<span class="${v&(128>>i)?'one':''}">${v&(128>>i)?1:0}</span>`).join('')}</div><p class="mem-status">${memorySelected<0x2000?'ROM · ':memorySelected<0x4000?'RAM · ':''}${writeable?t('Mémoire modifiable','Writable memory'):t('Lecture seule / non modifiable','Read-only / not writable')}</p><div class="mem-edit"><input id="memNewValue" aria-label="${t('Nouvelle valeur hexadécimale','New hex value')}" value="${hex(v)}" maxlength="2" ${s.run||!writeable?'disabled':''} onkeydown="if(event.key==='Enter')memoryWrite()"><button class="primary" ${s.run||!writeable?'disabled':''} onclick="memoryWrite()">${t('Écrire','Write')}</button></div><p class="mem-status">${s.run?t('Arrêter le Z80 pour modifier.','Stop Z80 to edit.'):t('Écriture de cet octet uniquement.','Writes this byte only.')}</p></aside>`;
}
function selectMemoryCell(el,a){
 el.select();
 if(!state||state.page!==15)return;
 memorySelected=a;
 document.querySelectorAll('.mem-byte.selected').forEach(n=>n.classList.remove('selected'));
 el.classList.add('selected');
 const panel=document.querySelector('.mem-inspector');if(panel)panel.outerHTML=memoryInspector(renderedState||state,a);
 const go=$('memGoto');if(go)go.value=hex(a,4);
}
async function nav(i){if(!state)return;if(state.edit&&!await tap(40,200))return;if(state.page===16&&state.disDetail&&!await tap(160,222))return;if(state.page===22&&state.academyActive&&!await tap(40,222))return;if(state.page!==0 && !await tap(state.page===17?300:40,222))return;if(i===0)return;const dest=[0,19,13,40][i];if(dest!==undefined)await navigate(dest);}

async function irqAction(action,extra={}){
 if(busy||!state||state.page!==51)return false;
 const shown=renderedState||state;if(action==='load'&&!confirm(shown.english?'Replace RAM with the selected example? Save your work first.':'Remplacer le programme RAM par cet exemple ? Sauvegarder le travail avant.'))return false;
 busy=true;let ok=false;try{while(fetching)await new Promise(r=>setTimeout(r,25));const r=await scFetch('/irqaction',{method:'POST',headers:{'X-SC-Action':'1','Content-Type':'application/x-www-form-urlencoded'},body:new URLSearchParams({action,revision:shown.demoRevision,...extra})});const msg=await r.text();await refresh(true);if(!r.ok)throw Error(msg);ok=true;}catch(e){$('error').textContent=e.message;}finally{busy=false;}
 if(ok&&action==='load'){irqEditing=false;draw(state,true);await openStudy();}return ok;
}
async function irqEdit(){
 if(busy||!state||state.page!==51||!state.debugSize)return;
 if(irqEditing){irqEditing=false;draw(state,true);return;}
 if($('source').value.trim()&&$('source').value!==savedAsmText&&!confirm(state.english?'Replace the editor draft with the loaded ASM?':'Remplacer le brouillon de l’éditeur par le source chargé ?'))return;
 const shown=state;busy=true;try{const r=await scFetch('/sourceview',{method:'POST',headers:{'X-SC-Action':'1','Content-Type':'application/x-www-form-urlencoded'},body:new URLSearchParams({page:51,revision:shown.demoRevision})});const text=await r.text();if(!r.ok)throw Error(text);asmSDPath='';asmSDRevision='';$('source').value=text;$('asmDocName').value=shown.debugContext;savedAsmText=null;savedAsmName='';irqEditing=true;irqEditRevision=shown.demoRevision;draw(state,true);updateAsmEditor();$('sourcePanel').scrollIntoView({block:'nearest'});}catch(e){$('error').textContent=e.message;}finally{busy=false;}
}
async function irqAssemble(action){
 if(!irqEditing||!state||state.page!==51||busy)return;
 if(irqEditRevision!==state.demoRevision){showAsmResult(state.english?'RAM context changed; reopen source.':'Programme RAM changé ; rouvrir le source.',true);return;}
 if(!confirm(state.english?'Assemble and replace the RAM program?':'Assembler et remplacer le programme RAM ?'))return;
 const ok=await irqAction('assemble',{source:$('source').value,name:asmFileName(),run:action==='run'?1:0});
 if(ok){irqEditRevision=state.demoRevision;showAsmResult(state.english?'Program assembled and loaded; periodic generator OFF.':'Programme assemblé et chargé ; générateur périodique arrêté.');await openStudy();}
}
function irqApply(){const f=Number($('irqFrequency').value),v=$('irqVector').value.trim();if(!Number.isInteger(f)||f<1||f>1000||!/^[0-9a-f]{1,2}$/i.test(v)){$('error').textContent=state.english?'Invalid frequency/vector':'Fréquence/vecteur invalide';return;}irqAction('config',{frequency:f,vector:parseInt(v,16),nmi:$('irqType').value});}
function irqHTML(s){
 const q=s.irq;if(!q)return '';const en=s.english, T=(a,b)=>en?b:a;
 const btn=(a,t,cl='')=>`<button class="${cl}" onclick="irqAction('${a}')">${t}</button>`;
 const E=['—','INT','NMI','RETI','RETN','?INT','?NMI','SP−','SP+'];
 let h=`<h2>${T('Laboratoire d’interruptions Z80','Z80 interrupt laboratory')}</h2><p>${T('Générateur virtuel en cycles Z80. Un seul cœur, une seule RAM.','Virtual generator in Z80 cycles. One core, one RAM.')}</p><div class="toolbar"><select id="irqChoice" aria-label="${T('Exercice','Exercise')}" onchange="irqAction('choose',{choice:this.value})">${q.choices.map((n,i)=>`<option value="${i}" ${q.choice===i?'selected':''}>${i+1}. ${esc(n)}</option>`).join('')}</select><button class="primary" onclick="irqAction('load',{choice:${q.choice}})">${T('Charger','Load')}</button></div><p><strong>${esc(q.requires)}</strong> — ${esc(q.task)}</p><p>${esc(q.notice)}</p>`;
 h+=`<div class="toolbar">${btn('int','INT'+(q.pending&1?' •':''),'primary')}${btn('nmi','NMI'+(q.pending&2?' •':''),'stop')}${btn('auto',q.auto?'AUTO ON':'AUTO OFF',q.auto?'run':'')}${btn('step',T('Pas à pas','Step'))}${btn('over',T('Passer appel','Step over'))}${btn(s.run?'stop':'run',s.run?'STOP':'RUN',s.run?'stop':'run')}<button onclick="openStudy()">${T('Source + points d’arrêt','Source + breakpoints')}</button><button onclick="irqEdit()">${irqEditing?T('Replier éditeur','Collapse editor'):T('Modifier ASM','Edit ASM')}</button></div>`;
 h+=`<div class="studioGrid"><section><h3>${T('CPU et pile','CPU and stack')}</h3><pre>PC ${hex(s.pc,4)}  SP ${hex(s.sp,4)}\nAF ${hex(s.af,4)} BC ${hex(s.bc,4)} DE ${hex(s.de,4)} HL ${hex(s.hl,4)}\nI ${hex(s.i)} R ${hex(s.r)} IM ${s.im} IFF ${s.iff1}/${s.iff2} HALT ${s.halted}\n${esc(s.debugRows.map(r=>hex(r[0],4)+' '+r[1]+' '+r[2]).join('\n'))}</pre><p>${T('SP initial / minimum observé','Initial / minimum SP')}: ${hex(q.initialSP,4)} / ${hex(q.minSP,4)} · ${Math.max(0,q.initialSP-q.minSP)} B ${q.stackWarning?'⚠':''}</p><div class="irqStack">${q.stack.map((v,i)=>`<span class="${i===0?'active':''}">${i===0?'SP → ':''}${hex((s.sp+i)&65535,4)} : ${hex(v)}</span>`).join('')}</div></section><section><h3>${T('Résultat matériel','Hardware result')}</h3><div class="display">${digits(s.digits)}</div><div class="matrix">${s.matrix.map(row=>Array.from({length:8},(_,i)=>`<span class="led ${(row&(128>>i))?'on':''}"></span>`).join('')).join('')}</div><p>${Array.from({length:8},(_,i)=>`<span class="relay ${s.relays&(1<<i)?'on':''}">R${i+1}</span>`).join('')}</p>${s.legacyIO?btn('input',T('Basculer entrée 0','Toggle input 0')):''}${s.neo?`<button onclick="irqAction('rx',{text:'A'})">${T('ACIA : envoyer A','ACIA: send A')}</button>`:''}<p>RAM 3000h : ${hex(q.result||0)}h ${q.result>=32&&q.result<127?esc(String.fromCharCode(q.result)):''}</p></section></div>`;
 h+=`<h3>${T('Générateur','Generator')}</h3><div class="toolbar"><label>Hz <input id="irqFrequency" type="number" min="1" max="1000" value="${q.frequency}" style="width:90px"></label><label>${T('Vecteur','Vector')} <input id="irqVector" maxlength="2" value="${hex(q.vector)}" style="width:64px"></label><select id="irqType"><option value="0" ${q.nmi?'':'selected'}>INT</option><option value="1" ${q.nmi?'selected':''}>NMI</option></select><button onclick="irqApply()">${T('Appliquer','Apply')}</button></div><p>INT ${q.accepted[0]}/${q.requested[0]} · NMI ${q.accepted[1]}/${q.requested[1]} · ${T('Fusionnées','Coalesced')} ${q.coalesced.join('/')}</p>`;
 const events=q.events.slice().reverse();const lo=events[0]?.[0]||0,hi=events[events.length-1]?.[0]||lo;
 h+=`<h3>${T('Trace réelle (cycles)','Actual event trace (cycles)')}</h3><svg viewBox="0 0 640 86" style="width:100%;max-height:110px" role="img" aria-label="${T('Événements par cycle','Events by cycle')}"><line x1="60" y1="20" x2="620" y2="20" stroke="#637e94"/><line x1="60" y1="48" x2="620" y2="48" stroke="#637e94"/><text x="3" y="23" fill="currentColor" font-size="12">INT</text><text x="3" y="51" fill="currentColor" font-size="12">NMI</text>${events.filter(e=>[1,2,5,6].includes(e[5])).map(e=>{let x=60+560*(e[0]-lo)/Math.max(1,hi-lo),y=(e[5]===1||e[5]===5)?20:48;return `<circle cx="${x}" cy="${y}" r="5" fill="${e[5]<=2?'#64d6a1':'#e5ad51'}"><title>${E[e[5]]} T=${e[0]}</title></circle>`;}).join('')}<text x="60" y="80" fill="currentColor" font-size="12">T ${lo} → ${hi}</text></svg><p class="muted">${T('Points : demandes (jaune), prises (vert). Ce n’est pas une capture électrique.','Dots: requests (yellow), acknowledges (green). Not an electrical capture.')}</p><pre>${q.events.map(e=>`${e[0]}  ${E[e[5]]}  PC ${hex(e[1],4)}→${hex(e[2],4)}  SP ${hex(e[3],4)}→${hex(e[4],4)}${e[5]<=2&&e[7]!==4294967295?'  ΔT '+e[7]:''}`).join('\n')}</pre>`;
 h+=`<div class="toolbar">${[[13,T('Débogueur complet','Full debugger')],[15,T('Mémoire','Memory')],[16,T('Désassemblage','Disassembly')],[18,T('Registres','Registers')],[20,T('Inspecteur','Inspector')]].map(x=>`<button onclick="navigate(${x[0]})">${x[1]}</button>`).join('')}</div>`;return h;
}


const studioPages=[13,15,16,17,18,20,3,5,51];
function drawStudioNav(s){
 const el=$('studioNav');el.hidden=!studioPages.includes(s.page);
 const key=s.page+':'+s.english;if(el.dataset.key===key)return;el.dataset.key=key;
 const en=s.english, items=[[17,en?'Assembler':'Assembleur'],[13,en?'Debugger':'Débogueur'],[15,en?'Memory dump':'Dump mémoire']];
 el.innerHTML=items.map(([dest,label])=>`<button class="${s.page===dest?'active':''}" onclick="navigate(${dest})">${label}</button>`).join('')+'<details class="compactMenu"><summary>'+ (en?'Tools':'Outils')+'</summary><div>'+[[16,en?'Disassembler':'Désassembleur'],[18,en?'Registers':'Registres'],[20,en?'Inspector':'Inspecteur'],[51,en?'Interrupts':'Interruptions'],[8,en?'Examples':'Exemples']].map(([d,l])=>`<button onclick="navigate(${d})">${l}</button>`).join('')+'</div></details>'+`<label id="workFontLabel" for="workFont">${en?'Text':'Texte'} <select id="workFont" aria-label="${en?'Workspace text size':'Taille du texte'}" onchange="setWorkFont(this.value);if(state.page===17)updateAsmEditor()">${[16,19,22,25,28,32].map(n=>`<option value="${n}" ${n===workFont?'selected':''}>${n}</option>`).join('')}</select></label>`;
}
function workPreference(key,fallback){try{return localStorage.getItem('sc166.'+key)||fallback;}catch(e){return fallback;}}
function saveWorkPreference(key,value){try{localStorage.setItem('sc166.'+key,String(value));}catch(e){}}
let workFont=Number(workPreference('font170',innerWidth<600?'19':'22'));
if(![16,19,22,25,28,32].includes(workFont))workFont=22;
function setWorkFont(value){workFont=Number(value);if(![16,19,22,25,28,32].includes(workFont))workFont=22;document.documentElement.style.setProperty('--work-font',workFont+'px');document.documentElement.style.setProperty('--work-line',Math.ceil(workFont*1.48)+'px');saveWorkPreference('font170',workFont);requestAnimationFrame(()=>{if($('source'))updateAsmEditor();});}
setWorkFont(workFont);
// Browser-local panel sizing; no firmware or SD writes.
const splitLimits={asm:[45,75,64],debug:[45,72,58]};
let activeSplit=null;
function splitValue(kind){const [lo,hi,def]=splitLimits[kind];const value=Number(workPreference(kind+'Share',def));return Number.isFinite(value)?Math.max(lo,Math.min(hi,value)):def;}
function applySplit(kind,value){const [lo,hi]=splitLimits[kind];value=Math.round(Math.max(lo,Math.min(hi,value)));document.documentElement.style.setProperty('--'+kind+'-share',value+'%');saveWorkPreference(kind+'Share',value);document.querySelectorAll('[data-split="'+kind+'"]').forEach(el=>el.setAttribute('aria-valuenow',value));}
for(const kind of Object.keys(splitLimits))applySplit(kind,splitValue(kind));
document.addEventListener('pointerdown',e=>{const el=e.target.closest('.splitHandle');if(!el||e.button!==0)return;e.preventDefault();el.focus({preventScroll:true});activeSplit={el,kind:el.dataset.split,id:e.pointerId};el.setPointerCapture(e.pointerId);document.documentElement.classList.add('splitDragging');});
document.addEventListener('pointermove',e=>{if(!activeSplit||activeSplit.id!==e.pointerId)return;const r=activeSplit.el.parentElement.getBoundingClientRect();if(r.width>0)applySplit(activeSplit.kind,(e.clientX-r.left)*100/r.width);});
function endSplit(e){if(!activeSplit||activeSplit.id!==e.pointerId)return;activeSplit=null;document.documentElement.classList.remove('splitDragging');}
for(const event of ['pointerup','pointercancel','lostpointercapture'])document.addEventListener(event,endSplit);
document.addEventListener('keydown',e=>{const el=e.target.closest('.splitHandle');if(!el||!['ArrowLeft','ArrowRight','Home','End'].includes(e.key))return;e.preventDefault();const kind=el.dataset.split;applySplit(kind,e.key==='Home'?splitLimits[kind][0]:e.key==='End'?splitLimits[kind][1]:splitValue(kind)+(e.key==='ArrowRight'?2:-2));});
function toggleEditorSize(){const e=document.querySelector('.asm-editor');e.style.height=e.style.height?'':'82vh';requestAnimationFrame(updateAsmEditor);}
let pickerGeneration=0,pickerDir='/SouthernCross/PROGRAMS';
function closeSDPicker(){pickerGeneration++;$('sdPicker').close();}
async function openSDPicker(){
 if(busy||!state||![17,51].includes(state.page))return;
 const dlg=$('sdPicker');if(dlg.open)return;dlg.showModal();$('sdPickerStatus').textContent='';$('sdTree').replaceChildren();
 const generation=++pickerGeneration;
 await loadTreeFolder(sdRoot,$('sdTree'),generation,0,asmSDPath?sdParent(asmSDPath):pickerDir);
}
async function loadTreeFolder(dir,host,generation,offset=0,expandPath=''){
 if(generation!==pickerGeneration)return;
 const status=$('sdPickerStatus');status.textContent=sdT('Lecture SD…','Reading SD…');
 try{
  const r=await scFetch('/sdlist?'+new URLSearchParams({dir,q:'',offset,kind:'asm'}),{cache:'no-store'});
  if(!r.ok)throw Error(await r.text());const data=await r.json();if(generation!==pickerGeneration)return;
  if(!offset)host.replaceChildren();
  for(const row of data.rows){
   if(row.dir){const d=document.createElement('details'),summary=document.createElement('summary'),child=document.createElement('div');summary.textContent='📁 '+row.name;child.className='treeFiles';d.append(summary,child);host.append(d);let loaded=false;
    d.addEventListener('toggle',()=>{if(d.open&&!loaded){loaded=true;loadTreeFolder(row.path,child,generation,0,expandPath);}});
    if(expandPath===row.path||expandPath.startsWith(row.path+'/'))d.open=true;
   }else if(/\.asm$/i.test(row.name)){const b=document.createElement('button');b.type='button';b.textContent='▧ '+row.name;b.title=row.path;const open=async()=>{if(busy)return;const ok=await openSDASM(row.path);if(ok===true){pickerDir=dir;closeSDPicker();}else status.textContent=$('asmResult').textContent;};b.ondblclick=open;b.onkeydown=e=>{if(e.key==='Enter'||e.key===' '){e.preventDefault();open();}};b.onclick=()=>{host.querySelectorAll('button.active').forEach(x=>x.classList.remove('active'));b.classList.add('active');};host.append(b);}
  }
  if(data.next>=0){const more=document.createElement('button');more.textContent=sdT('Afficher la suite…','Show more…');more.onclick=()=>{more.remove();loadTreeFolder(dir,host,generation,data.next,expandPath);};host.append(more);}
  if(!host.children.length){const empty=document.createElement('p');empty.textContent=sdT('Aucun fichier ASM','No ASM files');host.append(empty);}status.textContent='';
 }catch(e){if(generation===pickerGeneration)status.textContent=e.message;}
}

async function setBP(addr){if(busy||!state||state.run)return;busy=true;try{const r=await scFetch('/bp',{method:'POST',headers:{'X-SC-Action':'1','Content-Type':'application/x-www-form-urlencoded'},body:'address='+addr});if(!r.ok)throw Error(await r.text());await refresh(true);}catch(e){$('error').textContent=e.message;}finally{busy=false;}}

function directKey(e){if(e.key==='Escape'){e.preventDefault();e.target.value=e.target.defaultValue;e.target.blur();}else if(e.key==='Enter'){e.preventDefault();e.target.blur();}}
function styledInstruction(text){const match=String(text).match(/^(\S+)(.*)$/);return match?esc(match[1])+`<span class="operand">${esc(match[2])}</span>`:esc(text);}
function directReg(s,i){const v=s.labRegs[i],w=i<12?4:2;return `<label class="directReg ${changedRegisters[i]?'changed':''}"><span>${regNames[i]}</span><input aria-label="${regNames[i]}" maxlength="${w}" spellcheck="false" value="${hex(v,w)}" ${s.run?'disabled':''} onfocus="this.select()" onkeydown="directKey(event)" onchange="writeRegister(this,${i},${v})"></label>`;}
async function writeRegister(el,i,old){const t=el.value.trim(),w=i<12?4:2;if(!new RegExp('^[0-9a-f]{1,'+w+'}$','i').test(t)){el.value=el.defaultValue;$('error').textContent=state.english?'Invalid hexadecimal value':'Valeur hexadécimale invalide';return;}await registerValue(i,old,parseInt(t,16));}
async function registerValue(i,old,value){if(busy||!state||state.run||old===value)return;const shown=renderedState||state;busy=true;try{while(fetching)await new Promise(r=>setTimeout(r,25));const r=await scFetch('/registervalue',{method:'POST',headers:{'X-SC-Action':'1','Content-Type':'application/x-www-form-urlencoded'},body:new URLSearchParams({page:shown.page,revision:shown.demoRevision,index:i,original:old,value})});const msg=await r.text();await refresh(true);if(!r.ok)throw Error(msg);}catch(e){$('error').textContent=e.message;}finally{busy=false;}}
function directFlags(s){return `<div class="toolbar directFlags">${['S','Z','Y','H','X','P/V','N','C'].map((f,i)=>`<button ${s.run?'disabled':''} class="${(s.labRegs[0]&255)&(128>>i)?'active':''}" onclick="registerValue(0,${s.labRegs[0]},${s.labRegs[0]^(128>>i)})">${f}:${(s.labRegs[0]>>(7-i))&1}</button>`).join('')}</div>`;}
async function directByte(el,a,old){const t=el.value.trim();if(!/^[0-9a-f]{1,2}$/i.test(t)){el.value=el.defaultValue;$('error').textContent=state.english?'Invalid byte':'Octet invalide';return;}const value=parseInt(t,16);if(value===old)return;memorySelected=a;await memoryCommand('write',{address:a,original:old,value});}

async function navReg(i){if(await tap(238,36))await tap(i%2?235:80,62+Math.floor(i/2)*18);}
async function assembleSource(action='debug'){
 if(busy||!state)return;
 if(state.page===51){await irqAssemble(action);return;}
 if(state.page!==17||state.asmEditorReady===false)return;
 if(sourceConflict&&!confirm(state.english?'TFT source changed. Assemble your preserved Web draft anyway?':'La source TFT a changé. Assembler quand même le brouillon Web conservé ?'))return;
 if(!confirm(state.english?'Load this edited source into RAM?':'Charger cette version du code en RAM ?'))return;
 const ed=$('source'),draft=ed.value,name=asmFileName();
 busy=true;ed.readOnly=true;$('asmDocName').readOnly=true;
 try{
   while(fetching)await new Promise(r=>setTimeout(r,25));
   const r=await scFetch('/assemble',{method:'POST',headers:{'X-SC-Action':'1','Content-Type':'application/x-www-form-urlencoded'},body:new URLSearchParams({source:draft,base:lastTFTSource||'',baseName:lastTFTName,name,action})});
   let msg=await r.text();await refresh(true);
   if(!r.ok&&state&&!state.english)msg=msg.replace('Unknown mnemonic','Mnémonique inconnu').replace('Unbalanced parentheses','Parenthèses non équilibrées').replace('Unsupported operand or out of range','Opérande invalide ou valeur hors limites');
   showAsmResult(msg,!r.ok);
   if(r.ok&&state){assemblyNotice=msg;outputHint=guessOutput(draft);outputHintRevision=state.demoRevision;draw(state,true);}
   else if(state&&state.page===17){const m=msg.match(/(?:Ligne|Line)\s+(\d+)/i);if(m)focusAsmLine(Number(m[1]));}
 }catch(e){showAsmResult(e.message,true);}finally{busy=false;ed.readOnly=false;$('asmDocName').readOnly=false;}
}

const regNames=['AF','BC','DE','HL',"AF'","BC'","DE'","HL'",'PC','SP','IX','IY','I','R'];
$('nav').innerHTML=buttons.map((n,i)=>`<button data-dest="${destinations[i]}" onclick="navigate(${destinations[i]})">${n}</button>`).join('');
async function navigate(dest){if(busy||!state)return false;if(rackPhotoController)rackPhotoController.abort();const expected=state.page;let leave=0;if(state.guide||state.academyActive){if(!confirm(state.english?'Leaving this lesson restores RAM. Continue?':'Quitter cet exercice restaure la RAM. Continuer ?'))return false;leave|=1;}if(state.edit){if(!confirm(state.english?'Leave the current edit without confirming it?':'Quitter la saisie en cours sans la valider ?'))return false;leave|=2;}busy=true;try{while(fetching)await new Promise(r=>setTimeout(r,25));const r=await scFetch('/navigate',{method:'POST',headers:{'X-SC-Action':'1','Content-Type':'application/x-www-form-urlencoded'},body:'dest='+dest+'&expected='+expected+'&leave='+leave});if(!r.ok)throw Error(await r.text());await refresh(true);if(expected!==dest)window.scrollTo(0,0);return true;}catch(e){$('error').textContent=e.message;return false;}finally{busy=false;if(state?.page===12)updateSDWorkspace(state);}}
let asmExamplesVisible=workPreference('examples','open')!=='closed',webImportName='',outputHint=0,outputHintRevision=-1,personalDemosOpen=false;
const profileNames=['Classic','Classic Plus','Extended','SCNEO 1.0'];
// Only a hint: literal OUT operands or simple EQU aliases. Never guess a dynamic port.
function guessOutput(source){
 const clean=source.replace(/;[^\r\n]*/g,'');const eq={};
 const num=t=>/^[0-9a-f]+h$/i.test(t)?parseInt(t,16):/^0x[0-9a-f]+$/i.test(t)?parseInt(t,16):/^\d+$/.test(t)?Number(t):undefined;
 for(const m of clean.matchAll(/^\s*([a-z_][a-z_0-9]*)\s+EQU\s+([^\s]+)\s*$/gim))eq[m[1].toUpperCase()]=num(m[2]);
 const ports=new Set();for(const m of clean.matchAll(/\bOUT\s*\(\s*([a-z_0-9]+)\s*\)\s*,/gi)){const v=num(m[1])??eq[m[1].toUpperCase()];ports.add(v);}
 if([...ports].some(v=>v===undefined))return 0;
 return ports.has(0x81)&&!ports.has(0x80)&&!ports.has(0x82)?26:ports.has(0x80)&&ports.has(0x82)&&!ports.has(0x81)?25:0;
}
async function programOutput(target){
 if(busy||!state||state.page!==13||!state.debugSize)return;
 const shown=renderedState||state;busy=true;
 try{while(fetching)await new Promise(r=>setTimeout(r,25));const r=await scFetch('/programoutput',{method:'POST',headers:{'X-SC-Action':'1','Content-Type':'application/x-www-form-urlencoded'},body:new URLSearchParams({target,revision:shown.demoRevision})});if(!r.ok)throw Error(await r.text());await refresh(true);}catch(e){$('error').textContent=e.message;}finally{busy=false;}
}
function outputActions(s){
 if(!s.debugSize)return '';
 const en=s.english,hint=outputHintRevision===s.demoRevision?outputHint:0;
 return '<section class="panel"><h3>'+(en?'Run and see the result':'Exécuter et voir le résultat')+'</h3><p>'+(en?'Choose the actual output of your program. No built-in demo will be loaded.':'Choisis la sortie de ton programme. Aucune démonstration intégrée ne sera chargée.')+'</p>'+(hint?'<p>'+ (en?'Possible output detected (confirm): ':'Sortie possible détectée (à confirmer) : ')+(hint===26?'SC3 / 81h':'SC4 / 80h + 82h')+'</p>':'')+'<div class="toolbar"><button class="'+(hint===26?'primary':'')+'" onclick="programOutput(26)">'+(en?'Run → 8 relays':'Exécuter → 8 relais')+'</button><button class="'+(hint===25?'primary':'')+'" onclick="programOutput(25)">'+(en?'Run → LED matrix':'Exécuter → matrice LED')+'</button><button onclick="navigate(24)">'+(en?'Hardware setup':'Configuration matérielle')+'</button><button onclick="navigate(15)">'+(en?'View RAM':'Voir la mémoire')+'</button></div></section>';
}
function newWebASM(){
 if(busy||!state||state.page!==17)return;
 const editor=$('source');
 const rest=editor.value.replace(/^\s*ORG[ \t]+[^\r\n]*(?:\r?\n|$)/i,'').trim();
 if(rest&&!confirm(state.english?'Replace this Web draft? RAM and TFT are unchanged.':'Remplacer ce brouillon Web ? RAM et TFT inchangés.'))return;
 const origin=(editor.value.match(/^\s*ORG[ \t]+([0-9A-F]{4})h\b/i)||[])[1];
 const address=origin?parseInt(origin,16):0x2100;
 const max=state.rom&&state.rom.startsWith('SCNEO')?0x3800:0x4000;
 asmSDPath='';asmSDRevision='';webImportName='';editor.value='ORG '+hex(address>=0x2000&&address<max?address:0x2100,4)+'h\n';
 $('asmDocName').value='programme.asm';savedAsmText=null;savedAsmName='';updateAsmEditor();editor.focus();editor.setSelectionRange(editor.value.length,editor.value.length);
 showAsmResult(state.english?'New Web draft; ready to edit.':'Nouveau brouillon Web ; prêt à éditer.');
 draw(state,true);
}
let exampleLibraryKey='', exampleLibraryOpen=new Set([0]);
function toggleASMExamples(){asmExamplesVisible=!asmExamplesVisible;saveWorkPreference('examples',asmExamplesVisible?'open':'closed');if(state)renderExampleLibrary(state,true);if(asmExamplesVisible&&innerWidth<=760)$('asmLibrary').scrollIntoView({block:'start'});}
function renderExampleLibrary(s,force=false){
 if(!s||s.page!==17)return;
 const panel=$('sourcePanel'),library=$('asmLibrary'),search=$('asmLibrarySearch'),list=$('asmLibraryList');
 panel.classList.toggle('examplesClosed',!asmExamplesVisible);library.hidden=!asmExamplesVisible;
 $('asmLibraryToggle').setAttribute('aria-expanded',String(asmExamplesVisible));
 search.placeholder=s.english?'Search examples…':'Rechercher un exemple…';
 const query=search.value.trim().toLowerCase(),categories=s.programCategories||[],titles=s.programTitles||[];
 const key=JSON.stringify([s.english,query,categories,titles]);
 if(!force&&key===exampleLibraryKey)return;
 exampleLibraryKey=key;
 list.innerHTML=categories.map((c,i)=>{
   const hits=titles.slice(c[1],c[2]).map((name,k)=>[name,c[1]+k]).filter(([name])=>!query||name.toLowerCase().includes(query)||c[0].toLowerCase().includes(query));
   if(!hits.length)return '';
   return `<details data-group="${i}" ${query||exampleLibraryOpen.has(i)?'open':''} ontoggle="if(this.isConnected&&!$('asmLibrarySearch').value.trim()){if(this.open)exampleLibraryOpen.add(${i});else exampleLibraryOpen.delete(${i});}"><summary>${esc(c[0])} (${hits.length})</summary>${hits.map(([name,index])=>`<button type="button" onclick="fetchASMExample(${index})">${esc(name)}</button>`).join('')}</details>`;
 }).join('')||`<p class="exampleEmpty">${s.english?'No matching example':'Aucun exemple correspondant'}</p>`;
}
async function fetchASMExample(index){if(busy||!state||state.page!==17||(asmDraftDirty()&&!confirm(state.english?'Replace unsaved Web draft? RAM is unchanged.':'Remplacer le brouillon Web non enregistré ? RAM inchangée.')))return;busy=true;try{const r=await scFetch('/asmexample?index='+encodeURIComponent(index),{cache:'no-store'});if(!r.ok)throw Error(await r.text());$('source').value=await r.text();asmSDPath='';asmSDRevision='';webImportName='';$('asmDocName').value=(state.programTitles?.[index]||'exemple').replace(/[^a-zA-Z0-9_. -]/g,'_').slice(0,55)+'.asm';$('source').scrollTop=0;savedAsmText=null;savedAsmName='';updateAsmEditor();showAsmResult(state.english?'Example ready to edit, transfer or assemble.':'Exemple prêt à modifier, transférer ou assembler.');}catch(e){$('asmResult').textContent=e.message;}finally{busy=false;}}
let asmDetails=[];
function showAsmTemplateInfo(){
 const info=asmDetails[$('asmTemplateChoice').selectedIndex];
 $('asmTemplateInfo').textContent=info?`${state.english?info[4]:info[3]} | ${info[1]} T | ${state.english?'Flags':'Indicateurs'}: ${info[2]}`:'';
}
async function findAsmTemplates(){
 if(busy||!state||state.page!==17)return;
 const editor=$('source');
 const before=editor.value.slice(0,editor.selectionStart).split('\n').pop();
 const mnemonic=($('asmMnemonicInput').value||before.trim().replace(/^[A-Za-z_][A-Za-z_0-9]*:\s*/, '').split(/\s+/)[0]||'LD').trim().toUpperCase();
 busy=true;
 try {
  const r=await scFetch('/asmtemplates?detail=1&mnemonic='+encodeURIComponent(mnemonic),{cache:'no-store'});
  if(!r.ok)throw Error(await r.text());
  asmDetails=(await r.text()).split('\n').filter(Boolean).map(row=>row.split('\t'));
  const list=$('asmTemplateChoice');
  list.replaceChildren(...asmDetails.map(row=>new Option(row[0],row[0])));
  showAsmTemplateInfo();
  $('asmResult').textContent=asmDetails.length?(state.english?'Choose a template, then insert.':'Choisir un modèle puis insérer.'):(state.english?'No documented template found.':'Aucun modèle documenté trouvé.');
 }catch(e){$('asmResult').textContent=e.message;}finally{busy=false;}
}
function replaceAsmLine(source,a,b,value){
 if(a!==b)return [a,b,value];
 const start=a===0?0:source.lastIndexOf('\n',a-1)+1;
 const next=source.indexOf('\n',a),end=next<0?source.length:next;
 const line=source.slice(start,end);
 const prefix=(line.match(/^\s*(?:[A-Za-z_][A-Za-z_0-9]*:\s*)?/)||[''])[0];
 const semicolon=line.indexOf(';'),comment=semicolon<0?'':line.slice(semicolon);
 return [start,end,prefix+value+(comment?' '+comment:'')];
}
function insertAsmTemplate(){
 if(!state||state.page!==17)return;
 const ed=$('source'),v=$('asmTemplateChoice').value;if(!v)return;
 const [a,b,text]=replaceAsmLine(ed.value,ed.selectionStart,ed.selectionEnd,v);
 ed.setRangeText(text,a,b,'end');ed.focus();updateAsmEditor();
}
function loadExample(){if(confirm(state&&state.english?'Replace editor text?':'Remplacer le texte de l’éditeur ?')){$('source').value='ORG 2100h\nLD A,05h\nADD A,07h\nLD (2110h),A\nHALT';updateAsmEditor();}}
function openSource(){$('asmFile').click()}
let savedAsmText=null,savedAsmName='',asmLineCount=0,asmSaveKind='';
function asmFileName(){let n=$('asmDocName').value.trim().replace(/[^a-zA-Z0-9_. -]/g,'_').replace(/\.(asm|txt)$/i,'');return (n.slice(0,59)||'programme')+($('asmDocName').value.trim().match(/\.asm$/i)||['.asm'])[0];}
let asmErrorLine=0,asmErrorSource='';
function clearAsmHighlight(){asmErrorLine=0;asmErrorSource='';$('asmErrorLine').hidden=true;$('asmLines').querySelector('.asmBadNumber')?.classList.remove('asmBadNumber');}
function showAsmResult(msg,error=false){
 $('asmResult').textContent=msg;$('asmResult').dataset.error=error?'1':'0';
 clearAsmHighlight();
}
function positionAsmError(){
 const ed=$('source'),mark=$('asmErrorLine');
 if(!asmErrorLine||ed.value!==asmErrorSource){clearAsmHighlight();return;}
 const style=getComputedStyle(ed),height=parseFloat(style.lineHeight),top=parseFloat(style.paddingTop)+(asmErrorLine-1)*height-ed.scrollTop;
 mark.style.top=top+'px';mark.style.height=height+'px';mark.hidden=top+height<=0||top>=ed.clientHeight;
 const number=$('asmLines').children[asmErrorLine-1];if(number)number.classList.add('asmBadNumber');
}
// A display-only mirror: the textarea remains the only editable/saved source.
let asmColorText=null;
const asmMnemonics=new Set('ADC ADD AND BIT CALL CCF CP CPD CPDR CPI CPIR CPL DAA DEC DI DJNZ EI EX EXX HALT IM IN INC IND INDR INI INIR JP JR LD LDD LDDR LDI LDIR NEG NOP OR OTDR OTIR OUT OUTD OUTI POP PUSH RES RET RETI RETN RL RLA RLC RLCA RLD RR RRA RRC RRCA RRD RST SBC SCF SET SLA SLL SRA SRL SUB XOR'.split(' '));
const asmRegisters=new Set('A B C D E H L F AF BC DE HL IX IY IXH IXL IYH IYL SP I R NZ Z NC PO PE P M'.split(' '));
function paintAsmSource(ed){
 const mirror=$('asmColor');if(asmColorText!==ed.value){
  const html=ed.value.split('\n').map(line=>{
   const cut=line.indexOf(';'),code=cut<0?line:line.slice(0,cut),comment=cut<0?'':line.slice(cut);
   const tokens=code.match(/\$[0-9a-f]+|0x[0-9a-f]+|[0-9][0-9a-f]*h\b|[0-9]+|[a-z_][a-z0-9_]*'?|[^a-z0-9_$]+|./gi)||[];
   let cursor=0;
   return tokens.map(t=>{const u=t.toUpperCase(),at=cursor;cursor+=t.length;let cls='';
    if(/^[A-Z_][A-Z0-9_]*$/i.test(t)&&/^\s*:/.test(code.slice(cursor)))cls='asmLabel';
    else if(['ORG','EQU','DB','DW','DEFB','DEFW','END'].includes(u))cls='asmDirective';
    else if(asmMnemonics.has(u))cls='asmMnemonic';
    else if(asmRegisters.has(u.replace(/'$/,'')))cls='asmRegister';
    else if(/^(?:\$[0-9a-f]+|0x[0-9a-f]+|[0-9][0-9a-f]*h|[0-9]+)$/i.test(t))cls='asmNumber';
    return cls?`<span class="${cls}">${esc(t)}</span>`:esc(t);
   }).join('')+(comment?`<span class="asmComment">${esc(comment)}</span>`:'');
  }).join('\n');mirror.innerHTML=html+'\n';asmColorText=ed.value;
 }
 const style=getComputedStyle(ed);mirror.style.font=style.font;mirror.style.lineHeight=style.lineHeight;mirror.style.padding=style.padding;mirror.style.tabSize=style.tabSize;
 mirror.style.transform=`translate(${-ed.scrollLeft}px,${-ed.scrollTop}px)`;
}
function updateAsmEditor(){
 const ed=$('source'),g=$('asmLines'),count=ed.value.split('\n').length;
 if(count!==asmLineCount){g.replaceChildren(...Array.from({length:count},(_,i)=>{const span=document.createElement('span');span.textContent=i+1;return span;}));asmLineCount=count;}
 if(ed.clientHeight){g.style.height=ed.clientHeight+'px';g.scrollTop=ed.scrollTop;}paintAsmSource(ed);positionAsmError();
 const en=state&&state.english,where=ed.value.slice(0,ed.selectionStart).split('\n');
 $('asmCursor').textContent=(en?'Line ':'Ligne ')+where.length+' / '+count+' · '+(en?'Column ':'Colonne ')+(where[where.length-1].length+1);
 const saved=savedAsmText===ed.value&&savedAsmName===asmFileName()&&!sourceConflict;showSDPath();
 const protectedLocally=persistWorkspace();
 $('asmDocStatus').textContent=saved?(asmSaveKind==='download'?(en?'Download requested':'Téléchargement demandé'):(asmSaveKind==='sd'?(en?'Saved on SD':'Enregistré sur SD'):(en?'Saved copy':'Copie enregistrée'))):(protectedLocally?(en?'Recoverable browser draft (not saved to SD)':'Brouillon récupérable (non enregistré sur SD)'):(en?'Unprotected draft — save now':'Brouillon non protégé — enregistrer'));
}
function focusAsmLine(line){
 const ed=$('source'),lines=ed.value.split('\n');if(line<1||line>lines.length)return;
 const start=lines.slice(0,line-1).reduce((n,l)=>n+l.length+1,0);
 asmErrorLine=line;asmErrorSource=ed.value;
 ed.focus({preventScroll:true});ed.setSelectionRange(start,start);
 const banner=$('asmResult');if(innerWidth>=1000){const navHeight=$('workspaceNav').offsetHeight;window.scrollBy(0,$('sourcePanel').getBoundingClientRect().top-navHeight-8);}else banner.scrollIntoView({block:'start',behavior:'auto'});
 ed.scrollTop=Math.max(0,(line-1)*parseFloat(getComputedStyle(ed).lineHeight)-ed.clientHeight*.2);
 updateAsmEditor();const mark=$('asmErrorLine');mark.classList.remove('asmPulse');void mark.offsetWidth;mark.classList.add('asmPulse');
}
async function readSource(input){const f=input.files[0];if(!f||busy)return;if($('source').value.trim()&&!confirm(state&&state.english?'Replace the Web editor text?':'Remplacer le texte de l’éditeur Web ?')){input.value='';return;}if(f.size>8192){showAsmResult(state&&state.english?'File too large':'Fichier trop grand',true);input.value='';return;}const text=await f.text();asmSDPath='';asmSDRevision='';$('source').value=text;webImportName=f.name;$('asmDocName').value=f.name;savedAsmText=$('source').value;savedAsmName=asmFileName();asmSaveKind='file';$('source').scrollTop=0;updateAsmEditor();showAsmResult('');input.value='';}
async function saveSource(){
 if(busy)return;const text=$('source').value,name=asmFileName();
 try{
 if(window.showSaveFilePicker&&window.isSecureContext){const handle=await window.showSaveFilePicker({suggestedName:name,types:[{description:'ASM',accept:{'text/plain':['.asm']}}]});const writer=await handle.createWritable();await writer.write(text);await writer.close();asmSaveKind='file';}
 else {asmSaveKind='download';const a=document.createElement('a');a.href=URL.createObjectURL(new Blob([text],{type:'text/plain'}));a.download=name;document.body.appendChild(a);a.click();a.remove();setTimeout(()=>URL.revokeObjectURL(a.href),1000);}
 savedAsmText=text;savedAsmName=name;updateAsmEditor();showAsmResult(state&&state.english?'Save requested: '+name:'Enregistrement demandé : '+name);
 }catch(e){if(e.name!=='AbortError')showAsmResult(e.message,true);}
}
async function saveSourceSD(saveAs=false){
 if(busy||!state||(state.page!==17&&state.page!==51))return;
 let name=asmFileName(),path=(asmSDPath?sdParent(asmSDPath):sdRoot)+'/'+name;const source=$('source').value;
 if(saveAs){const relative=prompt(sdT('Nom et dossier relatifs à PROGRAMS','Name and folder relative to PROGRAMS'),path.slice(sdRoot.length+1));if(!relative)return;path=sdRoot+'/'+relative;name=sdLeaf(path);if(!/\.asm$/i.test(name)){name+='.asm';path+='.asm';}}
 if(!/^[a-zA-Z0-9_. -]{1,59}\.asm$/i.test(name)){showAsmResult(sdT('Nom ASM invalide','Invalid ASM name'),true);return;}
 const sync=state.page===17&&asmSDPath&&state.asmPath===asmSDPath&&!sourceConflict&&state.asmStamp!==undefined?{syncStamp:state.asmStamp,syncFrom:asmSDPath}:{};
 busy=true;sdOpening=true;const ed=$('source');ed.readOnly=true;$('asmDocName').readOnly=true;
 try{
  const base=path===asmSDPath?asmSDRevision:'';
  if(path===asmSDPath&&!base){showAsmResult(sdT('Version SD inconnue : rouvrir le fichier ou enregistrer sous.','Unknown SD revision: reopen the file or save as.'),true);return;}
  const send=replace=>sdPost('/asmsave',{name,source,path,replace,...sync,...(base?{fileBase:base}:{})});let r=await send(''),msg=await r.text();
  if(r.status===409&&msg.startsWith('EXISTS:')){if(!confirm(sdT('Remplacer le fichier SD ','Replace SD file ')+path.slice(sdRoot.length+1)+' ?'))return;r=await send(msg);msg=await r.text();if(r.status===409&&msg.startsWith('EXISTS:'))msg=sdT('Fichier modifié. Recommencer pour confirmer.','File changed. Save again to confirm.');}
  if(r.ok){asmSDPath=path;asmSDRevision=r.headers.get('X-SC-SD-Revision')||'';$('asmDocName').value=name;savedAsmText=source;savedAsmName=asmFileName();asmSaveKind='sd';const stamp=r.headers.get('X-SC-Saved-TFT');if(stamp!==null){await refresh(true);if(state.page===17&&String(state.asmStamp)===stamp){lastTFTSource=state.asmSource;lastTFTName=state.asmName||'';lastTFTPath=state.asmPath||'';lastTFTRevision=state.asmDiskRevision||'';sourceConflict=false;}}updateAsmEditor();}
  showAsmResult(msg,!r.ok);
 }catch(e){showAsmResult(e.message,true);}finally{sdOpening=false;busy=false;ed.readOnly=false;$('asmDocName').readOnly=false;if(state&&state.page===17)syncTFTSource(state);}
}
for(const event of ['input','scroll','click','keyup','select'])$('source').addEventListener(event,updateAsmEditor);
$('asmDocName').addEventListener('input',updateAsmEditor);
if(typeof ResizeObserver==='function'){const asmResize=new ResizeObserver(()=>{if($('source').clientHeight)updateAsmEditor();});asmResize.observe($('source'));}
$('sourcePanel').addEventListener('keydown',e=>{if((e.ctrlKey||e.metaKey)&&e.key.toLowerCase()==='s'){e.preventDefault();saveSourceSD();}});
window.addEventListener('beforeunload',e=>{if(!persistWorkspace()&&asmDraftDirty()){e.preventDefault();e.returnValue='';}});
window.addEventListener('pagehide',()=>persistWorkspace());

async function switchLanguage(){
 if(busy||!state)return;
 busy=true;
 try{const r=await scFetch('/language',{method:'POST',headers:{'X-SC-Action':'1'}});if(!r.ok)throw Error(await r.text());while(fetching)await new Promise(r=>setTimeout(r,25));await refresh(true);}catch(e){$('error').textContent=e.message;}finally{busy=false;}
}
let firstWebTiming=null,lastStateDuration=0;
async function refresh(force=false){if(fetching){if(!force)return;while(fetching)await new Promise(r=>setTimeout(r,25));}fetching=true;const requestStart=performance.now();
 const controller=new AbortController(),timer=setTimeout(()=>controller.abort(),15000);
 const headers={};if(!force&&state?.page===17&&typeof state.asmSource==='string'&&Number.isInteger(state.asmStamp))headers['X-SC-ASM-Stamp']=String(state.asmStamp);
 try{const r=await fetch('/state',{cache:'no-store',headers,signal:controller.signal});if(!r.ok)throw Error(state&&state.english?'Connection interrupted':'Connexion interrompue');const headersAt=performance.now();const next=await r.json();const dataAt=performance.now();lastStateDuration=dataAt-requestStart;
 if(next.asmSourceUnchanged){if(state?.page!==17||state.asmStamp!==next.asmStamp||typeof state.asmSource!=='string'){if(state)delete state.asmStamp;throw Error('ASM sync: full state required');}next.asmSource=state.asmSource;}
 if(next.page!==renderedPage || (state && next.rom!==state.rom))previousRegisters=null;
 changedRegisters=previousRegisters&&next.labRegs?next.labRegs.map((v,i)=>v!==previousRegisters[i]):[];
 previousRegisters=next.labRegs?next.labRegs.slice():null;
 state=next;connectionFailures=0;$('error').textContent='';draw(state,force);const drawAt=performance.now();const buildUs=r.headers?.get('X-SC-Build-Us'),bytes=r.headers?.get('X-SC-State-Bytes');const serverTiming=buildUs!==null&&buildUs!==undefined?` · ESP ${Math.round(Number(buildUs)/1000)} ms · ${bytes||'—'} B`:'';const currentTiming=`/state ${Math.round(dataAt-requestStart)} ms (headers ${Math.round(headersAt-requestStart)} ms) · UI ${Math.round(drawAt-dataAt)} ms${serverTiming}`;if(firstWebTiming===null){const nav=performance.getEntriesByType('navigation')[0];firstWebTiming=`HTML ${nav&&nav.responseEnd>0?Math.round(nav.responseEnd-nav.startTime)+' ms':'—'} · ${currentTiming} · total ${Math.round(drawAt)} ms`;} $('webTimingText').textContent=(state.english?'First sync: ':'Première synchro : ')+firstWebTiming+'\n'+(state.english?'Latest: ':'Dernière : ')+currentTiming;if(state.page===19||state.page===22&&state.academyActive)await readTerminal();}catch(e){connectionFailures=Math.min(5,connectionFailures+1);$('status').textContent=state&&state.english?'Connection interrupted — retrying…':'Connexion interrompue — nouvelle tentative…';$('error').textContent=e.name==='AbortError'?(state&&state.english?'Connection timeout':'Délai de connexion dépassé'):e.message;}finally{clearTimeout(timer);fetching=false;}}
async function startFractal(){if(busy||!state||state.page!==19||!confirm(state.english?'Reset CPU and replace code at 2100h / area 3100h?':'RESET CPU et remplacement du code a 2100h / zone 3100h ?'))return;busy=true;try{const r=await scFetch('/serial',{method:'POST',headers:{'X-SC-Action':'1','Content-Type':'application/x-www-form-urlencoded'},body:new URLSearchParams({mode:'demo',data:'mandelbrot'})});if(!r.ok)throw Error(await r.text());await refresh(true);}catch(e){$('error').textContent=e.message;}finally{busy=false;}}
async function syncRTC(){if(busy||!state||state.page!==27)return;busy=true;try{const d=new Date();const v=[d.getFullYear(),d.getMonth()+1,d.getDate(),d.getHours(),d.getMinutes(),d.getSeconds()].join(' ');const r=await scFetch('/rtc',{method:'POST',headers:{'X-SC-Action':'1','Content-Type':'application/x-www-form-urlencoded'},body:new URLSearchParams({date:v})});if(!r.ok)throw Error(await r.text());await refresh(true);}catch(e){$('error').textContent=e.message;}finally{busy=false;}}
async function readHexFile(input){const f=input.files[0];if(!f)return;if(f.size>8192){$('error').textContent=state&&state.english?'File too large (8192 bytes max)':'Fichier trop grand (8192 octets max)';return;}$('serialHex').value=await f.text();}
async function sendKey(key){if(busy||!state||state.page!==19)return;busy=true;try{const r=await scFetch('/serial',{method:'POST',headers:{'X-SC-Action':'1','Content-Type':'application/x-www-form-urlencoded'},body:new URLSearchParams({mode:'raw',data:key})});if(!r.ok)throw Error(await r.text());await refresh(true);}catch(e){$('error').textContent=e.message;}finally{busy=false;}}
async function sendTerminal(isHex,enter=false){if(busy||!state||state.page!==19)return;busy=true;try{const value=$(isHex?'serialHex':'serialText').value;const r=await scFetch('/serial',{method:'POST',headers:{'X-SC-Action':'1','Content-Type':'application/x-www-form-urlencoded'},body:new URLSearchParams({mode:isHex?'hex':enter?'text':'raw',data:value})});if(!r.ok)throw Error(await r.text());if(!isHex){const command=value;if(command && terminalHistory[terminalHistory.length-1]!==command){terminalHistory.push(command);if(terminalHistory.length>32)terminalHistory.shift();}terminalHistoryPos=terminalHistory.length;$('serialText').value='';}await refresh(true);}catch(e){$('error').textContent=e.message;}finally{busy=false;}}
const terminalHistory=[];let terminalHistoryPos=0;
function recallTerminal(delta){terminalHistoryPos=Math.max(0,Math.min(terminalHistory.length,terminalHistoryPos+delta));$('serialText').value=terminalHistory[terminalHistoryPos]||'';$('serialText').focus();}
$('serialText').addEventListener('keydown',e=>{if(e.key==='Enter'){e.preventDefault();sendTerminal(false,true);}else if(e.key==='ArrowUp'||e.key==='ArrowDown'){e.preventDefault();recallTerminal(e.key==='ArrowUp'?-1:1);}});
async function readTerminal(){try{const r=await scFetch('/serial',{cache:'no-store'});if(r.ok){let log=$(state.page===22?'academyLog':'serialLog'),t=await r.text();log.style.color=['#80e090','#ffbf57','#e7e7e7'][state.phosphor]||'#80e090';if(log.textContent!==t){const follow=log.scrollHeight-log.scrollTop-log.clientHeight<20;const pos=log.scrollTop;log.textContent=t;log.scrollTop=follow?log.scrollHeight:pos;}}}catch(e){}}
async function selectSD(n,revision){
 if(busy||!state||state.page!==12)return;
 busy=true;try{while(fetching)await new Promise(r=>setTimeout(r,25));const r=await scFetch('/sdselect',{method:'POST',headers:{'X-SC-Action':'1','Content-Type':'application/x-www-form-urlencoded'},body:'index='+n+'&revision='+revision});if(!r.ok)throw Error(await r.text());await refresh(true);}catch(e){$('error').textContent=e.message;}finally{busy=false;}
}
async function chooseLesson(n){
 if(busy||!state||![6,7].includes(state.page))return;
 busy=true;try{while(fetching)await new Promise(r=>setTimeout(r,25));
 const r=await scFetch('/lesson',{method:'POST',headers:{'X-SC-Action':'1','Content-Type':'application/x-www-form-urlencoded'},body:'index='+n});
 if(!r.ok)throw Error(await r.text());await refresh(true);
 }catch(e){$('error').textContent=e.message;}finally{busy=false;}
}
const lessonsEN=["First contact", "Read an address", "Write A5", "Write 3C", "Next address", "Previous address", "Two bytes", "Change a byte", "Choose RAM", "Write at another address", "Set all bits", "Clear all bits", "Relays", "LED matrix", "Execute Z80 code"];
function lessonPicker(s){return '<label for="lessonChoice">'+(s.english?'Choose a lesson':'Choisir un exercice')+'</label><select id="lessonChoice" style="display:block;width:100%;padding:12px;font:inherit;margin:8px 0 16px" onchange="chooseLesson(this.value)">'+(s.page===6?'<option selected disabled>'+(s.english?'Choose a lesson':'Choisir une leçon')+'</option>':'')+(s.english?lessonsEN:lessons).map((n,i)=>`<option value="${i}" ${s.page===7&&s.lessonIndex===i?'selected':''}>${i+1}. ${esc(n)}</option>`).join('')+'</select>';}
let displayedLanguage=-1;
function translateStatic(s){
 if(displayedLanguage===s.english)return;
 displayedLanguage=s.english;document.documentElement.lang=s.english?'en':'fr';
 $('nav').setAttribute('aria-label',s.english?'Main navigation':'Navigation principale');
 $('asmMnemonicInput').setAttribute('aria-label',s.english?'Mnemonic':'Mnémonique');
 $('asmTemplateChoice').setAttribute('aria-label',s.english?'Instruction template':'Modèle d’instruction');
 showAsmTemplateInfo();
 for(const el of document.querySelectorAll('[data-en][data-fr]'))el.textContent=s.english?el.dataset.en:el.dataset.fr;
}
let lastTFTSource=null,lastTFTName='',lastTFTPath='',sourceConflict=false;
// The SD browser is independent of the TFT's paginated file picker. An explicit
// open commits the source on the device, then adopts that exact response locally.
const sdRoot='/SouthernCross/PROGRAMS';
let asmSDPath='',asmSDRevision='',lastTFTRevision='',sdBrowseDir=sdRoot,sdBrowseOffset=0,sdBrowseNext=-1,sdBrowseRows=[],sdBrowsePick=null,sdBrowseMode='manage',sdOpening=false;
const sdT=(fr,en)=>state&&state.english?en:fr;
const sdPost=(url,data)=>scFetch(url,{method:'POST',headers:{'X-SC-Action':'1','Content-Type':'application/x-www-form-urlencoded'},body:new URLSearchParams(data)});
const sdLeaf=p=>p.slice(p.lastIndexOf('/')+1);
const sdParent=p=>p.slice(0,p.lastIndexOf('/'));
function asmDraftDirty(){
 const text=$('source').value,name=asmFileName();
 if(sourceConflict)return true;
 if(text===savedAsmText&&name===savedAsmName)return false;
 return lastTFTSource===null&&!recoveredWorkspace?(text!=='ORG 2100h\n'||name!=='programme.asm') : savedAsmText===null||text!==savedAsmText||name!==savedAsmName||sourceConflict;
}
function showSDPath(){const el=$('asmSDLocation');if(el)el.textContent=asmSDPath?(sdT('Source SD : ','SD source: ')+asmSDPath.slice(sdRoot.length+1)+(asmFileName()!==sdLeaf(asmSDPath)?sdT(' · nouveau nom à enregistrer',' · new name to save'):'')):sdT('Brouillon local / TFT','Local / TFT draft');}
function sdStatus(message,error=false){$('sdManagerStatus').textContent=message;$('sdManagerStatus').style.color=error?'#ffad9e':'';}
let sdVisitActive=false,sdNeedsRefresh=true;
let sdLocation='sd',sdCapacity=null,sdCatalogGroup=-1,sdCatalogSearch='';
function sdFormatSize(n){if(!Number.isFinite(n)||n<0)return '—';const units=['B','Kio','Mio','Gio'];let i=0;while(n>=1024&&i<3){n/=1024;i++;}return n.toLocaleString(state?.english?'en-GB':'fr-FR',{maximumFractionDigits:i?2:0})+' '+units[i];}
function sdRenderCapacity(){
 const el=$('sdSpace');el.replaceChildren();if(!sdCapacity||!state?.sd)return;
 const {total,used}=sdCapacity;if(!(total>0))return;
 const card=document.createElement('div');card.className='sdCapacity';const free=Math.max(0,total-used);
 const a=document.createElement('strong');a.textContent=sdFormatSize(free)+sdT(' libres',' free');
 const bar=document.createElement('progress');bar.max=total;bar.value=Math.min(total,Math.max(0,used));bar.setAttribute('aria-label',sdT('Espace utilisé','Used space'));
 const info=document.createElement('small');info.textContent=sdFormatSize(used)+sdT(' utilisés / ',' used / ')+sdFormatSize(total)+sdT(' au total',' total');card.append(a,bar,info);el.append(card);
}
function sdShowPlace(place){
 if(busy||!state||state.page!==12)return;
 if(place==='sd'){sdShortcut(sdRoot);return;}
 sdLocation=place;sdBrowsePick=null;sdCatalogGroup=-1;sdCatalogSearch='';sdStatus('');sdRenderPlace();
}
function sdGoUp(){if(busy)return;if(sdLocation==='sd'){if(sdBrowseDir===sdRoot)sdShowPlace('places');else sdGo(sdParent(sdBrowseDir));}else if(sdLocation==='flash'&&sdCatalogGroup>=0){sdCatalogGroup=-1;sdRenderPlace();}else if(sdLocation!=='places')sdShowPlace('places');}
function sdRefreshPlace(){if(sdLocation==='sd')return refreshSDBrowser();if(busy)return;refresh(true).then(()=>{if(state?.page===12)sdRenderPlace();});}
function sdRenderPlace(){
 const file=sdLocation==='sd';$('sdFilePane').hidden=!file;$('sdVirtualPane').hidden=file;
 $('sdUp').disabled=sdLocation==='places';
 document.querySelectorAll('.sdPlaces button').forEach(b=>{const code=b.getAttribute('onclick')||'';b.setAttribute('aria-current',String(file?code===`sdShortcut(sdRoot${sdBrowseDir===sdRoot?'':"+'"+sdBrowseDir.slice(sdRoot.length)+"'"})`:code===`sdShowPlace('${sdLocation}')`));});
 if(file){renderSDBreadcrumb();return;}
 const names={places:sdT('Emplacements','Locations'),flash:sdT('Programmes intégrés','Built-in examples'),rom:'ROMs',ram:'RAM Z80',draft:sdT('Brouillon ASM','ASM draft')};
 const path=$('sdFolder');path.replaceChildren();const root=document.createElement('button');root.textContent=names.places;root.onclick=()=>sdShowPlace('places');path.append(root);if(sdLocation!=='places')path.append(' / '+names[sdLocation]);
 const el=$('sdVirtualPane');el.replaceChildren();const card=document.createElement('div');card.className='sdVirtualCard';el.append(card);
 const title=document.createElement('h3');title.textContent=names[sdLocation];card.append(title);
 const note=t=>{const p=document.createElement('p');p.textContent=t;card.append(p);};
 const button=(label,action,parent=card)=>{const b=document.createElement('button');b.type='button';b.textContent=label;b.onclick=action;parent.append(b);return b;};
 if(sdLocation==='places'){
  const row=document.createElement('div');row.className='toolbar';card.append(row);
  for(const [key,label] of [['sd',sdT('Carte SD','SD card')],['flash',names.flash],['rom','ROMs'],['ram','RAM Z80'],['draft',names.draft]])button(label,()=>sdShowPlace(key),row);
  note(sdT('Stockage permanent, exemples intégrés en lecture seule et mémoire de travail sont distincts.','Persistent storage, read-only built-in examples and working memory are separate.'));
  if(state?.storageInfo){const m=state.storageInfo;note('Flash ESP32 : '+sdFormatSize(m.flash)+sdT(' · firmware : ',' · firmware: ')+sdFormatSize(m.sketch));note('DRAM : '+sdFormatSize(m.dramFree)+sdT(' libres',' free')+' · PSRAM : '+sdFormatSize(m.psramFree)+' / '+sdFormatSize(m.psramTotal));}
  else note(sdT('Capacités Flash et RAM non disponibles.','Flash and RAM capacities unavailable.'));
 }else if(sdLocation==='flash'){
  note(sdT('Catalogue du firmware — originaux en lecture seule. Les sources sont reconstruites depuis le code machine.','Firmware catalogue — read-only originals. Sources are reconstructed from machine code.'));
  const cats=state?.programCategories||[],titles=state?.programTitles||[];
  const search=document.createElement('input');search.type='search';search.placeholder=sdT('Rechercher un exemple','Search examples');search.value=sdCatalogSearch;card.append(search);
  const list=document.createElement('div');card.append(list);
  function entries(){list.replaceChildren();const q=sdCatalogSearch.toLowerCase();cats.forEach((c,i)=>{if(sdCatalogGroup>=0&&sdCatalogGroup!==i&&!q)return;const hits=titles.slice(c[1],c[2]).map((n,j)=>[n,c[1]+j]).filter(([n])=>!q||n.toLowerCase().includes(q)||c[0].toLowerCase().includes(q));if(!hits.length)return;const h=document.createElement('details');h.open=!!q||sdCatalogGroup===i;const summary=document.createElement('summary');summary.textContent=c[0]+' ('+hits.length+')';h.append(summary);for(const [name,index] of hits){const row=document.createElement('div');row.className='catalogRow';button(name,()=>sdBuiltIn(index,'open'),row);button(sdT('Exporter PC','Export PC'),()=>sdBuiltIn(index,'pc'),row);button(sdT('Copier SD','Copy to SD'),()=>sdBuiltIn(index,'sd'),row).disabled=!state?.sd;h.append(row);}list.append(h);});if(!list.childElementCount)list.textContent=sdT('Aucun exemple','No examples');}
  search.oninput=()=>{sdCatalogSearch=search.value;entries();};entries();button(sdT('Autres démonstrations : Academy','Other demonstrations: Academy'),()=>navigate(6));
 }else if(sdLocation==='rom'){
  note(sdT('ROMs et moniteurs intégrés. Changement de ROM uniquement dans les paramètres matériels.','Built-in ROMs and monitors. Change ROM only in hardware settings.'));
  for(const name of ['1.21','1.4','1.5','1.6','1.7','1.8','1.8-ACIA','SCNEO 1.0'])note('ROM '+name+(state?.rom===name?sdT(' — active',' — active'):''));
  button(sdT('Sélection des ROMs','Select ROM'),()=>navigate(4));
 }else if(sdLocation==='ram'){
  note(state?.debugContext||'—');note(sdT('Entrée : ','Entry: ')+(state?.debugSize?hex(state.debugEntry,4)+'h · '+state.debugSize+' B':'—')+' · PC '+hex(state?.pc||0,4)+'h');
  button(sdT('Dump mémoire','Memory dump'),()=>navigate(15));button(sdT('Sauvegarder RAM en BIN','Save RAM as BIN'),()=>sdTool('save'));
 }else if(sdLocation==='draft'){
  note(asmFileName());note(asmDraftDirty()?sdT('Brouillon non enregistré sur SD','Draft not saved on SD'):sdT('État de travail du navigateur','Browser workspace'));
  button(sdT('Reprendre dans ASM','Return to ASM'),()=>navigate(17));
 }
}
async function sdBuiltIn(index,action){
 if(busy||state?.page!==12||sdLocation!=='flash')return;
 if(action==='open'){if(await navigate(17))await fetchASMExample(index);return;}
 const title=state.programTitles?.[index]||'exemple',name=title.replace(/[^a-zA-Z0-9_. -]/g,'_').slice(0,55)+'.asm';
 let path='';if(action==='sd'){const relative=prompt(sdT('Nom de la copie (relatif à PROGRAMS)','Copy name (relative to PROGRAMS)'),name);if(!relative)return;path=sdRoot+'/'+relative;}
 busy=true;try{const r=await scFetch('/asmexample?index='+encodeURIComponent(index),{cache:'no-store'});if(!r.ok)throw Error(await r.text());const source=await r.text();
  if(action==='pc'){const a=document.createElement('a');a.href=URL.createObjectURL(new Blob([source],{type:'text/plain'}));a.download=name;document.body.appendChild(a);a.click();a.remove();setTimeout(()=>URL.revokeObjectURL(a.href),1000);sdStatus(sdT('Export demandé.','Export requested.'));}
  else {const data=Array.from(new TextEncoder().encode(source),x=>x.toString(16).padStart(2,'0')).join('');const reply=await sdPost('/sdmanage',{action:'upload',path,data});if(!reply.ok)throw Error(await reply.text());sdStatus(sdT('Copie SD vérifiée. Original inchangé.','SD copy verified. Original unchanged.'));}
 }catch(e){sdStatus(e.message,true);}finally{busy=false;}
}
function closeSDBrowser(){if(!busy)$('sdBrowser').hidden=true;}
function sdShortcut(dir){if(busy)return;$('sdKind').value='all';sdGo(dir);}
function sdGo(dir){if(busy)return;sdLocation='sd';sdNeedsRefresh=false;sdRenderPlace();$('sdSearch').value='';refreshSDBrowser(dir);}
function updateSDWorkspace(s){
 const show=s.page===12&&!s.fileDetails&&!s.fileFilterEdit&&!s.sdConfirm;
 if(!show){$('sdBrowser').hidden=true;if(s.page!==12){sdVisitActive=false;sdNeedsRefresh=true;}return;}
 $('sdBrowser').hidden=false;$('sdLoadAddress').disabled=!!(s.asmFiles||s.hexFiles);const note=$('sdDeviceNotice');note.textContent=s.notice||'';note.hidden=!s.notice;
 if(!sdVisitActive){sdVisitActive=true;sdLocation=s.sd?'sd':'places';sdBrowseDir=workPreference('sdFolder',sdRoot);if(sdBrowseDir!==sdRoot&&!sdBrowseDir.startsWith(sdRoot+'/'))sdBrowseDir=sdRoot;sdBrowseOffset=0;$('sdSearch').value='';$('sdKind').value='all';sdNeedsRefresh=true;sdRenderPlace();sdRenderCapacity();}
 if(!s.sd&&$('sdSpace').childElementCount)$('sdSpace').replaceChildren();
 if(sdNeedsRefresh&&!busy&&sdLocation==='sd'){sdNeedsRefresh=false;refreshSDBrowser(sdBrowseDir).then(ok=>{if(!ok&&sdBrowseDir!==sdRoot&&state?.page===12)refreshSDBrowser(sdRoot);});}
}
async function openSDBrowser(mode='manage'){
 if(busy||!state)return;
 if(mode==='open')return openSDPicker();
 if(state.page!==12){await navigate(12);return;}
 return refreshSDBrowser(sdBrowseDir);
}
async function refreshSDBrowser(dir=sdBrowseDir,offset=0){
 if(busy)return false;busy=true;sdStatus(sdT('Lecture SD…','Reading SD…'));
 try{
  const query=$('sdSearch').value.trim(),r=await scFetch('/sdlist?'+new URLSearchParams({dir,q:query,offset,kind:$('sdKind').value}),{cache:'no-store'});
  if(!r.ok)throw Error(await r.text());const data=await r.json();
  if(!state||state.page!==12)return false;
  sdBrowseDir=data.dir;sdBrowseOffset=offset;sdBrowseNext=data.next;sdBrowseRows=data.rows;sdBrowsePick=null;saveWorkPreference('sdFolder',data.dir);
  sdCapacity={total:Number(data.total),used:Number(data.used)};sdRenderCapacity();sdRenderPlace();
  $('sdPrev').disabled=offset===0;$('sdNext').disabled=data.next<0;$('sdUp').disabled=false;
  $('sdPrev').parentElement.hidden=offset===0&&data.next<0;
  renderSDBrowser();sdStatus(data.hidden?sdT('Fichiers hors périmètre masqués.','Files outside scope hidden.'):'');return true;
 }catch(e){sdStatus(e.message,true);return false;}finally{busy=false;}
}
function renderSDBreadcrumb(){
 const el=$('sdFolder');el.replaceChildren();let path=sdRoot;
 const home=document.createElement('button');home.textContent=sdT('Emplacements','Locations');home.onclick=()=>sdShowPlace('places');el.append(home,' / ');
 const parts=[sdT('Carte SD','SD card'),...sdBrowseDir.slice(sdRoot.length).split('/').filter(Boolean)];
 parts.forEach((name,i)=>{if(i){path+='/'+name;el.append(' / ');}const dest=path,b=document.createElement('button');b.textContent=name;b.onclick=()=>sdGo(dest);el.append(b);});
}
function renderSDBrowser(){
 const el=$('sdManagedRows');el.replaceChildren();
 const ordered=sdBrowseRows.slice().sort((a,b)=>Number(b.dir)-Number(a.dir)||a.name.localeCompare(b.name));
 for(const row of ordered){
  const b=document.createElement('button');b.type='button';b.className='sdManagedRow'+(sdBrowsePick===row?' active':'');
  const label=document.createElement('span');label.textContent=(row.dir?'📁 ':'▤ ')+row.name;
  const detail=document.createElement('small');detail.textContent=row.dir?sdT('Dossier','Folder'):(row.name.split('.').pop().toUpperCase()+' · '+row.size+' B'+(row.protected?' · 🔒':''));
  b.append(label,detail);b.onclick=()=>{if(busy)return;if(row.dir){sdGo(row.path);}else{sdBrowsePick=row;el.querySelectorAll('.sdManagedRow').forEach(x=>x.classList.toggle('active',x===b));updateSDSelection();}};
  b.ondblclick=()=>{if(!row.dir){sdBrowsePick=row;activateSDFile();}};
  b.onkeydown=e=>{if(e.key==='Enter'&&!row.dir){e.preventDefault();sdBrowsePick=row;activateSDFile();}};el.append(b);
 }
 if(!ordered.length){const p=document.createElement('p');p.textContent=sdT('Aucun fichier dans ce dossier.','No files in this folder.');el.append(p);}
 updateSDSelection();
}
function updateSDSelection(){
 const p=sdBrowsePick; $('sdMore').hidden=!p;if(!p)$('sdMore').open=false; $('sdSelected').textContent=p?p.name+(p.protected?sdT(' · Original protégé',' · Protected original'):''):sdT('Sélectionner un fichier','Select a file');
 $('sdOpenSelected').disabled=!p||!/\.(asm|bin|hex)$/i.test(p.name);
 $('sdOpenSelected').textContent=p&&/\.(bin|hex)$/i.test(p.name)?sdT('Préparer le chargement','Prepare load'):sdT('Ouvrir dans ASM','Open in ASM');
 $('sdDownloadSelected').disabled=!p||p.size>16384;
 $('sdCopySelected').disabled=!p||p.size>16384||!p.size;
 $('sdRenameSelected').disabled=!p||p.protected||p.size>16384||!p.size;
 $('sdDeleteSelected').disabled=!p||p.protected;
}
async function activateSDFile(){
 const p=sdBrowsePick;if(!p||busy||!state||state.page!==12)return;
 if(/\.asm$/i.test(p.name))return openSDASM(p.path);
 if(!/\.(bin|hex)$/i.test(p.name))return;
 busy=true;try{while(fetching)await new Promise(r=>setTimeout(r,25));const r=await sdPost('/sdinspect',{path:p.path});if(!r.ok)throw Error(await r.text());await refresh(true);}catch(e){sdStatus(e.message,true);}finally{busy=false;}
}
function openIndexedASM(){
 const s=renderedState||state;if(!s||s.page!==12||!s.asmFiles||s.fileSelection<0)return;
 const rel=(s.filePaths||[])[s.fileSelection];if(!rel)return;
 return openSDASM(sdRoot+'/'+rel,{index:s.fileSelection,revision:s.fileIndexRevision});
}
async function openSDASM(path,extra={}){
 if(busy||!state||![12,17,51].includes(state.page))return;
 const shown=state;
 const replace=asmDraftDirty()||shown.asmDirty;
 const message=(shown.run?sdT('Arrêter le Z80. ','Stop the Z80. '):'')+(replace?sdT('Remplacer les brouillons ASM non enregistrés (Web/TFT) par ','Replace unsaved ASM drafts (Web/TFT) with '):sdT('Ouvrir ','Open '))+sdLeaf(path)+' ?';
 if((replace||shown.run)&&!confirm(message))return;
 busy=true;sdOpening=true;const ed=$('source');ed.readOnly=true;$('asmDocName').readOnly=true;
 try{
  while(fetching)await new Promise(r=>setTimeout(r,25));
  const r=await sdPost('/sdopen',{path,page:shown.page,stamp:shown.asmStamp,confirm:replace?'1':'0',stop:shown.run?'1':'0',...extra});
  const raw=await r.text();if(!r.ok)throw Error(raw);
  const stamp=r.headers.get('X-SC-Source-Stamp'),revision=r.headers.get('X-SC-SD-Revision');await refresh(true);
  if(!state||state.page!==17||state.asmPath!==path||typeof state.asmSource!=='string'||(stamp!==null&&String(state.asmStamp)!==stamp))throw Error(sdT('Le TFT a changé pendant l’ouverture ; brouillon Web conservé.','TFT changed during opening; Web draft preserved.'));
  ed.value=raw;ed.scrollTop=0;ed.setSelectionRange(0,0);
  $('asmDocName').value=sdLeaf(path);webImportName=sdLeaf(path);asmSDPath=path;asmSDRevision=revision||state.asmDiskRevision||'';
  lastTFTSource=state.asmSource;lastTFTName=state.asmName||'';lastTFTPath=path;lastTFTRevision=state.asmDiskRevision||'';sourceConflict=false;
  savedAsmText=ed.value;savedAsmName=asmFileName();asmSaveKind='sd';
  $('sdBrowser').hidden=true;updateAsmEditor();showAsmResult(sdT('Source SD ouverte sur Web et TFT — RAM intacte.','SD source opened on Web and TFT — RAM unchanged.'));return true;
 }catch(e){sdStatus(e.message,true);$('error').textContent=e.message;showAsmResult(e.message,true);}
 finally{sdOpening=false;busy=false;ed.readOnly=false;$('asmDocName').readOnly=false;if(state&&state.page===17)syncTFTSource(state);}
}
async function sdManage(action){
 if(busy)return;const p=sdBrowsePick;
 let path=p&&p.path,dest='';
 if(action==='mkdir'){const name=prompt(sdT('Nom du nouveau dossier','New folder name'));if(!name||name.includes('/'))return;path=sdBrowseDir+'/'+name;}
 else if(!p)return;
 if(action==='copy'||action==='rename'){
  const name=prompt(sdT('Destination relative à PROGRAMS','Destination relative to PROGRAMS'),path.slice(sdRoot.length+1).replace(/(\.[^.]+)$/,action==='copy'?'_copie$1':'$1'));
  if(!name)return;dest=sdRoot+'/'+name;
 }
 busy=true;
 try{
  let r=await sdPost('/sdmanage',{action,path,dest}),msg=await r.text();
  if(r.status===409&&msg.startsWith('EXISTS:')){
   if(!confirm((action==='delete'?sdT('Supprimer ','Delete '):action==='rename'?sdT('Renommer / déplacer ','Rename / move '):sdT('Copier ','Copy '))+path.slice(sdRoot.length+1)+' ?'))return;
   r=await sdPost('/sdmanage',{action,path,dest,confirm:msg});msg=await r.text();
  }
  if(!r.ok)throw Error(msg);
  if(asmSDPath===path){if(action==='delete'){asmSDPath='';asmSDRevision='';savedAsmText=null;savedAsmName='';}else if(action==='rename'){asmSDPath=dest;if(asmFileName()===sdLeaf(path)){$('asmDocName').value=sdLeaf(dest);if(savedAsmName===sdLeaf(path))savedAsmName=sdLeaf(dest);}}updateAsmEditor();}
  await refresh(true);busy=false;await refreshSDBrowser();sdStatus(sdT('Opération terminée.','Operation complete.'));
 }catch(e){sdStatus(e.message,true);}finally{busy=false;}
}
async function sdUpload(input){
 const f=input.files[0];input.value='';if(!f||busy)return;
 if(!f.size||f.size>16384){sdStatus(sdT('Taille : 1 à 16 384 octets.','Size: 1 to 16,384 bytes.'),true);return;}
 busy=true;try{
  const bytes=new Uint8Array(await f.arrayBuffer()),data=Array.from(bytes,x=>x.toString(16).padStart(2,'0')).join('');
  const r=await sdPost('/sdmanage',{action:'upload',path:sdBrowseDir+'/'+f.name,data});if(!r.ok)throw Error(await r.text());
  await refresh(true);busy=false;await refreshSDBrowser();sdStatus(sdT('Fichier envoyé et vérifié.','Uploaded and verified.'));
 }catch(e){sdStatus(e.message,true);}finally{busy=false;}
}
async function sdDownload(){
 const p=sdBrowsePick;if(!p||busy)return;busy=true;
 try{
  const r=await sdPost('/sddownload',{path:p.path});const data=await r.text();if(!r.ok)throw Error(data);
  if(!/^(?:[0-9a-f]{2})*$/i.test(data))throw Error('Invalid download');
  const bytes=new Uint8Array(data.length/2);for(let i=0;i<bytes.length;i++)bytes[i]=parseInt(data.slice(i*2,i*2+2),16);
  const a=document.createElement('a');a.href=URL.createObjectURL(new Blob([bytes]));a.download=p.name;document.body.appendChild(a);a.click();a.remove();setTimeout(()=>URL.revokeObjectURL(a.href),1000);
  sdStatus(sdT('Téléchargement demandé.','Download requested.'));
 }catch(e){sdStatus(e.message,true);}finally{busy=false;}
}

function syncTFTSource(s){
 if(sdOpening||s.page!==17||typeof s.asmSource!=='string')return;
 const editor=$('source'),next=s.asmSource,name=s.asmName||'',path=s.asmPath||'',revision=s.asmDiskRevision||'';
 if(recoveredWorkspace||lastTFTSource===null||next!==lastTFTSource||name!==lastTFTName||path!==lastTFTPath||revision!==lastTFTRevision){
   if(!recoveredWorkspace&&(lastTFTSource===null||!asmDraftDirty())){
     editor.value=next;webImportName='';$('asmDocName').value=name||'programme.asm';asmSDPath=path;asmSDRevision=revision;
     savedAsmText=path&&!s.asmDirty?editor.value:null;savedAsmName=savedAsmText!==null?asmFileName():'';asmSaveKind=path?'sd':'';sourceConflict=false;
   }else if(editor.value!==next||asmFileName()!==(name||'programme.asm')||asmSDPath!==path||asmSDRevision!==revision){
     // A normal F5 with an unchanged TFT is not a new conflict.
     sourceConflict=sourceConflict||!recoveredWorkspace||lastTFTSource===null||next!==lastTFTSource||name!==lastTFTName||path!==lastTFTPath||revision!==lastTFTRevision;
   }
   else sourceConflict=false;
   lastTFTSource=next;lastTFTName=name;lastTFTPath=path;lastTFTRevision=revision;recoveredWorkspace=false;
 }
 updateAsmEditor();
 $('sourcePanel').querySelectorAll('button[onclick^="assembleSource("],button[onclick="sendTFTSource()"]').forEach(b=>b.disabled=s.asmEditorReady===false);
 $('sourceSyncInfo').textContent=(s.asmEditorReady===false?(s.english?'Finish TFT editing first. ':'Terminer la saisie TFT. '):'')+(s.english?'TFT source: ':'Source TFT : ')+(name|| (s.english?'Untitled':'Sans nom'))+(path&&s.asmDirty?(s.english?' — TFT draft not saved':' — brouillon TFT non enregistré'):'')+(sourceConflict?(s.english?' — TFT changed; your local draft is preserved.':' — TFT modifié ; brouillon Web conservé.'):'');
}
async function sendTFTSource(){
 if(busy||!state||state.page!==17||lastTFTSource===null)return;
 if(!confirm(state.english?'Replace the TFT editor source, without loading RAM?':'Remplacer le texte de l’atelier TFT, sans charger la RAM ?'))return;
 const base=lastTFTSource,baseName=lastTFTName,draft=$('source').value;
 busy=true;sdOpening=true;try{while(fetching)await new Promise(r=>setTimeout(r,25));
 const r=await scFetch('/asmtransfer',{method:'POST',headers:{'X-SC-Action':'1','Content-Type':'application/x-www-form-urlencoded'},body:new URLSearchParams({base,baseName,source:draft,name:asmFileName()})});
 const msg=await r.text();$('asmResult').textContent=msg;
 if(r.ok){await refresh(true);if(state.page===17&&typeof state.asmSource==='string'){lastTFTSource=state.asmSource;lastTFTName=state.asmName||'';lastTFTPath=state.asmPath||'';lastTFTRevision=state.asmDiskRevision||'';sourceConflict=false;}}else{await refresh(true);$('asmResult').textContent=msg;}
 }catch(e){$('asmResult').textContent=e.message;}finally{sdOpening=false;busy=false;syncTFTSource(state);}
}
async function applyCatalogAddress(){
 if(busy||!state||state.page!==12)return;
 busy=true;try{const r=await scFetch('/sdaddress',{method:'POST',headers:{'X-SC-Action':'1','Content-Type':'application/x-www-form-urlencoded'},body:new URLSearchParams({revision:state.fileIndexRevision,index:state.fileSelection})});if(!r.ok)throw Error(await r.text());await refresh(true);}catch(e){$('error').textContent=e.message;}finally{busy=false;}
}
async function sdTool(tool){
 if(busy||!state||state.page!==12)return;
 const shown=renderedState||state;
 busy=true;try{const r=await scFetch('/sdtool',{method:'POST',headers:{'X-SC-Action':'1','Content-Type':'application/x-www-form-urlencoded'},body:new URLSearchParams({tool,revision:shown.fileIndexRevision,index:shown.fileSelection<0?4294967295:shown.fileSelection})});if(!r.ok)throw Error(await r.text());await refresh(true);}catch(e){$('error').textContent=e.message;}finally{busy=false;}
}
async function prepareSD(back=false){
 if(busy||!state||state.page!==12)return;
 let related='';busy=true;try{const r=await scFetch('/sdprepare',{method:'POST',headers:{'X-SC-Action':'1','Content-Type':'application/x-www-form-urlencoded'},body:new URLSearchParams({revision:(renderedState||state).fileIndexRevision,index:(renderedState||state).fileSelection,back:back===2?'2':back?'1':'0'})});if(!r.ok)throw Error(await r.text());await refresh(true);if(back===2&&state?.page===12&&state.asmFiles&&state.fileSelection>=0){const rel=(state.filePaths||[])[state.fileSelection];if(rel)related=sdRoot+'/'+rel;}}catch(e){$('error').textContent=e.message;}finally{busy=false;}
 if(related)await openSDASM(related);
}
async function filterSD(){
 if(busy||!state||state.page!==12)return;
 const query=$('sdQuery').value,sort=$('sdSort').value,revision=(renderedState||state).fileIndexRevision;
 busy=true;try{const r=await scFetch('/sdfilter',{method:'POST',headers:{'X-SC-Action':'1','Content-Type':'application/x-www-form-urlencoded'},body:new URLSearchParams({query,sort,revision})});if(!r.ok)throw Error(await r.text());await refresh(true);}catch(e){$('error').textContent=e.message;}finally{busy=false;}
}
function restoreTFTSource(){if(lastTFTSource!==null&&confirm(state.english?'Replace Web draft with TFT source?':'Remplacer le brouillon Web par la source TFT ?')){$('source').value=lastTFTSource;asmSDPath=lastTFTPath;asmSDRevision=lastTFTRevision;webImportName='';$('asmDocName').value=lastTFTName||'programme.asm';savedAsmText=lastTFTPath&&!state.asmDirty?$('source').value:null;savedAsmName=savedAsmText!==null?asmFileName():'';asmSaveKind=lastTFTPath?'sd':'';sourceConflict=false;syncTFTSource(state);}}
async function openExtensionTool(tool){
 if(busy||!state)return;
 busy=true;
 try{
   const r=await scFetch('/extensiontool',{method:'POST',headers:{'X-SC-Action':'1','Content-Type':'application/x-www-form-urlencoded'},body:new URLSearchParams({page:(renderedState||state).page,tool})});
   if(!r.ok)throw Error(await r.text());await refresh(true);
 }catch(e){$('error').textContent=e.message;}finally{busy=false;}
}
let webFlagIndex=-1;
function flagPanel(s){const names=['S','Z','Y','H','X','P/V','N','C'];return '<p class="muted">'+(s.english?'Flag help (read only)':'Aide sur les flags (lecture seule)')+'</p><div class="toolbar">'+names.map((f,i)=>'<button type="button" class="'+(i===webFlagIndex?'active':'')+'" onclick="showFlag('+i+')">'+f+':'+((s.debugFlags>>(7-i))&1)+'</button>').join('')+'</div>'+(webFlagIndex>=0&&s.flagHelpText?'<p class="notice"><strong>'+names[webFlagIndex]+'</strong> — '+s.flagHelpText[webFlagIndex].map(esc).join(' · ')+'</p>':'');}
function showFlag(i){webFlagIndex=webFlagIndex===i?-1:i;if(state)draw(state,true);}
let debugOutputsOpen=false;
function draw(s,force){translateStatic(s);drawStudioNav(s);if(![17,51].includes(s.page)&&$('sdPicker').open)closeSDPicker();if(![12,17,51].includes(s.page))$("sdBrowser").hidden=true;const ident=(s.english?"RAM program: ":"Programme RAM : ")+s.debugContext+(s.debugChanged?(s.english?" — RAM changed":" — RAM modifiée"):"");if($("ramIdentity").textContent!==ident)$("ramIdentity").textContent=ident;syncTFTSource(s);const navLabels=s.english?['Home','Hardware / profiles','Programming','Terminal','Extensions','Academy','SD files','Settings']:buttons;document.querySelectorAll('#nav button').forEach((b,i)=>b.textContent=navLabels[i]);drawDemo(s);drawStudy(s);$('asmReturn').hidden=!(s.extensionDebugReturn===51||extensionWorkspace(s.extensionDebugReturn||0));$('serialPanel').hidden=s.page!==19; $('academyLogPanel').hidden=s.page!==22||!s.academyActive;$('sourcePanel').hidden=(s.page!==17&&!(s.page===51&&irqEditing))||!!s.edit;
 for(const a of ['assembleSource(\'keypad\')','sendTFTSource()','restoreTFTSource()']){const el=$('sourcePanel').querySelector('button[onclick="'+a+'"]');if(el)el.hidden=s.page===51;}
 if(s.page===51)$('asmReturn').hidden=true;if(sourceConflict)$('syncTools').open=true;if(!$('sourcePanel').hidden){restoreEditorPosition();updateAsmEditor();}$('status').textContent=`${s.english?'Profile':'Profil'} ${profileNames[s.extensionProfile||0]} | ROM ${s.rom} ${s.origin} | ${s.run?'RUN':'STOP'} | ${s.hz}/${s.targetHz?s.targetHz/1000:"MAX"} kHz | SD ${s.sd?'OK':s.english?'missing':'absente'}`;let html='';
if(s.edit&&s.page===14){html='<h2>'+(s.english?'HEX entry: ':'Saisie HEX : ')+hex(s.editValue,4)+'</h2><div class="grid">'+Array.from({length:16},(_,i)=>b(hex(i,1),22+(i%8)*39,124+Math.floor(i/8)*35)).join('')+'</div>'+b('Annuler',40,210)+b('Valider',180,210)+b('Effacer',260,210);}
else if(s.page===0){html='<div class="studioGrid"><section><h2>Southern Cross • 1993</h2><p>'+(s.english?'4 MHz Z80 board, 8 KiB ROM and 8 KiB RAM.':'Carte Z80 4 MHz, 8 Kio ROM et 8 Kio RAM.')+'</p><p>'+(s.english?'Historical board revision ':'Révision historique de la carte ')+['1.1','2.0','3.0','3.2'][s.boardSkin]+(s.english?' on TFT.</p>':' sur TFT.</p>')+'<input aria-label="'+(s.english?'Board revision':'Révision de carte')+'" type="range" min="0" max="3" step="1" value="'+s.boardSkin+'" onchange="tap(24+37*Number(this.value),42)"><img alt="Southern Cross '+['1.1','2.0','3.0','3.2'][s.boardSkin]+'" src="'+historicalBoardPhotos[s.boardSkin]+'" style="width:100%;max-width:460px;display:block;margin:8px auto"><p><button onclick="navigate(4)">'+(s.english?'Select ROM ':'Choisir ROM ')+esc(s.rom)+'</button> <button onclick="navigate(48)">'+(s.english?'ROM comparison':'Comparatif ROM')+'</button></p>'+'</section><section><div class="display">'+digits(s.digits)+'</div><div class="keygrid skin'+s.boardSkin+'">'+keyNames.map((row,r)=>row.map((k,c)=>{const key=b(k,179+c*30,83+r*24,s.active===codes[r][c]?'active':'');return r===3&&c===0?'<span class="minuskey"><button class="resetround skin'+s.boardSkin+'" title="RESET Z80" aria-label="RESET Z80" onclick="tap(151,155)"></button>'+key+'</span>':key;}).join('')).join('')+'</div>'+b(s.english?'Large keypad':'Grand clavier',275,178)+'</section></div>'}
else if(s.page===40){html='<h2>Studio</h2><div class="grid">'+['Programmation','Academie','Extensions','Programmes','Carte SD','Reglages'].map((n,i)=>b(n,55+i%3*105,65+Math.floor(i/3)*86)).join('')+'</div><button onclick="navigate(51)">'+(s.english?'Interrupt laboratory':'Laboratoire d’interruptions')+'</button>';}
else if(s.page===1||s.page===7){html=`<h2>${s.page===7?(s.english?'Guided lessons':'Exercices guidés'):(s.english?'Original keypad':'Clavier original')}</h2>${s.page===7?activeLesson175(s):''}${s.page===7?'':'<div class="display">'+digits(s.digits)+'</div>'}`;if(s.page===7)html+=`<p class="lessonGoal">${esc(s.goal)} — ${s.phase===5?s.pass?(s.english?'PASS':'REUSSI'):(s.english?'FAIL':'ECHEC'):s.phase===1?(s.english?'Expected key: ':'Touche attendue : ')+s.key:(s.english?'ROM processing...':'Traitement ROM...')} (${s.step}/${s.total})</p><div class="display">${digits(s.digits)}</div>`;else html+='<p>'+(s.english?'AD switches address/data. Fn 0 executes. + and - change the address.':'AD bascule adresse/donnée. Fn 0 exécute. + et - changent l’adresse.')+'</p>';html+='<div class="keygrid skin'+s.boardSkin+'">'+keyNames.map((row,r)=>row.map((k,c)=>b(k,33+c*63,108+r*26,s.active===codes[r][c]?'active':s.page===7&&s.phase===1&&s.key===k?'target':'')).join('')).join('')+'</div>';html+=s.page===7?bar(s.phase===5?'Refaire':s.run?'Pause':'Reprise',s.auto?'Manuel':'Demo',s.phase===5?(s.pass&&(s.lessonIndex===12||s.lessonIndex===13)?'Voir':'Suivant'):'Aide'):bar('Reset',s.run?'Stop':'Run','Aide')+`<button onclick="navigate(15)">${s.english?'Memory — last keypad entry':'Mémoire — dernière saisie clavier'}</button>`;}
else if(s.page===19){html='<h2>'+(s.english?'Serial monitor ':'Moniteur série ')+(s.rom==='SCNEO 1.0'?'SCNEO 1.0 / MC6850 IRQ':s.acia?(s.english?'MC6850 / derived 1.8-ACIA':'MC6850 / 1.8-ACIA derivee'):(s.english?'historical 1.8':'historique 1.8'))+'</h2><p><strong>'+esc(s.serialState)+'</strong> — '+esc(s.serialNotice)+'</p><div class="toolbar">'+b('Profils serie',40,34)+b('Commandes',120,34)+b('Exercices',200,34)+b('Outils',280,34)+b(s.serialAction,120,222)+`<button onclick="sendKey('H')">H</button><button onclick="sendKey('I')">I</button><button onclick="sendKey(String.fromCharCode(27))">ESC</button><button onclick="sendKey(String.fromCharCode(13))">${s.english?'ENTER':'ENTRÉE'}</button><button onclick="sendKey(' ')">${s.english?'SPACE':'ESPACE'}</button><button onclick="sendKey(String.fromCharCode(8))">BS</button>`+'<button onclick="startFractal()">Mandelbrot Z80</button>'+b('Accueil',40,222)+'</div>';}
else if(s.page===21){html='<h2>'+(s.english?'Historical extensions and Craig Jones':'Extensions historiques et Craig Jones')+'</h2>'+b('Profil '+(s.rom==='SCNEO 1.0'?'SCNEO':s.acia?'Extended':s.legacyIO?'Classic Plus':'Classic'),160,36)+'<button onclick="toggleRackPhotos()">'+(extensionRackPhotos?(s.english?'Hide photos':'Masquer photos'):(s.english?'Show photos':'Afficher photos'))+'</button><div class="grid">'+['SC4 — Matrice LED','SC3 — Relais','SC8 — RTC','SC7 — RAM','SC-6850 — recent','Craig Jones'].map((n,i)=>tile(n,55+i%3*105,80+Math.floor(i/3)*73,i)).join('')+'</div>'+bar('Profils','Sources','Clavier');}
else if(s.page===41){html='<h2>Craig Jones — conception originale 1992-1993</h2><p><a style="color:#a7d5ff" href="https://github.com/crsjones/Southern-Cross-Computer-z80" target="_blank" rel="noopener">Depot GitHub original</a></p><p><a style="color:#a7d5ff" href="https://www.facebook.com/groups/1553416258519631/" target="_blank" rel="noopener">Groupe Facebook Southern Cross</a></p>'+bar('Rack','Reglages','');}
else if(s.page===22){html='<h2>'+(s.english?'Serial academy — ':'Académie série — ')+(s.rom==='SCNEO 1.0'?'SCNEO':s.acia?'ACIA':s.english?'Original':'Originale')+'</h2>';if(!s.academyActive){html+='<p>'+(s.english?'RAM backed up; CPU reset at start. ROM 1.8 / SCNEO required.':'RAM sauvegardee, RESET CPU au depart. ROM 1.8 / SCNEO requise.')+'</p><div class="grid">'+s.academyGroups.map((n,i)=>'<button style="min-height:44px" class="'+(i===s.academyGroup?'primary':'')+'" onclick="chooseAcademyGroup('+i+')">'+esc(n)+'</button>').join('')+'</div><div class="grid">'+s.academyTitles.map((n,i)=>b(esc(n),160,62+i*25)).join('')+'</div>'+bar('Precedent','Suivant','Terminal');}else{html+='<h3>'+esc(s.academyTitle)+'</h3><p>Etapes '+s.academyStep+'/'+s.academyTotal+'</p><p>'+esc(s.academyHint)+'</p><pre>'+esc(s.academyCommand)+'</pre><p>'+esc(s.academyNotice)+'</p>'+b('Quitter / restaurer RAM',40,222)+b(s.academyPhase>=4?'Refaire':'Envoyer',120,222)+b(s.academyAuto?'Pause':'Demo',200,222)+b('Liste',280,222);}}
else if(s.page===23){const en=s.english,neo=s.rom==='SCNEO 1.0';html='<h2>'+(en?'Native commands ':'Commandes natives ')+esc(s.rom)+'</h2><pre>'+(neo?(en?'H: Help\nD AAAA: Display data\nM AAAA: Modify data\nG AAAA: Execute\nI: Intel HEX download\nT: Toggle single stepper (hardware latch not emulated)\nX: Exit':'H : aide\nD AAAA : afficher les données\nM AAAA : modifier les données\nG AAAA : exécuter\nI : charger Intel HEX\nT : basculer pas à pas (latch non émulé)\nX : quitter'):(en?'H: Help\nD AAAA: Dump (SPACE / ESC)\nM AAAA DD: Modify (ESC)\nG AAAA CR: Execute\nI: Intel HEX\nT: OUT 87h, latch not emulated\nX: Exit':'H : aide\nD AAAA : dump (SPACE / ESC)\nM AAAA DD : modifier (ESC)\nG AAAA CR : exécuter\nI : Intel HEX\nT : OUT 87h, latch non émulé\nX : quitter'))+'</pre>'+b(en?'CRT color':'Couleur CRT',80,194)+bar('Terminal',en?'Exercises':'Exercices',en?'Tools':'Outils');}
else if(s.page===24&&s.smartProfile){const q=s.smartProfile,en=s.english,names=['Classic','Classic Plus','Extended','SCNEO 1.0'];html='<h2>'+(q.general?(en?'Hardware setup — choose your purpose':'Configuration matérielle — choisir ton usage'):(en?'Extension setup':'Configuration extension'))+' — '+esc(q.name)+'</h2><p>'+(en?'Current: ':'Actuel : ')+names[q.current]+'</p><div class="grid">'+names.map((n,i)=>q.allowed&(1<<i)?b(n+' — '+(en?['Original keypad','LEDs and relays','Advanced cards / ACIA','SCNEO / interrupts']:['Kit original','LED et relais','Cartes avancées / ACIA','SCNEO / interruptions'])[i]+(i===q.recommended?' *':''),80+(i%2)*155,70+Math.floor(i/2)*31,i===q.selected?'active':''):'<button disabled>'+n+' [X]</button>').join('')+'</div><p>'+(q.reset?(en?'CPU reset; ROM and cards may change. Save modified CF first. RAM is preserved.':'RESET CPU ; ROM et cartes peuvent changer. Sauver CF modifiée. RAM conservée.'):(en?'Keep compatible profile; stop CPU if needed.':'Profil compatible conservé ; arrêt CPU si nécessaire.'))+'</p>'+(q.general?'<p>'+(en?'No demo is loaded. A profile change restarts the CPU and retains a compatible program in main RAM at its entry. Advanced cards can be removed.':'Aucune démo chargée. Un changement redémarre le CPU et conserve le programme compatible en RAM principale à son point d’entrée. Les cartes avancées peuvent être retirées.')+'</p>':'')+(q.runLoaded?'<p>'+(en?'Apply and run your existing program, not a demo.':'Appliquer puis exécuter ton programme, pas une démo.')+'</p>':'')+(q.load?'<p>'+(en?'Demo replaces code at 2100h.':'La démo remplace le code à 2100h.')+'</p>':'')+'<p>'+esc(q.notice)+'</p>'+b(q.general?(en?'Preferred':'Préféré'):(en?'Recommended':'Recommandé'),80,195)+b(q.runLoaded?(en?'Apply and run':'Appliquer et lancer'):(en?'Apply':'Appliquer'),240,195,'active')+b(en?'Cancel / back':'Annuler / retour',160,223)+(q.general?'<h3>'+(en?'Expert settings':'Réglages experts')+'</h3><p>'+(en?'Manual ROM and card settings. Leaving here cancels the pending selection.':'ROM et cartes manuelles. Quitter cet écran annule le choix en attente.')+'</p><div class="toolbar"><button onclick="navigate(4)">'+(en?'Choose ROM':'Choisir la ROM')+'</button><button onclick="navigate(21)">'+(en?'Extension rack':'Rack des extensions')+'</button></div>':'');}
else if(s.page===24&&s.profileForExample){html=`<h2>${s.english?'Relay configuration':'Configuration relais'}</h2><h3>${esc(s.programName)}</h3><p>${s.english?'Classic Plus required. ACIA and dual matrix are incompatible. This resets the CPU, may change ROM and installed cards, and overwrites code at 2100h.':'Classic Plus requis. ACIA et double matrice incompatibles. Cette opération redémarre le CPU, peut changer la ROM et les cartes, et remplace le code à 2100h.'}</p>`+b(s.english?'Enable Classic Plus + load':'Activer Classic Plus + charger',160,98)+b(s.english?'Cancel: back to example':'Annuler : retour exemple',160,222);}
else if(s.page===24){html='<h2>'+(s.english?'Hardware profiles':'Profils matériels')+'</h2><p>'+(s.english?'Selection resets the CPU; RAM is preserved.':'La sélection redémarre le CPU ; la RAM est conservée.')+'</p>'+b('Classic : carte seule',160,47,!s.acia&&!s.legacyIO?'active':'')+b('Classic Plus : matrice/relais',160,99,s.legacyIO?'active':'')+b('Extended : ACIA, IO isolees',160,151,s.acia&&s.rom!=='SCNEO 1.0'?'active':'')+b('SCNEO 1.0 - IRQ',160,190,s.rom==='SCNEO 1.0'?'active':'')+bar('Rack','Terminal','Clavier');}
else if(s.page===25&&s.dualMatrix){html='<h2>Double SC4 — 16 × 8</h2><p>80/82 + 81/83 : relais isolés</p><div class="studioGrid">'+[s.matrix,s.matrix2].map(m=>'<div class="matrix">'+m.map(row=>Array.from({length:8},(_,i)=>`<span class="led" style="background:${(row&(128>>i))?['#ff4d55','#43ed55','#ffb32e'][s.matrixColor||0]:'#20352a'}"></span>`).join('')).join('')+'</div>').join('')+'</div>'+bar('Rack',s.run&&(s.demoPage===s.page||s.personalOutput)?'Stop':'Run','Clavier');}
else if(s.page===25){html='<h2>'+(s.english?'LED matrix 8 x 8':'Matrice LED 8 x 8')+'</h2><p>'+(s.personalOutput?(s.english?'Live program output':'Sortie du programme en direct'):esc(s.matrixDemoName)+' — '+esc(s.matrixHint))+((s.matrixActiveDemo??s.matrixDemo)===1&&s.pongActive?' — Score '+s.pongScore:(s.matrixActiveDemo??s.matrixDemo)===5&&s.breakoutActive?' — '+s.pongScore+'/16 · Vies '+s.breakoutLives+(s.breakoutState===1?' · Gagné':s.breakoutState===2?' · Perdu':''):'')+'</p>'+((s.matrixActiveDemo??s.matrixDemo)===5&&s.breakoutActive?'<div class="display">'+digits(s.digits)+'</div>':'')+'<div class="studioGrid"><section><div class="matrix">'+s.matrix.map(row=>Array.from({length:8},(_,i)=>`<span class="led" style="background:${(row&(128>>i))?['#ff4d55','#43ed55','#ffb32e'][s.matrixColor||0]:['#56272c','#173c20','#443219'][s.matrixColor||0]}"></span>`).join('')).join('')+'</div><p>80h X / 82h Y</p></section><section><div class="grid">'+((s.matrixActiveDemo??s.matrixDemo)===5?b('4 ← Gauche',200,90)+b('6 Droite →',280,90)+b('0 Rejouer',240,130):Array.from({length:16},(_,i)=>b(hex(i,1),182+i%4*39,44+Math.floor(i/4)*31)).join(''))+'</div></section></div>'+bar('Rack',s.run&&(s.demoPage===s.page||s.personalOutput)?'Stop':'Run','Clavier');}
else if(s.page===26){html='<h2>SC3 / IO Lab</h2><p>'+(s.personalOutput?(s.english?'Live program output':'Sortie du programme en direct'):esc(s.relayDemoName)+' — '+esc(s.relayHint))+'</p><div class="studioGrid"><section>'+relayView175(s)+'<p>OUT 81h = '+hex(s.relays)+' / '+s.relays.toString(2).padStart(8,'0')+'</p></section><section><p>IN 83h = '+hex(s.inputs)+' / '+s.inputs.toString(2).padStart(8,'0')+'</p><div class="grid">'+((s.relayActiveDemo??s.relayDemo)===0?Array.from({length:16},(_,i)=>b(hex(i,1),182+i%4*39,44+Math.floor(i/4)*31)).join(''):Array.from({length:8},(_,i)=>b('E'+(i+1)+' : '+Number(!!(s.inputSwitches&(1<<i))),182+i%4*39,44+Math.floor(i/4)*31,s.inputSwitches&(1<<i)?'active':'')).join('')+Array.from({length:8},(_,i)=>b('BP'+(i+1),182+i%4*39,106+Math.floor(i/4)*31,s.inputPulses&(1<<i)?'active':'')).join(''))+'</div></section></div>'+bar('Rack',s.run&&(s.demoPage===s.page||s.personalOutput)?'Stop':'Run','Clavier');}
else if(s.page===27){html=rtcView175(s);}
else if(s.page===28){html='<h2>RAM DS1213B</h2><p>'+(s.english?'8192 bytes, NVS + CRC32. STOP required.':'8192 octets, NVS + CRC32. STOP obligatoire.')+'</p>'+b('Sauver RAM',80,120)+b(s.restoreArmed?'Confirmer restauration':'Restaurer RAM',240,120)+b(s.autoBackup?'Auto ON (STOP, 30s)':'Auto OFF',160,165)+'<p>'+esc(s.extensionNotice)+'</p>'+bar('Rack',s.run?'Stop':'Run','Clavier');}
else if(s.page===29){html='<h2>SC-6850</h2><p>'+(s.rom==='SCNEO 1.0'?'4E/4Fh · IRQ IM1 | ':'80/81h | ')+(s.acia?(s.english?'Active':'Actif'):(s.english?'Not installed':'Non installe'))+' | CR '+hex(s.aciaControl)+' SR '+hex(s.aciaStatus)+' | RX '+s.aciaRx+' / TX '+s.aciaTx+'</p>'+b('Profils',80,130)+b('Terminal',240,130)+bar('Rack',s.run?'Stop':'Run','Clavier');}
else if(s.page===30){html='<h2>'+(s.english?'Craig Jones cards and external EPROM — partial models':'Cartes Craig Jones et EPROM externe — modeles partiels')+'</h2><button onclick="toggleRackPhotos()">'+(extensionRackPhotos?(s.english?'Hide photos':'Masquer photos'):(s.english?'Show photos':'Afficher photos'))+'</button><div class="grid">'+(s.catalogPage?['SC-CF','SC-GBCART','SC-DEBUG','SC-CPU','SC-BP','SC5/SC6 EPROM']:['SC-APU','SC-MEM','SC-ALED','SC-LATCH-LCD']).map((n,i)=>tile(n,55+i%3*105,65+Math.floor(i/3)*78,(s.catalogPage&&i===5?-1:(s.catalogPage?10:6)+i))).join('')+'</div>'+bar('Rack','Precedent','Suivant');}
else if(s.page===32){const on=!!(s.scEnabled&2),cart=!!(s.advEnabled&2)&&s.cartMounted;html='<h2>SC-MEM — SRAM</h2><p>RAM '+(on?48:8)+' KiB — '+(s.english?'virtual model':'modele virtuel')+'</p><div style="display:flex;height:48px">'+['ROM','RAM',on?'SRAM':'—',cart?'CART':'—',on?'SRAM 32 KiB':'—'].map((a,i)=>`<button style="flex:${i===4?4:1};padding:0;background:${['#345c91','#287454',on?'#956423':'#394552',cart?'#345c91':'#394552',on?'#956423':'#394552'][i]}" onclick="tap(${[20,60,100,140,230][i]},55)">${a}</button>`).join('')+'</div><p>0000–1FFF ROM · 2000–3FFF RAM · 4000–5FFF '+(on?'SRAM':'—')+' · 6000–7FFF '+(cart?'CART':'—')+' · 8000–FFFF '+(on?'SRAM':'—')+'</p><p><strong>'+['0000–1FFF: ROM / read only','2000–3FFF: RAM / read-write','4000–5FFF: '+(on?'SRAM 8 KiB':'Unmapped / non mappe'),'6000–7FFF: '+(cart?'Cartridge ROM':'Unmapped / non mappe'),'8000–FFFF: '+(on?'SRAM 32 KiB':'Unmapped / non mappe')][s.memZone]+'</strong></p>'+b(on?(s.english?'Remove 40 KiB':'Retirer 40 Kio'):(s.english?'Add 40 KiB / confirm Extended':'Ajouter 40 Kio / confirmer Extended'),80,105)+(on?b((s.memZone===2||s.memZone===4)?((s.scMemProtect&(s.memZone===2?1:2))?(s.english?'Zone: read only':'Zone : lecture'):(s.english?'Zone: R/W':'Zone : L/E')):(s.english?'Select SRAM':'Choisir SRAM'),240,105):'')+b('‹',20,132)+' <strong>'+ (s.memExperiment+1)+'/6 '+(s.english?['Write / read','Before / after','Fill 16 bytes','Copy 4 bytes LDIR','Test 40 KiB (erases)','Execute in SRAM']:['Ecrire / relire','Avant / apres','Remplir 16 octets','Copier 4 octets LDIR','Tester 40 Kio (efface)','Executer en SRAM'])[s.memExperiment]+'</strong> '+b('›',297,132)+b(s.memEraseConfirm?(s.english?'CONFIRM SRAM ERASE':'CONFIRMER EFFACEMENT SRAM'):(s.english?'Prepare memory test':'Preparer test memoire'),160,154)+'<p>2100h: code Z80; 2180h / 2181h: readback.</p><pre>4000='+hex(s.scMem[0])+' 8000='+hex(s.scMem[1])+' | R '+s.scMemReads+' W '+s.scMemWrites+' | 2180/81 '+hex(s.scResult,4)+'</pre><p>'+esc(s.scNotice)+'</p>'+bar('Cartes',s.run?'Stop':'Run','Debug');}
else if(s.page>=31&&s.page<=34){const n=s.page-31;html='<h2>'+['SC-APU','SC-MEM','SC-ALED','SC-LATCH-LCD'][n]+'</h2><p>'+ (s.english?'Experimental model, virtual ports not certified.':'Modèle expérimental, ports virtuels non certifiés.') +'</p>'+b(s.scEnabled&(1<<n)?'Retirer':'Installer',80,55);if(n===0)html+='<pre>CMD '+hex(s.scCommand)+' | Statut virtuel '+hex(s.scStatus)+' | Ops '+s.scCount+(s.apuTimed?' | BUSY: '+s.apuBusy:'')+(s.apuCyclesMax?'\nAMD: '+s.apuCyclesMin+'-'+s.apuCyclesMax+' cycles':'')+'\nPile : '+s.scStack.map(x=>hex(x)).join(' ')+'\nResultat 2180h : '+hex(s.scResult,4)+'</pre>';if(n===1)html+='<pre>4000-5FFF : 8 Kio / 8000-FFFF : 32 Kio\n4000='+hex(s.scMem[0])+' 8000='+hex(s.scMem[1])+'\nLectures '+s.scMemReads+' / Ecritures '+s.scMemWrites+'</pre>';if(n===2)html+=rgbView175(s);if(n===3)html+='<pre class="ext-lcd">'+ (s.scLcdOn?(s.lcdWide?[0,40,20,60]:[0,40]).map(i=>esc(String.fromCharCode(...s.scChars.slice(i,i+(s.lcdWide?20:16))))).join('\n'):'LCD OFF')+'</pre>'+b(s.lcdWide?'LCD 20x4':'LCD 16x2',260,180);html+='<p>'+esc(s.scNotice)+'</p>'+bar('Cartes',s.run?'Stop':'Run','Debug');}
else if(s.page>=35&&s.page<=39){
 const n=s.page-35;
 html='<h2>'+['SC-CF','SC-GBCART','SC-DEBUG','SC-CPU','SC-BP'][n]+'</h2>';
 if(n<3)html+=(s.english?'<p>Virtual model, not PCB-certified.</p>':'<p>Modele virtuel, non certifie PCB.</p>')+b(s.advEnabled&(1<<n)?'Retirer':'Installer',80,55);
 if(n===0)html+=b((s.english?'Mount ':'Monter ')+(s.cfMedia||'CF_DEMO.img'),80,88)+b('>',140,88)+b('Sauver nouvelle copie SD',240,88)+'<pre>4 Kio / 8 secteurs | '+(s.cfMounted?(s.english?'Mounted':'Montee'):(s.english?'Missing':'Absente'))+(s.cfDirty?(s.english?' | MODIFIED':' | MODIFIEE'):'')+'\nCMD '+hex(s.cfCommand)+' SR '+hex(s.cfStatus)+' ERR '+hex(s.cfError)+' LBA '+s.cfLba+'\nPosition '+s.cfOffset+'/512 | '+(['IDLE','RD','WR',s.cfCommand===0xe4?'BUF RD':'IDENTIFY','BUF WR'][s.cfTransfer]||'?')+' | '+(s.cfRemaining||0)+' remaining\nSecteurs lus '+s.cfReads+' ecrits '+s.cfWrites+'\nOctet 0 '+hex(s.cfFirst)+' | RAM 2180/81 '+hex(s.scResult,4)+'</pre>';
 if(n===1)html+=b('Monter CART_DEMO.bin',160,88)+'<pre>Lecture seule 6000-7FFF, '+(s.cartBanks||0)+' banques de 8 Kio\n'+(s.cartMounted?(s.english?'Mounted':'Montee'):(s.english?'Missing':'Absente'))+' | Banque '+s.cartBank+' | 6000h '+hex(s.cartFirst)+'\nLectures CPU '+s.cartReads+' | RAM 2180/81 '+hex(s.scResult,4)+'</pre>';
 if(n===2)html+=b(s.busIO?'Filtre I/O':'Filtre tout',80,86)+b('Effacer trace',240,86)+'<pre>'+s.busEvents.map(e=>['MEM RD','MEM WR','IO RD','IO WR'][e[0]]+' '+hex(e[1],4)+' : '+hex(e[2])).join('\n')+'</pre><p>Derniers acces / '+s.busCount+'/64, bus logique.</p>';
 if(n===3)html+=(s.english?'<p>CPU bench, one Z80. SBC memory map preserved.</p>':'<p>Banc CPU, un seul Z80. Cartographie SBC conservee.</p>')+b('STEP',240,55)+'<pre>PC '+hex(s.pc,4)+' SP '+hex(s.sp,4)+'\n'+s.labRegs.slice(0,4).map((v,i)=>regNames[i]+' '+hex(v,4)).join(' ')+'\nIM '+s.im+' IFF '+s.iff1+'/'+s.iff2+'\nCible '+(s.targetHz?s.targetHz/1000+' kHz':'MAX')+', mesure '+s.hz+' kHz</pre>'+b('1 MHz',50,154)+b('2 MHz',160,154)+b('4 MHz',265,154)+b('6 MHz',50,177)+b('8 MHz',160,177)+b('MAX',265,177);
 if(n===4){const names=['Libre','SC-6850','SC-APU','SC-MEM','SC-ALED','SC-LCD','SC-CF','SC-GBCART','SC-DEBUG'];html+='<p>Slots auto '+s.slotsUsed+'/6 ; '+(s.rom==='SCNEO 1.0'?'ACIA 4E/4Fh; CF incompatible.':'ACIA reserve 80/81h.')+'</p><div class="grid">'+s.slots.map((id,i)=>b((i+1)+' : '+names[id],80+i%2*157,63+Math.floor(i/2)*38,id?'active':'')).join('')+'</div>';}
 html+='<p>'+esc(s.advNotice)+'</p>'+bar('Cartes',s.run?'Stop':'Run',n===4?'Profils':'Debug');
}
else if(s.page===42){html='<h2>'+(s.english?'Extension card':'Fiche extension')+'</h2>'+(cardPhotos[s.photoKind]?'<img alt="Carte assemblee" src="'+cardPhotos[s.photoKind]+'" style="width:100%;max-width:640px;object-fit:contain"><p>Historical photo / photo historique.</p>':(s.english?'<p>Original photo unavailable.</p>':'<p>Photo authentique indisponible.</p>'))+b('TEST CARTE (sans modifier RAM)',160,188,'active')+bar('Retour','Test carte','');}
else if(s.page===43){html='<h2>'+(s.english?'Isolated diagnostics: ':'Diagnostic isole : ')+esc(s.diagName)+'</h2><p>Modele logique, RAM/SD/NVS utilisateur intactes.</p>'+(s.diagAvailable?s.diagChecks.map(c=>'<p><strong>'+(c[1]?'OK':'ECHEC')+'</strong> — '+esc(c[0])+'</p>').join('')+'<p>'+s.diagChecks.filter(c=>c[1]).length+'/'+s.diagChecks.length+' | '+s.diagInstructions+' instructions</p>':'<p>RAM insuffisante.</p>')+(s.diagRelay?b('Laboratoire bus',160,188):'')+bar('Retour','Retester','Catalogue');}
else if(s.page===44){html='<h2>Bus 74HC273 — OUT (81h),A</h2><p>LD A,'+hex(s.diagBits)+'h</p><div class="toolbar">'+Array.from({length:8},(_,i)=>b('D'+(7-i)+':'+((s.diagBits>>(7-i))&1),23+i*39,77)).join('')+'</div><p>'+Array.from({length:8},(_,i)=>`<span class="relay ${(s.diagBusOK&&(s.diagOutput&(128>>i)))?'on':''}">R${8-i}</span>`).join('')+'</p><p>'+(s.diagBusOK?'Sortie Z80 : '+hex(s.diagOutput)+'h':'RAM insuffisante')+'</p>'+bar('Retour','Zero','Tout');}
else if(s.page===45){html='<h2>SC5/SC6 EPROM externe</h2><p>Preparation BIN/HEX 8, 16, 32 Kio via OUTILS_EPROM sur PC. Cible Z80 virtuelle : ROM a 0000h, resultat 2Ah en RAM 2200h. 8748 et port parallele non emules.</p>'+bar('Cartes','Test','Sources');}
else if(s.page===46){const en=s.english;html='<h2>'+(en?'Extension examples':'Exemples de l’extension')+'</h2><h3>'+esc(s.workshopName||'')+' — '+s.workshopIndex+'/'+s.workshopCount+'</h3><pre>'+esc(s.workshopSource||'')+'</pre><p>'+esc(s.workshopPurpose||'')+'</p><details open><summary>'+(en?'Learning sheet':'Fiche pédagogique')+'</summary><p>'+esc(s.workshopProfile||'')+'</p><p>'+esc(s.workshopTask||'')+'</p><p>'+(en?'Edit a copy, assemble and load, step through the instructions, then run and return to the peripheral.':'Modifier une copie, assembler et charger, avancer pas à pas puis exécuter et revenir au périphérique.')+'</p></details><p>'+esc(s.workshopNotice||'')+'</p><div class="toolbar">'+b(en?'Previous':'Précédent',55,180)+b(en?'Next':'Suivant',160,180)+b(en?'Edit ASM':'Éditer ASM',265,180)+'</div>'+bar(en?'Back':'Retour',en?'Load into RAM':'Charger en RAM',en?'Card test':'Test carte');}
else if(s.page===47){const en=s.english;html='<h2>'+(en?'Live I/O trace':'Trace des entrées/sorties')+'</h2><p>'+esc(s.debugContext)+' — PC '+hex(s.pc,4)+'h</p><p>'+(en?'Latest actual Z80 port accesses. Select a port to arm a breakpoint.':'Derniers accès réels aux ports du Z80. Choisir un port pour armer un point d’arrêt.')+'</p><pre>'+(s.ioTrace||[]).map(e=>(e[0]===1?'IN ':'OUT')+' '+hex(e[1])+'h   '+hex(e[2])+'h').join('\n')+'</pre><div class="toolbar">'+b('PORT: '+(s.ioPort<0?(en?'ALL':'TOUS'):hex(s.ioPort)),55,188)+b(['IN / OUT','IN','OUT'][s.ioMode],160,188)+b(s.ioArmed?(en?'BP active':'BP actif'):(en?'Arm BP':'Armer BP'),266,188)+'</div>'+bar(en?'Back':'Retour','STEP',s.run?'STOP':'RUN');}
else if(s.page===51){html=irqHTML(s);}
else if(s.page===20){
 const en=s.english,names=en?['History','Stack and calls','Input / output','Interrupts']:['Historique','Pile et appels','Entrées / sorties','Interruptions'];
 const desc=en?['Executed instructions','Calls and returns','CPU and peripheral exchanges','CPU events']:['Instructions exécutées','Appels et retours','Échanges CPU et périphériques','Réactions du processeur'];
 if(s.inspectTab===4){html='<h2>'+(en?'Debugging tools':'Outils de débogage')+'</h2><p>'+(en?'What do you want to observe?':'Que veux-tu observer ?')+'</p><div class="grid">'+names.map((n,i)=>b(n+' — '+desc[i],i%2?240:80,i>=2?145:70)).join('')+'</div>'+b(en?'Back':'Retour',120,222);}
 else {html='<h2>'+names[s.inspectTab]+'</h2><p>'+desc[s.inspectTab]+'</p><div class="toolbar">'+names.map((t,i)=>b(t,40+i*80,36,s.inspectTab===i?'active':'')).join('')+'</div><div class="toolbar">'+b(en?'Tools':'Outils',40,60)+b(s.inspectHelp?(en?'Back':'Retour'):(en?'Help / guided exercise':'Aide / exercice guidé'),115,60)+b(s.inspectExpert?(en?'Simple view':'Vue simple'):(en?'Expert view':'Vue expert'),195,60)+b(s.inspectFrozen?(en?'Resume live':'Reprendre direct'):(en?'Freeze display':'Figer affichage'),275,60)+'</div><pre style="white-space:pre-wrap;overflow-wrap:anywhere">'+esc(s.inspect||'')+'</pre>';
 if(s.inspectHelp){html+=s.inspectDemo?'<div class="toolbar">'+b(en?'Cancel':'Annuler',80,190)+b(en?'Load exercise':'Charger exercice',240,190,'primary')+'</div>':b(en?'Load guided exercise':'Charger un exercice guidé',160,194,'primary');}
 if(!s.inspectHelp&&!s.inspectFrozen){if(s.inspectTab===0)html+='<div class="toolbar">'+b(s.inspectRecording?(en?'Stop recording':'Arrêter enregistrement'):(en?'Record instructions':'Enregistrer les instructions'),50,190)+b(en?'Newer':'Plus récent',140,190)+b(en?'Older':'Plus ancien',205,190)+b(en?'Clear history':'Effacer historique',280,190)+'</div>';if(s.inspectTab===3)html+='<button onclick="navigate(51)">'+(en?'Interrupt laboratory':'Laboratoire interruptions')+'</button>';if(s.inspectTab===3)html+='<div class="toolbar">'+b(en?'Test NMI':'Tester NMI',80,180)+b(en?'Test INT FF':'Tester INT FF',240,180)+'</div>';}
 html+='<div class="toolbar">'+b(en?'Home':'Accueil',40,222)+b(s.advancedFromSerial?'Terminal':(en?'Debugger':'Débogueur'),120,222)+b(s.run?(en?'Stop':'Arrêter'):(en?'Run':'Exécuter'),200,222)+b(en?'Step':'Pas à pas',280,222)+'</div>';}
}
else if(s.page===6){html=lessonCatalog175(s);}
else if(s.page===2){html='<h2>'+(s.english?'8 × 8 matrix and relays':'Matrice 8 × 8 et relais')+'</h2><div class="matrix">'+s.matrix.map(row=>Array.from({length:8},(_,i)=>`<span class="led ${(row&(128>>i))?'on':''}"></span>`).join('')).join('')+'</div><p>'+Array.from({length:8},(_,i)=>`<span class="relay ${s.relays&(1<<i)?'on':''}">R${i+1}</span>`).join('')+'</p>'+(s.guide?'Demo active - Accueil pour quitter':b('Demo matrice',80,180)+b('Demo relais',240,180))+bar('Reset','Clavier','Aide')}
else if(s.page===3||s.page===5){html=`<h2>${s.english?"Z80 debugger":"Débogage Z80"}</h2><h3>${esc(s.debugContext)} ${s.debugChanged?"*":""} ${s.debugOutside?"!":""}</h3>${flagPanel(s)}<pre>PC ${hex(s.pc,4)}  SP ${hex(s.sp,4)}\nAF ${hex(s.af,4)}  BC ${hex(s.bc,4)}  DE ${hex(s.de,4)}  HL ${hex(s.hl,4)}\nIX ${hex(s.ix,4)}  IY ${hex(s.iy,4)}  F ${hex(s.af&255)}\nAF' ${hex(s.af2,4)} BC' ${hex(s.bc2,4)} DE' ${hex(s.de2,4)} HL' ${hex(s.hl2,4)}\nI ${hex(s.i)} R ${hex(s.r)} IM ${s.im} IFF ${s.iff1}/${s.iff2} HALT ${s.halted}\n${s.english?"PC bytes":"Octets PC"} : ${s.dump.map(n=>hex(n)).join(' ')}\n${esc(s.mnemonic)} | R = ${hex(s.result)}</pre><div class="toolbar">${b('Step',55,180)}${b(s.run?'Stop':'Run',160,180)}${b(s.page===3?'NMI':'INT',265,180)}</div>${bar('Reset',s.page===3?'Reg bis':'Reg CPU','Listing')}`}
else if(s.page===8){
    if(s.programView===0){html+=`<h2>${s.english?'Choose a category':'Choisir une catégorie'} — 30</h2><div class="grid">`+s.programCategories.map((c,i)=>b(esc(c[0])+' ('+(c[2]-c[1])+')',i%2?240:80,65+Math.floor(i/2)*54)).join('')+'</div>'+bar(s.english?'Last example':'Dernier exemple','Fichiers SD',s.english?'5+7 guide':'Guide 5+7');}
    else if(s.programView===1){const c=s.programCategories[s.programGroup];html+=`<h2>${esc(c[0])}</h2><div class="toolbar" style="flex-direction:column;align-items:stretch">`+s.programTitles.slice(c[1],c[2]).map((n,i)=>b((c[1]+i+1)+'. '+esc(n),160,49+i*24)).join('')+'</div>'+bar(s.english?'Categories':'Catégories',s.english?'Last example':'Dernier exemple','Fichiers SD');}
    else {html+=`<h2>${s.programIndex+1}/30 — ${esc(s.programName)}</h2>`+b(s.english?'Choose another example':'Choisir un autre exemple',160,42)+`<pre>${s.programLines.map(esc).join('\n')}</pre><p>${s.english?'Expected':'Résultat attendu'} ${hex(s.expected)}h ${s.english?'at':'en'} ${hex(s.resultAddr,4)}h. ${s.english?'Load address':'Adresse de chargement'} 2100h. ${s.programRelay?(s.english?'Classic Plus / relays required':'Classic Plus / relais requis'):(s.english?'Standalone Z80':'Z80 autonome')}</p>`+b(s.programRelay&&(!s.legacyIO||s.acia||s.dualMatrix)?(s.english?'Configure I/O':'Configurer IO'):(s.english?'Load + DEBUG':'Charger + DEBUG'),80,190)+b('Fichiers SD',240,190)+bar('Precedent','Suivant','Liste');}
}
else if(s.page===12){
 const en=s.english,valid=s.sd&&s.fileSelection>=0,fmt=s.asmFiles?'ASM':s.hexFiles?'HEX':'BIN';
 const text=(fr,enText)=>en?enText:fr;
 if(s.fileDetails){
   html='<h2>'+text('Informations fichier','File information')+'</h2><h3>'+esc(s.fileName)+'</h3>';
   html+='<p>'+esc((s.filePaths||[])[s.fileSelection]||'')+' · '+s.selectedFileBytes+' '+text('octets','bytes')+'</p><p>'+esc(s.filePurpose)+'</p><h3>'+text('Utilisation','How to use')+'</h3><p>'+esc(s.fileHow||'')+'</p><h3>'+text('Résultat attendu','Expected result')+'</h3><p>'+esc(s.fileExpected||'')+'</p><details><summary>'+text('Détails techniques','Technical details')+'</summary><p>'+esc(s.fileRequirement)+'</p><p>'+esc(s.fileCompatibility)+'</p></details>';
   if(s.relatedAsm)html+='<p><button onclick="prepareSD(2)">'+text('Source ASM correspondante','Matching ASM source')+'</button></p>';
   if(s.fileCatalogAddress)html+='<p>'+text('Adresse catalogue : ','Catalog address: ')+hex(s.fileCatalogAddress,4)+'h</p>';
   if(!s.asmFiles&&!s.hexFiles&&!s.fileRomImage)html+='<p>'+text('Adresse BIN actuelle : ','Current BIN address: ')+hex(s.fileAddress,4)+'h</p>';
   const action=s.asmFiles?text('Ouvrir dans ASM','Open in ASM'):s.fileRomImage?text('Voir les ROM','View ROMs'):s.fileAddressMismatch?text('Utiliser cette adresse','Use this address'):s.fileBlocked?text('Configurer / transférer','Configure / transfer'):text('Charger en RAM','Load into RAM');
   html+='<p>'+esc(s.notice||'')+'</p><div class="toolbar"><button onclick="prepareSD(true)">'+text('Retour aux fichiers','Back to files')+'</button><button class="primary" onclick="'+(s.asmFiles?'openIndexedASM()':'prepareSD()')+'">'+action+'</button></div>';
 }else if(s.fileFilterEdit){
   html='<h2>'+text('Recherche en cours sur le TFT','Search open on TFT')+'</h2><p>'+text('Valider ou annuler la recherche sur le TFT.','Apply or cancel the search on the TFT.')+'</p>';
 }else if(s.sdConfirm){
   html='<h2>'+text('Confirmer le chargement','Confirm loading')+'</h2><p>'+esc(s.fileName)+'</p><p>'+esc(s.notice||'')+'</p><div class="toolbar">'+b(text('Annuler','Cancel'),30,222)+b(text('Confirmer','Confirm'),200,222,'primary')+'</div>';
 }else{html='';}

}
else if([13,15,16,17,18].includes(s.page)){
html="";
if(s.edit){html+='<h2>'+(s.english?'Hexadecimal entry: ':'Saisie hexadecimale : ')+hex(s.editValue,4)+'</h2><div class="grid">'+Array.from({length:16},(_,i)=>b(hex(i,1),22+(i%8)*39,124+Math.floor(i/8)*35)).join('')+'</div>'+b('Annuler',40,210)+b('Valider',180,210)+b('Effacer',260,210);}
else if(s.page===13&&s.bpManager){
 const en=s.english;html='<h2>'+(en?'Breakpoints':'Points d’arrêt')+'</h2><p>'+(en?'Select an active point to remove it. Maximum 8.':'Sélectionner un point pour le retirer. Maximum 8.')+'</p><div class="grid">'+(s.breakpoints||[]).map((a,i)=>a<0?'':b(hex(a,4)+'h ×',i%2?240:80,99+Math.floor(i/2)*28,'stop')).join('')+'</div><div class="toolbar">'+b(en?'Back':'Retour',50,220)+b(en?'Add address':'Ajouter une adresse',160,220)+b(s.bpClearPending?(en?'Confirm clear all':'Confirmer tout effacer'):(en?'Clear all':'Tout effacer'),260,220,'stop')+'</div>';
}
else if(s.page===13){
const en=s.english;
html+=`<div class="debugHead"><h2>${en?'Z80 debugger':'Débogueur Z80'} — ${esc(s.debugContext)}</h2><p><strong>${en?'Entry':'Entrée'} ${s.debugSize?hex(s.debugEntry,4)+'h':'—'} · PC ${hex(s.pc,4)}h · SP ${hex(s.sp,4)}h · ${s.run?'RUN':s.halted?'HALT':'STOP'}</strong>${s.debugChanged?(en?' · RAM changed':' · RAM modifiée'):''}${s.debugOutside?(en?' · PC outside program':' · PC hors programme'):''}</p><div class="toolbar"><button class="primary" ${!s.debugSize?'disabled':''} onclick="tap(288,222)" title="${en?'Stop and return PC to entry; keep RAM and registers':'Arrêter et revenir au point d’entrée ; conserver RAM et registres'}">⏮ ${en?'Return to entry':'Retour début'}</button>${b(s.run?(en?'Stop':'Arrêter'):(en?'Run':'Exécuter'),220,222,s.run?'stop':'run')}${b(en?'Step':'Pas à pas',95,222)}${b(en?'Step over':'Passer appel',160,222)}<button onclick="navigate(17)">${en?'Back to ASM':'Retour ASM'}</button></div><div class="toolbar">${b((en?'Breakpoints':'Points d’arrêt')+' ('+(s.breakpoints||[]).filter(n=>n>=0).length+')',285,195)}${b(en?'Advanced tools':'Outils avancés',200,195)}${b(en?'Instruction help':'Aide instruction',40,195)}${s.debugSize?`<button onclick="openStudy()">${en?'Loaded ASM source':'Source ASM chargé'}</button>`:''}</div></div><div class="studioGrid debugGrid"><section><h3>${en?'Instructions':'Instructions'} ${s.loadedPCLine?' · ASM L'+s.loadedPCLine:''}</h3><div class="debugListing"><table><thead><tr><th>BP</th><th>${en?'Address':'Adresse'}</th><th>${en?'Bytes':'Octets'}</th><th>Instruction</th></tr></thead><tbody>${s.debugRows.map((r,i)=>`<tr class="${i===0?'current':''} ${r[3]?'hasBP':''} ${s.debugSize&&(r[0]<s.debugEntry||r[0]>=s.debugEntry+s.debugSize)?'outsideProgram':''}" ondblclick="if(!event.target.closest('button'))setBP(${r[0]})"><td><button class="bpDot ${r[3]?'':'off'}" aria-label="Breakpoint ${hex(r[0],4)}" aria-pressed="${!!r[3]}" ${s.run?'disabled':''} onclick="if(event.detail===0)setBP(${r[0]})" ondblclick="event.stopPropagation();setBP(${r[0]})">${r[3]?'●':'○'}</button></td><td>${hex(r[0],4)}</td><td>${esc(r[1])}</td><td>${styledInstruction(r[2])}</td></tr>`).join('')}</tbody></table></div>${s.debugSize?`<p class="debugRangeHint">${en?'Loaded span':'Zone chargée'} ${hex(s.debugEntry,4)}–${hex(s.debugEntry+s.debugSize-1,4)}h · ${en?'Dashed marker: outside span':'Trait pointillé : hors zone'}</p>`:''}</section><div class="splitHandle" data-split="debug" role="separator" tabindex="0" aria-orientation="vertical" aria-label="${en?'Disassembly width':'Largeur désassemblage'}" aria-valuemin="45" aria-valuemax="72" aria-valuenow="${splitValue('debug')}"></div><section><h3>${en?'Registers and flags':'Registres et flags'}</h3><div class="regGrid">${s.labRegs.map((r,i)=>directReg(s,i)).join('')}</div>${directFlags(s)}<p class="directHint">${en?'STOP: edit values directly · Enter / Esc · double-click instruction for breakpoint':'STOP : édition directe · Entrée / Échap · double-clic pour un point d’arrêt'}</p><p>IM ${s.im} · IFF ${s.iff1}/${s.iff2} · HALT ${s.halted}</p><h3>${en?'Watched memory':'Mémoire surveillée'}</h3><button onclick="navigate(15)">${en?'Memory dump':'Dump mémoire'} · ${hex(s.memAddr,4)}</button><pre>${s.memory.map(n=>hex(n)).join(' ')}</pre></section></div><details class="debugOutputs" ontoggle="if(this.isConnected)debugOutputsOpen=this.open" ${debugOutputsOpen?'open':''}><summary>${en?'View program output':'Visualiser le résultat'}</summary>${outputActions(s)}</details>`;
}
else if(s.page===15){html+=memoryExplorer(s);}
else if(s.page===16){html+='<h2>'+(s.english?'Disassembler':'Désassembleur')+'</h2>';if(s.disDetail){html+='<h3>'+esc(s.disTitle)+'</h3><p>'+esc(s.disInfo)+'</p><div class="toolbar">'+b('EDIT ASM',50,180)+b('BP',160,180)+b('DEBUG',260,180)+b(s.disFromDebugger?(s.english?'Back to debugger':'Retour au débogueur'):(s.english?'Back':'Retour'),160,222)+'</div>';}else{html+='<div class="grid">'+s.disLines.map((line,i)=>b(esc(line),100,75+i*14)).join('')+'</div><div class="toolbar">'+b('Accueil',30,222)+b('Début désassemblage',95,222)+b('Page precedente',160,222)+b('Page suivante',220,222)+b('PC',290,222)+'</div>';}}
else if(s.page===17){renderExampleLibrary(s);}
else {html+='<h2>'+(s.english?'Registers':'Registres')+'</h2><div class="grid">'+s.labRegs.map((v,i)=>directReg(s,i)).join('')+'</div><p>IM '+s.im+' | IFF '+s.iff1+'/'+s.iff2+' | HALT '+s.halted+'</p><div class="toolbar">'+['S','Z','Y','H','X','PV','N','C'].map((f,i)=>b(f+': '+Number(!!((s.af&255)&(128>>i))),20+i*39,202,((s.af&255)&(128>>i))?'active':'')).join('')+'</div>'+flagPanel(s)+bar(s.run?'Stop':'Run','NMI','INT FF');}}
else if(s.page===14){const en=s.english;html='<h2>'+(s.fileSaveMode?(en?'Save RAM as BIN':'Sauvegarder la RAM en BIN'):(en?'Load address':'Adresse de chargement'))+'</h2><p>'+esc(s.fileName)+' — '+(s.hexFiles?(en?'Address supplied by HEX':'Adresse fournie par le HEX'):hex(s.fileAddress,4)+'h')+(s.fileSaveMode?' — '+s.fileLength+' '+(en?'bytes to copy':'octets à copier'):'')+'</p>'+(!s.hexFiles?b(en?'Change HEX address':'Modifier adresse HEX',160,85):'');if(s.fileSaveMode)html+=b(en?'Change HEX length':'Modifier taille HEX',160,142)+b(en?'New automatic name':'Autre nom automatique',160,175);else html+='<p>'+(en?'BIN uses the chosen address; HEX contains its own addresses.':'Le BIN utilise l’adresse choisie ; le HEX contient ses propres adresses.')+'</p>';html+='<p>'+esc(s.notice)+'</p><div class="toolbar">'+b(s.fileSaveMode?(en?'Cancel':'Annuler'):(en?'Back to files':'Retour fichiers'),80,222)+(s.fileSaveMode?b(en?'Save BIN':'Enregistrer BIN',240,222,'primary'):'')+'</div>';}
else if(s.page===9){const en=s.english;html='<h2>'+(en?'Settings':'Réglages')+'</h2><button onclick="switchLanguage()">'+(en?'Language: English → Français':'Langue : Français → English')+'</button>'+b(en?'Hardware / profiles':'Matériel / profils',80,45,'active')+b(en?'Select ROM':'Choisir ROM',240,45)+b(en?'TFT color test':'Tester couleurs TFT',80,120)+b(en?'Sound test':'Tester son',240,120)+b(en?'Sound ON/OFF':'Son ON/OFF',80,161)+b(en?'Restart ROM':'Redémarrer ROM',240,161)+'<p>'+(en?'Touch calibration: use TFT.':'Étalonnage tactile : utiliser le TFT.')+'</p><p>'+(!s.sd?(en?'SD unavailable':'SD indisponible'):(en?['SD: no pending transaction','SD: old files restored','SD: save finalized','SD: PC recovery required']:['SD : aucune transaction en attente','SD : anciens fichiers restaurés','SD : sauvegarde finalisée','SD : récupération PC requise'])[s.sdRecovery||0])+'</p><button class="primary" onclick="navigate(49)">'+(en?'System diagnostics':'Diagnostic général')+'</button>'+ '<div class="toolbar">'+[[11,en?'Quick help':'Aide rapide'],[10,en?'Color test':'Test couleurs'],[48,en?'ROM comparison':'Comparatif ROM'],[41,en?'Sources':'Sources'],[3,en?'CPU debugger':'Débogueur CPU'],[5,en?'CPU registers':'Registres CPU'],[2,en?'Matrix and relays':'Matrice et relais']].map(([d,n])=>`<button onclick="navigate(${d})">${n}</button>`).join('')+'</div>'+bar('Sources','','')}
else if(s.page===50){const a=s.about;const en=s.english;html='<h2>'+(en?'About: ':'À propos : ')+esc(a?a.name:'')+'</h2>';if(a){html+=a.sections.map((t,i)=>'<h3>'+ (en?['History','Original purpose','Emulation and limits']:['Historique','Rôle original','Émulation et limites'])[i]+'</h3><p>'+esc(t)+'</p>').join('');html+='<p><a target="_blank" rel="noopener noreferrer" href="'+esc(a.source)+'">'+(en?'Primary source':'Source primaire')+'</a></p>';if(a.target===31)html+=b(s.apuTimed?'Timing ON / OFF':'Timing OFF / ON',160,187);html+='<div class="toolbar">'+b(en?'Back to card':'Retour extension',120,223)+b('Photo',200,223)+b(en?'Cards':'Cartes',280,223)+'</div>';}}
else if(s.page===49){const en=s.english;html='<h2>'+(en?'System diagnostics':'Diagnostic général')+'</h2><p>'+s.systemNext+'/'+s.systemResults.length+' — '+(en?'isolated logic + catalog tests':'tests logiques + catalogue isolés')+'</p><progress max="'+s.systemResults.length+'" value="'+s.systemNext+'"></progress><p>'+b(s.systemTesting?(en?'Cancel':'Arrêter'):(en?'Run tests':'Lancer les tests'),200,222,'active')+b(en?'Settings':'Réglages',120,222)+b(en?'Export SD':'Exporter SD',280,222)+b(s.systemHardwareView?(en?'Logic tests':'Tests logiques'):(en?'Hardware tests':'Tests matériels'),160,198)+'</p><table><thead><tr><th>'+(en?'Test':'Test')+'</th><th>'+(en?'Result':'Résultat')+'</th></tr></thead><tbody>'+s.systemResults.map(r=>'<tr><td>'+esc(r[0])+'</td><td>'+['—','OK',en?'FAIL':'ÉCHEC','N/A'][r[1]]+' '+r[2]+'/'+r[3]+(r[4]?' — '+esc(r[4]):'')+'</td></tr>').join('')+'</tbody></table><p>SD: '+(s.sd?'OK':'—')+' | Touch: '+(s.systemTouch?'I2C':'—')+' | Z80 '+s.hz+' kHz</p><p>'+ (en?'Last live CPU sample: ':'Dernier échantillon CPU réel : ')+(s.lastHz?Math.round(s.lastHz/1000)+' / '+(s.lastTargetHz?Math.round(s.lastTargetHz/1000)+' kHz':'MAX')+' · '+(en?'max slice ':'tranche max ')+s.sliceMaxUs+' µs':'—')+' · '+(en?'slice limit ':'limite tranche ')+s.sliceLimit+' T</p><p>Z80: core '+s.cpuCore+' | Audio: core '+s.audioCore+' · '+(en?'UI mutex wait mean/max: ':'Attente verrou UI moy/max : ')+s.uiLockMeanUs+' / '+s.uiLockMaxUs+' µs · '+(en?'waits ≥ 2 ms: ':'attentes ≥ 2 ms : ')+s.uiLockSlow+'</p><h3>'+(en?'Hardware checks':'Contrôles matériels')+'</h3><p>'+['SD 1 KiB','PSRAM 16 KiB',en?'Physical touch':'Tactile physique',en?'TFT visual confirmation':'Confirmation visuelle TFT'].map((n,i)=>esc(n)+': '+['—','OK',en?'FAIL':'ÉCHEC','N/A'][s.systemHardware[i]]).join(' · ')+'</p><p>'+(en?'Select Hardware tests, then Run tests. Touch targets and colors must be checked on the actual TFT.':'Sélectionner Tests matériels, puis Lancer les tests. Les cibles et couleurs doivent être vérifiées sur le TFT réel.')+'</p>'+(s.systemHardwareView?'<p>'+b(s.benchmarkStatus===1?(en?'Cancel benchmark':'Annuler benchmark'):'Bench CPU',55,52)+' '+(s.benchmarkStatus===2?Math.round(s.benchmarkHz/1000)+' kHz (isol.)':s.benchmarkStatus===1?Math.floor(s.benchmarkCycles/20000)+'%':(en?'Stop CPU before test':'Arrêter CPU avant test'))+'</p>':'')+'<p>'+(en?'Touch software timing (poll to TFT draw, not physical latency): ':'Temps logiciel tactile (lecture à dessin TFT, pas latence physique) : ')+(s.touchSamples?s.touchSamples+'/4 · '+(s.touchMeanUs/1000).toFixed(1)+' / '+(s.touchMaxUs/1000).toFixed(1)+' ms '+(en?'mean/max':'moy/max'):'—')+' · '+(en?'Max poll gap':'Intervalle max de lecture')+': '+(s.touchPollMaxUs/1000).toFixed(1)+' ms</p>'+'<p>'+ (s.systemReportStatus===1?esc(s.systemReport):s.systemReportStatus===2?(en?'Export failed':'Export impossible'):'')+'</p>';html+='<h3>'+(en?'30-minute stability observation':'Suivi de stabilité 30 minutes')+'</h3><p>'+ (en?['Idle','Running','Completed','Stopped']:['Inactif','En cours','Terminé','Arrêté'])[s.stabilityStatus]+' · '+Math.floor(s.stabilityElapsed/1000)+' s · '+s.stabilitySamples+' '+(en?'valid RUN samples':'échantillons RUN valides')+'</p><p>'+ (en?'CPU min/mean/max: ':'CPU min/moy/max : ')+(s.stabilitySamples?[s.stabilityMinHz,s.stabilityMeanHz,s.stabilityMaxHz].map(v=>(v/1000000).toFixed(3)).join(' / ')+' MHz':'—')+' · '+(en?'Mean target ratio: ':'Rapport moyen à la cible : ')+(s.stabilityPercentSamples?s.stabilityMeanPercent+'%':'—')+'</p><p>'+ (en?'Maximum UI loop gap: ':'Pause maximale de la boucle UI : ')+s.stabilityMaxGap+' ms · ≥100 ms: '+s.stabilityGaps100+' · ≥1 s: '+s.stabilityGaps1000+'</p><p>'+ (en?'Touch polls / contacts: ':'Lectures tactile / contacts : ')+s.stabilityPolls+' / '+s.stabilityContacts+' · '+(en?'max poll interval: ':'intervalle max : ')+(s.stabilityPollGap/1000).toFixed(1)+' ms</p>'+ (s.systemHardwareView?b(s.stabilityStatus===1?(en?'Stop monitor':'Arrêter le suivi'):(en?'Start 30-minute monitor':'Lancer le suivi 30 min'),160,104):'')+'<p>'+(en?'Observation continues while navigating; no machine reset. Export SD before power-off.':'Le suivi continue pendant la navigation, sans réinitialiser la machine. Exporter sur SD avant extinction.')+'</p>';}
else if(s.page===48){const en=s.english;const rows=[[en?'Keyboard / LED':'Clavier / LED','11111111'],['Intel HEX','11111111'],[en?'HEX system call':'Appel HEX','01111111'],[en?'Serial monitor':'Moniteur série','00111111'],[en?'Software serial':'Série logicielle','11111100'],['MC6850','00000011'],[en?'Buffers / IRQ':'Buffers / IRQ','00000001']];html='<h2>'+(en?'ROM comparison':'Comparatif des ROM')+'</h2><table><thead><tr><th>'+(en?'Feature':'Fonction')+'</th>'+['1.21','1.4','1.5','1.6','1.7','1.8','ACIA','NEO'].map(v=>'<th>'+v+'</th>').join('')+'</tr></thead><tbody>'+rows.map(r=>'<tr><td>'+r[0]+'</td>'+Array.from(r[1],v=>'<td>'+ (v==='1'?'<span style="color:#83dca5">✓</span>':'—')+'</td>').join('')+'</tr>').join('')+'</tbody></table><p>'+(en?'Historical features, not emulator validation.':'Fonctions historiques, pas une validation ESP32.')+'</p><p>1993: 1.21 relay test · 2021: 1.4 Intel HEX / 1.5 SBUG / 1.6 multi-board · 2022: 1.7 keyboard · 2023: 1.8 / ACIA / NEO IRQ</p><button onclick="navigate(4)">ROM</button>'}
else if(s.page===4){html='<h2>'+(s.english?'Historical monitors':'Moniteurs historiques')+'</h2><p>'+(s.english?'SCNEO: MC6850 4E/4F, IM1 IRQ.':'SCNEO : MC6850 4E/4F, IRQ IM1.')+'</p><div class="grid">'+['1.21','1.4','1.5','1.6','1.7','1.8'].map((r,i)=>b('ROM '+r,80+i%2*157,44+Math.floor(i/2)*37,s.rom===r?'active':'')).join('')+b('1.8-ACIA',80,153,s.rom==='1.8-ACIA'?'active':'')+b('SCNEO 1.0',240,153,s.rom==='SCNEO 1.0'?'active':'')+b('Tester copie SD (option)',160,180)+'</div><p>'+esc(s.romStatus)+'</p>'+(s.pendingROM>=0?'<p>'+(s.english?'Tap the same ROM again to confirm':'Retoucher la même ROM pour confirmer')+'</p>':'')+bar(s.english?'Compare':'Comparatif',s.english?'Keypad':'Clavier','FR / EN')}
else if(s.page===10){html='<h2>'+(s.english?'Color test':'Diagnostic couleurs')+'</h2><p>'+(s.english?'Inspect the rectangles on the TFT.':'Observer les rectangles sur le TFT.')+'</p>'+bar('Reglages','','')}
else{html='<h2>'+(s.english?'Quick help':'Aide rapide')+'</h2><p>'+(s.english?'AD switches address/data. RESET returns to the monitor. Fn 0 executes the program. Fn D and E start the extensions.':'AD bascule entre adresse et donnée. RESET revient au moniteur. Fn 0 exécute le programme. Fn D et E lancent les extensions.')+'</p>'+bar('Clavier','Guides','')}
if(s.page===49 && s.stabilityMemorySamples)html+='<p>'+(s.english?'Minimum free RAM / PSRAM: ':'RAM / PSRAM libres au minimum : ')+Math.floor(s.stabilityMinInternal/1024)+' / '+Math.floor(s.stabilityMinPsram/1024)+' KiB</p>';
if(s.page===49)html+='<p>'+(s.english?'Maximum UI refresh (including snapshot): ':'Rafraîchissement UI maximal (capture CPU incluse) : ')+(s.stabilityMaxPaintUs||0)+' µs · '+(s.stabilityPaintSamples||0)+(s.english?' samples':' mesures')+'</p>';
if(extensionWorkspace(s.page)){
 const en=s.english;
 if(extensionToolsPage!==s.page){extensionToolsPage=s.page;extensionToolsOpen=false;}
 let tools='';
 if(s.extensionAbout)tools+='<button onclick="openExtensionTool(\'profile\')">'+(en?'Profile / setup':'Profil / configuration')+' — '+(s.extensionReady?(en?'Ready':'Prêt'):(en?'Setup needed':'À configurer'))+'</button><button onclick="openExtensionTool(\'about\')">'+(en?'About this extension':'À propos')+'</button>';
 if(s.extensionExamples)tools+='<button onclick="openExtensionTool(\'examples\')">'+(en?'Z80 examples':'Exemples Z80')+'</button>';
 if(s.extensionIO)tools+='<button onclick="openExtensionTool(\'io\')">'+(en?'Live I/O trace':'Trace I/O en direct')+'</button>';
 if(s.page===33||s.page===34)tools+='<div class="grid">'+Array.from({length:16},(_,i)=>`<button onclick="extensionAction('key${i}')">${hex(i,1)}</button>`).join('')+'</div>';
 if(s.page===25)tools+=b('Couleur LED',70,160)+'<button onclick="extensionAction(\'dual\')">'+(s.dualMatrix?'1 × SC4':'2 × SC4')+'</button>';
 tools+='<button onclick="navigate(21)">'+(en?'Extension rack':'Rack extensions')+'</button>';
 const selection=((s.page===25&&!s.dualMatrix)||s.page===26)?demoPicker(s):'';
 const installed=s.page===33||s.page===34?' · '+((s.scEnabled&(1<<(s.page-31)))?(en?'Installed':'Installée'):(en?'Not installed':'Non installée')):'';
 html=hardwareIntro175(s)+'<div class="ext-program"><strong>'+ (en?'RAM program: ':'Programme RAM : ')+esc(s.debugSize?s.debugContext:(en?'None identified':'Aucun identifié'))+(s.debugChanged?' *':'')+'</strong><span>'+ (s.run?'RUN':s.halted?'HALT':'STOP')+installed+'</span></div>'+selection+'<p class="hardwareNote" style="margin:6px 0">'+(en?'Run executes the program already in RAM. Load demo may replace code in RAM; confirm when a program is identified.':'Exécuter lance le programme déjà en RAM. Charger une démo peut remplacer le code en RAM ; confirmation si un programme est identifié.')+'</p>'+extensionActionButtons(s)+html+studyButtons(s)+'<button onclick="toggleExtensionTools()">'+(en?'Extension options / help':'Options / aide de l’extension')+'</button>'+(extensionToolsOpen?'<div class="toolbar">'+tools+'</div>':'');
}else if([13,15,16,17,18,20,3,5].includes(s.page)&&(s.extensionDebugReturn===51||extensionWorkspace(s.extensionDebugReturn||0))&&!s.edit&&!s.bpManager){html=extensionReturnButtons(s)+(s.page===13?studyButtons(s):'')+html;}
else {
 if(s.extensionAbout)html='<div class="toolbar"><button onclick="openExtensionTool(\'about\')">'+(s.english?'About this extension':'À propos de cette extension')+'</button></div>'+html;
 if(s.extensionExamples||s.extensionIO)html+='<div class="toolbar">'+(s.extensionExamples?'<button onclick="openExtensionTool(\'examples\')">'+(s.english?'Extension examples':'Exemples de l’extension')+'</button>':'')+(s.extensionIO?'<button onclick="openExtensionTool(\'io\')">'+(s.english?'Live I/O trace':'Trace I/O en direct')+'</button>':'')+'</div>';
}

if(!force && renderedPage===s.page && activeSplit)return;
if(!force && renderedPage===s.page && document.activeElement && (['lessonChoice','demoChoice','sdQuery','sdSort'].includes(document.activeElement.id)||document.activeElement.matches('#content input,#content select,#content textarea')))return;
if(html!==last||force){const oldDebugScroll=document.querySelector(".debugListing")?.scrollTop||0;const samePC=renderedPage===s.page&&renderedState?.pc===s.pc;const lessonScroll=$('lessonList175')?.scrollTop||0;const oldRows=$('sdRows');const oldScroll=oldRows?oldRows.scrollTop:0;const oldMemScroll=$('memScroll')?.scrollLeft||0;const oldMemY=$('memScroll')?.scrollTop||0;const focused=document.activeElement;const editLabel=renderedPage===s.page&&focused&&focused.matches('#content .directReg input,#content .directByte')?focused.getAttribute('aria-label'):null;const action=renderedPage===s.page&&focused&&focused.matches('#content button')?focused.getAttribute('onclick'):null;$('content').innerHTML=html;if($('lessonList175'))$('lessonList175').scrollTop=lessonScroll;if(samePC&&document.querySelector('.debugListing'))document.querySelector('.debugListing').scrollTop=oldDebugScroll;const newRows=$('sdRows');if(newRows)newRows.scrollTop=oldScroll;if($('memScroll')){$('memScroll').scrollLeft=oldMemScroll;$('memScroll').scrollTop=oldMemY;}if(editLabel&&!s.run){const next=Array.from($('content').querySelectorAll('input')).find(el=>el.getAttribute('aria-label')===editLabel);if(next)next.focus({preventScroll:true});}if(action){const replacement=Array.from($('content').querySelectorAll('button')).find(b=>b.getAttribute('onclick')===action);if(replacement)replacement.focus({preventScroll:true});}last=html;renderedPage=s.page;for(const btn of $('content').querySelectorAll('button')){if(btn.textContent.trim()==='Accueil'||btn.textContent.trim()==='Home')btn.hidden=true;}}
$('content').hidden=(s.page===17&&!s.edit)||(s.page===12&&!s.fileDetails&&!s.fileFilterEdit&&!s.sdConfirm);
updateSDWorkspace(s);
$('sourcePanel').classList.toggle('examplesClosed',s.page!==17||!asmExamplesVisible);if(s.page!==17)$('asmLibrary').hidden=true;
renderedState=s;
if(extensionRackPhotos&&([21,30].includes(s.page)||extensionWorkspace(s.page)))setTimeout(loadRackPhotos,0);
persistWorkspace();
const group=s.page===24&&s.smartProfile?.general?24:s.page===49?9:[13,15,16,17,18,20,3,5,51].includes(s.page)?17:[19,22,23].includes(s.page)?19:[2,21,24,25,26,27,28,29,30,31,32,33,34,35,36,37,38,39,43,44,45,46,47,50].includes(s.page)?21:[6,7,8].includes(s.page)?6:s.page;for(const btn of $('nav').querySelectorAll('button'))btn.classList.toggle('active',Number(btn.dataset.dest)===group);
}
// Do not queue polling requests. Slow down on static screens and after network errors.
async function pollState(){
 if(!busy&&!fetching&&!rackPhotoLoading&&!document.hidden)await refresh();
 if(extensionRackPhotos&&([21,30].includes(state?.page)||extensionWorkspace(state?.page)))loadRackPhotos();
 const active=state&&(state.page===19||(state.page===22&&state.academyActive)||state.systemTesting||state.stabilityStatus===1||(state.run&&![4,6,9,12,17,21,24,30,48,49].includes(state.page)));
 // No fast polling on catalogues / editor just because the Z80 is running.
 const base=active?(state.run&&[25,26].includes(state.page)?100:500):1800;
 const delay=Math.max(base,Math.min(2500,lastStateDuration*1.25));
 setTimeout(pollState,document.hidden?2500:connectionFailures?Math.min(8000,1000*2**connectionFailures):delay);
}
// Browser-only workspace. Never write RAM, SD or navigate on recovery.
const workspaceKey='sc169.workspace.v1';
let recoveredWorkspace=false, workspaceReady=false, pendingCursor=null, lastWorkspaceJSON='', localProtected=false;
let editorPosition={start:0,end:0,top:0,left:0};
function restoreWorkspace(){
 let d=null;
 for(const kind of ['sessionStorage','localStorage']){
  try{const raw=window[kind].getItem(workspaceKey);if(!raw)continue;
   const v=JSON.parse(raw);if(v&&v.schema===1&&typeof v.text==='string'&&typeof v.name==='string'&&v.text.length<=131072){d=v;break;}
  }catch(e){}
 }
 if(!d)return;
 const ed=$('source');ed.value=d.text;$('asmDocName').value=d.name;
 asmSDPath=typeof d.path==='string'?d.path:'';asmSDRevision=typeof d.revision==='string'?d.revision:'';
 savedAsmText=typeof d.savedText==='string'?d.savedText:null;savedAsmName=typeof d.savedName==='string'?d.savedName:'';
 asmSaveKind=['sd','file','download'].includes(d.saveKind)?d.saveKind:'';
 webImportName=typeof d.importName==='string'?d.importName:'';
 lastTFTSource=typeof d.tftText==='string'?d.tftText:null;lastTFTName=typeof d.tftName==='string'?d.tftName:'';
 lastTFTPath=typeof d.tftPath==='string'?d.tftPath:'';lastTFTRevision=typeof d.tftRevision==='string'?d.tftRevision:'';
 sourceConflict=!!d.conflict;recoveredWorkspace=true;workspaceReady=true;
 pendingCursor=d.cursor||null;if(pendingCursor)editorPosition=pendingCursor;
 if(Number.isInteger(d.memorySelected)&&d.memorySelected>=0&&d.memorySelected<=65535)memorySelected=d.memorySelected;
 $('status').textContent='Connexion… · Espace de travail récupéré / Workspace recovered';
}
function restoreEditorPosition(){
 if(!pendingCursor||$('sourcePanel').hidden)return;
 const ed=$('source'),p=pendingCursor;pendingCursor=null;
 const safe=(n,max)=>Math.max(0,Math.min(max,Number(n)||0));
 ed.setSelectionRange(safe(p.start,ed.value.length),safe(p.end,ed.value.length));
 ed.scrollTop=safe(p.top,ed.scrollHeight);ed.scrollLeft=safe(p.left,ed.scrollWidth);
}
function persistWorkspace(){
 if(!workspaceReady&&!state)return false;
 const ed=$('source');
 if(!workspaceReady&&lastTFTSource===null&&$('sourcePanel').hidden)return false;
 workspaceReady=true;
 if(!pendingCursor&&!$('sourcePanel').hidden)editorPosition={start:ed.selectionStart,end:ed.selectionEnd,top:ed.scrollTop,left:ed.scrollLeft};
 const d={schema:1,text:ed.value,name:$('asmDocName').value,path:asmSDPath,revision:asmSDRevision,savedText:savedAsmText,savedName:savedAsmName,saveKind:asmSaveKind,importName:webImportName,conflict:sourceConflict,tftText:lastTFTSource,tftName:lastTFTName,tftPath:lastTFTPath,tftRevision:lastTFTRevision,cursor:editorPosition,memorySelected};
 const raw=JSON.stringify(d);if(raw===lastWorkspaceJSON&&localProtected)return true;
 let stored=false;
 try{sessionStorage.setItem(workspaceKey,raw);}catch(e){}
 try{localStorage.setItem(workspaceKey,raw);stored=true;}catch(e){}
 // Session storage alone survives F5, but not closing the tab: warn on unload.
 lastWorkspaceJSON=raw;localProtected=stored;return stored;
}
restoreWorkspace();
document.addEventListener('visibilitychange',()=>{if(!document.hidden&&!busy&&!fetching&&!rackPhotoLoading)refresh(true);});
pollState();
</script></html>)SCWEB";
#include "WebHTMLGzip.h"
// Accept only an explicit gzip token with nonzero quality; otherwise serve plain HTML.
static bool webAcceptsGzip(const char *header) {
    while(header && *header) {
        while(*header==' ' || *header=='\t' || *header==',') ++header;
        const char *end=strchr(header,',');
        if(!end) end=header+strlen(header);
        const char *tokenEnd=header;
        while(tokenEnd<end && *tokenEnd!=';' && *tokenEnd!=' ' && *tokenEnd!='\t') ++tokenEnd;
        if(tokenEnd-header==4 && strncmp(header,"gzip",4)==0) {
            const char *q=tokenEnd;
            while(q<end && *q!='q' && *q!='Q') ++q;
            if(q==end) return true;
            ++q; while(q<end && (*q==' '||*q=='\t')) ++q;
            if(q==end || *q!='=') return false;
            return strtod(q+1,nullptr)>0.0;
        }
        header=end; if(*header) ++header;
    }
    return false;
}
static bool authorized() {
    return true;
}
#include "SDWebManager.h"
static void webState() {
    if(!authorized())return;
    // The Web server and TFT run serially on loopTask. Large snapshots are
    // scratch allocations, preferably in PSRAM, not automatic stack objects.
    struct WebStateStorage { View view; WebMemory extended; };
    const uint32_t stateStarted=micros();
    static ScratchBuffer<WebStateStorage> reusableSnapshot;
    static ScratchBuffer<char> reusableJSON;
#if defined(ARDUINO_ARCH_ESP32)
    if(!reusableSnapshot) reusableSnapshot.reset(static_cast<WebStateStorage*>(heap_caps_malloc(sizeof(WebStateStorage),MALLOC_CAP_SPIRAM|MALLOC_CAP_8BIT)));
    if(!reusableJSON) reusableJSON.reset(static_cast<char*>(heap_caps_malloc(64000,MALLOC_CAP_SPIRAM|MALLOC_CAP_8BIT)));
#endif
    ScratchBuffer<WebStateStorage> stateStorage;
    if(!reusableSnapshot)stateStorage=makeScratch<WebStateStorage>(1);
    auto *rawStorage=reusableSnapshot?reusableSnapshot.get():stateStorage.get();
    if(!rawStorage){web.send(503,"text/plain","Snapshot memory unavailable");return;}
    auto *storage=new (rawStorage) WebStateStorage;
    View &v=storage->view;
    WebMemory *extended=page==LAB_DUMP?&storage->extended:nullptr;
    static bool firstState=true;
    static int lastStatePage=-1;
    const bool logState=firstState||(lastStatePage!=int(page)&&(isExtensionPage(page)||page==PHOTO_VIEW||page==EXT_ABOUT));
    if(logState)stackReport("GET /state begin");
    captureView(v,extended);
    const size_t outCapacity=(page==FILES||page==LAB_ASM||page==IRQ_LAB)?64000:24000;
    ScratchBuffer<char> buffer;
    if(!reusableJSON)buffer=makeScratch<char>(outCapacity);
    char *out=reusableJSON?reusableJSON.get():buffer.get();
    if(!out){web.send(503,"text/plain","Memoire insuffisante");return;}
    const auto &l=lessons[lessonIndex];
    snprintf(out,outCapacity,"{\"page\":%d,\"run\":%d,\"hz\":%lu,\"sd\":%d,\"rom\":\"%s\",\"origin\":\"%s\",\"digits\":[%u,%u,%u,%u,%u,%u],\"matrix\":[%u,%u,%u,%u,%u,%u,%u,%u],\"relays\":%u,\"pc\":%u,\"sp\":%u,\"af\":%u,\"bc\":%u,\"de\":%u,\"hl\":%u,\"ix\":%u,\"iy\":%u,\"af2\":%u,\"bc2\":%u,\"de2\":%u,\"hl2\":%u,\"i\":%u,\"r\":%u,\"im\":%u,\"iff1\":%u,\"iff2\":%u,\"halted\":%u,\"dump\":[%u,%u,%u,%u,%u,%u,%u,%u],\"result\":%u,\"active\":%d,\"guide\":%d,\"list\":%d,\"lessonIndex\":%d,\"lesson\":\"%s\",\"goal\":\"%s\",\"phase\":%d,\"step\":%d,\"total\":%u,\"key\":\"%s\",\"pass\":%d,\"auto\":%d}",
        page,v.run,(unsigned long)(v.hz/1000),sdOK,romVersion,romOrigin,v.digits[0],v.digits[1],v.digits[2],v.digits[3],v.digits[4],v.digits[5],v.matrix[0],v.matrix[1],v.matrix[2],v.matrix[3],v.matrix[4],v.matrix[5],v.matrix[6],v.matrix[7],v.relays,v.pc,v.sp,(v.a<<8)|v.f,(v.b<<8)|v.c,(v.d<<8)|v.e,(v.h<<8)|v.l,v.ix,v.iy,v.af2,v.bc2,v.de2,v.hl2,v.i,v.r,v.im,v.iff1,v.iff2,v.halted,v.dump[0],v.dump[1],v.dump[2],v.dump[3],v.dump[4],v.dump[5],v.dump[6],v.dump[7],v.result,activeKey,guideActive,lessonList,lessonIndex,interfaceCaption(l.title,english),interfaceCaption(l.goal,english),guidePhase,guideStep,l.count,guideStep<l.count?keyName(l.keys[guideStep]):"-",guidePass,autoGuide);
    size_t pos=strlen(out);
    if(pos && out[pos-1]=='}')out[--pos]=0;
    auto append=[&](const char *fmt,auto... args){if(pos>=outCapacity-1){pos=outCapacity;return;}int n=snprintf(out+pos,outCapacity-pos,fmt,args...);if(n>0)pos+=static_cast<size_t>(n);};
    auto quoted=[&](const char *str){
        auto put=[&](char c){if(pos>=outCapacity-1){pos=outCapacity;return;}out[pos++]=c;};
        static constexpr char hexDigits[]="0123456789abcdef";
        put('"');
        for(const unsigned char *c=reinterpret_cast<const unsigned char*>(str);*c && pos<outCapacity;++c){
            if(*c=='"'||*c=='\\'){put('\\');put(char(*c));}
            else if(*c<32){put('\\');put('u');put('0');put('0');put(hexDigits[*c>>4]);put(hexDigits[*c&15]);}
            else put(char(*c));
        }
        put('"');if(pos<outCapacity)out[pos]=0;
    };
#if defined(ARDUINO_ARCH_ESP32)
    if(page==FILES)append(",\"storageInfo\":{\"flash\":%lu,\"sketch\":%lu,\"dramFree\":%lu,\"psramFree\":%lu,\"psramTotal\":%lu}",(unsigned long)ESP.getFlashChipSize(),(unsigned long)ESP.getSketchSize(),(unsigned long)heap_caps_get_free_size(MALLOC_CAP_INTERNAL|MALLOC_CAP_8BIT),(unsigned long)ESP.getFreePsram(),(unsigned long)ESP.getPsramSize());
#endif
    append(",\"notice\":");quoted(interfaceCaption(notice,english));append(",\"romStatus\":");quoted(interfaceCaption(romStatus,english));
    append(",\"cpuCore\":%u,\"audioCore\":%u",unsigned(SC_Z80_CORE),unsigned(SC_AUDIO_CORE));
    append(",\"uiLockSamples\":%lu,\"uiLockMeanUs\":%lu,\"uiLockMaxUs\":%lu,\"uiLockSlow\":%lu",(unsigned long)uiLockSamples,(unsigned long)(uiLockSamples?uiLockTotalUs/uiLockSamples:0),(unsigned long)uiLockMaxUs,(unsigned long)uiLockSlow);
    append(",\"extensionProfile\":%u,\"extensionReady\":%u",currentExtensionProfile(),aboutFor(page)&&extensionConfigReady(page));
    if(page==PROFILE_SELECT && smartProfileOpen){
        unsigned allowed=0;for(unsigned i=0;i<4;++i)if(smartProfileCompatible(smartRequest,i))allowed|=1u<<i;
        append(",\"smartProfile\":{\"general\":%u,\"runLoaded\":%u,\"current\":%u,\"selected\":%u,\"recommended\":%u,\"allowed\":%u,\"reset\":%u,\"load\":%u,\"revision\":%lu,\"name\":",smartRequest.general,smartRequest.runLoaded,currentExtensionProfile(),smartRequest.selected,smartRecommended(smartRequest),allowed,smartNeedsReset(smartRequest,smartRequest.selected),smartRequest.x>=0,(unsigned long)smartRevision);
        const auto *a=aboutFor(smartRequest.target);quoted(smartRequest.general?tr("Profils","Profiles"):a?a->name:"Extension");append(",\"notice\":");quoted(smartNotice);append("}");
    }
    append(",\"extensionExamples\":%u,\"extensionIO\":%u,\"extensionAbout\":%u",workshopCount(page),hasCardDiagnostic(page)?1u:0u,aboutFor(page)?1u:0u);
    if(page==EXT_ABOUT){
        const auto *a=aboutFor(aboutReturn);
        if(a){append(",\"about\":{\"target\":%u,\"name\":",unsigned(a->target));quoted(a->name);append(",\"source\":");quoted(a->source);append(",\"sections\":[");for(unsigned i=0;i<3;++i){if(i)append(",");quoted((english?a->en:a->fr)[i]);}append("]}");}
    }
    if(page==EXT_WORKSHOP){
        const auto *example=workshopSelected();
        append(",\"workshopIndex\":%u,\"workshopCount\":%u,\"workshopName\":",workshopIndex+1,workshopCount(workshopReturn));
        quoted(example?example->name:"");append(",\"workshopSource\":");quoted(example?example->source:"");append(",\"workshopPurpose\":");quoted(example?workshopPurpose(*example):"");append(",\"workshopProfile\":");quoted(example?workshopProfile(*example):"");append(",\"workshopTask\":");quoted(example?workshopTask(*example):"");
        append(",\"workshopNotice\":");quoted(workshopNotice);
    }
    if(page==EXT_IO_LIVE){
        takeCPU();const bool armed=machine.hw.ioBreakMode!=0;giveCPU();
        append(",\"ioPort\":%d,\"ioMode\":%u,\"ioArmed\":%u,\"ioTrace\":[",ioFilterPort,ioFilterMode,armed?1u:0u);
        bool comma=false;
        for(unsigned i=0;i<v.ioCount;++i){
            const auto &event=v.ioEvents[i];
            const unsigned direction=event.kind==AdvancedExtensions::PortRead?1u:2u;
            if((ioFilterPort>=0 && uint8_t(event.address)!=ioFilterPort)||(ioFilterMode&&ioFilterMode!=direction))continue;
            append("%s[%u,%u,%u]",comma?",":"",direction,unsigned(uint8_t(event.address)),unsigned(event.value));comma=true;
        }
        append("]");
    }
    append(",\"demoRevision\":%lu,\"personalOutput\":%u",(unsigned long)debugRevision,personalOutputReady(page));
    append(",\"extensionDebugReturn\":%u,\"matrixActiveDemo\":%u,\"relayActiveDemo\":%u",unsigned(extensionDebugReturn),legacyActiveIndex(EXT_MATRIX),legacyActiveIndex(EXT_RELAYS));
    append(",\"demoPage\":%d,\"demoAddress\":%u,\"demoLength\":%u,\"demoSource\":\"",extensionProgramReady(demoPage)?demoPage:HOME,demoAddress,extensionProgramReady(demoPage)?demoLength:0);
    for(const unsigned char *c=(const unsigned char*)demoSource;extensionProgramReady(page)&&*c;++c){
        if(*c=='"'||*c=='\\')append("\\%c",*c);
        else if(*c==10)append("\\n");
        else if(*c<32)append("\\u%04x",unsigned(*c));
        else append("%c",*c);
    }
    append("\",\"demoRAM\":[");
    static uint8_t demoRam[2048];
    // Only the active demonstration page consumes the live dump.
    unsigned count=extensionProgramReady(page)?std::min(2048u,demoLength):0;
    if(count) {
        takeCPU();
        for(unsigned i=0;i<count;++i)demoRam[i]=machine.hw.read(demoAddress+i);
        giveCPU();
    }
    for(unsigned i=0;i<count;++i)append("%s%u",i?",":"",demoRam[i]);
    append("]");
    append(",\"acia\":%d,\"aciaControl\":%u,\"aciaStatus\":%u,\"aciaRx\":%lu,\"aciaTx\":%lu,\"rtc\":%d,\"rtcWall\":%d,\"rtcRegs\":[%u,%u,%u,%u,%u,%u,%u,%u],\"restoreArmed\":%d",v.acia,v.aciaControl,v.aciaStatus,(unsigned long)v.aciaRx,(unsigned long)v.aciaTx,v.rtc,v.rtcWall,v.rtcRegs[0],v.rtcRegs[1],v.rtcRegs[2],v.rtcRegs[3],v.rtcRegs[4],v.rtcRegs[5],v.rtcRegs[6],v.rtcRegs[7],restoreArmed);append(",\"extensionNotice\":");quoted(interfaceCaption(extensionNotice,english));
    append(",\"matrixDemo\":%u,\"matrixDemoName\":\"%s\",\"matrixHint\":\"%s\",\"relayDemo\":%u,\"relayDemoName\":\"%s\",\"relayHint\":\"%s\",\"inputs\":%u,\"inputSwitches\":%u,\"inputPulses\":%u,\"pongActive\":%u,\"pongScore\":%u",
        matrixDemo,legacyDemoTitle(EXT_MATRIX,matrixDemo),interfaceCaption(matrixDemos[matrixDemo].hint,english),
        relayDemo,legacyDemoTitle(EXT_RELAYS,relayDemo),interfaceCaption(relayDemos[relayDemo].hint,english),
        v.inputs,v.inputSwitches,v.inputPulses,v.pongActive,v.pongScore);
    append(",\"breakoutActive\":%u,\"breakoutLives\":%u,\"breakoutState\":%u",v.breakoutActive,v.breakoutLives,v.breakoutState);
    char command[80];academyCommand(command,sizeof(command));
    const auto &al=activeSerialLesson(academyIndex);
    append(",\"sdRecovery\":%u",sdRecoveryState);
    append(",\"boardSkin\":%u,\"photoKind\":%d,\"english\":%u,\"pendingROM\":%d",boardSkin,extensionPhotoKind(photoReturn),english,pendingROM);
    if(page==SYSTEM_DIAGNOSTIC) {
        append(",\"lastHz\":%lu,\"lastTargetHz\":%lu,\"sliceLimit\":%lu,\"sliceMaxUs\":%lu,\"windowBusyUs\":%lu,\"windowWallUs\":%lu,\"windowSlices\":%lu",(unsigned long)v.lastHz,(unsigned long)v.lastTargetHz,(unsigned long)v.sliceLimit,(unsigned long)v.sliceMaxUs,(unsigned long)v.windowBusyUs,(unsigned long)v.windowWallUs,(unsigned long)v.windowSlices);
        append(",\"systemNext\":%u,\"systemTesting\":%u,\"systemTouch\":%u,\"systemResults\":[",systemNext,systemTesting,touchOK);
        for(unsigned i=0;i<systemTestCount;++i) {
            const auto &r=systemResults[i];
            append("%s[\"%s\",%u,%u,%u,\"%s\"]",i?",":"",systemTestName(i),r.status,r.passed,r.checks,r.detail);
        }
        append("],\"systemHardwareView\":%u,\"systemHardware\":[%u,%u,%u,%u],\"systemReportStatus\":%u,\"systemReport\":\"%s\"",systemHardwareView,systemHardware[0],systemHardware[1],systemHardware[2],systemHardware[3],systemReportStatus,systemReport);
        append(",\"touchSamples\":%u,\"touchMeanUs\":%lu,\"touchMaxUs\":%lu,\"touchPollMaxUs\":%lu",touchTiming.samples,(unsigned long)touchTiming.average(),(unsigned long)touchTiming.maximum,(unsigned long)touchTiming.maxPollGap);
        append(",\"benchmarkStatus\":%u,\"benchmarkHz\":%lu,\"benchmarkCycles\":%lu",benchmarkStatus,(unsigned long)benchmarkHz,(unsigned long)benchmarkCycles);
        append(",\"stabilityStatus\":%u,\"stabilityElapsed\":%lu,\"stabilitySamples\":%lu,\"stabilityMeanHz\":%lu,\"stabilityMinHz\":%lu,\"stabilityMaxHz\":%lu,\"stabilityPercentSamples\":%lu,\"stabilityMeanPercent\":%lu,\"stabilityMaxGap\":%lu,\"stabilityGaps100\":%lu,\"stabilityGaps1000\":%lu",stability.status,(unsigned long)stability.elapsed,(unsigned long)stability.samples,(unsigned long)stability.meanHz(),(unsigned long)stability.minHz,(unsigned long)stability.maxHz,(unsigned long)stability.percentSamples,(unsigned long)stability.meanPercent(),(unsigned long)stability.maxLoopGap,(unsigned long)stability.gaps100,(unsigned long)stability.gaps1000);
    }
    if(page==SYSTEM_DIAGNOSTIC)append(",\"stabilityPaintSamples\":%lu,\"stabilityMaxPaintUs\":%lu",(unsigned long)stability.paintSamples,(unsigned long)stability.maxPaintUs);
    if(page==SYSTEM_DIAGNOSTIC)append(",\"stabilityMemorySamples\":%lu,\"stabilityMinInternal\":%lu,\"stabilityMinPsram\":%lu",(unsigned long)stability.memorySamples,(unsigned long)(stability.memorySamples?stability.minInternal:0),(unsigned long)(stability.memorySamples?stability.minPsram:0));
    if(page==SYSTEM_DIAGNOSTIC)append(",\"stabilityPolls\":%lu,\"stabilityPollGap\":%lu,\"stabilityContacts\":%lu",(unsigned long)stability.polls,(unsigned long)stability.pollGap,(unsigned long)stability.contacts);
    if(page==CARD_DIAGNOSTIC || page==DIAGNOSTIC_BUS) {
        append(",\"diagName\":\"%s\",\"diagAvailable\":%u,\"diagInstructions\":%lu,\"diagRelay\":%u,\"diagBits\":%u,\"diagOutput\":%u,\"diagBusOK\":%u,\"diagChecks\":[",cardTestName(diagnosticCard),diagnosticReport.available,(unsigned long)diagnosticReport.instructions,diagnosticCard==CardTest::Relay,diagnosticBits,diagnosticOutput,diagnosticBusOK);
        for(unsigned i=0;i<diagnosticReport.count;++i)append("%s[\"%s\",%u]",i?",":"",diagnosticReport.checks[i].name,diagnosticReport.checks[i].passed);
        append("]");
    }
    append(",\"serialState\":");quoted(interfaceCaption(serialStateLabel(),english));append(",\"serialNotice\":");quoted(interfaceCaption(serialNotice,english));append(",\"serialAction\":");quoted(interfaceCaption(serialActionLabel(),english));append(",\"advancedFromSerial\":%d",advancedFromSerial);
    append(",\"phosphor\":%u,\"legacyIO\":%d,\"academyActive\":%d,\"academyAuto\":%d,\"academyPhase\":%u,\"academyStep\":%u,\"academyTotal\":%u",serialPhosphor,v.legacyIO,academyActive,academyAuto,academyPhase,academyStep,al.count);
    append(",\"academyTitle\":");quoted(interfaceCaption(al.title,english));
    append(",\"academyHint\":");quoted((academyPhase==2||academyPhase==3)?interfaceCaption(al.steps[academyStep].hint,english):"");
    append(",\"academyCommand\":");quoted(command);append(",\"academyNotice\":");quoted(interfaceCaption(academyNotice,english));
    append(",\"academyGroup\":%u,\"academyGroups\":[",(academyIndex%activeSerialLessonCount())/5);
    for(unsigned i=0;i<activeSerialLessonCount()/5;++i){if(i)append(",");quoted(academyGroupTitle(i));}
    append("],\"academyTitles\":[");
    for(unsigned i=0;i<5;++i){if(i)append(",");quoted(interfaceCaption(activeSerialLesson((academyIndex%activeSerialLessonCount())/5*5+i).title,english));}
    append("]");
    const auto &p=programs[programIndex];
    auto d=studioDecode(v.pc,v.dump);
    char safeContext[64];snprintf(safeContext,sizeof(safeContext),"%s",v.context);
    for(char *q=safeContext;*q;++q)if(*q=='"'||*q=='\\'||(unsigned char)*q<32)*q=' ';
    append(",\"debugContext\":\"%s\",\"debugEntry\":%u,\"debugSize\":%u,\"debugChanged\":%u,\"debugOutside\":%u,\"debugFlags\":%u",safeContext,v.contextEntry,v.contextSize,v.contextChanged,v.contextOutside,v.f);
    if(page==IRQ_LAB){
        append(",\"irq\":{\"choice\":%u,\"loaded\":%d,\"active\":%u,\"auto\":%u,\"nmi\":%u,\"vector\":%u,\"frequency\":%u,\"pending\":%u,\"initialSP\":%u,\"minSP\":%u,\"stackWarning\":%u,\"requested\":[%lu,%lu],\"accepted\":[%lu,%lu],\"coalesced\":[%lu,%lu],\"notice\":",irqChoice,irqLoadedRevision==debugRevision?irqLoaded:-1,v.irqActive,v.irqAutomatic,v.irqAutoNmi,v.irqVector,v.irqFrequency,v.irqPending,v.irqInitialSP,v.irqMinSP,v.irqStackWarning,(unsigned long)v.irqRequested[0],(unsigned long)v.irqRequested[1],(unsigned long)v.irqAccepted[0],(unsigned long)v.irqAccepted[1],(unsigned long)v.irqCoalesced[0],(unsigned long)v.irqCoalesced[1]);
        quoted(irqNotice);append(",\"task\":");quoted(english?irqExercises[irqChoice].taskEN:irqExercises[irqChoice].taskFR);
        append(",\"requires\":");quoted(irqExercises[irqChoice].neo?"SCNEO 1.0":irqExercises[irqChoice].io?"Classic Plus / ROM 1.8":"Classic / ROM 1.8");
        append(",\"choices\":[");for(unsigned j=0;j<irqExerciseCount;++j){if(j)append(",");quoted(irqName(j));}append("],\"stack\":[");for(unsigned j=0;j<sizeof(v.irqStack);++j)append("%s%u",j?",":"",v.irqStack[j]);
        append("],\"result\":%u,\"events\":[",v.irqResult);for(unsigned j=0;j<v.irqCount;++j){const auto &e=v.irqEvents[j];append("%s[%llu,%u,%u,%u,%u,%u,%u,%lu]",j?",":"",(unsigned long long)e.cycle,e.pc,e.next,e.spBefore,e.spAfter,e.kind,e.vector,(unsigned long)e.latency);}append("]}");
    }
    append(",\"loadedSourceOriginal\":%u,\"loadedPCLine\":%u,\"sourceBreakLines\":[",loadedSourceAvailable()&&loadedSourceOriginal,loadedPCLine(v.pc,v.contextChanged));
    if(loadedSourceAvailable()&&!v.contextChanged){bool comma=false;for(int address:v.bpList){if(address>=debugStart&&uint32_t(address)<uint32_t(debugStart)+debugSize&&loadedSourceMap[address-debugStart]){append("%s%u",comma?",":"",loadedSourceMap[address-debugStart]);comma=true;}}}append("]");
    append(",\"debugZero\":%u,\"bpManager\":%u,\"bpClearPending\":%u,\"breakpoints\":[",v.contextZero,bpManager,bpClearPending);
    for(int j=0;j<8;++j)append("%s%d",j?",":"",v.bpList[j]);append("]");
    append(",\"mnemonic\":\"%s\",\"programIndex\":%d,\"programName\":\"%s\",\"expected\":%u,\"resultAddr\":%u,\"fileAddress\":%u,\"fileLength\":%u,\"fileCount\":%d,\"memAddr\":%u,\"memory\":[%u,%u,%u,%u,%u,%u,%u,%u],\"listing\":[",d.text,programIndex,programTitle(programIndex),p.expected,p.result,fileAddress,fileLength,fileCount,v.memAddr,v.memory[0],v.memory[1],v.memory[2],v.memory[3],v.memory[4],v.memory[5],v.memory[6],v.memory[7]);
    unsigned offset=0;
    for(int i=0;i<4;i++){
        auto dec=studioDecode(v.pc+offset,v.dump+offset);char bytes[13]="";
        for(int j=0;j<dec.length;j++)snprintf(bytes+2*j,3,"%02X",v.dump[offset+j]);
        append("%s\"%c%04X %s %s\"",i?",":"",v.bp==(uint16_t)(v.pc+offset)?'*':' ',(uint16_t)(v.pc+offset),bytes,dec.text);offset+=dec.length;
    }
    append("],\"debugRows\":[");offset=0;
    for(int i=0;i<(page==LISTING?20:6) && offset+8<=sizeof(v.dump);++i){
        uint16_t addr=v.pc+offset;auto dec=studioDecode(addr,v.dump+offset);char bytes[19]="";
        for(int j=0;j<dec.length&&j<6;++j)snprintf(bytes+3*j,4,"%02X ",v.dump[offset+j]);
        append("%s[%u,\"%s\",\"%s\",%u]",i?",":"",addr,bytes,dec.text,viewBreakpoint(v,addr));offset+=dec.length;
    }
    append("],\"fileName\":");quoted(fileName);
    append(",\"fileSelection\":%d,\"selectedFileBytes\":%lu,\"hexFiles\":%s,\"fileSaveMode\":%s,\"fileRows\":[",fileSelection,(unsigned long)selectedFileBytes,hexFiles?"true":"false",fileSaveMode?"true":"false");
    if(page==FILES)for(int i=0;i<fileCount;++i){if(i)append(",");quoted(fileNames[i]);}
    append("],\"fileIndexRevision\":%lu,\"fileNeedsNeo\":%s,\"asmFiles\":%s,\"fileScanLimited\":%s,\"fileScanError\":%s,\"filePaths\":[",(unsigned long)fileIndexRevision,fileNeedsNeo()?"true":"false",asmFiles?"true":"false",fileScanLimited?"true":"false",fileScanError?"true":"false");
    if(page==FILES)for(int i=0;i<fileCount;++i){if(i)append(",");quoted(asmPaths[i]+sizeof("/SouthernCross/PROGRAMS/")-1);}
    append("]");
    if(page==FILES){
        append(",\"fileQuery\":");quoted(fileQuery);
        append(",\"sdConfirm\":%s,\"fileFilterEdit\":%s",fileConfirmPath[0]?"true":"false",fileFilterEdit?"true":"false");
        append(",\"fileSortName\":%s,\"fileCatalogAddress\":%u,\"fileRomImage\":%s",fileSortName?"true":"false",selectedLibraryEntry?selectedLibraryEntry->address:0,selectedLibraryEntry&&selectedLibraryEntry->category==14?"true":"false");
        append(",\"filePurpose\":");quoted(libraryPurpose(english));
        append(",\"fileRequirement\":");quoted(libraryRequirement(english));
        append(",\"relatedAsm\":%s",relatedAsmEntry()?"true":"false");
        append(",\"fileHow\":");quoted(libraryHow(english));append(",\"fileExpected\":");quoted(libraryExpected(english));
        const auto check=selectedFileCheck();append(",\"fileDetails\":%s,\"fileBlocked\":%s,\"fileAddressMismatch\":%s",fileDetails?"true":"false",check.message?"true":"false",!asmFiles&&!hexFiles&&selectedLibraryEntry&&selectedLibraryEntry->address>=0x2000&&fileAddress!=selectedLibraryEntry->address?"true":"false");append(",\"fileCompatibility\":");quoted(check.message?check.message:selectedLibraryEntry?tr("Configuration compatible","Configuration compatible"):tr("Compatibilite inconnue","Compatibility unknown"));
    }
    if(page==LISTING||page==LAB_REG||page==DEBUG||page==REGISTERS){
        append(",\"flagHelpText\":[");
        for(int i=0;i<8;++i){if(i)append(",");append("[");for(int j=0;j<3;++j){if(j)append(",");quoted(english?flagEN[i][j]:flagFR[i][j]);}append("]");}append("]");
    }
    const uint32_t sourceStamp=tftSourceStamp();
    append(",\"asmStamp\":%lu,\"asmDirty\":%s,\"asmPath\":",(unsigned long)sourceStamp,tftSourceDirty()?"true":"false");quoted(sourceSDPath);
    char diskRevision[64]="";
    if(sourceSDPath[0]&&sourceDiskKnown)snprintf(diskRevision,sizeof(diskRevision),"EXISTS:%lu:%lu",(unsigned long)sourceDiskLength,(unsigned long)sourceDiskHash);
    append(",\"asmDiskRevision\":");quoted(diskRevision);
    if(page==LAB_ASM){
        uint32_t knownStamp=0;
        const bool sameSource=webUnsigned(web.header("X-SC-ASM-Stamp").c_str(),UINT32_MAX,knownStamp)&&knownStamp==sourceStamp;
        if(sameSource)append(",\"asmSourceUnchanged\":true");
        else {
            snprintf(sourceScratch,sourceScratchCapacity,"ORG %04Xh\n%s",labAsmPC,labSource);
            append(",\"asmSource\":");quoted(sourceScratch);
        }
        append(",\"asmName\":");quoted(sourceName);
        append(",\"asmEditorReady\":%s",asmSourceScreen()?"true":"false");
    }
    append(",\"programLines\":[");offset=0;
    for(int i=0;offset<p.size;i++){
        uint8_t raw[6]={};for(unsigned j=0;j<6&&offset+j<p.size;j++)raw[j]=p.code[offset+j];auto dec=studioDecode(0x2100+offset,raw);char bytes[13]="";
        for(int j=0;j<dec.length&&offset+j<p.size;j++)snprintf(bytes+2*j,3,"%02X",p.code[offset+j]);
        append("%s\"%04X %s %s\"",i?",":"",0x2100+offset,bytes,dec.text);offset+=dec.length;
    }
    append("]");
    append(",\"profileForExample\":%u",page==PROFILE_SELECT&&profileReturn==PROGRAMS);
    if(page==PROGRAMS||page==LAB_ASM||page==FILES){
        append(",\"programView\":%u,\"programGroup\":%d,\"programRelay\":%u,\"programCategories\":[",programView,programGroup,p.relay);
        for(int i=0;i<6;++i){append("%s[",i?",":"");quoted(programCategoryTitle(i));append(",%d,%d]",categoryStart[i],categoryStart[i+1]);}
        append("],\"programTitles\":[");for(int i=0;i<programCount;++i){if(i)append(",");quoted(programTitle(i));}append("]");
    }
    const unsigned webMemoryCount=page==LAB_DUMP?webMemoryWindow:memoryWindow;
    append(",\"memFirst\":%u,\"memLast\":%u,\"memNotice\":",v.memFirst,v.memLast);quoted(memoryNotice);append(",\"memRecent\":[");
    for(unsigned i=0;i<webMemoryCount;++i)append("%s%u",i?",":"",(extended?extended->memoryRecent:v.memoryRecent)[i]);
    append("],\"memWritable\":[");for(unsigned i=0;i<webMemoryCount;++i)append("%s%u",i?",":"",(extended?extended->memoryWritable:v.memoryWritable)[i]);
    append("],\"edit\":%u,\"editValue\":%u,\"labMemory\":[",labEdit,labValue);
    const uint8_t *mem=extended?extended->memory:v.memory,*dis=v.dis;const uint16_t *regs=v.regs;
    for(unsigned i=0;i<webMemoryCount;++i)append("%s%u",i?",":"",mem[i]);
    append("],\"labRegs\":[");for(int i=0;i<14;++i)append("%s%u",i?",":"",regs[i]);
    append("],\"disLines\":[");offset=0;
    for(int i=0;i<9;++i){auto dec=studioDecode(labDisAddress+offset,dis+offset);char bytes[13]="";for(int j=0;j<dec.length;++j)snprintf(bytes+2*j,3,"%02X",dis[offset+j]);append("%s\"%04X %s %s\"",i?",":"",(uint16_t)(labDisAddress+offset),bytes,dec.text);offset+=dec.length;}
    append("],\"disDetail\":%u,\"disFromDebugger\":%u",disDetail,disFromDebugger);
    if(disDetail){
        uint8_t raw[6];takeCPU();
        for(int i=0;i<6;++i)raw[i]=machine.hw.read(disSelected+i);
        giveCPU();
        auto dec=studioDecode(disSelected,raw);
        const auto *info=labInfo(raw);
        // Escape strings from the opcode tables for JSON (including quotes and slashes).
        auto quoted=[&](const char *str){
            append("\"");
            for(const unsigned char *c=(const unsigned char*)str;*c;++c){
                if(*c=='"'||*c=='\\')append("\\%c",*c);
                else if(*c<32)append("\\u%04x",unsigned(*c));
                else append("%c",*c);
            }
            append("\"");
        };
        char detail[256];snprintf(detail,sizeof(detail),"%04X  %s",disSelected,dec.text);
        append(",\"disTitle\":");quoted(detail);
        char description[180];labInstructionExplanation(raw,description,sizeof(description));
        snprintf(detail,sizeof(detail),"%s: %s | Flags: %s | %s",tr("Cycles","Cycles"),info?info->cycles:"?",info?info->flags:"?",description);
        append(",\"disInfo\":");quoted(detail);
    }
    if (page == ADV_DEBUG) {
        char info[1100] = ""; size_t len=0;
        auto line=[&](const char *fmt, auto... args) {
            if(len<sizeof(info)-1){int n=snprintf(info+len,sizeof(info)-len,fmt,args...);if(n>0)len+=n;}
        };
        bool recording;
        takeCPU();recording=machine.trace.enabled;giveCPU();
        if(advancedTab>=4) {}
        else if(advancedFrozen) {
            for(unsigned i=0;i<inspectorRow && i<16;++i)line("%s\n",inspectorCache[i]);
        } else if(advancedHelp){if(advancedDemoPending)line("%s\n%s\n%s",tr("Charger en RAM 2100h ?","Load at RAM 2100h?"),tr("Le code, PC et points d'arret seront modifies.","Code, PC and breakpoints will change."),tr("Document ASM conserve.","ASM document preserved."));else{for(unsigned i=0;i<7;++i)line("%s\n",inspectorGuide(advancedTab,i));if(advancedDemoNotice[0])line("%s\n",advancedDemoNotice);}}
        else {
            takeCPU();
            if(advancedTab==0){line("%u/128 | %s | %s %u\n",machine.trace.count,machine.trace.enabled?tr("ACTIF","ON"):tr("ARRET","OFF"),tr("Recul","Offset"),traceOffset);
                for(unsigned i=0;i<inspectorPageSize && traceOffset+i<machine.trace.count;++i){auto e=machine.trace.latest(traceOffset+i);auto d=studioDecode(e.pc,e.bytes);if(advancedExpert)line("%04X -> %04X  %s  A:%02X F:%02X T:%lu IRQ:%u\n",e.pc,e.next,inspectorTraceInstruction(e,d.text),e.a,e.f,(unsigned long)e.ticks,e.event);else line("%04Xh  %s\n",e.pc,inspectorTraceInstruction(e,d.text));}
                if(!machine.trace.count)line("%s\n",tr("Enregistrer puis Pas a pas ou Executer","Record, then Step or Run"));}
            else if(advancedTab==1){line("SP %04Xh — %s\n",machine.cpu.sp,tr("sommet de pile","top of stack"));for(int i=0;i<8;++i){uint16_t a=machine.cpu.sp+i*2;line("%04X: %04X\n",a,machine.hw.read(a)|(uint16_t(machine.hw.read(a+1))<<8));}}
            else if(advancedTab==2){if(advancedExpert){for(int i=0;i<8;++i)line("%02X OUT %02X  RD %lu  WR %lu\n",0x80+i,machine.hw.portLast[i],(unsigned long)machine.hw.portReads[i],(unsigned long)machine.hw.portWrites[i]);}else{for(unsigned i=0;i<v.ioCount;++i){const auto &e=v.ioEvents[i];line("%s %04Xh  %02Xh  %s\n",e.kind==AdvancedExtensions::PortRead?"IN":"OUT",e.address,e.value,inspectorPortName(e.address,v));}if(!v.ioCount)line("%s\n",tr("Executer un IN ou un OUT","Execute IN or OUT"));}}
            else if(advancedExpert)line("IM %u IFF %u/%u I %02X HALT %u\nINT %u NMI %u\nEvent %u PC %04X Table %04X",machine.cpu.interrupt_mode,machine.cpu.iff1,machine.cpu.iff2,machine.cpu.i,machine.cpu.halted,machine.cpu.int_pending,machine.cpu.nmi_pending,machine.cpu.debug_event,machine.cpu.debug_from,machine.cpu.debug_table);
            else line("%s: %s | IM %u\nINT %s / NMI %s\n%s",tr("INT autorisee","INT enabled"),machine.cpu.iff1?tr("oui","yes"):tr("non","no"),machine.cpu.interrupt_mode,machine.cpu.int_pending?tr("en attente","pending"):tr("aucune","none"),machine.cpu.nmi_pending?tr("en attente","pending"):tr("aucune","none"),tr("Tester puis faire Pas a pas","Test then Step"));
            giveCPU();
        }
        append(",\"inspectTab\":%u,\"inspectFrozen\":%u,\"inspectExpert\":%u,\"inspectHelp\":%u,\"inspectRecording\":%u,\"inspectDemo\":%u,\"inspect\":\"",advancedTab,advancedFrozen,advancedExpert,advancedHelp,recording,advancedDemoPending);
        for(const unsigned char *c=(const unsigned char*)info;*c;++c){if(*c=='"'||*c=='\\')append("\\%c",*c);else if(*c<32)append("\\u%04x",unsigned(*c));else append("%c",*c);}
        append("\"");
    }
    append(",\"matrixColor\":%u,\"dualMatrix\":%u,\"matrix2\":[%u,%u,%u,%u,%u,%u,%u,%u],\"autoBackup\":%u",matrixColor,v.dualMatrix,v.matrix2[0],v.matrix2[1],v.matrix2[2],v.matrix2[3],v.matrix2[4],v.matrix2[5],v.matrix2[6],v.matrix2[7],autoBackup);
    append(",\"memZone\":%u,\"memConfirm\":%u,\"memExperiment\":%u,\"memEraseConfirm\":%u",memZone,memConfirm,memExperiment,memEraseConfirm);
    append(",\"scMemProtect\":%u",v.scMemProtect);
    append(",\"apuWaitTotal\":%lu,\"cfAborts\":%lu,\"cartBankErrors\":%lu",(unsigned long)v.apuWaitTotal,(unsigned long)v.cfAborts,(unsigned long)v.cartBankErrors);
    const auto apuTiming=ScientificExtensions::referenceTiming(v.scCommand);
    append(",\"apuCyclesMin\":%u,\"apuCyclesMax\":%u,\"apuTimed\":%u,\"apuBusy\":%lu",(v.scCount||v.apuBusy)?apuTiming.minimum:0,(v.scCount||v.apuBusy)?apuTiming.maximum:0,v.apuTimed,(unsigned long)v.apuBusy);
    append(",\"catalogPage\":%u,\"scEnabled\":%u,\"scCommand\":%u,\"scStatus\":%u,\"scCount\":%lu,\"scResult\":%u,\"scMem\":[%u,%u],\"scMemReads\":%lu,\"scMemWrites\":%lu,\"scFrames\":%lu,\"scLedError\":%u,\"scLcdOn\":%d,\"scNotice\":",catalogPage,v.scEnabled,v.scCommand,v.scStatus,(unsigned long)v.scCount,(v.scResult[1]<<8)|v.scResult[0],v.scMem[0],v.scMem[1],(unsigned long)v.scMemReads,(unsigned long)v.scMemWrites,(unsigned long)v.scFrames,v.scLedError,v.scLcdOn);quoted(scienceNotice);append(",\"scStack\":[");
    for(unsigned i=0;i<v.scDepth;++i)append("%s%u",i?",":"",v.scStack[i]);
    append("],\"scRGB\":[");for(unsigned i=0;i<8;++i)append("%s[%u,%u,%u]",i?",":"",v.scRGB[i][0],v.scRGB[i][1],v.scRGB[i][2]);
    append("],\"lcdWide\":%d,\"scChars\":[",lcdWide);for(unsigned i=0;i<80;++i)append("%s%u",i?",":"",v.scChars[i]);append("]");
    append(",\"advEnabled\":%u,\"slotsUsed\":%u,\"slots\":[",v.advEnabled,v.slotsUsed);
    for(unsigned i=0;i<6;++i)append("%s%u",i?",":"",v.slots[i]);
    append("],\"cfMounted\":%d,\"cfDirty\":%d,\"cfCommand\":%u,\"cfStatus\":%u,\"cfError\":%u,\"cfLba\":%lu,\"cfTransfer\":%u,\"cfOffset\":%u,\"cfReads\":%lu,\"cfWrites\":%lu,\"cfFirst\":%u",v.cfMounted,v.cfDirty,v.cfCommand,v.cfStatus,v.cfError,(unsigned long)v.cfLba,v.cfTransfer,v.cfOffset,(unsigned long)v.cfReads,(unsigned long)v.cfWrites,v.cfFirst);
    char media[80];cfMediaPath(media,sizeof(media));
    append(",\"cfRemaining\":%u,\"cartBanks\":%u,\"cfMedia\":",v.cfRemaining,v.cartBanks);quoted(strrchr(media,'/')+1);
    append(",\"cartMounted\":%d,\"cartBank\":%u,\"cartFirst\":%u,\"cartReads\":%lu,\"busIO\":%d,\"busCount\":%u,\"targetHz\":%lu,\"advNotice\":",v.cartMounted,v.cartBank,v.cartFirst,(unsigned long)v.cartReads,v.busIO,v.busCount,(unsigned long)v.targetHz);quoted(advNotice);append(",\"busEvents\":[");
    for(unsigned i=0;i<6 && i<v.busCount;++i){auto e=v.busEvents[i];append("%s[%u,%u,%u]",i?",":"",e.kind,e.address,e.value);}
    append("]}");
    if(pos>=outCapacity){web.send(500,"text/plain","State too large");return;}
    const uint32_t buildUs=micros()-stateStarted;
    char timing[16],sizeText[16];snprintf(timing,sizeof(timing),"%lu",(unsigned long)buildUs);snprintf(sizeText,sizeof(sizeText),"%lu",(unsigned long)pos);
    web.sendHeader("Cache-Control","no-store");web.sendHeader("X-SC-Build-Us",timing);web.sendHeader("X-SC-State-Bytes",sizeText);
    const uint32_t sendStarted=micros();web.send_P(200,"application/json",out,pos);
#if defined(ARDUINO_ARCH_ESP32)
    static uint32_t lastTiming=0;
    if(logState||millis()-lastTiming>=5000){lastTiming=millis();Serial.printf("[SC] state %lu B | build=%lu us | send=%lu us | RSSI=%d dBm\n",(unsigned long)pos,(unsigned long)buildUs,(unsigned long)(micros()-sendStarted),SC_WIFI_AP?0:WiFi.RSSI());}
#else
    (void)sendStarted;
#endif
    if(logState)stackReport("GET /state complete");
    firstState=false;lastStatePage=int(page);
}
static void webBegin() {
    if(strlen(SC_WIFI_SSID)==0 || strlen(SC_WIFI_PASSWORD)<8) {
        snprintf(networkStatus,sizeof(networkStatus),"Web : config mot de passe manquante");return;
    }
    bool ok=false;
    if(SC_WIFI_AP){WiFi.mode(WIFI_AP);ok=WiFi.softAP(SC_WIFI_SSID,SC_WIFI_PASSWORD);}
    else{WiFi.mode(WIFI_STA);WiFi.begin(SC_WIFI_SSID,SC_WIFI_PASSWORD);ok=true;}
    if(!ok){WiFi.mode(WIFI_OFF);snprintf(networkStatus,sizeof(networkStatus),"Web : connexion impossible");return;}
    String ip=(SC_WIFI_AP?WiFi.softAPIP():WiFi.localIP()).toString();snprintf(networkStatus,sizeof(networkStatus),"Web : http://%s",ip.c_str());
    if(!SC_WIFI_AP && WiFi.status()!=WL_CONNECTED)snprintf(networkStatus,sizeof(networkStatus),"Web : connexion STA en cours");
    static const char *headers[]={"X-SC-Action","Accept-Encoding","If-None-Match","X-SC-ASM-Stamp"};web.collectHeaders(headers,4);
    web.on("/",HTTP_GET,[]{
        if(!authorized())return;
        stackReport("GET / begin");
        web.sendHeader("Cache-Control","no-cache");
        web.sendHeader("Vary","Accept-Encoding");
        const bool gzip=webAcceptsGzip(web.header("Accept-Encoding").c_str());
        const char *etag=gzip?"\"sc-public-gzip\"":"\"sc-public-html\"";
        web.sendHeader("ETag",etag);
        if(web.header("If-None-Match")==etag){
            web.send(304,"text/plain","");stackReport("GET / cached");return;
        }
        if(gzip) {
            web.sendHeader("Content-Encoding","gzip");
            web.send_P(200,"text/html; charset=utf-8",reinterpret_cast<const char*>(webHTMLGzip),sizeof(webHTMLGzip));
        } else {
            web.send_P(200,"text/html; charset=utf-8",webHTML);
        }
        stackReport("GET / complete");
    });
    web.on("/photo169",HTTP_GET,[]{
        uint32_t id=0;
        if(!webUnsigned(web.arg("id").c_str(),sizeof(scWebPhotos)/sizeof(scWebPhotos[0])-1,id)){
            web.send(404,"text/plain","Photo not found");return;
        }
        web.sendHeader("Cache-Control","public, max-age=31536000, immutable");
        const auto &photo=scWebPhotos[id];
#if defined(ARDUINO_ARCH_ESP32)
        Serial.printf("[SC] photo %lu begin (%lu B)\n",(unsigned long)id,(unsigned long)photo.length);
        stackReport("photo begin");
#endif
        web.send_P(200,"image/jpeg",reinterpret_cast<const char*>(photo.data),photo.length);
        stackReport("photo complete");
    });
    web.on("/thumb173",HTTP_GET,[]{
        uint32_t id=0;
        if(!webUnsigned(web.arg("id").c_str(),sizeof(scWebThumbs)/sizeof(scWebThumbs[0])-1,id)){
            web.send(404,"text/plain","Thumbnail not found");return;
        }
        const auto &photo=scWebThumbs[id];
#if defined(ARDUINO_ARCH_ESP32)
        // Do not start a non-essential transfer if the network heap is already under pressure.
        if(heap_caps_get_free_size(MALLOC_CAP_INTERNAL|MALLOC_CAP_8BIT)<10240 ||
           heap_caps_get_largest_free_block(MALLOC_CAP_INTERNAL|MALLOC_CAP_8BIT)<4096){
            web.sendHeader("Cache-Control","no-store");web.send(503,"text/plain","Thumbnail deferred: low internal heap");return;
        }
#endif
        web.sendHeader("Cache-Control","public, max-age=31536000, immutable");
        stackReport("thumbnail begin");
        web.send_P(200,"image/jpeg",reinterpret_cast<const char*>(photo.data),photo.length);
        stackReport("thumbnail complete");
    });
    web.on("/state",HTTP_GET,webState);
    web.on("/sdlist",HTTP_GET,webSDList);
    web.on("/sdopen",HTTP_POST,webSDOpen);
    web.on("/sddownload",HTTP_POST,webSDDownload);
    web.on("/sdmanage",HTTP_POST,webSDManage);
    web.on("/irqaction",HTTP_POST,[]{
        uint32_t rev=0,choice=0,frequency=0,vector=0,nmi=0;
        if(web.header("X-SC-Action")!="1"||page!=IRQ_LAB||drawerOpen||physicalTouchHeld||guideActive||academyActive||labEdit||bpManager||!webUnsigned(web.arg("revision").c_str(),UINT32_MAX,rev)||rev!=debugRevision){web.send(409,"text/plain","Context changed / Contexte modifie");return;}
        const String action=web.arg("action");bool ok=true;
        if(action=="choose"&&webUnsigned(web.arg("choice").c_str(),irqExerciseCount-1,choice)){irqChoice=choice;irqLoadArmed=false;dirty=true;}
        else if(action=="load"&&webUnsigned(web.arg("choice").c_str(),irqExerciseCount-1,choice)&&choice==irqChoice)ok=irqLoad(choice,true);
        else if(action=="int")ok=irqManual(false);
        else if(action=="nmi")ok=irqManual(true);
        else if(action=="auto")ok=irqToggleAuto();
        else if(action=="step")irqStep();
        else if(action=="over")stepOver();
        else if(action=="run"){takeCPU();if(!machine.irq.active)machine.irq.start(machine.cpu.sp);if(!running)toggleRun();giveCPU();dirty=true;}
        else if(action=="stop"){takeCPU();if(running)toggleRun();giveCPU();dirty=true;}
        else if(action=="config"&&webUnsigned(web.arg("frequency").c_str(),1000,frequency)&&webUnsigned(web.arg("vector").c_str(),255,vector)&&webUnsigned(web.arg("nmi").c_str(),1,nmi))ok=irqConfigure(frequency,vector,nmi);
        else if(action=="input"){takeCPU();ok=machine.hw.legacyIOEnabled&&!machine.hw.aciaEnabled;if(ok)machine.hw.inputSwitches^=1;giveCPU();dirty=true;}
        else if(action=="rx"){String text=web.arg("text");takeCPU();ok=machine.hw.neoMode&&text.length()==1&&machine.serial.enqueue(text.c_str(),1);giveCPU();dirty=true;}
        else if(action=="edit")ok=openLoadedSource(true);
        else if(action=="assemble" && web.hasArg("source")&&web.hasArg("name")){
            String text=web.arg("source"),name=web.arg("name");allocateSourceEditor();
            if(!text.length()||text.length()>=labSourceCapacity-1||strlen(text.c_str())!=text.length()||!name.length()||name.length()>=sizeof(debugName)){web.send(400,"text/plain","Invalid source/name");return;}
            bool safeName=true;for(const char *p=name.c_str();*p;++p)if(!isalnum((unsigned char)*p)&&*p!='_'&&*p!='-'&&*p!='.'&&*p!=' ')safeName=false;
            if(!safeName){web.send(400,"text/plain","Invalid name");return;}
            takeCPU();uint16_t frequency=machine.irq.frequency;uint8_t vector=machine.irq.vector;bool autoNmi=machine.irq.autoNmi;giveCPU();
            ok=loadAsmSource(text.c_str(),irqNotice,sizeof(irqNotice),name.c_str());
            if(ok){takeCPU();machine.irq.start(machine.cpu.sp);machine.irq.frequency=frequency;machine.irq.vector=vector;machine.irq.autoNmi=autoNmi;giveCPU();go(IRQ_LAB);if(web.arg("run")=="1")irqRun();}
        }else {web.send(400,"text/plain","Invalid IRQ action");return;}
        web.send(ok?200:409,"text/plain",ok?"OK":irqNotice[0]?irqNotice:"IRQ action refused");
    });
    web.on("/language",HTTP_POST,[]{
        if(web.header("X-SC-Action")!="1"){web.send(403,"text/plain","Refused");return;}
        toggleLanguage();
        web.send(200,"text/plain","OK");
    });
    web.on("/navigate",HTTP_POST,[]{
        if(web.header("X-SC-Action")!="1"||!web.hasArg("dest")){web.send(403,"text/plain","Refuse");return;}
        uint32_t dest;
        if(!webUnsigned(web.arg("dest").c_str(),IRQ_LAB,dest)){web.send(400,"text/plain","Destination invalide");return;}
        if(web.hasArg("expected")) {uint32_t expected;
            if(!webUnsigned(web.arg("expected").c_str(),IRQ_LAB,expected)||expected!=uint32_t(page)) {web.send(409,"text/plain","Page changed");return;}
            uint32_t leave=0;
            if(web.hasArg("leave")&&!webUnsigned(web.arg("leave").c_str(),3,leave)){web.send(400,"text/plain","Invalid confirmation");return;}
            if(dest!=uint32_t(page) && (((guideActive||academyActive)&&!(leave&1))||(labEdit&&!(leave&2)))){web.send(409,"text/plain","Confirm leaving current lesson/edit");return;}
        }
        if(dest!=PROFILE_SELECT&&dest!=HELP&&dest!=COLORS&&dest!=DEBUG&&dest!=REGISTERS&&dest!=EXTENSIONS&&dest!=SOURCES&&dest!=HOME&&dest!=STUDIO_MENU&&dest!=ROMS&&dest!=ROM_COMPARE&&dest!=LAB_ASM&&dest!=SERIAL_MONITOR&&dest!=EXT_HUB&&dest!=LEARN&&dest!=FILES&&dest!=SETTINGS&&dest!=LAB_DUMP&&dest!=LAB_DIS&&dest!=LISTING&&dest!=LAB_REG&&dest!=SYSTEM_DIAGNOSTIC&&dest!=IRQ_LAB&&dest!=ADV_DEBUG&&dest!=PROGRAMS&&dest!=KEYBOARD&&dest!=SERIAL_ACADEMY&&dest!=SERIAL_REFERENCE){web.send(400,"text/plain","Destination invalide");return;}
#if defined(ARDUINO_ARCH_ESP32)
        Serial.printf("[SC] navigate %u -> %lu begin\n",unsigned(page),(unsigned long)dest);
#endif
        if(dest==PROFILE_SELECT){if(page!=PROFILE_SELECT)openHardwareSetup();}else go(static_cast<Page>(dest));
        stackReport("navigate complete");web.send(200,"text/plain","OK");
    });
    // Explicit, revision-checked source retrieval; no large source in polling JSON.
    web.on("/sourceview",HTTP_POST,[]{
        uint32_t expected,revision;
        if(web.header("X-SC-Action")!="1"||(!returnWorkspace(page)&&page!=LISTING)||guideActive||academyActive||labEdit||bpManager||drawerOpen||legacyPicker||
            !webUnsigned(web.arg("page").c_str(),IRQ_LAB,expected)||expected!=unsigned(page)||!webUnsigned(web.arg("revision").c_str(),UINT32_MAX,revision)||revision!=debugRevision){web.send(409,"text/plain","Context changed");return;}
        if(!ensureLoadedSource()){web.send(409,"text/plain",tr("Source non disponible / RAM modifiee","Source unavailable / RAM changed"));return;}
        web.send(200,"text/plain",loadedSourceText.get());
    });
    web.on("/studyaction",HTTP_POST,[]{
        uint32_t expected,revision,line;
        if(web.header("X-SC-Action")!="1"||(!returnWorkspace(page)&&page!=LISTING)||guideActive||academyActive||labEdit||bpManager||drawerOpen||legacyPicker||
            !webUnsigned(web.arg("page").c_str(),IRQ_LAB,expected)||expected!=unsigned(page)||!webUnsigned(web.arg("revision").c_str(),UINT32_MAX,revision)||revision!=debugRevision||!loadedSourceAvailable()){web.send(409,"text/plain","Context changed");return;}
        String action=web.arg("action");bool ok=false;
        if(action=="bp"&&webUnsigned(web.arg("line").c_str(),65535,line))ok=sourceBreakpoint(line);
        else if(action=="step"||action=="stop"){takeCPU();if(running)toggleRun();if(action=="step")ok=debugStepLocked();else ok=true;giveCPU();dirty=true;}
        else if(action=="run"){if(running)ok=true;else if(extensionWorkbench(page))ok=extensionRunCurrent(page);else {takeCPU();if(!running)toggleRun();giveCPU();dirty=true;ok=true;}}
        web.send(ok?200:409,"text/plain",ok?"OK":tr("STOP / ligne executable / RAM identique requis","STOP / executable line / matching RAM required"));
    });
    web.on("/extensionaction",HTTP_POST,[]{
        if(!authorized())return;
        uint32_t expected,revision,selected,origin,run;
        if(web.header("X-SC-Action")!="1" || !webUnsigned(web.arg("page").c_str(),IRQ_LAB,expected) ||
            !webUnsigned(web.arg("revision").c_str(),UINT32_MAX,revision) || !webUnsigned(web.arg("origin").c_str(),IRQ_LAB,origin) ||
            !webUnsigned(web.arg("run").c_str(),1,run) || !webUnsigned(web.arg("selected").c_str(),9,selected)){
            web.send(400,"text/plain","Invalid extension action");return;
        }
        if(expected!=unsigned(page)||revision!=debugRevision||origin!=unsigned(extensionDebugReturn)||run!=unsigned(running)||legacyPicker||extensionInputOpen||drawerOpen||labEdit||bpManager||guideActive||academyActive||
            (page==EXT_MATRIX&&selected!=matrixDemo)||(page==EXT_RELAYS&&selected!=relayDemo)){
            web.send(409,"text/plain","Extension / program changed");return;
        }
        const String action=web.arg("action");bool ok=false;
        if(action=="back" || action=="returnrun")ok=returnToExtension(action=="returnrun");
        else if(action=="source")ok=openLoadedSource(true);
        else if(extensionWorkbench(page)){
            if(action=="debug"){go(LISTING);ok=true;}
            else if(action=="load")ok=extensionLoadSelected(true);
            else if(action=="stop" && running){takeCPU();if(running)toggleRun();giveCPU();dirty=true;ok=true;}
            else if(action=="run" && !running)ok=extensionRunCurrent(page);
            else if(action=="dual" && page==EXT_MATRIX){smartEnsure(page,!machine.hw.dualMatrix,-1,-1);ok=true;}
            else if((page==EXT_ALED||page==EXT_LCD) && !strncmp(action.c_str(),"key",3)){
                uint32_t key;if(webUnsigned(action.c_str()+3,15,key)&&pendingKey<0){pendingKey=int(key);fingerOnKey=false;ok=true;}
            }
        }
        web.send(ok||smartProfileOpen?200:409,"text/plain",ok?"OK":smartNotice[0]?smartNotice:"Action unavailable");
    });
    web.on("/extensiontool",HTTP_POST,[]{
        uint32_t expected;
        if(web.header("X-SC-Action")!="1" || !web.hasArg("page") || !web.hasArg("tool")){
            web.send(403,"text/plain","Refused");return;
        }
        if(!webUnsigned(web.arg("page").c_str(),IRQ_LAB,expected) || expected!=uint32_t(page)){
            web.send(409,"text/plain","Page changed");return;
        }
        if(!(web.arg("tool")!="examples") && workshopCount(page))openHardwareWorkshop();
        else if(!(web.arg("tool")!="io") && hasCardDiagnostic(page))openLiveIO();
        else if(!(web.arg("tool")!="about") && aboutFor(page))openExtensionAbout(page);
        else if(!(web.arg("tool")!="profile") && aboutFor(page))openSmartProfile(page);
        else {web.send(400,"text/plain","Unavailable tool");return;}
        web.send(200,"text/plain","OK");
    });
    web.on("/sdinspect",HTTP_POST,[]{
        if(!sdWebGuard())return;
        if(page!=FILES||fileFilterEdit||fileDetails||drawerOpen||physicalTouchHeld||guideActive||academyActive){web.send(409,"text/plain","File context changed");return;}
        const String path=web.arg("path");const char *p=path.c_str();
        if(!managedProgramPath(p)){web.send(400,"text/plain","Invalid program path");return;}
        const char *ext=strrchr(p,'.');
        if(strcasecmp(ext,".bin")&&strcasecmp(ext,".hex")){web.send(400,"text/plain","BIN / HEX only");return;}
        fileQuery[0]=0;chooseFileFormat(!strcasecmp(ext,".hex")?1:0);
        for(int i=0;i<fileCount;++i){
            if(strcmp(asmPaths[i],p))continue;
            selectIndexedFile(i);fileTechnical=false;fileDetails=true;dirty=true;
            web.send(200,"text/plain","OK");return;
        }
        web.send(409,"text/plain",tr("Fichier hors index ou disparu","File outside index or missing"));
    });
    web.on("/sdtool",HTTP_POST,[]{
        if(web.header("X-SC-Action")!="1"||page!=FILES||fileFilterEdit||fileDetails){web.send(403,"text/plain","Refuse");return;}
        uint32_t revision,index;
        if(!webUnsigned(web.arg("revision").c_str(),UINT32_MAX,revision)||revision!=fileIndexRevision||!webUnsigned(web.arg("index").c_str(),UINT32_MAX,index)||index!=uint32_t(fileSelection)){web.send(409,"text/plain","Fichier modifie / File changed");return;}
        const String tool=web.arg("tool");
        if(!(tool!="info")&&fileSelection>=0)sdMenuAction(-40);
        else if(!(tool!="refresh"))sdMenuAction(-42);
        else if(!(tool!="save")&&sdOK)sdMenuAction(-43);
        else if(!(tool!="address")&&!asmFiles&&!hexFiles)sdMenuAction(-44);
        else if(!(tool!="examples"))sdMenuAction(-45);
        else if(!(tool!="editor"))sdMenuAction(-46);
        else {web.send(400,"text/plain","Unavailable tool");return;}
        web.send(200,"text/plain","OK");
    });
    web.on("/sdprepare",HTTP_POST,[]{
        if(web.header("X-SC-Action")!="1"||page!=FILES||!fileDetails||fileSelection<0){web.send(403,"text/plain","Refuse");return;}
        uint32_t revision,index,back;
        if(!webUnsigned(web.arg("revision").c_str(),UINT32_MAX,revision)||revision!=fileIndexRevision||!webUnsigned(web.arg("index").c_str(),UINT32_MAX,index)||index!=uint32_t(fileSelection)||!webUnsigned(web.arg("back").c_str(),2,back)){web.send(409,"text/plain","Fichier modifie / File changed");return;}
        if(back==2){if(!selectRelatedAsm()){web.send(409,"text/plain",notice);return;}}else if(back){fileDetails=false;dirty=true;}else fileDetailAction();
        web.send(200,"text/plain","OK");
    });
    web.on("/sdaddress",HTTP_POST,[]{
        if(web.header("X-SC-Action")!="1"||page!=FILES||asmFiles||hexFiles||fileFilterEdit||fileDetails||fileSelection<0){web.send(403,"text/plain","Refuse");return;}
        uint32_t revision,index;
        if(!web.hasArg("revision")||!web.hasArg("index")||!webUnsigned(web.arg("revision").c_str(),UINT32_MAX,revision)||revision!=fileIndexRevision||!webUnsigned(web.arg("index").c_str(),UINT32_MAX,index)||index!=uint32_t(fileSelection)){web.send(409,"text/plain","Fichier modifie / File changed");return;}
        identifyLibraryFile();
        if(!selectedLibraryEntry||selectedLibraryEntry->address<0x2000||selectedLibraryEntry->address>=userRAMEnd()){web.send(400,"text/plain","Adresse non verifiee / Address not verified");return;}
        fileAddress=selectedLibraryEntry->address;dirty=true;web.send(200,"text/plain","OK");
    });
    web.on("/sdfilter",HTTP_POST,[]{
        if(web.header("X-SC-Action")!="1"||page!=FILES||fileFilterEdit||fileDetails||!web.hasArg("query")||!web.hasArg("sort")){web.send(403,"text/plain","Refuse");return;}
        uint32_t revision,sort;
        if(!web.hasArg("revision")||!webUnsigned(web.arg("revision").c_str(),UINT32_MAX,revision)||revision!=fileIndexRevision){web.send(409,"text/plain","Index modifie / Index changed");return;}
        String query=web.arg("query");
        if(strlen(query.c_str())>28||!webUnsigned(web.arg("sort").c_str(),1,sort)){web.send(400,"text/plain","Filtre invalide / Invalid filter");return;}
        for(const unsigned char *c=(const unsigned char*)query.c_str();*c;++c)if(*c<32||*c>126){web.send(400,"text/plain","ASCII only");return;}
        snprintf(fileQuery,sizeof(fileQuery),"%s",query.c_str());fileSortName=sort!=0;scanFiles();if(fileSelection<0&&fileCount)selectIndexedFile(0);dirty=true;web.send(200,"text/plain","OK");
    });
    web.on("/asmtemplates",HTTP_GET,[]{
        if(!authorized())return;
        if(page!=LAB_ASM){web.send(409,"text/plain","ASM context changed");return;}
        const String input=web.arg("mnemonic");
        const char *raw=input.c_str();size_t len=strlen(raw);
        if(!len||len>10){web.send(400,"text/plain","Invalid mnemonic");return;}
        char mnemonic[16];for(size_t i=0;i<len;++i){if(!isalpha((unsigned char)raw[i])){web.send(400,"text/plain","Invalid mnemonic");return;}mnemonic[i]=toupper((unsigned char)raw[i]);}mnemonic[len]=0;
        const bool detail=!(web.arg("detail")!="1");
        constexpr size_t capacity=32768;
        auto storage=makeScratch<char>(capacity);
        if(!storage){web.send(503,"text/plain","Memory unavailable");return;}
        char *result=storage.get();result[0]=0;size_t used=0;
        const unsigned count=cacheAsmTemplates(mnemonic);
        for(unsigned i=0;i<count;++i) {
            char line[64];
            expandAsmTemplate(asmCachedPattern(i),line,sizeof(line));
            const auto &info=asmCachedInfo(i);
            const int wrote=detail?snprintf(result+used,capacity-used,"%s\t%s\t%s\t%s\t%s\n",line,info.cycles,info.flags,info.fr,info.en):snprintf(result+used,capacity-used,"%s\n",line);
            if(wrote<0||size_t(wrote)>=capacity-used){web.send(507,"text/plain","Template list too large");return;}
            used+=size_t(wrote);
        }
        web.send(200,"text/plain; charset=utf-8",result);
    });
    web.on("/asmexample",HTTP_GET,[]{
        uint32_t i;
        if((page!=LAB_ASM&&page!=FILES)||!webUnsigned(web.arg("index").c_str(),programCount-1,i)){web.send(400,"text/plain","Invalid example context / selection");return;}
        static char exampleText[2048];
        const auto &p=programs[i];
        const int n=snprintf(exampleText,sizeof(exampleText),"ORG 2100h\n");
        if(!reconstructSource(p.code,p.size,0x2100,exampleText+n,sizeof(exampleText)-n)){web.send(500,"text/plain","Example too large");return;}
        web.send(200,"text/plain",exampleText);
    });
    web.on("/asmtransfer",HTTP_POST,[]{
        if(web.header("X-SC-Action")!="1"||page!=LAB_ASM||asmNewPending||labEdit||guideActive||labAsmLine[0]||labSourceFiles||labSourcePreview||labLineMenu||!labSourceView||!web.hasArg("base")||!web.hasArg("baseName")||!web.hasArg("source")){web.send(403,"text/plain","Terminer edition TFT / Finish TFT editing");return;}
        allocateSourceEditor();
        String base=web.arg("base"),baseName=web.arg("baseName"),draft=web.arg("source");
        snprintf(sourceScratch,sourceScratchCapacity,"ORG %04Xh\n%s",labAsmPC,labSource);
        if(strcmp(base.c_str(),sourceScratch)||strcmp(baseName.c_str(),sourceName)){web.send(409,"text/plain","Source TFT modifiee / TFT source changed");return;}
        size_t n=strlen(draft.c_str());
        if(n>=sourceScratchCapacity){web.send(400,"text/plain","Source trop longue / Source too long");return;}
        memcpy(sourceScratch,draft.c_str(),n+1);
        char name[64];String proposed=web.arg("name");
        bool named=proposed.length()&&proposed.length()<sizeof(name);
        for(const char *c=proposed.c_str();named&&*c;++c)if(!isalnum((unsigned char)*c)&&*c!='_'&&*c!='-'&&*c!='.'&&*c!=' ')named=false;
        snprintf(name,sizeof(name),"%s",named?proposed.c_str():sourceName[0]?sourceName:"WEB.ASM");
        char priorPath[112];snprintf(priorPath,sizeof(priorPath),"%s",sourceSDPath);
        const bool sameDocument=priorPath[0]&&!strcasecmp(sourceName,name);
        if(!importEditableSource(sourceScratch,n,name)){web.send(400,"text/plain",sourceImportError);return;}
        if(sameDocument)snprintf(sourceSDPath,sizeof(sourceSDPath),"%s",priorPath);
        labSourceEditing=labSourceInsert=labSourceDelete=-1;labSelected=-1;labSourcePreview=false;labAsmPreview=false;
        labStatus(tr("Brouillon Web recu - RAM intacte","Web draft received - RAM unchanged"));dirty=true;
        web.send(200,"text/plain","Source TFT mise a jour / TFT source updated");
    });
    web.on("/sdselect",HTTP_POST,[]{
        if(web.header("X-SC-Action")!="1"||!web.hasArg("index")||page!=FILES||fileFilterEdit||fileDetails){web.send(403,"text/plain","Refuse");return;}
        uint32_t n;
        if(fileCount<=0||!webUnsigned(web.arg("index").c_str(),unsigned(fileCount-1),n)){web.send(400,"text/plain","Fichier invalide");return;}
        uint32_t revision;
        if(!web.hasArg("revision")||!webUnsigned(web.arg("revision").c_str(),UINT32_MAX,revision)||revision!=fileIndexRevision){web.send(409,"text/plain","Liste modifiee : actualiser / File list changed: refresh");return;}
        selectIndexedFile(int(n));notice[0]=0;dirty=true;web.send(200,"text/plain","OK");
    });
    web.on("/lesson",HTTP_POST,[]{
        if(web.header("X-SC-Action")!="1"||!web.hasArg("index")||(page!=LEARN&&page!=GUIDE)){web.send(403,"text/plain","Refuse");return;}
        uint32_t n;
        if(lessonCount<=0||!webUnsigned(web.arg("index").c_str(),unsigned(lessonCount-1),n)){web.send(400,"text/plain","Exercice invalide");return;}
        startGuide(int(n));web.send(200,"text/plain","OK");
    });
    web.on("/academygroup",HTTP_POST,[]{
        if(web.header("X-SC-Action")!="1"||page!=SERIAL_ACADEMY||academyActive){web.send(409,"text/plain","Academy context changed");return;}
        uint32_t group,expected;
        if(!webUnsigned(web.arg("group").c_str(),activeSerialLessonCount()/5-1,group)||!webUnsigned(web.arg("expected").c_str(),activeSerialLessonCount()/5-1,expected)||expected!=(academyIndex%activeSerialLessonCount())/5){web.send(409,"text/plain","Academy group changed");return;}
        academyIndex=group*5;academyCategoryView=false;dirty=true;web.send(200,"text/plain","OK");
    });
    web.on("/demoselect",HTTP_POST,[]{
        if(web.header("X-SC-Action")!="1"||!web.hasArg("page")||(page!=EXT_MATRIX&&page!=EXT_RELAYS)||guideActive|| (page==EXT_MATRIX && machine.hw.dualMatrix)){web.send(403,"text/plain","Commande refusee");return;}
        uint32_t expectedPage,index;
        if(!webUnsigned(web.arg("page").c_str(),IRQ_LAB,expectedPage)||expectedPage!=uint32_t(page)){web.send(409,"text/plain","Context changed");return;}
        if(web.hasArg("revision")||web.hasArg("selected")){
            uint32_t rev,selected;
            if(!webUnsigned(web.arg("revision").c_str(),UINT32_MAX,rev)||rev!=debugRevision||!webUnsigned(web.arg("selected").c_str(),legacyDemoCount(page)-1,selected)||selected!=(page==EXT_MATRIX?matrixDemo:relayDemo)){web.send(409,"text/plain","Demo selection changed");return;}
        }
        unsigned count=legacyDemoCount(page);
        if(!count||!webUnsigned(web.arg("index").c_str(),count-1,index)){web.send(400,"text/plain","Demo invalide");return;}
        selectLegacyPreview(index);
        web.send(200,"text/plain","Selection only; RAM unchanged");
    });
    web.on("/demolab",HTTP_POST,[]{
        if(web.header("X-SC-Action")!="1"||!web.hasArg("page")||!web.hasArg("revision")||!demoSource[0]||guideActive){web.send(403,"text/plain","Demo non active");return;}
        uint32_t revision,expectedPage;
        if(!webUnsigned(web.arg("revision").c_str(),UINT32_MAX,revision)||!webUnsigned(web.arg("page").c_str(),IRQ_LAB,expectedPage)||expectedPage!=uint32_t(page)){web.send(409,"text/plain","Contexte modifie / context changed");return;}
        takeCPU();bool current=demoCommandCurrent(page,uint32_t(revision));giveCPU();
        if(!current){web.send(409,"text/plain","Demo modifiee / changed: refresh");return;}
        String action=web.arg("action");
        if(!strcmp(action.c_str(),"assemble")){
            String text=web.arg("source");
            if(strlen(text.c_str())>=sizeof(demoSource)){web.send(400,"text/plain","Source trop longue");return;}
            auto &source=sourceScratch;char msg[140];
            snprintf(source,sourceScratchCapacity,"ORG %04Xh\n%s",demoAddress,text.c_str());
            Page previous=page;
            char demoName[sizeof(debugName)];
            takeCPU();snprintf(demoName,sizeof(demoName),"%s",debugName);giveCPU();
            if(!loadAsmSource(source,msg,sizeof(msg),demoName)){web.send(400,"text/plain",msg);return;}
            strcpy(demoSource,text.c_str());demoAddress=fileAddress;demoLength=fileLength;demoPage=previous;demoGeneration=machineResetGeneration;
            if(previous==EXT_MATRIX||previous==EXT_RELAYS){legacyLoadedCode=nullptr;legacyLoadedGeneration=machineResetGeneration;}
            go(previous);
            web.send(200,"text/plain",msg);return;
        }
        const bool ok=executeDemoCommand(page,uint32_t(revision),action.c_str());
        web.send(ok?200:409,"text/plain",ok?"OK":"Demo / action invalide");
    });
    web.on("/asmsave",HTTP_POST,[]{
        if(!authorized())return;
        if(web.header("X-SC-Action")!="1"||(page!=LAB_ASM&&page!=IRQ_LAB)||guideActive||!web.hasArg("source")||!web.hasArg("name")){web.send(403,"text/plain","Context changed / Contexte modifie");return;}
        String name=web.arg("name"),text=web.arg("source");
        const size_t n=strlen(text.c_str());
        takeCPU();bool transfer=machine.hw.advanced.transfer;giveCPU();
        if(!sdOK||transfer){web.send(409,"text/plain",tr("SD indisponible ou transfert CF actif","SD unavailable or CF transfer active"));return;}
        allocateSourceEditor();
        if(!n||n>=labSourceCapacity-1||n!=text.length()||name.length()>63){web.send(400,"text/plain",tr("Nom ou source invalide","Invalid name or source"));return;}
        char path[112];String requested=web.arg("path");
        int plen=web.hasArg("path")?snprintf(path,sizeof(path),"%s",requested.c_str()):snprintf(path,sizeof(path),"/SouthernCross/PROGRAMS/%s",name.c_str());
        const char *suffix=strrchr(path,'.');
        if(plen<=0||plen>=int(sizeof(path))||!managedProgramPath(path)||!suffix||strcasecmp(suffix,".asm")||strcmp(strrchr(path,'/')+1,name.c_str()) ){web.send(400,"text/plain",tr("Nom ou chemin ASM invalide","Invalid ASM name or path"));return;}
        if(protectedProgram(path)){web.send(403,"text/plain",tr("Exemple protege : enregistrer sous un autre nom","Protected example: save under another name"));return;}
        if(sdTransactionPending()){web.send(409,"text/plain",tr("Journal SD a recuperer","Recover SD journal"));return;}
        if(web.hasArg("path")&&!sdWebParent(path)){web.send(400,"text/plain",tr("Dossier absent","Folder not found"));return;}
        uint32_t syncStamp=0;
        const bool syncRequested=web.hasArg("syncStamp");
        const bool sameLinkedFile=sourceSDPath[0]&&!strcasecmp(sourceSDPath,path);
        const bool maySync=syncRequested&&page==LAB_ASM&&asmSourceScreen()&&!running&&!labAsmLine[0]&&
            !strcmp(sourceSDPath,web.arg("syncFrom").c_str())&&sourceSDPath[0]&&
            webUnsigned(web.arg("syncStamp").c_str(),UINT32_MAX,syncStamp)&&syncStamp==tftSourceStamp();
        // A linked document must still have the raw revision it was opened with.
        // Unlike the replace confirmation, this is checked before any write.
        if(web.hasArg("fileBase")){
            uint32_t len=0,hash=0;char current[64]="";
            if(digestSDFile(path,len,hash))snprintf(current,sizeof(current),"EXISTS:%lu:%lu",(unsigned long)len,(unsigned long)hash);
            if(!current[0]||web.arg("fileBase")!=current){web.send(409,"text/plain",tr("Fichier SD modifie ou absent : rouvrir ou enregistrer sous","SD file changed or missing: reopen or save as"));return;}
        }
        auto finishSaved=[&](const char *message){
            const uint32_t newHash=sdHash(reinterpret_cast<const uint8_t*>(text.c_str()),n);
            char revision[64];snprintf(revision,sizeof(revision),"EXISTS:%lu:%lu",(unsigned long)n,(unsigned long)newHash);
            web.sendHeader("X-SC-SD-Revision",revision);
            if(maySync&&openWorkshopSource(path)){
                labSourceView=true;dirty=true;
                labStatus(tr("Source SD mise a jour - RAM intacte","SD source updated - RAM unchanged"));
                char stampText[16];snprintf(stampText,sizeof(stampText),"%lu",(unsigned long)tftSourceStamp());
                web.sendHeader("X-SC-Saved-TFT",stampText);
                web.send(200,"text/plain",tr("Enregistre sur SD et synchronise TFT - RAM intacte","Saved on SD and TFT synchronized - RAM unchanged"));return;
            }
            // Do not silently overwrite an unrelated/changed TFT draft. If the
            // saved disk file is its backing file, the old TFT text is no longer clean.
            if(sameLinkedFile)sourceSDOrigin=0;
            if(page==LAB_ASM&&asmSourceScreen()){
                snprintf(sourceScratch,sourceScratchCapacity,"ORG %04Xh\n%s",labAsmPC,labSource);
                if(!strcmp(text.c_str(),sourceScratch)&&!strcasecmp(name.c_str(),sourceName)){
                    snprintf(sourceSDPath,sizeof(sourceSDPath),"%s",path);
                    sourceSDHash=sdHash(reinterpret_cast<const uint8_t*>(labSource),strlen(labSource));sourceSDOrigin=labAsmPC;recordSourceDisk(n,newHash);
                }
            }
            web.send(200,"text/plain",syncRequested||sameLinkedFile?tr("Enregistre sur SD ; TFT non synchronise (rouvrir le fichier)","Saved on SD; TFT not synchronized (reopen file)"):message);
        };
        if(SD_MMC.exists(path)){
            uint32_t len,hash;
            if(!digestSDFile(path,len,hash)){web.send(409,"text/plain",tr("Lecture du fichier existant impossible","Cannot read existing file"));return;}
            char token[64];snprintf(token,sizeof(token),"EXISTS:%lu:%lu",(unsigned long)len,(unsigned long)hash);
            if(web.arg("replace")!=token){web.send(409,"text/plain",token);return;}
            if(!replaceVerifiedAsm(path,reinterpret_cast<const uint8_t*>(text.c_str()),n,len,hash)){web.send(500,"text/plain",tr("Echec : verifier .bak / .tmp sur SD","Failed: check SD .bak / .tmp"));return;}
            finishSaved(tr("Source remplacee et verifiee - RAM intacte","Source replaced and verified - RAM unchanged"));return;
        }
        if(!newSDPathAvailable(path)){web.send(409,"text/plain",tr("Recuperer .bak/.tmp avant sauvegarde","Recover .bak/.tmp before saving"));return;}
        SD_MMC.mkdir("/SouthernCross");SD_MMC.mkdir("/SouthernCross/PROGRAMS");
        if(!saveNewVerifiedSD(path,reinterpret_cast<const uint8_t*>(text.c_str()),n)){web.send(500,"text/plain",tr("Echec sauvegarde SD","SD save failed"));return;}
        finishSaved(tr("Source ASM enregistree sur SD - RAM intacte","ASM source saved on SD - RAM unchanged"));
    });
    web.on("/assemble",HTTP_POST,[]{
        if(!authorized())return;
        if(web.header("X-SC-Action")!="1"||!web.hasArg("source")||page!=LAB_ASM||!asmSourceScreen()||guideActive){web.send(403,"text/plain","Terminer edition TFT / Finish TFT editing");return;}
        String action=web.arg("action");
        if(action.length()&&action!="debug"&&action!="run"&&action!="keypad"&&action!="extension"){web.send(400,"text/plain","Invalid assembly action");return;}
        if(action=="extension" && !returnWorkspace(extensionDebugReturn)){web.send(409,"text/plain","No extension context");return;}
        String source=web.arg("source");
        char msg[140];
        allocateSourceEditor();
        if(strlen(source.c_str())>=labSourceCapacity-1||strlen(source.c_str())!=source.length()){web.send(400,"text/plain",tr("Source trop longue pour editeur commun","Source too long for shared editor"));return;}
        // loadAsmSource validates before stopping or changing the CPU.
        snprintf(sourceScratch,sourceScratchCapacity,"ORG %04Xh\n%s",labAsmPC,labSource);
        if(web.hasArg("base") && (!web.hasArg("baseName") || strcmp(web.arg("base").c_str(),sourceScratch) || strcmp(web.arg("baseName").c_str(),sourceName))){web.send(409,"text/plain","Source TFT modifiee / TFT source changed");return;}
        bool sameSource=strcmp(source.c_str(),sourceScratch)==0;
        if(sameSource){
            const auto *entry=trustedAsmEntry(source.c_str());
            if(entry){
                takeCPU();const auto check=libraryCheck(entry);giveCPU();
                if(check.message && check.target!=ROMS && check.target!=SERIAL_MONITOR){
                    if(!labAssemble(source.c_str(),labObject)||!labObject.length){web.send(400,"text/plain","ASM invalide / Invalid ASM");return;}
                    labSourcePreview=true;labObjectScroll=0;
                    if(!prepareCatalogProgram(entry,80,220)){web.send(409,"text/plain",tr("Verifier le profil propose","Review proposed profile"));return;}
                    labSourcePreview=false;
                }
            }
        }
        // Imported file names are display metadata only, never paths.
        String imported=web.arg("name");const char *name=imported.c_str();
        bool safeName=*name && strlen(name)<sizeof(debugName);
        for(const char *c=name;safeName&&*c;++c)if(!isalnum((unsigned char)*c)&&*c!='_'&&*c!='-'&&*c!='.'&&*c!=' ')safeName=false;
        const uint16_t editorOrigin=labAsmPC;
        const bool preserveEditorOrigin=!sameSource&&labSource[0];
        bool ok=loadAsmSource(source.c_str(),msg,sizeof(msg),safeName?name:sameSource&&sourceName[0]?sourceName:nullptr);
        if(preserveEditorOrigin)labAsmPC=editorOrigin;
        if(ok && (action=="run"||action=="keypad")){
            if(action=="keypad")go(KEYBOARD);
            takeCPU();if(!running)toggleRun();giveCPU();dirty=true;
        }
        if(ok && action=="extension" && !returnToExtension(true))snprintf(msg,sizeof(msg),"%s",tr("Programme charge, configurer extension avant RUN","Program loaded; configure extension before RUN"));
        web.send(ok?200:400,"text/plain",msg);
    });
    web.on("/programoutput",HTTP_POST,[]{
        if(!authorized())return;
        uint32_t target,rev;
        if(web.header("X-SC-Action")!="1"||page!=LISTING||labEdit||bpManager||guideActive||academyActive){web.send(403,"text/plain","Refused");return;}
        if(!webUnsigned(web.arg("target").c_str(),EXT_RELAYS,target)||(target!=EXT_MATRIX&&target!=EXT_RELAYS)||!webUnsigned(web.arg("revision").c_str(),UINT32_MAX,rev)||rev!=debugRevision){web.send(409,"text/plain","Program changed / invalid output");return;}
        if(!runLoadedOutput(static_cast<Page>(target))){web.send(409,"text/plain",smartNotice);return;}
        web.send(200,"text/plain","OK");
    });
    web.on("/bp",HTTP_POST,[]{
        if(!authorized())return;
        if(web.header("X-SC-Action")!="1"||!web.hasArg("address")||page!=LISTING||labEdit){web.send(403,"text/plain","Commande refusee");return;}
        uint32_t a;
        if(!webUnsigned(web.arg("address").c_str(),65535,a)){web.send(400,"text/plain","Adresse invalide");return;}
        takeCPU();bool ok=!running&&toggleBreakpoint(uint16_t(a));giveCPU();dirty=true;
        web.send(ok?200:409,"text/plain",ok?"OK":"STOP requis ou 8 points utilises");
    });
    web.on("/serial",HTTP_GET,[]{
        if(!authorized())return;
        static char log[TerminalBuffer::Rows*(TerminalBuffer::Cols+1)+1];
        terminal.text(log,sizeof(log));web.sendHeader("Cache-Control","no-store");web.send(200,"text/plain",log);
    });
    web.on("/serial",HTTP_POST,[]{
        if(!authorized())return;
        if(web.header("X-SC-Action")!="1"||page!=SERIAL_MONITOR||!web.hasArg("mode")||!web.hasArg("data")){web.send(403,"text/plain","Refuse");return;}
        String data=web.arg("data"), mode=web.arg("mode");bool ok=false;
        size_t n=strlen(data.c_str());
        if(!(mode!="demo") && !(data!="mandelbrot"))ok=startMandelbrot();
        else if(!(mode!="hex")){if(n<=8192)ok=sendSerialHex(data.c_str());}
        else if(!(mode!="text") && n<128){char raw[129];memcpy(raw,data.c_str(),n);raw[n++]='\r';ok=sendSerial(raw,n);}
        else if(!(mode!="raw") && n && n<128){ok=sendSerial(data.c_str(),n);}
        web.send(ok?200:409,"text/plain",ok?"OK":serialNotice);
    });
    web.on("/rtc",HTTP_POST,[]{
        if(!authorized())return;
        if(web.header("X-SC-Action")!="1"||page!=EXT_RTC||!web.hasArg("date")){web.send(403,"text/plain","Refuse");return;}
        unsigned y,m,d,h,mi,se;String date=web.arg("date");
        bool ok=sscanf(date.c_str(),"%u %u %u %u %u %u",&y,&m,&d,&h,&mi,&se)==6 && setWallClock(y,m,d,h,mi,se);
        web.send(ok?200:400,"text/plain",ok?"OK":"Date invalide / RTC occupe");
    });
    web.on("/registervalue",HTTP_POST,[]{
        if(!authorized())return;
        uint32_t expected,revision,index,original,value;
        if(web.header("X-SC-Action")!="1"||(page!=LISTING&&page!=LAB_REG&&page!=REGISTERS&&page!=DEBUG)||labEdit||bpManager||drawerOpen||physicalTouchHeld||guideActive||academyActive||
           !webUnsigned(web.arg("page").c_str(),IRQ_LAB,expected)||expected!=unsigned(page)||
           !webUnsigned(web.arg("revision").c_str(),UINT32_MAX,revision)||revision!=debugRevision||
           !webUnsigned(web.arg("index").c_str(),13,index)||!webUnsigned(web.arg("original").c_str(),65535,original)||
           !webUnsigned(web.arg("value").c_str(),65535,value)||!mpf26::valid(index,value)){
            web.send(409,"text/plain","Invalid value or context / Valeur ou contexte invalide");return;
        }
        takeCPU();
        bool ok=!running&&mpf26::edit(machine.cpu,index,uint16_t(original),uint16_t(value));
        if(ok){temporaryBreak=-1;loadedProgram=-1;}
        giveCPU();dirty=true;
        web.send(ok?200:409,"text/plain",ok?"OK":"STOP required or value changed / STOP requis ou valeur modifiee");
    });
    web.on("/memory",HTTP_POST,[]{
        if(!authorized())return;
        if(web.header("X-SC-Action")!="1"||page!=LAB_DUMP||labEdit||physicalTouchHeld||drawerOpen){web.send(409,"text/plain","Memory view busy / Vue memoire occupee");return;}
        uint32_t expected,top,first,last;
        if(!webUnsigned(web.arg("page").c_str(),IRQ_LAB,expected)||expected!=LAB_DUMP||
           !webUnsigned(web.arg("top").c_str(),65535,top)||top!=memoryAddress||
           !webUnsigned(web.arg("first").c_str(),65535,first)||first!=memoryFirst||
           !webUnsigned(web.arg("last").c_str(),65535,last)||last!=memoryLast){web.send(409,"text/plain","Memory view changed");return;}
        String action=web.arg("action");
        if(!(action!="range")){
            uint32_t start,end;
            if(!webUnsigned(web.arg("start").c_str(),65535,start)||!webUnsigned(web.arg("end").c_str(),65535,end)||start>end){web.send(400,"text/plain","Invalid range");return;}
            memoryKeypadFocus=false;memoryRange(start,end,start);
        }else if(!(action!="goto")){
            uint32_t a;
            if(!webUnsigned(web.arg("address").c_str(),65535,a)){web.send(400,"text/plain","Invalid address");return;}
            memoryKeypadFocus=false;
            // Keep the selected range when possible; otherwise open the containing 256-byte block.
            if(a<first||a>last)memoryRange(uint16_t(a&0xFF00),uint16_t(a|0xFF),uint16_t(a));
            else memoryRange(uint16_t(first),uint16_t(last),uint16_t(a));
        }else if(!(action!="write")){
            uint32_t a,original,value,window=memoryWindow;
            if(web.arg("window").length()&&(!webUnsigned(web.arg("window").c_str(),webMemoryWindow,window)||(window!=56&&window!=64&&window!=128&&window!=256))){web.send(400,"text/plain","Invalid memory window");return;}
            if(!webUnsigned(web.arg("address").c_str(),65535,a)||a<top||a-top>=window||a>last||
               !webUnsigned(web.arg("original").c_str(),255,original)||!webUnsigned(web.arg("value").c_str(),255,value)){
                web.send(400,"text/plain","Invalid byte / address");return;
            }
            takeCPU();
            bool writable=(a>=0x2000&&a<0x4000)||(a>=0x4000&&!machine.hw.advanced.mapped(uint16_t(a))&&machine.hw.science.writable(uint16_t(a)));
            bool ok=!running&&writable&&machine.hw.read(uint16_t(a))==original;
            if(ok){machine.hw.write(uint16_t(a),uint8_t(value));ok=machine.hw.read(uint16_t(a))==value;if(ok)loadedProgram=-1;}
            giveCPU();
            snprintf(memoryNotice,sizeof(memoryNotice),"%s",ok?tr("Octet modifie","Byte updated"):tr("Refus : STOP / valeur changee / ROM","Refused: STOP / changed value / ROM"));dirty=true;
            if(!ok){web.send(409,"text/plain",memoryNotice);return;}
        }else if(!(action!="scroll")){
            uint32_t row,max=(uint32_t(memoryMaxTop())-memoryFirst)/8;
            if(!webUnsigned(web.arg("row").c_str(),max,row)){web.send(400,"text/plain","Invalid row");return;}
            memoryMove(int32_t(row)-int32_t((uint32_t(memoryAddress)-memoryFirst)/8));
        }else{
            const char *names[]={"keypad","program","pc","sp","rom","ram","all"};
            int i=0;while(i<7&&action!=names[i])++i;
            if(i==7){web.send(400,"text/plain","Unknown memory action");return;}
            memoryShortcut(-50-i);
        }
        web.send(200,"text/plain","OK");
    });
    web.on("/tap",HTTP_POST,[]{
        if(!authorized())return;
        if(web.header("X-SC-Action")!="1"||!web.hasArg("x")||!web.hasArg("y")||!web.hasArg("page")){web.send(403,"text/plain","Refused");return;}
        uint32_t x,y,expectedPage;
        if(!webUnsigned(web.arg("x").c_str(),319,x)||!webUnsigned(web.arg("y").c_str(),239,y)||!webUnsigned(web.arg("page").c_str(),IRQ_LAB,expectedPage)){web.send(400,"text/plain","Invalid tap");return;}
        if(expectedPage!=uint32_t(page)){web.send(409,"text/plain","Page changed");return;}
        if(page==LAB_DUMP && (physicalTouchHeld||drawerOpen)){web.send(409,"text/plain","Memory view busy");return;}
        if(page==LAB_DUMP && web.hasArg("memTop")){
            uint32_t t,f,l,e;
            if(!webUnsigned(web.arg("memTop").c_str(),65535,t)||t!=memoryAddress||!webUnsigned(web.arg("memFirst").c_str(),65535,f)||f!=memoryFirst||!webUnsigned(web.arg("memLast").c_str(),65535,l)||l!=memoryLast||!webUnsigned(web.arg("memEdit").c_str(),10,e)||e!=labEdit){web.send(409,"text/plain","Memory view changed");return;}
        }
        if(page==LISTING && (bpManager||web.hasArg("bpManager"))){
            if(web.arg("bpManager")!=(bpManager?"1":"0") || web.arg("bpClear")!=(bpClearPending?"1":"0")){web.send(409,"text/plain","Breakpoint dialog changed");return;}
        }
        if(page==EXT_ABOUT){
            uint32_t target;
            if(!webUnsigned(web.arg("aboutTarget").c_str(),EXT_ABOUT,target)||target!=uint32_t(aboutReturn)){
                web.send(409,"text/plain","Extension changed");return;
            }
        }
        if(page==PROFILE_SELECT && smartProfileOpen){
            uint32_t rev;if(!webUnsigned(web.arg("smartRevision").c_str(),UINT32_MAX,rev)||rev!=smartRevision){web.send(409,"text/plain","Configuration changed");return;}
        }
        if(page==PROFILE_SELECT && !smartProfileOpen && web.hasArg("smartRevision") && web.arg("smartRevision")!="0"){
            web.send(409,"text/plain","Configuration closed");return;
        }
        if(page==PROFILE_SELECT&&!smartProfileOpen&&(profileReturn==PROGRAMS||web.hasArg("exampleProfile"))){
            uint32_t mode,i;
            if(!webUnsigned(web.arg("exampleProfile").c_str(),1,mode)||mode!=unsigned(profileReturn==PROGRAMS)||
               (mode&&(!webUnsigned(web.arg("exampleIndex").c_str(),programCount-1,i)||i!=uint32_t(programIndex)))){
                web.send(409,"text/plain","Example profile changed");return;
            }
        }
        if(page==PROGRAMS){
            uint32_t v,g,i;
            if(!webUnsigned(web.arg("exampleView").c_str(),2,v)||!webUnsigned(web.arg("exampleGroup").c_str(),5,g)||!webUnsigned(web.arg("exampleIndex").c_str(),programCount-1,i)||v!=programView||g!=uint32_t(programGroup)||i!=uint32_t(programIndex)){
                web.send(409,"text/plain","Example selection changed");return;
            }
        }
        if(page==SERIAL_ACADEMY&&!academyActive&&web.hasArg("academyGroup")){
            uint32_t group;
            if(!webUnsigned(web.arg("academyGroup").c_str(),activeSerialLessonCount()/5-1,group)||group!=(academyIndex%activeSerialLessonCount())/5){web.send(409,"text/plain","Academy group changed");return;}
        }
        if(legacyPicker||academyCategoryView){web.send(409,"text/plain","Fermer la liste TFT / Close TFT demo list");return;}
        if(page==FILES&&(fileFilterEdit||fileDetails)){web.send(409,"text/plain","Fermer la fiche TFT / Close TFT dialog");return;}
        if(page==FILES&&x>=99&&y>=207){
            uint32_t revision,index,confirm;
            if(fileSelection<0||!web.hasArg("sdRevision")||!web.hasArg("sdIndex")||
               !webUnsigned(web.arg("sdRevision").c_str(),UINT32_MAX,revision)||revision!=fileIndexRevision||
               !webUnsigned(web.arg("sdIndex").c_str(),UINT32_MAX,index)||index!=uint32_t(fileSelection)||!webUnsigned(web.arg("sdConfirm").c_str(),1,confirm)||confirm!=unsigned(fileConfirmPath[0]!=0)){
                web.send(409,"text/plain","Fichier modifie / file changed");return;
            }
        }
        if(page==ADV_DEBUG && web.hasArg("inspectTab")) {
            uint32_t tab,frozen;
            if(!webUnsigned(web.arg("inspectTab").c_str(),4,tab)||tab!=advancedTab||!webUnsigned(web.arg("inspectFrozen").c_str(),1,frozen)||frozen!=unsigned(advancedFrozen)){web.send(409,"text/plain","Inspector changed");return;}
            uint32_t mode;
            if((web.hasArg("inspectExpert")&&(!webUnsigned(web.arg("inspectExpert").c_str(),1,mode)||mode!=unsigned(advancedExpert)))||(web.hasArg("inspectHelp")&&(!webUnsigned(web.arg("inspectHelp").c_str(),1,mode)||mode!=unsigned(advancedHelp)))||(web.hasArg("inspectDemo")&&(!webUnsigned(web.arg("inspectDemo").c_str(),1,mode)||mode!=unsigned(advancedDemoPending)))){web.send(409,"text/plain","Inspector view changed");return;}
        }
        if(page==SYSTEM_DIAGNOSTIC && web.hasArg("diagnosticView")) {
            uint32_t view;
            if(!webUnsigned(web.arg("diagnosticView").c_str(),1,view)||view!=unsigned(systemHardwareView)){web.send(409,"text/plain","Diagnostic view changed");return;}
            if(systemHardwareView && x>=82 && x<238 && y>=92 && y<116) {
                uint32_t status;
                if(!webUnsigned(web.arg("monitorStatus").c_str(),3,status)||status!=stability.status){web.send(409,"text/plain","Monitor status changed");return;}
            }
        }
        if(page==SETTINGS&&y>=67&&y<101){web.send(400,"text/plain","Invalid tap");return;}
        if(page==SERIAL_MONITOR) handleSerialCommandTap(x,y); else handleTap(x,y);fingerOnKey=false;web.send(200,"text/plain","OK");
    });
    web.begin();webStarted=true;Serial.println(networkStatus);
}
static void webPoll(){
    if(!webStarted)return;
    static bool staConfigured=false;
    static uint32_t lastIPCheck=0;
    if(!SC_WIFI_AP && WiFi.status()!=WL_CONNECTED){
        staConfigured=false;
        static uint32_t lastRetry=0;
        if(millis()-lastRetry>=15000){
            lastRetry=millis();
            WiFi.begin(SC_WIFI_SSID,SC_WIFI_PASSWORD);
            snprintf(networkStatus,sizeof(networkStatus),"Web : reconnexion STA");dirty=true;
        }
        return;
    }
    if(!SC_WIFI_AP && (!staConfigured||millis()-lastIPCheck>=1000)){
#if defined(ARDUINO_ARCH_ESP32) && SC_WIFI_LOW_LATENCY
        if(!staConfigured){const bool ok=WiFi.setSleep(false);Serial.printf("[SC] WiFi low latency: %s | RSSI=%d dBm\n",ok?"OK":"not available",WiFi.RSSI());}
#endif
        staConfigured=true;lastIPCheck=millis();
        String ip=WiFi.localIP().toString();char status[48];
        snprintf(status,sizeof(status),"Web : http://%s",ip.c_str());
        if(strcmp(status,networkStatus)){snprintf(networkStatus,sizeof(networkStatus),"%s",status);dirty=true;}
    }
    web.handleClient();
#if defined(ARDUINO_ARCH_ESP32)
    static bool lowReported=false;
    if(!lowReported && uxTaskGetStackHighWaterMark(nullptr)<2048){
        lowReported=true;stackReport("WARNING low loop stack");
    }
#endif
}
#else
static void webBegin() {}
static void webPoll() {}
#endif
