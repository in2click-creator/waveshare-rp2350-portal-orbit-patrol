from pathlib import Path
import struct,sys
mhz=sys.argv[1]
folder="build21-"+mhz
mode="Deck"
data=Path(f'{folder}/tilt.bin').read_bytes()
count=(len(data)+255)//256
uf2=bytearray()
for i in range(count):
    uf2+=struct.pack('<8I',0x0a324655,0x9e5d5157,0x2000,0x10000000+i*256,256,i,count,0xe48bff59)
    uf2+=data[i*256:i*256+256].ljust(476,b'\0')+struct.pack('<I',0x0ab16f30)
assert len(uf2)==count*512
assert b''.join(uf2[j+32:j+288] for j in range(0,len(uf2),512))[:len(data)]==data
Path(f'Portal-21-{mode}-{mhz}MHz.uf2').write_bytes(uf2)
