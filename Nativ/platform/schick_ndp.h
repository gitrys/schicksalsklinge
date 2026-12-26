// NDP1 wie Werkzeuge/mkpatch.py. Nur beim Start, keine Aenderung am Archivleser.
// Eigenstaendig, damit auch der statische Windows-Bau keine weitere DLL braucht.
#pragma once
#include <stdint.h>
#include <vector>
#include <fcntl.h>
#include <sys/stat.h>

namespace schick_ndp {
typedef std::vector<uint8_t> Bytes;
static uint32_t le(const uint8_t *p) {
    return p[0] | p[1]<<8 | p[2]<<16 | (uint32_t)p[3]<<24;
}

// MD5 (RFC 1321), ausschliesslich zum Abgleich mit den NDP-Pruefsummen.
static bool matches(const Bytes &data, const uint8_t *header) {
    if (data.size()!=le(header)) return false;
    static const unsigned shift[] = {7,12,17,22, 5,9,14,20, 4,11,16,23, 6,10,15,21};
    static const uint32_t k[] = {
        0xd76aa478,0xe8c7b756,0x242070db,0xc1bdceee,0xf57c0faf,0x4787c62a,0xa8304613,0xfd469501,
        0x698098d8,0x8b44f7af,0xffff5bb1,0x895cd7be,0x6b901122,0xfd987193,0xa679438e,0x49b40821,
        0xf61e2562,0xc040b340,0x265e5a51,0xe9b6c7aa,0xd62f105d,0x02441453,0xd8a1e681,0xe7d3fbc8,
        0x21e1cde6,0xc33707d6,0xf4d50d87,0x455a14ed,0xa9e3e905,0xfcefa3f8,0x676f02d9,0x8d2a4c8a,
        0xfffa3942,0x8771f681,0x6d9d6122,0xfde5380c,0xa4beea44,0x4bdecfa9,0xf6bb4b60,0xbebfbc70,
        0x289b7ec6,0xeaa127fa,0xd4ef3085,0x04881d05,0xd9d4d039,0xe6db99e5,0x1fa27cf8,0xc4ac5665,
        0xf4292244,0x432aff97,0xab9423a7,0xfc93a039,0x655b59c3,0x8f0ccc92,0xffeff47d,0x85845dd1,
        0x6fa87e4f,0xfe2ce6e0,0xa3014314,0x4e0811a1,0xf7537e82,0xbd3af235,0x2ad7d2bb,0xeb86d391
    };
    uint32_t h[]={0x67452301,0xefcdab89,0x98badcfe,0x10325476};
    size_t size=(data.size()+72)&~size_t(63);
    for (size_t pos=0; pos<size; pos+=64) {
        uint8_t block[64]={};
        for (unsigned j=0;j<64;j++) {
            size_t i=pos+j;
            if (i<data.size()) block[j]=data[i];
            else if (i==data.size()) block[j]=128;
            else if (i>=size-8) block[j]=((uint64_t)data.size()*8)>>(8*(i-size+8));
        }
        uint32_t a=h[0], b=h[1], c=h[2], d=h[3];
        for (unsigned i=0;i<64;i++) {
            unsigned j; uint32_t f;
            if (i<16)      { f=(b&c)|(~b&d); j=i; }
            else if (i<32) { f=(b&d)|(c&~d); j=5*i+1; }
            else if (i<48) { f=b^c^d; j=3*i+5; }
            else           { f=c^(b|~d); j=7*i; }
            unsigned s=shift[4*(i/16)+i%4];
            uint32_t t=a+f+k[i]+le(block+4*(j%16));
            a=d; d=c; c=b; b+=(t<<s)|(t>>(32-s));
        }
        h[0]+=a; h[1]+=b; h[2]+=c; h[3]+=d;
    }
    for (int i=0;i<4;i++) if (le(header+4+4*i)!=h[i]) return false;
    return true;
}

// gzip.compress erzeugt einen einzelnen DEFLATE-Strom ohne optionale Kopffelder.
struct Bits {
    const uint8_t *p;
    size_t pos, end;
    bool ok;
    unsigned take(unsigned n) {
        if (pos+n>end) { ok=false; return 0; }
        unsigned v=0;
        for (unsigned i=0;i<n;i++,pos++) v|=((p[pos/8]>>(pos%8))&1u)<<i;
        return v;
    }
};
struct Huffman {
    int count[16], symbol[288];
    bool init(const unsigned *len,int n) {
        memset(count,0,sizeof count);
        for (int i=0;i<n;i++) if (len[i]) ++count[len[i]];
        int freeCodes=1, j=0;
        for (int k=1;k<=15;k++) {
            freeCodes=2*freeCodes-count[k];
            if (freeCodes<0) return false;
            for (int i=0;i<n;i++) if (len[i]==(unsigned)k) symbol[j++]=i;
        }
        return true;
    }
    int next(Bits &b) const {
        int base=0, code=0;
        for (int k=1;k<=15;k++) {
            code=2*code+b.take(1);
            if (code<count[k]) return symbol[base+code];
            base+=count[k]; code-=count[k];
        }
        b.ok=false; return -1;
    }
};
static bool trees(Bits &b,unsigned type,Huffman &lit,Huffman &dist) {
    unsigned len[320];
    int nl=288, nd=32;
    if (type==1) {
        for (int i=0;i<320;i++) len[i]=i<144?8:i<256?9:i<280?7:i<288?8:5;
    } else {
        static const int order[]={16,17,18,0,8,7,9,6,10,5,11,4,12,3,13,2,14,1,15};
        nl=257+b.take(5); nd=1+b.take(5);
        int n=4+b.take(4);
        unsigned sizes[19]={};
        for (int i=0;i<n;i++) sizes[order[i]]=b.take(3);
        Huffman codes;
        if (!codes.init(sizes,19)) return false;
        for (int i=0;i<nl+nd;) {
            int v=codes.next(b);
            if (!b.ok || (!i && v==16)) return false;
            int rep=v<16?1:v==16?3+b.take(2):v==17?3+b.take(3):11+b.take(7);
            if (i+rep>nl+nd) return false;
            unsigned value=v<16?v:v==16?len[i-1]:0;
            while (rep--) len[i++]=value;
        }
    }
    return b.ok && len[256] && lit.init(len,nl) && dist.init(len+nl,nd);
}
// Rohes DEFLATE aus p[start..end). Die Laenge muss vorher bekannt sein und genau stimmen.
static bool inflate(const Bytes &p,size_t start,size_t end,size_t size,uint32_t want_crc,Bytes &out) {
    out.clear();
    out.reserve(size);
    Bits b={p.data(),start*8,end*8,true};
    bool last;
    do {
        last=b.take(1);
        unsigned type=b.take(2);
        if (!b.ok || type==3) return false;
        if (!type) {
            b.pos=(b.pos+7)&~size_t(7);
            unsigned n=b.take(16);
            if (b.take(16)!=(n^65535) || n>size-out.size() || b.pos+8*n>b.end) return false;
            while (n--) out.push_back(b.take(8));
            continue;
        }
        Huffman lit,dist;
        if (!trees(b,type,lit,dist)) return false;
        for (;;) {
            int v=lit.next(b);
            if (!b.ok || v>285) return false;
            if (v==256) break;
            if (out.size()==size) return false;
            if (v<256) { out.push_back(v); continue; }
            static const unsigned lengths[]={3,4,5,6,7,8,9,10,11,13,15,17,19,23,27,31,35,43,51,59,67,83,99,115,131,163,195,227,258};
            unsigned n=lengths[v-257]+b.take(v<265 || v==285?0:(v-261)/4);
            int d=dist.next(b);
            if (!b.ok || d>29) return false;
            unsigned offset=d<4?d+1:1+((2+(d&1))<<(d/2-1))+b.take(d/2-1);
            if (!b.ok || offset>out.size() || n>size-out.size()) return false;
            while (n--) out.push_back(out[out.size()-offset]);
        }
    } while (!last);
    if (!b.ok || (b.pos+7)/8!=b.end/8 || out.size()!=size) return false;
    uint32_t crc=~0u;
    for (uint8_t v:out) {
        crc^=v;
        for (int i=0;i<8;i++) crc=(crc>>1)^((crc&1)?0xedb88320u:0);
    }
    return ~crc==want_crc;
}
static bool unpack(const Bytes &gz,Bytes &out) {
    if (gz.size()<18 || le(gz.data())!=0x00088b1f) return false;
    size_t size=le(gz.data()+gz.size()-4);
    if (size<45 || size>16*1024*1024) return false;
    return inflate(gz,10,gz.size()-8,size,le(gz.data()+gz.size()-8),out) && !memcmp(out.data(),"NDP1",4);
}

static bool load(const char *path,Bytes &data,long limit=16*1024*1024) {
    FILE *f=fopen(path,"rb");
    if (!f) return false;
    long len=fseek(f,0,SEEK_END)==0?ftell(f):-1;
    bool ok=len>0 && len<=limit && fseek(f,0,SEEK_SET)==0;
    if (ok) {
        data.resize(len);
        ok=fread(data.data(),1,len,f)==(size_t)len && fgetc(f)==EOF && !ferror(f);
    }
    fclose(f);
    return ok;
}
static bool apply(const Bytes &p,const Bytes &src,FILE *out) {
    size_t left=le(p.data()+24);
    if (!left || left>16*1024*1024) return false;
    for (size_t i=44;i<p.size();) {
        int op=p[i++];
        if (!op) return !left && i==p.size();
        if ((op!=1 && op!=2) || p.size()-i<(op==1?8u:4u)) return false;
        size_t pos=op==1?le(p.data()+i):i+4;
        if (op==1) i+=4;
        size_t n=le(p.data()+i); i+=4;
        const Bytes &from=op==1?src:p;
        if (n>left || pos>from.size() || n>from.size()-pos) return false;
        if (fwrite(from.data()+pos,1,n,out)!=n) return false;
        if (op==2) i+=n;
        left-=n;
    }
    return false;
}
static const char *prepare(const char *original,const char *patch,const char *target) {
    Bytes gz,p,src,check;
    if (!load(patch,gz)) return "SCHICK.DAT.ndp fehlt oder ist nicht lesbar";
    if (!unpack(gz,p)) return "ungueltige SCHICK.DAT.ndp";
    if (!load(original,src) || !matches(src,p.data()+4)) return "andere SCHICK.DAT";
    if (load(target,check) && matches(check,p.data()+24)) {
        fprintf(stderr,"SCHICK.DAT: gepruefte Kopie verwendet\n");
        return NULL;
    }
    char tmp[1100];
#ifdef _WIN32
    snprintf(tmp,sizeof tmp,"%s.%lu.tmp",target,(unsigned long)GetCurrentProcessId());
    int fd=_open(tmp,_O_CREAT|_O_EXCL|_O_BINARY|_O_WRONLY,_S_IREAD|_S_IWRITE);
#else
    snprintf(tmp,sizeof tmp,"%s.XXXXXX",target);
    int fd=mkstemp(tmp);
#endif
    if (fd<0) return "keine Zwischendatei moeglich";
    FILE *out=fdopen(fd,"wb");
    if (!out) { close(fd); return "Zwischendatei nicht schreibbar"; }
    bool ok=apply(p,src,out);
    if (fclose(out)!=0 || !ok || !load(tmp,check) || !matches(check,p.data()+24))
        return "Fehler beim Erzeugen oder Pruefen der Kopie";
#ifdef _WIN32
    if (!MoveFileExA(tmp,target,MOVEFILE_REPLACE_EXISTING))
#else
    if (rename(tmp,target)!=0)
#endif
        return "Kopie nicht ersetzbar";
    fprintf(stderr,"SCHICK.DAT: korrigierte Kopie erstellt und geprueft\n");
    return NULL;
}
}
