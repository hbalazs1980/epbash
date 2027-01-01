#include <cstdlib>
// Headless Enterprise 128 runner on top of ep128emu libs.
// usage: ephl romdir workdir script [outprefix]
#include "ep128emu.hpp"
#include "display.hpp"
#include "soundio.hpp"
#include "ep128vm.hpp"
#include "nick.hpp"
#include <cstdio>
#include <iostream>
#include <cstring>
#include <string>
#include <vector>
#include <fstream>
#include <sstream>
#include <map>
#include <unistd.h>
#include <dirent.h>
#include <fcntl.h>
#include <sys/wait.h>
#include <sys/stat.h>

extern int st_k, st_hit;
struct Disp : public Ep128Emu::VideoDisplay {
  DisplayParameters dp;
  std::vector<uint8_t> frame, last;
  std::map<int,int> hist; int line = 0; bool invs = false; int frames = 0;
  Disp() : frame(768*300, 0), last(768*300, 0) {}
  void setDisplayParameters(const DisplayParameters& d) override { dp = d; }
  const DisplayParameters& getDisplayParameters() const override { return dp; }
  void drawLine(const uint8_t *buf, size_t nBytes) override {
    if (line >= 300) { line++; return; }
    uint8_t *o = &frame[line*768];
    const uint8_t *p = buf; int x = 0;
    while (x < 768 && size_t(p - buf) < nBytes) {
      int n = *p++;
      switch (n) {
        case 1: for (int i=0;i<16;i++) o[x++]=p[0]; break;
        case 2: for (int j=0;j<2;j++) for (int i=0;i<8;i++) o[x++]=p[j]; break;
        case 3: for (int b=7;b>=0;b--){ uint8_t c=(p[2]>>b)&1?p[1]:p[0]; o[x++]=c; o[x++]=c; } break;
        case 4: for (int j=0;j<4;j++) for (int i=0;i<4;i++) o[x++]=p[j]; break;
        case 6: for (int b=7;b>=0;b--) o[x++]=(p[2]>>b)&1?p[1]:p[0]; for (int b=7;b>=0;b--) o[x++]=(p[5]>>b)&1?p[4]:p[3]; break;
        case 8: for (int j=0;j<8;j++){ o[x++]=p[j]; o[x++]=p[j]; } break;
        default: x = 768; break;
      }
      p += n;
    }
    line++;
  }
  void vsyncStateChange(bool s, unsigned int) override {
    if (s && !invs) { if (line > 100) { last = frame; frames++; } hist[line]++; line = 0; }
    invs = s;
  }
};

struct Audio : public Ep128Emu::AudioOutput {
  std::vector<int16_t> data;
  void sendAudioData(const int16_t *buf, size_t n) override { data.insert(data.end(), buf, buf + n*2); }
};

static std::map<char,std::pair<int,bool>> keymap; // char -> code, shift
static void initKeys() {
  const char *rows[10] = { "n\\bcvxz", "h\001gdfsa", "uqyrtew", "7164532", "", "8\0019-0^", "j\001k;l:]", "", "m\001,/.\001 ", "i\001o@p[" };
  for (int r=0;r<10;r++) { const char *s = rows[r]; for (int b=0; s[b]; b++) if (s[b]!='\001') keymap[s[b]] = {r*8+b,false}; }
  for (char c='a'; c<='z'; c++) keymap[c-32] = {keymap[c].first,true};
  keymap['"'] = {keymap['2'].first,true};
  keymap['!'] = {keymap['1'].first,true};
  keymap['\n'] = {0x3E,false};
}

static void savePNGppm(Disp &d, const std::string &fn) {
  // write PPM 768x288 (doubled vertically to 576 for aspect)
  std::FILE *f = std::fopen(fn.c_str(), "wb");
  std::fprintf(f, "P6 768 600 255\n");
  for (int y=0;y<300;y++) for (int rep=0;rep<2;rep++) for (int x=0;x<768;x++) {
    float r,g,b; Ep128::Nick::convertPixelToRGB(d.last[y*768+x], r,g,b);
    unsigned char px[3] = {(unsigned char)(r*255+.5f),(unsigned char)(g*255+.5f),(unsigned char)(b*255+.5f)};
    std::fwrite(px,1,3,f);
  }
  std::fclose(f);
}

