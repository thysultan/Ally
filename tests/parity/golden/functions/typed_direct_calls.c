#include "runtime.h"
static i64 _re[1];
static i64 _rs[8388608];
static c32 _c0[]={99,111,110,115,111,108,101,0};static i64 _s0[4]={0,(i64)_c0,(i64)(sizeof(_c0)/sizeof(c32)-1),(i64)&fun_of_str};
static c32 _c1[]={32,0};static i64 _s1[4]={0,(i64)_c1,(i64)(sizeof(_c1)/sizeof(c32)-1),(i64)&fun_of_str};
static c32 _c2[]={112,114,105,110,116,0};static i64 _s2[4]={0,(i64)_c2,(i64)(sizeof(_c2)/sizeof(c32)-1),(i64)&fun_of_str};
static c32 _c3[]={120,0};static i64 _s3[4]={0,(i64)_c3,(i64)(sizeof(_c3)/sizeof(c32)-1),(i64)&fun_of_str};
static c32 _c4[]={50,46,53,0};static i64 _s4[4]={0,(i64)_c4,(i64)(sizeof(_c4)/sizeof(c32)-1),(i64)&fun_of_str};
static c32 _c5[]={51,0};static i64 _s5[4]={0,(i64)_c5,(i64)(sizeof(_c5)/sizeof(c32)-1),(i64)&fun_of_str};
static c32 _c6[]={111,116,104,101,114,32,0};static i64 _s6[4]={0,(i64)_c6,(i64)(sizeof(_c6)/sizeof(c32)-1),(i64)&fun_of_str};
static i64 fun0(i64,p64,p64);static i64 fun0_i(i64,p64,p64);static i64 fun1(i64,p64,p64);static i64 fun1_i(i64,p64,p64);static i64 fun2(i64,p64,p64);static i64 fun2_i(i64,p64,p64);static i64 fun3(i64,p64,p64);static i64 fun3_i(i64,p64,p64);static i64 fun0_r(i64,p64,p64);static i64 fun0_ri(i64,p64,p64);static i64 fun1_r(i64,p64,p64);static i64 fun1_ri(i64,p64,p64);static i64 fun2_r(i64,p64,p64);static i64 fun2_ri(i64,p64,p64);static inline __attribute__((always_inline)) i64 fun0_b(i64 arc,p64 arv,p64 art,i64 _raw){art=env_to_get(art,p64);i64 rax=0;p64 pax=0;i08 eax=0;do{{{{p64 agv=arv;{{{rax=0<arc?agv[0]:null;if(_raw){pax=&arv[0];*pax=agv[0];}else{pax=&arv[0];*pax=f64_to_bits(any_to_f64(rax));}}{rax=1<arc?agv[1]:null;if(_raw){pax=&arv[1];*pax=agv[1];}else{pax=&arv[1];*pax=any_to_int(rax);}}{rax=2<arc?agv[2]:null;pax=&arv[2];*pax=rax;}}}}_ts1:;{{{{{{{{{{i64 rsi=0;i64 rdi=2;p64 rbp=0;p64 rsp=arv+3;{{{{pax=&arv[0];rax=flt_to_any(bits_to_f64(*pax));}rsp[0]=rax;}{{rax=any_to_dec(4,0);}rsp[1]=rax;}}}rax=typ_num_toFixed(rdi,rsp);}}i64 rbx=rax;p64 pbx=pax;{rax=str_to_any(_s1);rax=any_to_add(rbx,rax);}}i64 rbx=rax;p64 pbx=pax;{pax=&arv[1];rax=int_to_any(*pax);rax=any_to_add(rbx,rax);}}i64 rbx=rax;p64 pbx=pax;{rax=str_to_any(_s1);rax=any_to_add(rbx,rax);}}i64 rbx=rax;p64 pbx=pax;{pax=&arv[2];rax=*pax;rax=any_to_add(rbx,rax);}}return rax;}}}}}}}while(0);
#if defined(__clang__) && !defined(__TINYC__)
return rax;
#else
return ally_tail_finish(rax);
#endif
}static i64 fun0_i(i64,p64,p64);
static i64 fun0_i(i64 arc,p64 arv,p64 art){return fun0_b(arc,arv,art,0);}
static i64 fun0_ri(i64 arc,p64 arv,p64 art){return fun0_b(arc,arv,art,1);}
static i64 fun0(i64 arc,p64 arv,p64 art){if(ally_tail_body()){
#if defined(__clang__) && !defined(__TINYC__)
ally_musttail return fun0_i(arc,arv,art);
#else
return fun0_i(arc,arv,art);
#endif
}return ally_enter(fun0_i,arc,arv,art);}
static i64 fun0_r(i64 arc,p64 arv,p64 art){if(ally_tail_body()){
#if defined(__clang__) && !defined(__TINYC__)
ally_musttail return fun0_ri(arc,arv,art);
#else
return fun0_ri(arc,arv,art);
#endif
}return ally_enter(fun0_ri,arc,arv,art);}
static inline __attribute__((always_inline)) i64 fun1_b(i64 arc,p64 arv,p64 art,i64 _raw){art=env_to_get(art,p64);i64 rax=0;p64 pax=0;i08 eax=0;do{i64 rsi=0;i64 rdi=1;i64 f1[7]={0};p64 rbp=f1;p64 rsp=rbp+6;{{{p64 agv=arv;{{{rax=0<arc?agv[0]:null;if(_raw){pax=&f1[6];*pax=agv[0];}else{pax=&f1[6];*pax=any_to_int(rax);}}}}}_ts2:;{{{{i64 rsi=0;i64 rdi=1;i64 f2[7]={0};p64 rbp=f2;p64 rsp=rbp+6;{{{{i64 _il=({pax=&f1[6];*pax;});i64 _ir=(2LL);rax=var_to_any(_il<_ir);}i64 zfg=any_to_bit(rax,i64);if(zfg){{{{pax=&f1[6];rax=int_to_any(*pax);return rax;}}}}}}}}{{{i64 _il16[1]={0};{{i64 _il=({pax=&f1[6];*pax;});i64 _ir=(1LL);rax=int_to_any((i64)((u64)(_il)-(u64)(_ir)));}rax=any_to_int(rax);_il16[0]=rax;}p64 _iv16=arv;i64 _ia16[2];arv=_ia16;{{{{i64 rsi=0;i64 rdi=1;i64 f3[7]={0};p64 rbp=f3;p64 rsp=rbp+6;{{{{i64 _il=({pax=&_il16[0];*pax;});i64 _ir=(2LL);rax=var_to_any(_il<_ir);}i64 zfg=any_to_bit(rax,i64);if(zfg){{{{pax=&_il16[0];rax=int_to_any(*pax);goto _ie16;}}}}}}}}{{{pax=&ars[4];rax=*pax;i64 rbx=rax;p64 pbx=0;{i64 rsi=0;i64 rdi=1;p64 rbp=0;p64 rsp=arv+1;{{{{rsp[0]=any_to_int(int_to_any((i64)((u64)(({pax=&_il16[0];*pax;}))-(u64)((1LL)))));}}}}pbx=any_to_obj(rbx,1);rax=fun1_ri(rdi,rsp,pbx);
#if !defined(__clang__) || defined(__TINYC__)
rax=ally_tail_finish(rax);
#endif
}}i64 rbx=rax;p64 pbx=pax;{{pax=&ars[4];rax=*pax;i64 rbx=rax;p64 pbx=0;{i64 rsi=0;i64 rdi=1;p64 rbp=0;p64 rsp=arv+1;{{{{rsp[0]=any_to_int(int_to_any((i64)((u64)(({pax=&_il16[0];*pax;}))-(u64)((2LL)))));}}}}pbx=any_to_obj(rbx,1);rax=fun1_ri(rdi,rsp,pbx);
#if !defined(__clang__) || defined(__TINYC__)
rax=ally_tail_finish(rax);
#endif
}}rax=any_to_add(rbx,rax);}}goto _ie16;}}}}_ie16:;arv=_iv16;}i64 rbx=rax;p64 pbx=pax;{{i64 _il18[1]={0};{{i64 _il=({pax=&f1[6];*pax;});i64 _ir=(2LL);rax=int_to_any((i64)((u64)(_il)-(u64)(_ir)));}rax=any_to_int(rax);_il18[0]=rax;}p64 _iv18=arv;i64 _ia18[2];arv=_ia18;{{{{i64 rsi=0;i64 rdi=1;i64 f4[7]={0};p64 rbp=f4;p64 rsp=rbp+6;{{{{i64 _il=({pax=&_il18[0];*pax;});i64 _ir=(2LL);rax=var_to_any(_il<_ir);}i64 zfg=any_to_bit(rax,i64);if(zfg){{{{pax=&_il18[0];rax=int_to_any(*pax);goto _ie18;}}}}}}}}{{{pax=&ars[4];rax=*pax;i64 rbx=rax;p64 pbx=0;{i64 rsi=0;i64 rdi=1;p64 rbp=0;p64 rsp=arv+1;{{{{rsp[0]=any_to_int(int_to_any((i64)((u64)(({pax=&_il18[0];*pax;}))-(u64)((1LL)))));}}}}pbx=any_to_obj(rbx,1);rax=fun1_ri(rdi,rsp,pbx);
#if !defined(__clang__) || defined(__TINYC__)
rax=ally_tail_finish(rax);
#endif
}}i64 rbx=rax;p64 pbx=pax;{{pax=&ars[4];rax=*pax;i64 rbx=rax;p64 pbx=0;{i64 rsi=0;i64 rdi=1;p64 rbp=0;p64 rsp=arv+1;{{{{rsp[0]=any_to_int(int_to_any((i64)((u64)(({pax=&_il18[0];*pax;}))-(u64)((2LL)))));}}}}pbx=any_to_obj(rbx,1);rax=fun1_ri(rdi,rsp,pbx);
#if !defined(__clang__) || defined(__TINYC__)
rax=ally_tail_finish(rax);
#endif
}}rax=any_to_add(rbx,rax);}}goto _ie18;}}}}_ie18:;arv=_iv18;}rax=any_to_add(rbx,rax);}}return rax;}}}}}}}while(0);
#if defined(__clang__) && !defined(__TINYC__)
return rax;
#else
return ally_tail_finish(rax);
#endif
}static i64 fun1_i(i64,p64,p64);
static i64 fun1_i(i64 arc,p64 arv,p64 art){return fun1_b(arc,arv,art,0);}
static i64 fun1_ri(i64 arc,p64 arv,p64 art){return fun1_b(arc,arv,art,1);}
static i64 fun1(i64 arc,p64 arv,p64 art){if(ally_tail_body()){
#if defined(__clang__) && !defined(__TINYC__)
ally_musttail return fun1_i(arc,arv,art);
#else
return fun1_i(arc,arv,art);
#endif
}return ally_enter(fun1_i,arc,arv,art);}
static i64 fun1_r(i64 arc,p64 arv,p64 art){if(ally_tail_body()){
#if defined(__clang__) && !defined(__TINYC__)
ally_musttail return fun1_ri(arc,arv,art);
#else
return fun1_ri(arc,arv,art);
#endif
}return ally_enter(fun1_ri,arc,arv,art);}
static inline __attribute__((always_inline)) i64 fun2_b(i64 arc,p64 arv,p64 art,i64 _raw){art=env_to_get(art,p64);i64 rax=0;p64 pax=0;i08 eax=0;do{{{{p64 agv=arv;{{{rax=0<arc?agv[0]:null;if(_raw){pax=&arv[0];*pax=agv[0];}else{pax=&arv[0];*pax=f64_to_bits(any_to_f64(rax));}}}}}_ts3:;{{f64 _fl=({pax=&arv[0];bits_to_f64(*pax);});f64 _fr=(0x1p+1);rax=flt_to_any(_fl*_fr);}}}}}while(0);
#if defined(__clang__) && !defined(__TINYC__)
return rax;
#else
return ally_tail_finish(rax);
#endif
}static i64 fun2_i(i64,p64,p64);
static i64 fun2_i(i64 arc,p64 arv,p64 art){return fun2_b(arc,arv,art,0);}
static i64 fun2_ri(i64 arc,p64 arv,p64 art){return fun2_b(arc,arv,art,1);}
static i64 fun2(i64 arc,p64 arv,p64 art){if(ally_tail_body()){
#if defined(__clang__) && !defined(__TINYC__)
ally_musttail return fun2_i(arc,arv,art);
#else
return fun2_i(arc,arv,art);
#endif
}return ally_enter(fun2_i,arc,arv,art);}
static i64 fun2_r(i64 arc,p64 arv,p64 art){if(ally_tail_body()){
#if defined(__clang__) && !defined(__TINYC__)
ally_musttail return fun2_ri(arc,arv,art);
#else
return fun2_ri(arc,arv,art);
#endif
}return ally_enter(fun2_ri,arc,arv,art);}
static i64 fun3_i(i64 arc,p64 arv,p64 art){art=env_to_get(art,p64);i64 rax=0;p64 pax=0;i08 eax=0;do{{{{p64 agv=arv;{{{rax=0<arc?agv[0]:null;pax=&arv[0];*pax=rax;}}}}_ts4:;{{{{{rax=str_to_any(_s6);i64 rbx=rax;p64 pbx=pax;{pax=&arv[0];rax=*pax;rax=any_to_add(rbx,rax);}}return rax;}}}}}}}while(0);
#if defined(__clang__) && !defined(__TINYC__)
return rax;
#else
return ally_tail_finish(rax);
#endif
}static i64 fun3_i(i64,p64,p64);
static i64 fun3(i64 arc,p64 arv,p64 art){if(ally_tail_body()){
#if defined(__clang__) && !defined(__TINYC__)
ally_musttail return fun3_i(arc,arv,art);
#else
return fun3_i(arc,arv,art);
#endif
}return ally_enter(fun3_i,arc,arv,art);}

