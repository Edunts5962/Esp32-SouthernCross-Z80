; REQUIRES_ROM=SCNEO
; Standalone debugger demo: output OK through native ROM system calls.
; Demo autonome DEBUG : affiche OK par les appels systeme du moniteur.
ORG 2100h
IM 1
LD C,44
RST 30h
LD A,4Fh
LD C,23
RST 30h
LD A,4Bh
RST 30h
WAIT: LD A,(3F65h)
OR A
JR NZ,WAIT
IN A,(4Eh)
BIT 1,A
JR Z,WAIT
HALT
