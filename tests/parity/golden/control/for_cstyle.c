#include "runtime.h"
static i64 _re[1];
static i64 _rs[8388608];
static c32 _c0[]={99,111,110,115,111,108,101,0};static i64 _s0[4]={0,(i64)_c0,(i64)(sizeof(_c0)/sizeof(c32)-1),(i64)&fun_of_str};
static c32 _c1[]={112,114,105,110,116,0};static i64 _s1[4]={0,(i64)_c1,(i64)(sizeof(_c1)/sizeof(c32)-1),(i64)&fun_of_str};

#include "runtime-noinline.h"
int main(int argc, char** argv){i64 rax=0;p64 pax=0;i08 eax=0;_argc=argc;_argv=argv;art=(p64)_re;ars=(p64)_rs;ars_end=ars+sizeof(_rs)/sizeof(i64);are=(p64)_re;arv=ars+1026;do{{{{{i64 mod_v=mod_sys();p64 pbx=&mod_v;{p64 mod=any_to_obj(*pbx,1);rax=str_to_any(_s0);static i64 rsi;p64 slt;rax=any_to_key(rax,*pbx,&slt,mod,&rsi,rsi,0);pax=slt;pax=&ars[0];*pax=rax;}}}{i64 rsi=0;i64 rdi=2;i64 f1[8]={0};p64 rbp=f1;p64 rsp=rbp+6;{{{
#include "runtime-inline.h"
{i64 rsi=0;i64 rdi=0;p64 rbp=0;{pax=&f1[7];*pax=rax;i64 rbx=rax;p64 pbx=pax;{rax=any_to_dec(0,0);*pbx=rax;}}while(1){{pax=&f1[7];rax=*pax;i64 rbx=rax;p64 pbx=pax;{rax=any_to_dec(3,0);rax=any_to_ltn(rbx,rax);}}i64 zfg=any_to_bit(rax,i64);if(!zfg)break;{{{{{pax=&ars[0];rax=*pax;i64 _br=rax;static i64 _bf0;i64 rbx;p64 pbx=0;if(_bf0)rbx=_bf0;else{rbx=_br;pbx=any_to_obj(rbx,1);rax=str_to_any(_s1);static i64 rsi;p64 slt;rax=any_to_key(rax,rbx,&slt,pbx,&rsi,rsi,0);pax=slt;_bf0=rax;rbx=rax;}{i64 _sv0=call_recv_get();call_recv_set(_br);i64 rsi=0;i64 rdi=1;p64 rbp=0;p64 rsp=arv+2;{{{{pax=&f1[7];rax=*pax;}rsp[0]=rax;}}}pbx=any_to_obj(rbx,1);rax=fun_to_get(pbx,x64)(rdi,rsp,pbx);call_recv_set(_sv0);}}}}}}{pax=&f1[7];rax=*pax;i64 rbx=rax;p64 pbx=pax;{rbx=*pax=any_to_add(rbx,any_to_dec(1,0));}}}}
#include "runtime-noinline.h"
}}}}{{pax=&ars[1];*pax=rax;i64 rbx=rax;p64 pbx=pax;{rax=any_to_dec(0,0);*pbx=rax;}}}{{{{
#include "runtime-inline.h"
{i64 _lv1_0=arv[2];i64 _lv1_1=arv[3];i64 _lv1_2=ars[1];_lv1_0=any_to_dec(0,0);if(1&&(i08)_lv1_0!=-128&&(i08)_lv1_1!=-128&&(i08)_lv1_2!=-128&&(_lv1_0&255)==0){i64 _li=_lv1_0>>8;i64 _ll=4;{
#if defined(__clang__)
#pragma clang loop unroll_count(8)
#endif
while((_li<_ll)){{_lv1_1=any_to_dec(0,0);
#if defined(__clang__)
#pragma clang loop unroll_count(8)
#endif
while((val_order(_lv1_1,any_to_dec(4,0))<0)){_lv1_2=({i64 _na=_lv1_2;((i08)_na!=-128)?num_add(_na,any_to_dec(1,0),1):any_to_add(_na,any_to_dec(1,0));});_lv1_1=({i64 _na=_lv1_1;((i08)_na!=-128)?num_add(_na,any_to_dec(1,0),1):any_to_add(_na,any_to_dec(1,0));});}}if(_li>=36028797018963967LL){_lv1_0=cof_to_dec(_li);_lv1_0=any_to_add(_lv1_0,any_to_dec(1,0));goto _ln1;}_li++;}}_lv1_0=cof_to_dec(_li);goto _ld1;}_ln1:;{
#if defined(__clang__)
#pragma clang loop unroll_count(8)
#endif
while((val_order(_lv1_0,any_to_dec(4,0))<0)){_lv1_1=any_to_dec(0,0);{_lv1_1=any_to_dec(0,0);
#if defined(__clang__)
#pragma clang loop unroll_count(8)
#endif
while((val_order(_lv1_1,any_to_dec(4,0))<0)){_lv1_2=({i64 _na=_lv1_2;((i08)_na!=-128)?num_add(_na,any_to_dec(1,0),1):any_to_add(_na,any_to_dec(1,0));});_lv1_1=({i64 _na=_lv1_1;((i08)_na!=-128)?num_add(_na,any_to_dec(1,0),1):any_to_add(_na,any_to_dec(1,0));});}}_lv1_0=any_to_add(_lv1_0,any_to_dec(1,0));}}_ld1:;arv[2]=_lv1_0;arv[3]=_lv1_1;ars[1]=_lv1_2;}
#include "runtime-noinline.h"
}}}}{{pax=&ars[0];rax=*pax;i64 _br=rax;static i64 _bf1;i64 rbx;p64 pbx=0;if(_bf1)rbx=_bf1;else{rbx=_br;pbx=any_to_obj(rbx,1);rax=str_to_any(_s1);static i64 rsi;p64 slt;rax=any_to_key(rax,rbx,&slt,pbx,&rsi,rsi,0);pax=slt;_bf1=rax;rbx=rax;}{i64 _sv1=call_recv_get();call_recv_set(_br);i64 rsi=0;i64 rdi=1;p64 rbp=0;p64 rsp=arv+2;{{{{pax=&ars[1];rax=*pax;}rsp[0]=rax;}}}pbx=any_to_obj(rbx,1);rax=fun_to_get(pbx,x64)(rdi,rsp,pbx);call_recv_set(_sv1);}}}}}}while(0);ally_loop_drain();return 0;}