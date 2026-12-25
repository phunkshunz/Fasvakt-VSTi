#pragma once
// Local, same-machine reference transport. No sockets, disk recordings or audio-thread locks.
// Sample timestamps, generation, owner and a monotonic lease guard every read.
// Pairing is optional; unsupported mapping or host timeline -> sidechain remains available.
#include <atomic>
#include <chrono>
#include <cstdint>
#include <cstring>
#include <cmath>
#include <cstdio>
#include <new>
#include <thread>
#include <algorithm>
#if defined(_WIN32)
 #ifndef NOMINMAX
 #define NOMINMAX
 #endif
 #include <windows.h>
#else
 #include <sys/mman.h>
 #include <sys/stat.h>
 #include <fcntl.h>
 #include <unistd.h>
 #include <cerrno>
#endif
namespace fas {
class PairLink {
 static constexpr uint64_t magicValue=0x46534b5650414952ull;
 static constexpr unsigned groups=8, frames=65536, mask=frames-1;
 static constexpr uint32_t staleMs=900;
 static_assert(std::atomic<uint64_t>::is_always_lock_free && std::atomic<uint32_t>::is_always_lock_free,"FASVAKT requires lock-free 64/32-bit atomics for paired reference");
 struct Frame {std::atomic<uint64_t> seq{0},time{0},epoch{0},payload{0};};
 struct Group {std::atomic<uint64_t> lease{0},epoch{0};std::atomic<uint32_t> rate{0};Frame reference[frames];};
 struct Shared {std::atomic<uint64_t> magic{0};Group group[groups];};
static constexpr size_t mappingBytes=(sizeof(Shared)+16383u)&~size_t(16383u); // Darwin reports page-rounded shm size, use common 16 KiB boundary.
public:
 enum State{Off=0,Waiting=1,Linked=2,Collision=3,NoTimeline=4,Unavailable=5};
 PairLink()=default;~PairLink(){close();}
 PairLink(const PairLink&)=delete;PairLink& operator=(const PairLink&)=delete;
 bool open(){
  close();bool created=false;
#if defined(_WIN32)
  mapping=CreateFileMappingA(INVALID_HANDLE_VALUE,nullptr,PAGE_READWRITE,0,(DWORD)mappingBytes,"Local\\PhunkshunzFasvaktPhasePairV140P");
  if(!mapping)return false;created=GetLastError()!=ERROR_ALREADY_EXISTS;
  ptr=static_cast<Shared*>(MapViewOfFile(mapping,FILE_MAP_ALL_ACCESS,0,0,mappingBytes));
  if(!ptr){CloseHandle(mapping);mapping=nullptr;return false;}
#else
  // POSIX shm names are user-scoped and mode 0600; no project filenames or paths are stored.
  // macOS POSIX name length is bounded; include UID.
  char name[32]{};auto uid=(unsigned)getuid();std::snprintf(name,sizeof(name),"/phk-fsv140p-%u",uid);
  int fd=shm_open(name,O_RDWR|O_CREAT|O_EXCL,0600);
  if(fd>=0){created=true;if(ftruncate(fd,(off_t)mappingBytes)!=0){::close(fd);shm_unlink(name);return false;}}
  else if(errno==EEXIST)fd=shm_open(name,O_RDWR,0600);
  if(fd<0)return false;struct stat st{};bool ok=false;
  for(int tries=0;tries<20;++tries){if(fstat(fd,&st)==0&&st.st_size==(off_t)mappingBytes&&st.st_uid==getuid()&&(st.st_mode&077)==0){ok=true;break;}std::this_thread::sleep_for(std::chrono::milliseconds(2));}
  if(!ok){::close(fd);return false;}
  void* addr=mmap(nullptr,mappingBytes,PROT_READ|PROT_WRITE,MAP_SHARED,fd,0);::close(fd);
  if(addr==MAP_FAILED)return false;ptr=static_cast<Shared*>(addr);
#endif
  if(created){new(ptr) Shared();ptr->magic.store(magicValue,std::memory_order_release);}
  for(int tries=0;tries<30&&ptr->magic.load(std::memory_order_acquire)!=magicValue;++tries)std::this_thread::sleep_for(std::chrono::milliseconds(2));
  if(ptr->magic.load(std::memory_order_acquire)!=magicValue){close();return false;}
  // Process-specific, instance-specific nonsecret lease ID. Never reuse 0.
  uint64_t pid=
#if defined(_WIN32)
  GetCurrentProcessId();
#else
  (uint64_t)getpid();
#endif
  token=(uint32_t)(now()^(pid*0x9e3779b9ull)^uint64_t(reinterpret_cast<uintptr_t>(this)))|1u;
  return true;
 }
 bool available()const{return ptr!=nullptr;}
 void close(){
  release();
  if(ptr){
#if defined(_WIN32)
   UnmapViewOfFile(ptr);
#else
   munmap(ptr,mappingBytes);
#endif
   ptr=nullptr;
  }
#if defined(_WIN32)
  if(mapping){CloseHandle(mapping);mapping=nullptr;}
#endif
 }
 void release(){
  if(!ptr||owned<0)return;
  auto& g=ptr->group[owned];uint64_t lease=g.lease.load(std::memory_order_acquire);
  while((uint32_t)lease==token&&!g.lease.compare_exchange_weak(lease,0,std::memory_order_acq_rel)){}
  owned=-1;lastEnd=0;ownEpoch=0;
 }
 State publish(int group,int64_t sample,double sr,const float* L,const float* R,int n,bool discontinuity=false){
  if(!ptr)return Unavailable;if(group<0||group>=(int)groups||!L||n<=0)return Waiting;
  if(owned!=group)release();
  auto& g=ptr->group[group];uint32_t t=nowMs();
  uint64_t lease=g.lease.load(std::memory_order_acquire);
  const uint32_t owner=(uint32_t)lease;
  if(owner!=token&&owner!=0&&uint32_t(t-(uint32_t)(lease>>32))<staleMs)return Collision;
  const uint64_t nextLease=(uint64_t(t)<<32)|token;
  if(!g.lease.compare_exchange_strong(lease,nextLease,std::memory_order_acq_rel))return Collision;
  if(owner!=token){owned=group;discontinuity=true;}
  uint32_t rate=(uint32_t)std::lround(sr);
  if(discontinuity||sample!=lastEnd||g.rate.load(std::memory_order_relaxed)!=rate||ownEpoch==0){
   g.rate.store(rate,std::memory_order_relaxed);
   ownEpoch=g.epoch.fetch_add(1,std::memory_order_acq_rel)+1;
  }
  lastEnd=sample+n;
  const uint64_t epoch=ownEpoch;
  for(int i=0;i<n;++i){
   if((uint32_t)g.lease.load(std::memory_order_acquire)!=token){owned=-1;return Collision;}
   uint64_t pos=(uint64_t)(sample+i);
   auto& f=g.reference[pos&mask];
   uint64_t seq=f.seq.load(std::memory_order_relaxed);if(seq&1)++seq;
   f.seq.exchange(seq+1,std::memory_order_acq_rel);
   float mono=.5f*(L[i]+(R?R[i]:L[i]));if(!std::isfinite(mono))mono=0;
   uint32_t bits;std::memcpy(&bits,&mono,sizeof(bits));
   f.epoch.store(epoch,std::memory_order_relaxed);f.time.store(pos,std::memory_order_relaxed);f.payload.store((uint64_t(token)<<32)|bits,std::memory_order_relaxed);
   f.seq.store(seq+2,std::memory_order_release);
  }
  return Linked;
 }
 State read(int group,int64_t sample,double sr,float* out,int n){
  if(!ptr)return Unavailable;
  if(group<0||group>=(int)groups||!out||n<=0)return Waiting;
  auto& g=ptr->group[group];uint64_t lease=g.lease.load(std::memory_order_acquire);uint32_t owner=(uint32_t)lease;
  uint32_t t=nowMs();
  if(owner==0||uint32_t(t-(uint32_t)(lease>>32))>=staleMs||g.rate.load(std::memory_order_acquire)!=(uint32_t)std::lround(sr))return Waiting;
  uint64_t epoch=g.epoch.load(std::memory_order_acquire);
  for(int i=0;i<n;++i){uint64_t pos=(uint64_t)(sample+i);auto& f=g.reference[pos&mask];uint64_t a=f.seq.load(std::memory_order_acquire);
   if(a&1||f.epoch.load(std::memory_order_relaxed)!=epoch||f.time.load(std::memory_order_relaxed)!=pos)return Waiting;
   uint64_t packed=f.payload.load(std::memory_order_relaxed);if((uint32_t)(packed>>32)!=owner)return Waiting;uint32_t bits=(uint32_t)packed;
   std::atomic_thread_fence(std::memory_order_acquire);if(a!=f.seq.load(std::memory_order_acquire))return Waiting;
   std::memcpy(out+i,&bits,sizeof(bits));
   if(!std::isfinite(out[i]))return Waiting;
  }
  if((uint32_t)g.lease.load(std::memory_order_acquire)!=owner||g.epoch.load(std::memory_order_acquire)!=epoch)return Waiting;
  return Linked;
 }
private:
 static uint64_t now(){return (uint64_t)std::chrono::duration_cast<std::chrono::nanoseconds>(std::chrono::steady_clock::now().time_since_epoch()).count();}
 static uint32_t nowMs(){return (uint32_t)(now()/1000000ull);}
 Shared* ptr=nullptr;uint32_t token=0;uint64_t ownEpoch=0;int owned=-1;int64_t lastEnd=0;
#if defined(_WIN32)
 HANDLE mapping=nullptr;
#endif
};
} // namespace fas
