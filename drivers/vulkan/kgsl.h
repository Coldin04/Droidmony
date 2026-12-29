

// A compression mode does not by itself imply a GPU fault. Only test builds
// opt into the workaround for KGSL's UBWC 3 layout.
enum class HpsPolicy { normal, direct, off };
#include "kgsl_policy.h"
static constexpr HpsPolicy kgsl_policy(u32 mode,HpsPolicy requested){
    constexpr u32 KGSL_UBWC_3_0=3;
    return mode==KGSL_UBWC_3_0?requested:HpsPolicy::normal;
}
static HpsPolicy hps_policy;
static bool turnip_sysmem(){
    const char *old=getenv("TU_DEBUG");
    char *flags=nullptr;
    if(asprintf(&flags,"%s%ssysmem,noubwc",old?old:"",old&&*old?",":"")<0)return false;
    bool ok=setenv("TU_DEBUG",flags,1)==0;
    free(flags);
    return ok;
}
// Read the same compression mode as Turnip. The guest sees the device node
// but not necessarily the host's sysfs tree. Zero means unknown.
static u32 kgsl_ubwc(int fd){
    struct Property { u32 type; void *value; size_t size; };
    constexpr u32 KGSL_PROP_UBWC_MODE=0x1b;
    u32 mode=0;
    Property prop={KGSL_PROP_UBWC_MODE,&mode,sizeof mode};
    int r;
    do r=ioctl(fd,_IOWR(9,2,Property),&prop); while(r<0&&errno==EINTR);
    return r==0?mode:0;
}