int main(int argc, char **argv) {
  if (argc < 4) { std::fprintf(stderr,"usage\n"); return 1; }
  std::string romdir = argv[1], workdir = argv[2];
  initKeys();
  Disp disp; Audio audio;
  audio.setParameters(0, 44100.0f);
  Ep128::Ep128VM vm(disp, audio);
  { const char *er = std::getenv("EP_RAM"); vm.resetMemoryConfiguration(er ? std::atoi(er) : 1024); }
  // EP_EXOS, EP_EXDOS: other files; EP_BRD: brd.rom in this segment (hexadecimal); 4: then BASIC is in 05 (the German machine with EXOS 2.1)
  const char *eo = std::getenv("EP_EXOS"), *ed = std::getenv("EP_EXDOS"); const char *eb = std::getenv("EP_BRD"); int brd = eb ? int(std::strtol(eb, nullptr, 16)) : 0;
  std::string exos = romdir + "/" + (eo ? eo : "exos24uk.rom"), exdos = romdir + "/" + (ed ? ed : "exdos14isdos10uk.rom");
  { std::FILE *f = std::fopen(exos.c_str(), "rb"); long n = 0; if (f) { std::fseek(f, 0, SEEK_END); n = std::ftell(f); std::fclose(f); }
    for (int i=0;i<4 && i*16384L<n;i++) vm.loadROMSegment(i, exos.c_str(), i*16384); }
  std::string basic = romdir + "/basic21.rom", gr = romdir + "/brd.rom"; vm.loadROMSegment(brd == 4 ? 5 : 4, basic.c_str(), 0); if (brd) vm.loadROMSegment(brd, gr.c_str(), 0);
  std::string fio = romdir + "/epfileio.rom"; if (!std::getenv("EP_NOFIO")) vm.loadROMSegment(0x10, fio.c_str(), 0);
  if (const char *dk = std::getenv("EP_DISK")) {   // EXDOS + a 720K disk image
    std::string ex = exdos;
    vm.loadROMSegment(0x20, ex.c_str(), 0); vm.loadROMSegment(0x21, ex.c_str(), 16384);
    vm.setDiskImageFile(0, dk, -1, 2, -1);
    if (const char *db = std::getenv("EP_DISKB")) vm.setDiskImageFile(1, db, -1, 2, -1);
  }
#ifdef ENABLE_SDEXT
  if (const char *sd = std::getenv("EP_SD")) {     // an SD card adapter with this card image (a multiple of 128 MB)
    if (const char *fl = std::getenv("EP_FLASH")) {   // the 112 KB image of an SD cartridge with EXDOS 3.0: segments 4, 5, 6 and the 64 KB flash of segment 7
      for (int i = 0; i < 3; i++) vm.loadROMSegment(4 + i, fl, i * 16384);
      vm.configureSDCard(true, std::string(fl) + ".64k");
    } else {
    std::string ex = exdos;
    vm.loadROMSegment(0x20, ex.c_str(), 0); vm.loadROMSegment(0x21, ex.c_str(), 16384);
    vm.configureSDCard(true, romdir + "/sdext05.rom");
    }
    vm.setDiskImageFile(8, sd, -1, -1, -1);
  }
#endif
  vm.setEnableFileIO(true);
  vm.setWorkingDirectory(workdir);
  vm.setEnableDisplay(true);
  vm.setEnableAudioOutput(true);
  vm.reset(true);
  auto runFrames = [&](int n){ for (int i=0;i<n;i++) vm.run(20000); };
  std::istream &sc = std::cin; setvbuf(stdout,NULL,_IONBF,0); std::string ln;
  while (std::getline(sc, ln)) {
    std::istringstream is(ln); std::string cmd; is >> cmd;
    if (cmd == "hist") { for (auto &h : disp.hist) std::printf("%d:%d ", h.first, h.second); std::printf("\n"); disp.hist.clear(); } else if (cmd == "sync") std::printf("OK\n"); else if (cmd == "wait") { int n; is >> n; runFrames(n); }
    else if (cmd == "type") { std::string rest; std::getline(is, rest); if (!rest.empty()) rest = rest.substr(1);
      for (char &c : rest) if (c=='|') c='\n';
      for (char c : rest) { auto k = keymap[c]; if (k.second) vm.setKeyboardState(0x07, true);
        vm.setKeyboardState(k.first, true); runFrames(4); vm.setKeyboardState(k.first, false); if (k.second) vm.setKeyboardState(0x07,false); runFrames(4); } }
    else if (cmd == "sweep" || cmd == "trc") {   // sweep START STEP COUNT FRAMES KEY OUT: processes with their own card; the key at START + i * STEP us.  trc START FRAMES KEY OUT US: one of them, a line every US microseconds
      int st=0, sp=1, n=1, fr, key, us=0; std::string out; if (cmd=="sweep") is >> st >> sp >> n >> fr >> std::hex >> key >> std::dec >> out; else is >> st >> fr >> std::hex >> key >> std::dec >> out >> us;
      int live=0; { std::ofstream z(out); }
      for (int i=0;i<n;i++) {
        if (live>=4) { int x; wait(&x); live--; }
        pid_t pid=fork(); if (pid) { live++; continue; }
        char cp[200]; cp[0]=0;
        for (int f=3; f<64; f++) { char l[64], t[500]; std::snprintf(l,64,"/proc/self/fd/%d",f); ssize_t k=readlink(l,t,499); if (k<4) continue; t[k]=0; if (!std::strstr(t,".img")) continue;
          std::snprintf(cp,200,"/tmp/sw/c%d.img",(int)getpid()); std::string c=std::string("cp --sparse=always '")+t+"' "+cp; if (std::system(c.c_str())) _exit(1); int g=open(cp,O_RDWR); dup2(g,f); close(g); }
        if (cp[0]) unlink(cp);
        int d=st+i*sp; vm.run(d); vm.setKeyboardState(key,true);
        FILE *o=std::fopen(out.c_str(),"a"); bool hang=false; long tot=(long)fr*20000, when=-1; int q=us?us:20000;
        for (long t=0;t<tot;t+=q) { if (t==80000) vm.setKeyboardState(key,false); vm.run(q); unsigned pc=vm.getProgramCounter();
          if (us) { auto &r=vm.getZ80Registers(); unsigned s=r.SP.W; std::fprintf(o,"%ld pc %04X sp %04X af %04X bc %04X de %04X hl %04X pg %02X %02X %02X %02X |",t,pc,s,(unsigned)r.AF.W,(unsigned)r.BC.W,(unsigned)r.DE.W,(unsigned)r.HL.W,vm.getMemoryPage(0),vm.getMemoryPage(1),vm.getMemoryPage(2),vm.getMemoryPage(3)); for (int j=0;j<10;j++) std::fprintf(o," %02X%02X",vm.readMemory((s+2*j+1)&0xFFFF,true),vm.readMemory((s+2*j)&0xFFFF,true)); std::fprintf(o,"\n"); }
          if (pc==0x38 && vm.readMemory(0x38,true)==0xFF) { if (when<0) when=t; else if (t-when>200) { hang=true; break; } } }
        std::fprintf(o,"END %d %s at %ld pc %04X pg %02X %02X %02X %02X\n",d,hang?"HANG":"ok",when,(unsigned)vm.getProgramCounter(),vm.getMemoryPage(0),vm.getMemoryPage(1),vm.getMemoryPage(2),vm.getMemoryPage(3)); std::fclose(o);
        if (!us) { char p[300]; std::snprintf(p,300,"%s.%d.png",out.c_str(),d); if (hang||n<5) savePNGppm(disp,p); }
        _exit(0);
      }
      while (live-- > 0) { int x; wait(&x); }
    }
    else if (cmd == "irqs") { int n,f1,f2; std::string out; is >> n >> f1 >> f2 >> out; int live=0; { std::ofstream z(out); }
      for (int i=0;i<n;i++) { if (live>=4) { int x; wait(&x); live--; } pid_t pid=fork(); if (pid) { live++; continue; }
        char cp[200]; cp[0]=0; for (int f=3; f<64; f++) { char l[64], t[500]; std::snprintf(l,64,"/proc/self/fd/%d",f); ssize_t k=readlink(l,t,499); if (k<4) continue; t[k]=0; if (!std::strstr(t,".img")) continue;
          std::snprintf(cp,200,"/tmp/sw/c%d.img",(int)getpid()); std::string c=std::string("cp --sparse=always '")+t+"' "+cp; if (std::system(c.c_str())) _exit(1); int g=open(cp,O_RDWR); dup2(g,f); close(g); }
        if (cp[0]) unlink(cp);
        st_k=i; st_hit=0; vm.setKeyboardState(0x3E,true); runFrames(4); vm.setKeyboardState(0x3E,false); runFrames(f1); int h=st_hit; vm.setKeyboardState(0x46,true); runFrames(4); vm.setKeyboardState(0x46,false); runFrames(f2);
        bool hang=vm.getProgramCounter()==0x38&&vm.readMemory(0x38,true)==0xFF; if (!hang) { vm.run(137); hang=vm.getProgramCounter()==0x38&&vm.readMemory(0x38,true)==0xFF; }
        unsigned pc=vm.getProgramCounter(); char p[300]; std::snprintf(p,300,"%s.%d.png",out.c_str(),i); savePNGppm(disp,p); FILE *o=std::fopen(out.c_str(),"a"); std::fprintf(o,"%d irq %d %s pc %04X pg %02X %02X %02X %02X\n",i,h,hang?"HANG":"ok",pc,vm.getMemoryPage(0),vm.getMemoryPage(1),vm.getMemoryPage(2),vm.getMemoryPage(3)); std::fclose(o); _exit(0); }
      while (live-- > 0) { int x; wait(&x); } }
    else if (cmd == "down") { int c; is >> std::hex >> c; vm.setKeyboardState(c, true); }
    else if (cmd == "up") { int c; is >> std::hex >> c; vm.setKeyboardState(c, false); }
    else if (cmd == "shot") { std::string fn; is >> fn; savePNGppm(disp, fn); }
    else if (cmd == "reset") vm.reset(false);
    else if (cmd == "step") { int n; is >> n; vm.run(n); }
    else if (cmd == "pc") { auto &r = vm.getZ80Registers(); std::printf("pc %04X sp %04X\n", (unsigned)vm.getProgramCounter(), (unsigned)r.SP.W); }
    else if (cmd == "bt") { auto &r = vm.getZ80Registers(); unsigned sp=r.SP.W; std::printf("pc %04X pg %02X", (unsigned)vm.getProgramCounter(), vm.getMemoryPage(2)); for (int i=0;i<12;i++) std::printf(" %02X%02X", vm.readMemory((sp+2*i+1)&0xFFFF,true), vm.readMemory((sp+2*i)&0xFFFF,true)); std::printf("\n"); }
    else if (cmd == "pages") { std::printf("pages %02X %02X %02X %02X\n", vm.getMemoryPage(0),vm.getMemoryPage(1),vm.getMemoryPage(2),vm.getMemoryPage(3)); }
    else if (cmd == "regs") { std::string b; vm.listCPURegisters(b); std::printf("%s\n", b.c_str()); }
    else if (cmd == "peek") { int a,n; is >> std::hex >> a >> n; for (int i=0;i<n;i++) std::printf("%02X ", vm.readMemory(a+i,true)); std::printf("\n"); }
    else if (cmd == "wav") { std::string fn; is >> fn; std::FILE *f = std::fopen(fn.c_str(),"wb");
      uint32_t ds = audio.data.size()*2, sr=44100, br=sr*4; uint32_t v;
      std::fwrite("RIFF",1,4,f); v=36+ds; std::fwrite(&v,4,1,f); std::fwrite("WAVEfmt ",1,8,f); v=16; std::fwrite(&v,4,1,f);
      uint16_t s=1; std::fwrite(&s,2,1,f); s=2; std::fwrite(&s,2,1,f); std::fwrite(&sr,4,1,f); std::fwrite(&br,4,1,f); s=4; std::fwrite(&s,2,1,f); s=16; std::fwrite(&s,2,1,f);
      std::fwrite("data",1,4,f); std::fwrite(&ds,4,1,f); std::fwrite(audio.data.data(),2,audio.data.size(),f); std::fclose(f); }
    else if (cmd == "pokep") { int a; is >> std::hex >> a; int v; while (is >> std::hex >> v) { vm.writeMemory(a++, uint8_t(v), false); } }
    else if (cmd == "poke") { int a; is >> std::hex >> a; int v; while (is >> std::hex >> v) { vm.writeMemory(a++, uint8_t(v), true); } }
    else if (cmd == "io") { std::string b; vm.listIORegisters(b); std::printf("%s\n", b.c_str()); }
    else if (cmd == "speek") { int sg,a,n; is >> std::hex >> sg >> a >> n; for (int i=0;i<n;i++) { if(i%16==0) std::printf("\n%04X: ",a+i); std::printf("%02X ", vm.readMemory(sg*0x4000+((a+i)&0x3FFF),false)); } std::printf("\n"); }
    else if (cmd == "vpeek") { int a,n; is >> std::hex >> a >> n; for (int i=0;i<n;i++) { if(i%16==0) std::printf("\n%04X: ",a+i); std::printf("%02X ", vm.readMemory(0x3F0000+((a+i)&0xFFFF),false)); } std::printf("\n"); }
    else if (cmd == "dump") { int a,n; std::string fn; is >> std::hex >> a >> n >> fn; std::FILE *f=std::fopen(fn.c_str(),"wb"); for(int i=0;i<n;i++){uint8_t v=vm.readMemory(a+i,false); std::fwrite(&v,1,1,f);} std::fclose(f); }
    else if (cmd == "clearaudio") audio.data.clear();
    else if (cmd == "profs") { int n; std::string fn; is >> n >> fn; std::map<std::string,uint32_t> h; long total=(long)n*20000/97;
      for (long i=0;i<total;i++) { vm.run(97); auto &r = vm.getZ80Registers(); unsigned sp=r.SP.W; char b[96]; int o=std::snprintf(b,sizeof b,"%02X %04X",vm.getMemoryPage(2),(unsigned)vm.getProgramCounter());
        for (int j=0;j<6;j++) o+=std::snprintf(b+o,sizeof b-o," %02X%02X",vm.readMemory((sp+2*j+1)&0xFFFF,true),vm.readMemory((sp+2*j)&0xFFFF,true)); h[b]++; }
      std::FILE *f=std::fopen(fn.c_str(),"w"); for (auto &e: h) std::fprintf(f,"%s %u\n",e.first.c_str(),e.second); std::fclose(f); }
    else if (cmd == "prof") { int n; std::string fn; is >> n >> fn; std::map<uint32_t,uint32_t> h; long total=(long)n*20000/97;
      for (long i=0;i<total;i++) { vm.run(97); uint32_t k=(uint32_t(vm.getMemoryPage(2))<<16)|vm.getProgramCounter(); h[k]++; }
      std::FILE *f=std::fopen(fn.c_str(),"w"); for (auto &e: h) std::fprintf(f,"%02X %04X %u\n",e.first>>16,e.first&0xFFFF,e.second); std::fclose(f); }
  }
  std::printf("frames=%d\n", disp.frames);
  return 0;
}