#include "runtime-noinline.h"
int main(int argc, char** argv){i64 rax=0;p64 pax=0;i08 eax=0;_argc=argc;_argv=argv;art=(p64)_re;ars=(p64)_rs;ars_end=ars+sizeof(_rs)/sizeof(i64);are=(p64)_re;arv=ars+1030;do{{{{{i64 mod_v=mod_sys();p64 pbx=&mod_v;{p64 mod=any_to_obj(*pbx,1);rax=str_to_any(_s0);static i64 rsi;p64 slt;rax=any_to_key(rax,*pbx,&slt,mod,&rsi,rsi,0);pax=slt;pax=&ars[0];*pax=rax;}}}{{pax=&ars[1];*pax=rax;i64 rbx=rax;p64 pbx=pax;{{static i64 rbp[4];fun_to_set(rbp,&fun0);len_to_set(rbp,3);env_to_set(rbp,art);rax=fun_to_any(rbp);}*pbx=rax;}}}{{pax=&ars[0];rax=*pax;i64 _br=rax;static i64 _bf4;i64 rbx;p64 pbx=0;if(_bf4)rbx=_bf4;else{rbx=_br;pbx=any_to_obj(rbx,1);rax=str_to_any(_s2);static i64 rsi;p64 slt;rax=any_to_key(rax,rbx,&slt,pbx,&rsi,rsi,0);pax=slt;_bf4=rax;rbx=rax;}{i64 _sv4=call_recv_get();call_recv_set(_br);i64 rsi=0;i64 rdi=1;p64 rbp=0;p64 rsp=arv+2;{{{{{pax=&ars[1];rax=*pax;i64 rbx=rax;p64 pbx=0;{i64 rsi=0;i64 rdi=3;p64 rbp=0;p64 rsp=arv+3;{{{{rsp[0]=f64_to_bits(0x1.47ae147ae147bp-7);}}{{rsp[1]=({rax=any_to_dec(7,0);any_to_int(rax);});}}{{rax=str_to_any(_s3);}rsp[2]=rax;}}}pbx=any_to_obj(rbx,1);rax=fun0_ri(rdi,rsp,pbx);
#if !defined(__clang__) || defined(__TINYC__)
rax=ally_tail_finish(rax);
#endif
}}}rsp[0]=rax;}}}pbx=any_to_obj(rbx,1);rax=fun_to_get(pbx,x64)(rdi,rsp,pbx);call_recv_set(_sv4);}}}{{pax=&ars[0];rax=*pax;i64 _br=rax;static i64 _bf5;i64 rbx;p64 pbx=0;if(_bf5)rbx=_bf5;else{rbx=_br;pbx=any_to_obj(rbx,1);rax=str_to_any(_s2);static i64 rsi;p64 slt;rax=any_to_key(rax,rbx,&slt,pbx,&rsi,rsi,0);pax=slt;_bf5=rax;rbx=rax;}{i64 _sv5=call_recv_get();call_recv_set(_br);i64 rsi=0;i64 rdi=1;p64 rbp=0;p64 rsp=arv+2;{{{{{pax=&ars[1];rax=*pax;i64 rbx=rax;p64 pbx=0;{i64 rsi=0;i64 rdi=3;p64 rbp=0;p64 rsp=arv+3;{{{{rsp[0]=f64_to_bits(0x1p+0);}}{{rsp[1]=({rax=any_to_dec(29,-1);any_to_int(rax);});}}{{rax=null;}rsp[2]=rax;}}}pbx=any_to_obj(rbx,1);rax=fun0_ri(rdi,rsp,pbx);
#if !defined(__clang__) || defined(__TINYC__)
rax=ally_tail_finish(rax);
#endif
}}}rsp[0]=rax;}}}pbx=any_to_obj(rbx,1);rax=fun_to_get(pbx,x64)(rdi,rsp,pbx);call_recv_set(_sv5);}}}{{pax=&ars[0];rax=*pax;i64 _br=rax;static i64 _bf6;i64 rbx;p64 pbx=0;if(_bf6)rbx=_bf6;else{rbx=_br;pbx=any_to_obj(rbx,1);rax=str_to_any(_s2);static i64 rsi;p64 slt;rax=any_to_key(rax,rbx,&slt,pbx,&rsi,rsi,0);pax=slt;_bf6=rax;rbx=rax;}{i64 _sv6=call_recv_get();call_recv_set(_br);i64 rsi=0;i64 rdi=1;p64 rbp=0;p64 rsp=arv+2;{{{{{pax=&ars[1];rax=*pax;i64 rbx=rax;p64 pbx=0;{i64 rsi=0;i64 rdi=3;p64 rbp=0;p64 rsp=arv+3;{{{{rsp[0]=f64_to_bits(0x1.77p+10);}}{{rsp[1]=({{rax=0;i64 rbx=rax;p64 pbx=pax;{rax=any_to_dec(29,-1);rax=any_to_sub(rbx,rax);}}any_to_int(rax);});}}{{i64 rsi=0;i64 rdi=1;p64 rsp;p64 rbp=arr_lit_new(rdi,&rsp);len_to_set(rbp,rdi);{{{{rax=any_to_dec(1,0);}rsp[0]=rax;}}rax=mem_to_any(rbp);}}rsp[2]=rax;}}}pbx=any_to_obj(rbx,1);rax=fun0_ri(rdi,rsp,pbx);
#if !defined(__clang__) || defined(__TINYC__)
rax=ally_tail_finish(rax);
#endif
}}}rsp[0]=rax;}}}pbx=any_to_obj(rbx,1);rax=fun_to_get(pbx,x64)(rdi,rsp,pbx);call_recv_set(_sv6);}}}{{pax=&ars[0];rax=*pax;i64 _br=rax;static i64 _bf8;i64 rbx;p64 pbx=0;if(_bf8)rbx=_bf8;else{rbx=_br;pbx=any_to_obj(rbx,1);rax=str_to_any(_s2);static i64 rsi;p64 slt;rax=any_to_key(rax,rbx,&slt,pbx,&rsi,rsi,0);pax=slt;_bf8=rax;rbx=rax;}{i64 _sv8=call_recv_get();call_recv_set(_br);i64 rsi=0;i64 rdi=1;p64 rbp=0;p64 rsp=arv+2;{{{{{pax=&ars[1];rax=*pax;i64 rbx=rax;p64 pbx=0;{i64 rsi=0;i64 rdi=3;p64 rbp=0;p64 rsp=arv+3;{{{{rsp[0]=({rax=null;f64_to_bits(any_to_f64(rax));});}}{{rsp[1]=({rax=null;any_to_int(rax);});}}{{rax=any_to_dec(1,0);}rsp[2]=rax;}}}pbx=any_to_obj(rbx,1);rax=fun0_ri(rdi,rsp,pbx);
#if !defined(__clang__) || defined(__TINYC__)
rax=ally_tail_finish(rax);
#endif
}}}rsp[0]=rax;}}}pbx=any_to_obj(rbx,1);rax=fun_to_get(pbx,x64)(rdi,rsp,pbx);call_recv_set(_sv8);}}}{{pax=&ars[0];rax=*pax;i64 _br=rax;static i64 _bf9;i64 rbx;p64 pbx=0;if(_bf9)rbx=_bf9;else{rbx=_br;pbx=any_to_obj(rbx,1);rax=str_to_any(_s2);static i64 rsi;p64 slt;rax=any_to_key(rax,rbx,&slt,pbx,&rsi,rsi,0);pax=slt;_bf9=rax;rbx=rax;}{i64 _sv9=call_recv_get();call_recv_set(_br);i64 rsi=0;i64 rdi=1;p64 rbp=0;p64 rsp=arv+2;{{{{{pax=&ars[1];rax=*pax;i64 rbx=rax;p64 pbx=0;{i64 rsi=0;i64 rdi=3;p64 rbp=0;p64 rsp=arv+3;{{{{rsp[0]=({rax=str_to_any(_s4);f64_to_bits(any_to_f64(rax));});}}{{rsp[1]=({rax=str_to_any(_s5);any_to_int(rax);});}}{{rax=any_to_dec(2,0);}rsp[2]=rax;}}}pbx=any_to_obj(rbx,1);rax=fun0_ri(rdi,rsp,pbx);
#if !defined(__clang__) || defined(__TINYC__)
rax=ally_tail_finish(rax);
#endif
}}}rsp[0]=rax;}}}pbx=any_to_obj(rbx,1);rax=fun_to_get(pbx,x64)(rdi,rsp,pbx);call_recv_set(_sv9);}}}{{i64 _iv=(9223372036854775807LL);pax=&ars[2];*pax=_iv;}}{{pax=&ars[0];rax=*pax;i64 _br=rax;static i64 _bf10;i64 rbx;p64 pbx=0;if(_bf10)rbx=_bf10;else{rbx=_br;pbx=any_to_obj(rbx,1);rax=str_to_any(_s2);static i64 rsi;p64 slt;rax=any_to_key(rax,rbx,&slt,pbx,&rsi,rsi,0);pax=slt;_bf10=rax;rbx=rax;}{i64 _sv10=call_recv_get();call_recv_set(_br);i64 rsi=0;i64 rdi=1;p64 rbp=0;p64 rsp=arv+3;{{{{{pax=&ars[1];rax=*pax;i64 rbx=rax;p64 pbx=0;{i64 rsi=0;i64 rdi=3;p64 rbp=0;p64 rsp=arv+4;{{{{rsp[0]=f64_to_bits(int_to_f64(({pax=&ars[2];*pax;})));}}{{rsp[1]=any_to_int(int_to_any(({pax=&ars[2];*pax;})));}}{{rax=any_to_dec(0,0);}rsp[2]=rax;}}}pbx=any_to_obj(rbx,1);rax=fun0_ri(rdi,rsp,pbx);
#if !defined(__clang__) || defined(__TINYC__)
rax=ally_tail_finish(rax);
#endif
}}}rsp[0]=rax;}}}pbx=any_to_obj(rbx,1);rax=fun_to_get(pbx,x64)(rdi,rsp,pbx);call_recv_set(_sv10);}}}{{f64 _fv=((0x1p+0)/(0x1.8p+1));pax=&ars[3];*pax=f64_to_bits(_fv);}}{{pax=&ars[0];rax=*pax;i64 _br=rax;static i64 _bf11;i64 rbx;p64 pbx=0;if(_bf11)rbx=_bf11;else{rbx=_br;pbx=any_to_obj(rbx,1);rax=str_to_any(_s2);static i64 rsi;p64 slt;rax=any_to_key(rax,rbx,&slt,pbx,&rsi,rsi,0);pax=slt;_bf11=rax;rbx=rax;}{i64 _sv11=call_recv_get();call_recv_set(_br);i64 rsi=0;i64 rdi=1;p64 rbp=0;p64 rsp=arv+4;{{{{pax=&ars[3];rax=flt_to_any(bits_to_f64(*pax));}rsp[0]=rax;}}}pbx=any_to_obj(rbx,1);rax=fun_to_get(pbx,x64)(rdi,rsp,pbx);call_recv_set(_sv11);}}}{{pax=&ars[0];rax=*pax;i64 _br=rax;static i64 _bf12;i64 rbx;p64 pbx=0;if(_bf12)rbx=_bf12;else{rbx=_br;pbx=any_to_obj(rbx,1);rax=str_to_any(_s2);static i64 rsi;p64 slt;rax=any_to_key(rax,rbx,&slt,pbx,&rsi,rsi,0);pax=slt;_bf12=rax;rbx=rax;}{i64 _sv12=call_recv_get();call_recv_set(_br);i64 rsi=0;i64 rdi=1;p64 rbp=0;p64 rsp=arv+4;{{{{{pax=&ars[1];rax=*pax;i64 rbx=rax;p64 pbx=0;{i64 rsi=0;i64 rdi=3;p64 rbp=0;p64 rsp=arv+5;{{{{rsp[0]=f64_to_bits((({pax=&ars[3];bits_to_f64(*pax);})*(0x1.8p+1)));}}{{rsp[1]=any_to_int(int_to_any((i64)((u64)(({pax=&ars[2];*pax;}))-(u64)((1LL)))));}}{{rax=any_to_dec(0,0);}rsp[2]=rax;}}}pbx=any_to_obj(rbx,1);rax=fun0_ri(rdi,rsp,pbx);
#if !defined(__clang__) || defined(__TINYC__)
rax=ally_tail_finish(rax);
#endif
}}}rsp[0]=rax;}}}pbx=any_to_obj(rbx,1);rax=fun_to_get(pbx,x64)(rdi,rsp,pbx);call_recv_set(_sv12);}}}{{pax=&ars[0];rax=*pax;i64 _br=rax;static i64 _bf13;i64 rbx;p64 pbx=0;if(_bf13)rbx=_bf13;else{rbx=_br;pbx=any_to_obj(rbx,1);rax=str_to_any(_s2);static i64 rsi;p64 slt;rax=any_to_key(rax,rbx,&slt,pbx,&rsi,rsi,0);pax=slt;_bf13=rax;rbx=rax;}{i64 _sv13=call_recv_get();call_recv_set(_br);i64 rsi=0;i64 rdi=1;p64 rbp=0;p64 rsp=arv+4;{{{{{pax=&ars[1];rax=*pax;i64 rbx=rax;p64 pbx=0;{i64 rsi=0;i64 rdi=2;p64 rbp=0;p64 rsp=arv+5;{{{{rax=any_to_dec(1,0);}rsp[0]=rax;}{{rax=any_to_dec(2,0);}rsp[1]=rax;}}}pbx=any_to_obj(rbx,1);rax=fun0_i(rdi,rsp,pbx);
#if !defined(__clang__) || defined(__TINYC__)
rax=ally_tail_finish(rax);
#endif
}}}rsp[0]=rax;}}}pbx=any_to_obj(rbx,1);rax=fun_to_get(pbx,x64)(rdi,rsp,pbx);call_recv_set(_sv13);}}}{{pax=&ars[0];rax=*pax;i64 _br=rax;static i64 _bf14;i64 rbx;p64 pbx=0;if(_bf14)rbx=_bf14;else{rbx=_br;pbx=any_to_obj(rbx,1);rax=str_to_any(_s2);static i64 rsi;p64 slt;rax=any_to_key(rax,rbx,&slt,pbx,&rsi,rsi,0);pax=slt;_bf14=rax;rbx=rax;}{i64 _sv14=call_recv_get();call_recv_set(_br);i64 rsi=0;i64 rdi=1;p64 rbp=0;p64 rsp=arv+4;{{{{{pax=&ars[1];rax=*pax;i64 rbx=rax;p64 pbx=0;{i64 rsi=0;i64 rdi=4;p64 rbp=0;p64 rsp=arv+5;{{{{rax=any_to_dec(1,0);}rsp[0]=rax;}{{rax=any_to_dec(2,0);}rsp[1]=rax;}{{rax=any_to_dec(3,0);}rsp[2]=rax;}{{rax=any_to_dec(4,0);}rsp[3]=rax;}}}pbx=any_to_obj(rbx,1);rax=fun0_i(rdi,rsp,pbx);
#if !defined(__clang__) || defined(__TINYC__)
rax=ally_tail_finish(rax);
#endif
}}}rsp[0]=rax;}}}pbx=any_to_obj(rbx,1);rax=fun_to_get(pbx,x64)(rdi,rsp,pbx);call_recv_set(_sv14);}}}{{pax=&ars[4];*pax=rax;i64 rbx=rax;p64 pbx=pax;{{p64 rbp=new_to_get(0,8);blk_kind_set(rbp,KIND_FUN);fun_to_set(rbp,&fun1);len_to_set(rbp,1);env_to_set(rbp,art);rax=fun_to_any(rbp);}*pbx=rax;}}}{{pax=&ars[0];rax=*pax;i64 _br=rax;static i64 _bf20;i64 rbx;p64 pbx=0;if(_bf20)rbx=_bf20;else{rbx=_br;pbx=any_to_obj(rbx,1);rax=str_to_any(_s2);static i64 rsi;p64 slt;rax=any_to_key(rax,rbx,&slt,pbx,&rsi,rsi,0);pax=slt;_bf20=rax;rbx=rax;}{i64 _sv20=call_recv_get();call_recv_set(_br);i64 rsi=0;i64 rdi=1;p64 rbp=0;p64 rsp=arv+5;{{{{{i64 _il21[1]={0};{rax=any_to_dec(20,0);rax=any_to_int(rax);_il21[0]=rax;}p64 _iv21=arv;i64 _ia21[2];arv=_ia21;{{{{i64 rsi=0;i64 rdi=1;i64 f5[7]={0};p64 rbp=f5;p64 rsp=rbp+6;{{{{i64 _il=({pax=&_il21[0];*pax;});i64 _ir=(2LL);rax=var_to_any(_il<_ir);}i64 zfg=any_to_bit(rax,i64);if(zfg){{{{pax=&_il21[0];rax=int_to_any(*pax);goto _ie21;}}}}}}}}{{{pax=&ars[4];rax=*pax;i64 rbx=rax;p64 pbx=0;{i64 rsi=0;i64 rdi=1;p64 rbp=0;p64 rsp=arv+1;{{{{rsp[0]=any_to_int(int_to_any((i64)((u64)(({pax=&_il21[0];*pax;}))-(u64)((1LL)))));}}}}pbx=any_to_obj(rbx,1);rax=fun1_ri(rdi,rsp,pbx);
#if !defined(__clang__) || defined(__TINYC__)
rax=ally_tail_finish(rax);
#endif
}}i64 rbx=rax;p64 pbx=pax;{{pax=&ars[4];rax=*pax;i64 rbx=rax;p64 pbx=0;{i64 rsi=0;i64 rdi=1;p64 rbp=0;p64 rsp=arv+1;{{{{rsp[0]=any_to_int(int_to_any((i64)((u64)(({pax=&_il21[0];*pax;}))-(u64)((2LL)))));}}}}pbx=any_to_obj(rbx,1);rax=fun1_ri(rdi,rsp,pbx);
#if !defined(__clang__) || defined(__TINYC__)
rax=ally_tail_finish(rax);
#endif
}}rax=any_to_add(rbx,rax);}}goto _ie21;}}}}_ie21:;arv=_iv21;}}rsp[0]=rax;}}}pbx=any_to_obj(rbx,1);rax=fun_to_get(pbx,x64)(rdi,rsp,pbx);call_recv_set(_sv20);}}}{{pax=&ars[5];*pax=rax;i64 rbx=rax;p64 pbx=pax;{{static i64 rbp[4];fun_to_set(rbp,&fun2);len_to_set(rbp,1);env_to_set(rbp,art);rax=fun_to_any(rbp);}*pbx=rax;}}}{{pax=&ars[0];rax=*pax;i64 _br=rax;static i64 _bf23;i64 rbx;p64 pbx=0;if(_bf23)rbx=_bf23;else{rbx=_br;pbx=any_to_obj(rbx,1);rax=str_to_any(_s2);static i64 rsi;p64 slt;rax=any_to_key(rax,rbx,&slt,pbx,&rsi,rsi,0);pax=slt;_bf23=rax;rbx=rax;}{i64 _sv23=call_recv_get();call_recv_set(_br);i64 rsi=0;i64 rdi=1;p64 rbp=0;p64 rsp=arv+6;{{{{{pax=&ars[5];rax=*pax;i64 rbx=rax;p64 pbx=pax;{if(any_is_fun(rbx)&&fun_to_get(any_to_val(rbx,p64),x64)==&fun2){i64 rsi=0;i64 rdi=1;p64 rbp=0;p64 rsp=arv+7;{{{{rsp[0]=f64_to_bits(0x1.4p+0);}}}}pbx=any_to_obj(rbx,1);rax=fun2_ri(rdi,rsp,pbx);
#if !defined(__clang__) || defined(__TINYC__)
rax=ally_tail_finish(rax);
#endif
}else{i64 rsi=0;i64 rdi=1;p64 rbp=0;p64 rsp=arv+7;{{{{rax=any_to_dec(125,-2);}rsp[0]=rax;}}}pbx=any_to_obj(rbx,1);rax=fun_to_get(pbx,x64)(rdi,rsp,pbx);}}}}rsp[0]=rax;}}}pbx=any_to_obj(rbx,1);rax=fun_to_get(pbx,x64)(rdi,rsp,pbx);call_recv_set(_sv23);}}}{{pax=&ars[5];rax=*pax;i64 rbx=rax;p64 pbx=pax;{{static i64 rbp[4];fun_to_set(rbp,&fun3);len_to_set(rbp,1);env_to_set(rbp,art);rax=fun_to_any(rbp);}*pbx=rax;}}}{{pax=&ars[0];rax=*pax;i64 _br=rax;static i64 _bf25;i64 rbx;p64 pbx=0;if(_bf25)rbx=_bf25;else{rbx=_br;pbx=any_to_obj(rbx,1);rax=str_to_any(_s2);static i64 rsi;p64 slt;rax=any_to_key(rax,rbx,&slt,pbx,&rsi,rsi,0);pax=slt;_bf25=rax;rbx=rax;}{i64 _sv25=call_recv_get();call_recv_set(_br);i64 rsi=0;i64 rdi=1;p64 rbp=0;p64 rsp=arv+6;{{{{{i64 _il26[1]={0};{rax=any_to_dec(125,-2);_il26[0]=rax;}{{{{{rax=str_to_any(_s6);i64 rbx=rax;p64 pbx=pax;{pax=&_il26[0];rax=*pax;rax=any_to_add(rbx,rax);}}goto _ie26;}}}}_ie26:;}}rsp[0]=rax;}}}pbx=any_to_obj(rbx,1);rax=fun_to_get(pbx,x64)(rdi,rsp,pbx);call_recv_set(_sv25);}}}}}}while(0);ally_loop_drain();return 0;}