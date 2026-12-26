#include "runtime.h"
static i64 _re[1];
static i64 _rs[8388608];

#include "cold.h"
int main(int argc, char** argv){i64 rax=0;p64 pax=0;i08 eax=0;_argc=argc;_argv=argv;art=(p64)_re;ars=(p64)_rs;ars_end=ars+sizeof(_rs)/sizeof(i64);are=(p64)_re;arv=ars+1025;do{{{{{pax=&ars[0];*pax=rax;i64 rbx=rax;p64 pbx=pax;{{rax=any_to_dec(4,0);i64 rbx=rax;p64 pbx=pax;{rax=any_to_dec(8,0);rax=any_to_add(rbx,rax);}}*pbx=rax;}}}}}}while(0);ally_loop_drain();return 0;}