#include "runtime.h"
static i64 _re[1];
static i64 _rs[8388608];
static unsigned char _c0[]={99,111,110,115,111,108,101,0};static i64 _s0[4]={0,(i64)_c0,(i64)(sizeof(_c0)-1),(i64)&fun_of_str};
static unsigned char _c1[]={112,114,105,110,116,0};static i64 _s1[4]={0,(i64)_c1,(i64)(sizeof(_c1)-1),(i64)&fun_of_str};
static unsigned char _c2[]={101,108,108,0};static i64 _s2[4]={0,(i64)_c2,(i64)(sizeof(_c2)-1),(i64)&fun_of_str};
static unsigned char _c3[]={0};static i64 _s3[4]={0,(i64)_c3,(i64)(sizeof(_c3)-1),(i64)&fun_of_str};
static unsigned char _c4[]={115,111,117,114,99,101,0};static i64 _s4[4]={0,(i64)_c4,(i64)(sizeof(_c4)-1),(i64)&fun_of_str};
static unsigned char _c5[]={102,108,97,103,115,0};static i64 _s5[4]={0,(i64)_c5,(i64)(sizeof(_c5)-1),(i64)&fun_of_str};
static unsigned char _c6[]={97,92,47,98,0};static i64 _s6[4]={0,(i64)_c6,(i64)(sizeof(_c6)-1),(i64)&fun_of_str};
static unsigned char _c7[]={97,0};static i64 _s7[4]={0,(i64)_c7,(i64)(sizeof(_c7)-1),(i64)&fun_of_str};
static unsigned char _c8[]={105,0};static i64 _s8[4]={0,(i64)_c8,(i64)(sizeof(_c8)-1),(i64)&fun_of_str};
static unsigned char _rc0[]={101,108,108,0};static unsigned char _rk0[]={0};static i64 _rb0[]={1,101,1,108,1,108,11,0};
static i64 _rm0[]={0,0,1,1,1,0,3,101,0,1,101,0,0,0,0,0,0,0,0,137438953472,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,1,3,0,0,0,1,2,65,77,0,-1,1,0,101,0,1,2,108,0,1,4,108,0,0};
static i64 _r0[10]={(i64)_rc0,(i64)(sizeof(_rc0)-1),(i64)_rk0,(i64)(sizeof(_rk0)-1),(i64)_rb0,7,0,0,0,(i64)_rm0};
static i64 _ri0;
static unsigned char _rc1[]={97,92,47,98,0};static unsigned char _rk1[]={0};static i64 _rb1[]={1,97,1,47,1,98,11,0};
static i64 _rm1[]={0,0,1,1,1,1,3,47,0,1,47,0,0,0,0,0,0,0,140737488355328,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,1,3,0,0,0,1,2,65,77,0,-1,1,0,97,0,1,2,47,0,1,4,98,0,0};
static i64 _r1[10]={(i64)_rc1,(i64)(sizeof(_rc1)-1),(i64)_rk1,(i64)(sizeof(_rk1)-1),(i64)_rb1,7,0,0,0,(i64)_rm1};
static i64 _ri1;
static unsigned char _rc2[]={97,0};static unsigned char _rk2[]={105,0};static i64 _rb2[]={1,65,11,0};
static i64 _rm2[]={0,0,1,1,2,0,1,65,0,1,65,0,0,0,0,0,0,0,0,2,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,1,1,0,0,0,0,0,65,69,0,-1,1,0,65,0,0};
static i64 _r2[10]={(i64)_rc2,(i64)(sizeof(_rc2)-1),(i64)_rk2,(i64)(sizeof(_rk2)-1),(i64)_rb2,3,0,2,0,(i64)_rm2};
static i64 _ri2;
static i64 _st0[16] __attribute__((section("__DATA,__allyst"), aligned(16)));
static i64 _st1[16] __attribute__((section("__DATA,__allyst"), aligned(16)));
static i64 _st2[16] __attribute__((section("__DATA,__allyst"), aligned(16)));
static i64 _st3[16] __attribute__((section("__DATA,__allyst"), aligned(16)));
static i64 _st4[16] __attribute__((section("__DATA,__allyst"), aligned(16)));
static i64 _st5[16] __attribute__((section("__DATA,__allyst"), aligned(16)));
static i64 _st6[16] __attribute__((section("__DATA,__allyst"), aligned(16)));

