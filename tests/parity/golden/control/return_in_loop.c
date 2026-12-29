#include "runtime.h"
static i64 _re[1];
static i64 _rs[8388608];
static c32 _c0[]={99,111,110,115,111,108,101,0};static i64 _s0[4]={0,(i64)_c0,(i64)(sizeof(_c0)/sizeof(c32)-1),(i64)&fun_of_str};
static c32 _c1[]={112,114,105,110,116,0};static i64 _s1[4]={0,(i64)_c1,(i64)(sizeof(_c1)/sizeof(c32)-1),(i64)&fun_of_str};
static i64 fun0(i64,p64,p64);static i64 fun0_i(i64,p64,p64);static i64 fun0_i(i64 arc,p64 arv,p64 art){art=env_to_get(art,p64);i64 rax=0;p64 pax=0;i08 eax=0;do{i64 rsi=0;i64 rdi=2;i64 f1[8]={0};p64 rbp=f1;p64 rsp=rbp+6;{{{p64 agv=arv;{{{rax=0<arc?agv[0]:null;pax=&f1[6];*pax=rax;}}}}_ts1:;{{{{{pax=&f1[7];*pax=rax;i64 rbx=rax;p64 pbx=pax;{rax=any_to_dec(0,0);*pbx=rax;}}}{i64 rsi=0;i64 rdi=2;i64 f2[8]={0};p64 rbp=f2;p64 rsp=rbp+6;{{{while(1){{pax=&f1[7];rax=*pax;i64 rbx=rax;p64 pbx=pax;{rax=any_to_dec(10,0);rax=any_to_ltn(rbx,rax);}}i64 zfg=any_to_bit(rax,i64);if(!zfg)break;{i64 rsi=0;i64 rdi=2;i64 f3[8]={0};p64 rbp=f3;p64 rsp=rbp+6;{{{i64 rsi=0;i64 rdi=2;i64 f4[8]={0};p64 rbp=f4;p64 rsp=rbp+6;{{{{pax=&f1[7];rax=*pax;i64 rbx=rax;p64 pbx=pax;{pax=&f1[6];rax=*pax;rax=any_to_cmp(rbx,rax);}}i64 zfg=any_to_bit(rax,i64);if(zfg){{{{pax=&f1[7];rax=*pax;return rax;}}}}}}}}{{pax=&f1[7];rax=*pax;i64 rbx=rax;p64 pbx=pax;{rax=any_to_dec(1,0);rax=any_to_add(rbx,rax);*pbx=rax;}}}}}}}}}}}{{rax=0;i64 rbx=rax;p64 pbx=pax;{rax=any_to_dec(1,0);rax=any_to_sub(rbx,rax);}}return rax;}}}}}}}while(0);
#if defined(__clang__) && !defined(__TINYC__)
return rax;
#else
return ally_tail_finish(rax);
#endif
}static i64 fun0_i(i64,p64,p64);
static i64 fun0(i64 arc,p64 arv,p64 art){if(ally_tail_body()){
#if defined(__clang__) && !defined(__TINYC__)
ally_musttail return fun0_i(arc,arv,art);
#else
return fun0_i(arc,arv,art);
#endif
}return ally_enter(fun0_i,arc,arv,art);}

