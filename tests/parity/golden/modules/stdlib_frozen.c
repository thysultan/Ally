#include "runtime.h"
static i64 _re[1];
static i64 _rs[8388608];
static c32 _c0[]={99,111,110,115,111,108,101,0};static i64 _s0[4]={0,(i64)_c0,(i64)(sizeof(_c0)/sizeof(c32)-1),(i64)&fun_of_str};
static c32 _c1[]={97,100,100,0};static i64 _s1[4]={0,(i64)_c1,(i64)(sizeof(_c1)/sizeof(c32)-1),(i64)&fun_of_str};
static c32 _c2[]={112,114,105,110,116,0};static i64 _s2[4]={0,(i64)_c2,(i64)(sizeof(_c2)/sizeof(c32)-1),(i64)&fun_of_str};
static c32 _c3[]={115,113,114,116,0};static i64 _s3[4]={0,(i64)_c3,(i64)(sizeof(_c3)/sizeof(c32)-1),(i64)&fun_of_str};
static i64 fun0(i64,p64,p64);static i64 fun0_i(i64,p64,p64);static i64 fun1(i64,p64,p64);static i64 fun1_i(i64,p64,p64);static i64 fun2(i64,p64,p64);static i64 fun2_i(i64,p64,p64);static i64 fun0_i(i64 arc,p64 arv,p64 art){art=env_to_get(art,p64);i64 rax=0;p64 pax=0;i08 eax=0;do{{{{p64 agv=arv;{{{rax=0<arc?agv[0]:null;pax=&arv[0];*pax=rax;}{rax=1<arc?agv[1]:null;pax=&arv[1];*pax=rax;}}}}_ts1:;{{{{{pax=&arv[0];rax=*pax;i64 rbx=rax;p64 pbx=pax;{pax=&arv[1];rax=*pax;rax=any_to_add(rbx,rax);}}return rax;}}}}}}}while(0);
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
static i64 fun1_i(i64 arc,p64 arv,p64 art){art=env_to_get(art,p64);i64 rax=0;p64 pax=0;i08 eax=0;do{{{{p64 agv=arv;{{{rax=0<arc?agv[0]:null;pax=&arv[0];*pax=rax;}}}}_ts2:;{{pax=&arv[0];rax=*pax;i64 rbx=rax;p64 pbx=pax;{rax=any_to_dec(1,0);rax=any_to_add(rbx,rax);}}}}}}while(0);
#if defined(__clang__) && !defined(__TINYC__)
return rax;
#else
return ally_tail_finish(rax);
#endif
}static i64 fun1_i(i64,p64,p64);
static i64 fun1(i64 arc,p64 arv,p64 art){if(ally_tail_body()){
#if defined(__clang__) && !defined(__TINYC__)
ally_musttail return fun1_i(arc,arv,art);
#else
return fun1_i(arc,arv,art);
#endif
}return ally_enter(fun1_i,arc,arv,art);}
static i64 fun2_i(i64 arc,p64 arv,p64 art){art=env_to_get(art,p64);i64 rax=0;p64 pax=0;i08 eax=0;do{{{{p64 agv=arv;{{{rax=0<arc?agv[0]:null;pax=&arv[0];*pax=rax;}}}}_ts3:;{{pax=&arv[0];rax=*pax;i64 rbx=rax;p64 pbx=pax;{rax=any_to_dec(2,0);rax=any_to_add(rbx,rax);}}}}}}while(0);
#if defined(__clang__) && !defined(__TINYC__)
return rax;
#else
return ally_tail_finish(rax);
#endif
}static i64 fun2_i(i64,p64,p64);
static i64 fun2(i64 arc,p64 arv,p64 art){if(ally_tail_body()){
#if defined(__clang__) && !defined(__TINYC__)
ally_musttail return fun2_i(arc,arv,art);
#else
return fun2_i(arc,arv,art);
#endif
}return ally_enter(fun2_i,arc,arv,art);}

#include "runtime-noinline.h"
int main(int argc, char** argv){i64 rax=0;p64 pax=0;i08 eax=0;_argc=argc;_argv=argv;art=(p64)_re;ars=(p64)_rs;ars_end=ars+sizeof(_rs)/sizeof(i64);are=(p64)_re;arv=ars+1032;do{{{{{i64 mod_v=mod_sys();p64 pbx=&mod_v;{p64 mod=any_to_obj(*pbx,1);rax=str_to_any(_s0);static i64 rsi;p64 slt;rax=any_to_key(rax,*pbx,&slt,mod,&rsi,rsi,0);pax=slt;pax=&ars[0];*pax=rax;}}}{{i64 mod_v=mod_sys();p64 pbx=&mod_v;rax=*pbx;pax=&ars[1];*pax=rax;}}{{i64 mod_v=mod_math();p64 pbx=&mod_v;rax=*pbx;pax=&ars[2];*pax=rax;}}{{p64 pbx=&are[0];{{{{pax=&ars[1024];*pax=rax;i64 rbx=rax;p64 pbx=pax;{{static i64 rbp[4];fun_to_set(rbp,&fun0);len_to_set(rbp,2);env_to_set(rbp,art);rax=fun_to_any(rbp);}*pbx=rax;}}}{{{{}}i64 rsi=0;i64 rdi=2;p64 rsp;p64 rbp=sub_cap_new(rdi,2,&rsp);len_to_set(rbp,rdi);env_to_set(rbp,art);p64 art=rbp;{{{{pax=art;eax=0;while(eax--)pax=env_to_get(pax,p64);pax=&mem_to_get(pax,p64)[0];*pax=rax;rax=str_to_any(_s1);pax[sub_cap(art)]=rax;i64 rbx=rax;p64 pbx=pax;{pax=&ars[1024];rax=*pax;*pbx=rax;}}}}env_to_set(rbp,0);rax=sub_to_any(rbp);}if(pbx)*pbx=rax;}}}}rax=*pbx;pax=&ars[3];*pax=rax;}}{{p64 pbx=&are[0];{p64 mod=any_to_obj(*pbx,1);rax=str_to_any(_s1);static i64 rsi;p64 slt;rax=any_to_key(rax,*pbx,&slt,mod,&rsi,rsi,0);pax=slt;pax=&ars[4];*pax=rax;}}}{{pax=&ars[5];*pax=rax;i64 rbx=rax;p64 pbx=pax;{pax=&ars[2];rax=*pax;*pbx=rax;}}}{{pax=&ars[6];*pax=rax;i64 rbx=rax;p64 pbx=pax;{{static i64 rbp[4];fun_to_set(rbp,&fun1);len_to_set(rbp,1);env_to_set(rbp,art);rax=fun_to_any(rbp);}*pbx=rax;}}}{{pax=&ars[6];rax=*pax;i64 rbx=rax;p64 pbx=pax;{{static i64 rbp[4];fun_to_set(rbp,&fun2);len_to_set(rbp,1);env_to_set(rbp,art);rax=fun_to_any(rbp);}*pbx=rax;}}}{{pax=&ars[0];rax=*pax;i64 _br=rax;static i64 _bf3;i64 rbx;p64 pbx=0;if(_bf3)rbx=_bf3;else{rbx=_br;pbx=any_to_obj(rbx,1);rax=str_to_any(_s2);static i64 rsi;p64 slt;rax=any_to_key(rax,rbx,&slt,pbx,&rsi,rsi,0);pax=slt;_bf3=rax;rbx=rax;}{i64 _sv3=call_recv_get();call_recv_set(_br);i64 rsi=0;i64 rdi=6;p64 rbp=0;p64 rsp=arv+7;{{{{{rax=any_to_dec(9,0);rax=ally_math_sqrt(rax);}}rsp[0]=rax;}{{{pax=&ars[3];rax=*pax;i64 _br=rax;static i64 _bf4;i64 rbx;p64 pbx=0;if(_bf4)rbx=_bf4;else{rbx=_br;pbx=any_to_obj(rbx,1);rax=str_to_any(_s1);static i64 rsi;p64 slt;rax=any_to_key(rax,rbx,&slt,pbx,&rsi,rsi,0);pax=slt;_bf4=rax;rbx=rax;}{i64 _sv4=call_recv_get();call_recv_set(_br);i64 rsi=0;i64 rdi=2;p64 rbp=0;p64 rsp=arv+13;{{{{rax=any_to_dec(1,0);}rsp[0]=rax;}{{rax=any_to_dec(2,0);}rsp[1]=rax;}}}pbx=any_to_obj(rbx,1);rax=fun_to_get(pbx,x64)(rdi,rsp,pbx);call_recv_set(_sv4);}}}rsp[1]=rax;}{{{pax=&ars[4];rax=*pax;i64 rbx=rax;p64 pbx=pax;{i64 rsi=0;i64 rdi=2;p64 rbp=0;p64 rsp=arv+13;{{{{rax=any_to_dec(2,0);}rsp[0]=rax;}{{rax=any_to_dec(3,0);}rsp[1]=rax;}}}pbx=any_to_obj(rbx,1);rax=fun_to_get(pbx,x64)(rdi,rsp,pbx);}}}rsp[2]=rax;}{{{pax=&ars[5];rax=*pax;i64 _br=rax;static i64 _bf5;i64 rbx;p64 pbx=0;if(_bf5)rbx=_bf5;else{rbx=_br;pbx=any_to_obj(rbx,1);rax=str_to_any(_s3);static i64 rsi;p64 slt;rax=any_to_key(rax,rbx,&slt,pbx,&rsi,rsi,0);pax=slt;_bf5=rax;rbx=rax;}{i64 _sv5=call_recv_get();call_recv_set(_br);i64 rsi=0;i64 rdi=1;p64 rbp=0;p64 rsp=arv+13;{{{{rax=any_to_dec(4,0);}rsp[0]=rax;}}}pbx=any_to_obj(rbx,1);rax=fun_to_get(pbx,x64)(rdi,rsp,pbx);call_recv_set(_sv5);}}}rsp[3]=rax;}{{{i64 _il6[1]={0};{rax=any_to_dec(1,0);_il6[0]=rax;}{{pax=&_il6[0];rax=*pax;i64 rbx=rax;p64 pbx=pax;{rax=any_to_dec(2,0);rax=any_to_add(rbx,rax);}}}_ie6:;}}rsp[4]=rax;}{{{{pax=&ars[1];rax=*pax;i64 rbx=rax;p64 pbx=pax;{rax=str_to_any(_s0);pbx=any_to_obj(rbx,1);static i64 rsi;p64 slt;rax=any_to_key(rax,rbx,&slt,pbx,&rsi,rsi,0);pax=slt;}}i64 rbx=rax;p64 pbx=pax;{pax=&ars[0];rax=*pax;rax=any_to_cmp(rbx,rax);}}}rsp[5]=rax;}}}pbx=any_to_obj(rbx,1);rax=fun_to_get(pbx,x64)(rdi,rsp,pbx);call_recv_set(_sv3);}}}}}}while(0);ally_loop_drain();return 0;}