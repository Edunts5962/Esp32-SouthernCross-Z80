from pathlib import Path
import gzip
root=Path(__file__).resolve().parents[1]/"Firmware"/"SouthernCross"
html=(root/"LocalWeb.h").read_bytes().split(b'R"SCWEB(',1)[1].split(b')SCWEB"',1)[0]
data=gzip.compress(html,compresslevel=9,mtime=0)
lines=['#pragma once','// Generated compressed HTML.','static const unsigned char webHTMLGzip[] PROGMEM = {']
for i in range(0,len(data),16): lines.append('    '+', '.join(f'0x{x:02x}' for x in data[i:i+16])+',')
lines.append('};')
(root/'WebHTMLGzip.h').write_text('\n'.join(lines)+'\n')
assert gzip.decompress(data)==html
