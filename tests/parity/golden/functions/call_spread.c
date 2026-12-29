#include "runtime.h"
static i64 _re[1];
static i64 _rs[8388608];
static c32 _c0[]={99,111,110,115,111,108,101,0};static i64 _s0[4]={0,(i64)_c0,(i64)(sizeof(_c0)/sizeof(c32)-1),(i64)&fun_of_str};
static c32 _c1[]={112,114,105,110,116,0};static i64 _s1[4]={0,(i64)_c1,(i64)(sizeof(_c1)/sizeof(c32)-1),(i64)&fun_of_str};
static i64 fun0(i64,p64,p64);static i64 fun0_i(i64,p64,p64);static i64 fun0_i(i64 arc,p64 arv,p64 art){art=env_to_get(art,p64);i64 rax=0;p64 pax=0;i08 eax=0;do{{{{p64 agv=arv;{{{rax=0<arc?agv[0]:null;pax=&arv[0];*pax=rax;}{rax=1<arc?agv[1]:null;pax=&arv[1];*pax=rax;}{rax=2<arc?agv[2]:null;pax=&arv[2];*pax=rax;}}}}_ts1:;{{{{i64 rsi=0;i64 rdi=3;p64 rsp;p64 rbp=arr_lit_new(rdi,&rsp);len_to_set(rbp,rdi);{{{{pax=&arv[0];rax=*pax;}rsp[0]=rax;}{{pax=&arv[1];rax=*pax;}rsp[1]=rax;}{{pax=&arv[2];rax=*pax;}rsp[2]=rax;}}rax=mem_to_any(rbp);}}}}}}}}while(0);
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
int main(int argc, char** argv){i64 rax=0;p64 pax=0;i08 eax=0;_argc=argc;_argv=argv;art=(p64)_re;ars=(p64)_rs;ars_end=ars+sizeof(_rs)/sizeof(i64);are=(p64)_re;arv=ars+1027;do{{{{{i64 mod_v=mod_sys();p64 pbx=&mod_v;{p64 mod=any_to_obj(*pbx,1);rax=str_to_any(_s0);static i64 rsi;p64 slt;rax=any_to_key(rax,*pbx,&slt,mod,&rsi,rsi,0);pax=slt;pax=&ars[0];*pax=rax;}}}{{pax=&ars[1];*pax=rax;i64 rbx=rax;p64 pbx=pax;{i64 rsi=0;i64 rdi=2;p64 rsp;p64 rbp=arr_lit_new(rdi,&rsp);len_to_set(rbp,rdi);{{{{rax=any_to_dec(7,0);}rsp[0]=rax;}{{rax=any_to_dec(8,0);}rsp[1]=rax;}}rax=mem_to_any(rbp);}*pbx=rax;}}}{{pax=&ars[0];rax=*pax;i64 _br=rax;static i64 _bf0;i64 rbx;p64 pbx=0;if(_bf0)rbx=_bf0;else{rbx=_br;pbx=any_to_obj(rbx,1);rax=str_to_any(_s1);static i64 rsi;p64 slt;rax=any_to_key(rax,rbx,&slt,pbx,&rsi,rsi,0);pax=slt;_bf0=rax;rbx=rax;}{i64 _sv0=call_recv_get();call_recv_set(_br);i64 rsi=0;i64 rdi=1;p64 rbp=0;p64 rsp=arv+2;{{{{{i64 rbx=rax;p64 pbx=pax;{{pax=&ars[1];rax=*pax;}rbx=any_to_mat(rax,rax,rbp,rsp,rsi+0,rdi);rsi+=rbx-1;rdi+=rbx-1;if(rbp)rsp=mem_to_get(rbp,p64);}}}}}}pbx=any_to_obj(rbx,1);rax=fun_to_get(pbx,x64)(rdi,rsp,pbx);call_recv_set(_sv0);}}}{{pax=&ars[0];rax=*pax;i64 _br=rax;static i64 _bf1;i64 rbx;p64 pbx=0;if(_bf1)rbx=_bf1;else{rbx=_br;pbx=any_to_obj(rbx,1);rax=str_to_any(_s1);static i64 rsi;p64 slt;rax=any_to_key(rax,rbx,&slt,pbx,&rsi,rsi,0);pax=slt;_bf1=rax;rbx=rax;}{i64 _sv1=call_recv_get();call_recv_set(_br);i64 rsi=0;i64 rdi=3;p64 rbp=0;p64 rsp=arv+2;{{{{rax=any_to_dec(1,0);}rsp[0]=rax;}{{{i64 rbx=rax;p64 pbx=pax;{{pax=&ars[1];rax=*pax;}rbx=any_to_mat(rax,rax,rbp,rsp,rsi+1,rdi);rsi+=rbx-1;rdi+=rbx-1;if(rbp)rsp=mem_to_get(rbp,p64);}}}}{{rax=any_to_dec(9,0);}rsp[2+rsi]=rax;}}}pbx=any_to_obj(rbx,1);rax=fun_to_get(pbx,x64)(rdi,rsp,pbx);call_recv_set(_sv1);}}}{{pax=&ars[0];rax=*pax;i64 _br=rax;static i64 _bf2;i64 rbx;p64 pbx=0;if(_bf2)rbx=_bf2;else{rbx=_br;pbx=any_to_obj(rbx,1);rax=str_to_any(_s1);static i64 rsi;p64 slt;rax=any_to_key(rax,rbx,&slt,pbx,&rsi,rsi,0);pax=slt;_bf2=rax;rbx=rax;}{i64 _sv2=call_recv_get();call_recv_set(_br);i64 rsi=0;i64 rdi=1;p64 rbp=0;p64 rsp=arv+2;{{{{i64 rsi=0;i64 rdi=2;p64 rsp;p64 rbp=arr_lit_new(rdi,&rsp);len_to_set(rbp,rdi);{{{{rax=any_to_dec(0,0);}rsp[0]=rax;}{{{i64 rbx=rax;p64 pbx=pax;{{pax=&ars[1];rax=*pax;}rbx=any_to_mat(rax,rax,rbp,rsp,rsi+1,rdi);rsi+=rbx-1;rdi+=rbx-1;if(rbp)rsp=mem_to_get(rbp,p64);}}}}}rax=mem_to_any(rbp);}}rsp[0]=rax;}}}pbx=any_to_obj(rbx,1);rax=fun_to_get(pbx,x64)(rdi,rsp,pbx);call_recv_set(_sv2);}}}{{pax=&ars[2];*pax=rax;i64 rbx=rax;p64 pbx=pax;{{static i64 rbp[4];fun_to_set(rbp,&fun0);len_to_set(rbp,3);env_to_set(rbp,art);rax=fun_to_any(rbp);}*pbx=rax;}}}{{pax=&ars[0];rax=*pax;i64 _br=rax;static i64 _bf3;i64 rbx;p64 pbx=0;if(_bf3)rbx=_bf3;else{rbx=_br;pbx=any_to_obj(rbx,1);rax=str_to_any(_s1);static i64 rsi;p64 slt;rax=any_to_key(rax,rbx,&slt,pbx,&rsi,rsi,0);pax=slt;_bf3=rax;rbx=rax;}{i64 _sv3=call_recv_get();call_recv_set(_br);i64 rsi=0;i64 rdi=2;p64 rbp=0;p64 rsp=arv+3;{{{{{pax=&ars[2];rax=*pax;i64 rbx=rax;p64 pbx=0;{i64 rsi=0;i64 rdi=2;p64 rbp=0;p64 rsp=arv+5;{{{{{i64 rbx=rax;p64 pbx=pax;{{pax=&ars[1];rax=*pax;}rbx=any_to_mat(rax,rax,rbp,rsp,rsi+0,rdi);rsi+=rbx-1;rdi+=rbx-1;if(rbp)rsp=mem_to_get(rbp,p64);}}}}{{rax=any_to_dec(3,0);}rsp[1+rsi]=rax;}}}pbx=any_to_obj(rbx,1);rax=fun0_i(rdi,rsp,pbx);
#if !defined(__clang__) || defined(__TINYC__)
rax=ally_tail_finish(rax);
#endif
}}}rsp[0]=rax;}{{{pax=&ars[2];rax=*pax;i64 rbx=rax;p64 pbx=0;{i64 rsi=0;i64 rdi=2;p64 rbp=0;p64 rsp=arv+5;{{{{rax=any_to_dec(0,0);}rsp[0]=rax;}{{{i64 rbx=rax;p64 pbx=pax;{{pax=&ars[1];rax=*pax;}rbx=any_to_mat(rax,rax,rbp,rsp,rsi+1,rdi);rsi+=rbx-1;rdi+=rbx-1;if(rbp)rsp=mem_to_get(rbp,p64);}}}}}}pbx=any_to_obj(rbx,1);rax=fun0_i(rdi,rsp,pbx);
#if !defined(__clang__) || defined(__TINYC__)
rax=ally_tail_finish(rax);
#endif
}}}rsp[1]=rax;}}}pbx=any_to_obj(rbx,1);rax=fun_to_get(pbx,x64)(rdi,rsp,pbx);call_recv_set(_sv3);}}}}}}while(0);ally_loop_drain();return 0;}