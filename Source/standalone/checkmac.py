# Offline integrity check for both ad hoc signed Mach-O slices.
import struct,hashlib
def check(p):
    f=p.read_bytes()
    assert struct.unpack_from(">II",f)==(0xcafebabe,2)
    for i,expected in enumerate((0x01000007,0x0100000c)):
        cpu,sub,o,size,align=struct.unpack_from(">5I",f,8+20*i)
        data=f[o:o+size]
        assert cpu==expected==struct.unpack_from("<I",data,4)[0] and len(data)==size
        pos=32
        found=False
        for j in range(struct.unpack_from("<I",data,16)[0]):
            cmd,n=struct.unpack_from("<II",data,pos)
            if cmd==0x1d:
                off,length=struct.unpack_from("<II",data,pos+8)
                blob=data[off:off+length]
                assert blob[:4]==bytes.fromhex("fade0cc0")
                for k in range(struct.unpack_from(">I",blob,8)[0]):
                    slot,where=struct.unpack_from(">II",blob,12+k*8)
                    if slot:continue
                    cd=blob[where:]
                    magic,_,_,flags,hashbase,_,_,count,limit=struct.unpack_from(">9I",cd)
                    assert magic==0xfade0c02 and flags&2 and limit==off
                    step=1<<cd[39]
                    digest={1:hashlib.sha1,2:hashlib.sha256}[cd[37]]
                    assert count==(limit+step-1)//step
                    for page in range(count):
                        start=hashbase+page*cd[36]
                        assert digest(data[page*step:min(limit,(page+1)*step)]).digest()==cd[start:start+cd[36]]
                    print(p.name,hex(cpu),count,'signed pages verified')
                    found=True
            pos+=n
        assert found
