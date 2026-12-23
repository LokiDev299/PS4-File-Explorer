import struct,zlib,os
w=h=512
rows=[]
for y in range(h):
    row=bytearray([0])
    for x in range(w):
        c=(12,20,36)
        if 76<=x<436 and 154<=y<382: c=(31,103,210)
        if 76<=x<245 and 116<=y<170: c=(31,103,210)
        if 76<=x<436 and 190<=y<382: c=(47,145,255)
        if 98<=x<414 and 208<=y<218: c=(126,198,255)
        row.extend(c)
    rows.append(bytes(row))
def chunk(t,d):
    return struct.pack('!I',len(d))+t+d+struct.pack('!I',zlib.crc32(t+d)&0xffffffff)
os.makedirs('sce_sys',exist_ok=True)
with open('sce_sys/icon0.png','wb') as f:
    f.write(b'\x89PNG\r\n\x1a\n'+chunk(b'IHDR',struct.pack('!2I5B',w,h,8,2,0,0,0))+chunk(b'IDAT',zlib.compress(b''.join(rows),9))+chunk(b'IEND',b''))