#include "runtime-noinline.h"
int main(int argc, char** argv){i64 rax=0;p64 pax=0;i08 eax=0;_argc=argc;_argv=argv;art=(p64)_re;ars=(p64)_rs;ars_end=ars+sizeof(_rs)/sizeof(i64);are=(p64)_re;arv=ars+1025;rex_static_fill(_st0,_r0,str_to_any(_s2),str_to_any(_s3),str_to_any(_s4),str_to_any(_s5));rex_static_fill(_st1,_r0,str_to_any(_s0),str_to_any(_s0),str_to_any(_s0),str_to_any(_s0));rex_static_fill(_st2,_r1,str_to_any(_s6),str_to_any(_s3),str_to_any(_s4),str_to_any(_s5));rex_static_fill(_st3,_r0,str_to_any(_s0),str_to_any(_s0),str_to_any(_s0),str_to_any(_s0));rex_static_fill(_st4,_r2,str_to_any(_s7),str_to_any(_s8),str_to_any(_s4),str_to_any(_s5));rex_static_fill(_st5,_r0,str_to_any(_s0),str_to_any(_s0),str_to_any(_s0),str_to_any(_s0));rex_static_fill(_st6,_r0,str_to_any(_s2),str_to_any(_s3),str_to_any(_s4),str_to_any(_s5));do{{{{{i64 mod_v=mod_sys();p64 pbx=&mod_v;{p64 mod=any_to_obj(*pbx,1);rax=str_to_any(_s0);static i64 rsi;p64 slt;rax=any_to_key(rax,*pbx,&slt,mod,&rsi,rsi,0);pax=slt;pax=&ars[0];*pax=rax;}}}{{pax=&ars[0];rax=*pax;i64 _br=rax;static i64 _bf0;i64 rbx;p64 pbx=0;if(_bf0)rbx=_bf0;else{rbx=_br;pbx=any_to_obj(rbx,1);rax=str_to_any(_s1);static i64 rsi;p64 slt;rax=any_to_key(rax,rbx,&slt,pbx,&rsi,rsi,0);pax=slt;_bf0=rax;rbx=rax;}{i64 _sv0=call_recv_get();call_recv_set(_br);i64 rsi=0;i64 rdi=1;p64 rbp=0;p64 rsp=arv+1;{{{{{i64 rbx=rax;p64 pbx=pax;{rax=sub_to_any(_st0+2);rax=any_to_tof(rax,0);}}}rsp[0]=rax;}}}pbx=any_to_obj(rbx,1);rax=fun_to_get(pbx,x64)(rdi,rsp,pbx);call_recv_set(_sv0);}}}{{pax=&ars[0];rax=*pax;i64 _br=rax;static i64 _bf1;i64 rbx;p64 pbx=0;if(_bf1)rbx=_bf1;else{rbx=_br;pbx=any_to_obj(rbx,1);rax=str_to_any(_s1);static i64 rsi;p64 slt;rax=any_to_key(rax,rbx,&slt,pbx,&rsi,rsi,0);pax=slt;_bf1=rax;rbx=rax;}{i64 _sv1=call_recv_get();call_recv_set(_br);i64 rsi=0;i64 rdi=1;p64 rbp=0;p64 rsp=arv+1;{{{{rax=any_to_dec(222934,0);}rsp[0]=rax;}}}pbx=any_to_obj(rbx,1);rax=fun_to_get(pbx,x64)(rdi,rsp,pbx);call_recv_set(_sv1);}}}{{pax=&ars[0];rax=*pax;i64 _br=rax;static i64 _bf2;i64 rbx;p64 pbx=0;if(_bf2)rbx=_bf2;else{rbx=_br;pbx=any_to_obj(rbx,1);rax=str_to_any(_s1);static i64 rsi;p64 slt;rax=any_to_key(rax,rbx,&slt,pbx,&rsi,rsi,0);pax=slt;_bf2=rax;rbx=rax;}{i64 _sv2=call_recv_get();call_recv_set(_br);i64 rsi=0;i64 rdi=1;p64 rbp=0;p64 rsp=arv+1;{{{{rax=sub_to_any(_st2+2);}rsp[0]=rax;}}}pbx=any_to_obj(rbx,1);rax=fun_to_get(pbx,x64)(rdi,rsp,pbx);call_recv_set(_sv2);}}}{{pax=&ars[0];rax=*pax;i64 _br=rax;static i64 _bf3;i64 rbx;p64 pbx=0;if(_bf3)rbx=_bf3;else{rbx=_br;pbx=any_to_obj(rbx,1);rax=str_to_any(_s1);static i64 rsi;p64 slt;rax=any_to_key(rax,rbx,&slt,pbx,&rsi,rsi,0);pax=slt;_bf3=rax;rbx=rax;}{i64 _sv3=call_recv_get();call_recv_set(_br);i64 rsi=0;i64 rdi=1;p64 rbp=0;p64 rsp=arv+1;{{{{rax=sub_to_any(_st4+2);}rsp[0]=rax;}}}pbx=any_to_obj(rbx,1);rax=fun_to_get(pbx,x64)(rdi,rsp,pbx);call_recv_set(_sv3);}}}{{pax=&ars[0];rax=*pax;i64 _br=rax;static i64 _bf4;i64 rbx;p64 pbx=0;if(_bf4)rbx=_bf4;else{rbx=_br;pbx=any_to_obj(rbx,1);rax=str_to_any(_s1);static i64 rsi;p64 slt;rax=any_to_key(rax,rbx,&slt,pbx,&rsi,rsi,0);pax=slt;_bf4=rax;rbx=rax;}{i64 _sv4=call_recv_get();call_recv_set(_br);i64 rsi=0;i64 rdi=1;p64 rbp=0;p64 rsp=arv+1;{{{{rax=sub_to_any(_st6+2);}rsp[0]=rax;}}}pbx=any_to_obj(rbx,1);rax=fun_to_get(pbx,x64)(rdi,rsp,pbx);call_recv_set(_sv4);}}}}}}while(0);ally_loop_drain();return 0;}