#include "runtime-noinline.h"
int main(int argc, char** argv){i64 rax=0;p64 pax=0;i08 eax=0;_argc=argc;_argv=argv;art=(p64)_re;ars=(p64)_rs;ars_end=ars+sizeof(_rs)/sizeof(i64);are=(p64)_re;arv=ars+1026;do{{{{{i64 mod_v=mod_sys();p64 pbx=&mod_v;{p64 mod=any_to_obj(*pbx,1);rax=str_to_any(_s0);static i64 rsi;p64 slt;rax=any_to_key(rax,*pbx,&slt,mod,&rsi,rsi,0);pax=slt;pax=&ars[0];*pax=rax;}}}{{pax=&ars[1];*pax=rax;i64 rbx=rax;p64 pbx=pax;{{p64 rbp=new_to_get(0,8);blk_kind_set(rbp,KIND_FUN);fun_to_set(rbp,&fun0);len_to_set(rbp,1);env_to_set(rbp,art);rax=fun_to_any(rbp);}*pbx=rax;}}}{{pax=&ars[0];rax=*pax;i64 _br=rax;static i64 _bf1;i64 rbx;p64 pbx=0;if(_bf1)rbx=_bf1;else{rbx=_br;pbx=any_to_obj(rbx,1);rax=str_to_any(_s1);static i64 rsi;p64 slt;rax=any_to_key(rax,rbx,&slt,pbx,&rsi,rsi,0);pax=slt;_bf1=rax;rbx=rax;}{i64 _sv1=call_recv_get();call_recv_set(_br);i64 rsi=0;i64 rdi=1;p64 rbp=0;p64 rsp=arv+2;{{{{{i64 _il2[2]={0};{rax=any_to_dec(3,0);_il2[0]=rax;}{{{{{pax=&_il2[1];*pax=rax;i64 rbx=rax;p64 pbx=pax;{rax=any_to_dec(0,0);*pbx=rax;}}}{i64 rsi=0;i64 rdi=2;i64 f5[8]={0};p64 rbp=f5;p64 rsp=rbp+6;{{{
#include "runtime-inline.h"
while(1){{pax=&_il2[1];rax=*pax;i64 rbx=rax;p64 pbx=pax;{rax=any_to_dec(10,0);rax=any_to_ltn(rbx,rax);}}i64 zfg=any_to_bit(rax,i64);if(!zfg)break;{i64 rsi=0;i64 rdi=2;i64 f6[8]={0};p64 rbp=f6;p64 rsp=rbp+6;{{{i64 rsi=0;i64 rdi=2;i64 f7[8]={0};p64 rbp=f7;p64 rsp=rbp+6;{{{{pax=&_il2[1];rax=*pax;i64 rbx=rax;p64 pbx=pax;{pax=&_il2[0];rax=*pax;rax=any_to_cmp(rbx,rax);}}i64 zfg=any_to_bit(rax,i64);if(zfg){{{{pax=&_il2[1];rax=*pax;goto _ie2;}}}}}}}}{{pax=&_il2[1];rax=*pax;i64 rbx=rax;p64 pbx=pax;{rax=any_to_dec(1,0);rax=any_to_add(rbx,rax);*pbx=rax;}}}}}}}
#include "runtime-noinline.h"
}}}}{{rax=0;i64 rbx=rax;p64 pbx=pax;{rax=any_to_dec(1,0);rax=any_to_sub(rbx,rax);}}goto _ie2;}}}}_ie2:;}}rsp[0]=rax;}}}pbx=any_to_obj(rbx,1);rax=fun_to_get(pbx,x64)(rdi,rsp,pbx);call_recv_set(_sv1);}}}{{pax=&ars[0];rax=*pax;i64 _br=rax;static i64 _bf4;i64 rbx;p64 pbx=0;if(_bf4)rbx=_bf4;else{rbx=_br;pbx=any_to_obj(rbx,1);rax=str_to_any(_s1);static i64 rsi;p64 slt;rax=any_to_key(rax,rbx,&slt,pbx,&rsi,rsi,0);pax=slt;_bf4=rax;rbx=rax;}{i64 _sv4=call_recv_get();call_recv_set(_br);i64 rsi=0;i64 rdi=1;p64 rbp=0;p64 rsp=arv+2;{{{{{i64 _il5[2]={0};{rax=any_to_dec(99,0);_il5[0]=rax;}{{{{{pax=&_il5[1];*pax=rax;i64 rbx=rax;p64 pbx=pax;{rax=any_to_dec(0,0);*pbx=rax;}}}{i64 rsi=0;i64 rdi=2;i64 f8[8]={0};p64 rbp=f8;p64 rsp=rbp+6;{{{
#include "runtime-inline.h"
while(1){{pax=&_il5[1];rax=*pax;i64 rbx=rax;p64 pbx=pax;{rax=any_to_dec(10,0);rax=any_to_ltn(rbx,rax);}}i64 zfg=any_to_bit(rax,i64);if(!zfg)break;{i64 rsi=0;i64 rdi=2;i64 f9[8]={0};p64 rbp=f9;p64 rsp=rbp+6;{{{i64 rsi=0;i64 rdi=2;i64 f10[8]={0};p64 rbp=f10;p64 rsp=rbp+6;{{{{pax=&_il5[1];rax=*pax;i64 rbx=rax;p64 pbx=pax;{pax=&_il5[0];rax=*pax;rax=any_to_cmp(rbx,rax);}}i64 zfg=any_to_bit(rax,i64);if(zfg){{{{pax=&_il5[1];rax=*pax;goto _ie5;}}}}}}}}{{pax=&_il5[1];rax=*pax;i64 rbx=rax;p64 pbx=pax;{rax=any_to_dec(1,0);rax=any_to_add(rbx,rax);*pbx=rax;}}}}}}}
#include "runtime-noinline.h"
}}}}{{rax=0;i64 rbx=rax;p64 pbx=pax;{rax=any_to_dec(1,0);rax=any_to_sub(rbx,rax);}}goto _ie5;}}}}_ie5:;}}rsp[0]=rax;}}}pbx=any_to_obj(rbx,1);rax=fun_to_get(pbx,x64)(rdi,rsp,pbx);call_recv_set(_sv4);}}}}}}while(0);ally_loop_drain();return 0;}