#include "runtime.h"
static i64 _re[1];
static i64 _rs[8388608];
static c32 _c0[]={99,111,110,115,111,108,101,0};static i64 _s0[4]={0,(i64)_c0,(i64)(sizeof(_c0)/sizeof(c32)-1),(i64)&fun_of_str};
static c32 _c1[]={112,114,105,110,116,0};static i64 _s1[4]={0,(i64)_c1,(i64)(sizeof(_c1)/sizeof(c32)-1),(i64)&fun_of_str};
static i64 fun0(i64,p64,p64);static i64 fun0_i(i64,p64,p64);static i64 fun1(i64,p64,p64);static i64 fun1_i(i64,p64,p64);static i64 fun0_r(i64,p64,p64);static i64 fun0_ri(i64,p64,p64);static i64 fun1_r(i64,p64,p64);static i64 fun1_ri(i64,p64,p64);static inline __attribute__((always_inline)) i64 fun0_b(i64 arc,p64 arv,p64 art,i64 _raw){art=env_to_get(art,p64);i64 rax=0;p64 pax=0;i08 eax=0;do{{{{p64 agv=arv;{{{rax=0<arc?agv[0]:null;if(_raw){pax=&arv[0];*pax=agv[0];}else{pax=&arv[0];*pax=f64_to_bits(any_to_f64(rax));}}{rax=1<arc?agv[1]:null;if(_raw){pax=&arv[1];*pax=agv[1];}else{pax=&arv[1];*pax=f64_to_bits(any_to_f64(rax));}}}}}_ts1:;{{{{{f64 _fv=((({pax=&arv[0];bits_to_f64(*pax);})*({pax=&arv[0];bits_to_f64(*pax);}))+(({pax=&arv[1];bits_to_f64(*pax);})*({pax=&arv[1];bits_to_f64(*pax);})));pax=&arv[2];*pax=f64_to_bits(_fv);}}{pax=&arv[2];rax=flt_to_any(bits_to_f64(*pax));return rax;}}}}}}}while(0);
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
static inline __attribute__((always_inline)) i64 fun1_b(i64 arc,p64 arv,p64 art,i64 _raw){art=env_to_get(art,p64);i64 rax=0;p64 pax=0;i08 eax=0;do{{{{p64 agv=arv;{{{rax=0<arc?agv[0]:null;if(_raw){pax=&arv[0];*pax=agv[0];}else{pax=&arv[0];*pax=f64_to_bits(any_to_f64(rax));}}{rax=1<arc?agv[1]:null;pax=&arv[1];*pax=rax;}}}}_ts2:;{{{{{f64 _fl=({pax=&arv[0];bits_to_f64(*pax);});f64 _fr=({pax=&arv[1];rax=*pax;any_to_f64(rax);});rax=flt_to_any(_fl*_fr);}return rax;}}}}}}}while(0);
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

#include "runtime-noinline.h"
int main(int argc, char** argv){i64 rax=0;p64 pax=0;i08 eax=0;_argc=argc;_argv=argv;art=(p64)_re;ars=(p64)_rs;ars_end=ars+sizeof(_rs)/sizeof(i64);are=(p64)_re;arv=ars+1028;do{{{{{i64 mod_v=mod_sys();p64 pbx=&mod_v;{p64 mod=any_to_obj(*pbx,1);rax=str_to_any(_s0);static i64 rsi;p64 slt;rax=any_to_key(rax,*pbx,&slt,mod,&rsi,rsi,0);pax=slt;pax=&ars[0];*pax=rax;}}}{{pax=&ars[1];*pax=rax;i64 rbx=rax;p64 pbx=pax;{{static i64 rbp[4];fun_to_set(rbp,&fun0);len_to_set(rbp,2);env_to_set(rbp,art);rax=fun_to_any(rbp);}*pbx=rax;}}}{{pax=&ars[2];*pax=rax;i64 rbx=rax;p64 pbx=pax;{{static i64 rbp[4];fun_to_set(rbp,&fun1);len_to_set(rbp,2);env_to_set(rbp,art);rax=fun_to_any(rbp);}*pbx=rax;}}}{{f64 _fv=({{i64 _il0[3]={0};{rax=any_to_dec(3,0);rax=f64_to_bits(any_to_f64(rax));_il0[0]=rax;}{rax=any_to_dec(4,0);rax=f64_to_bits(any_to_f64(rax));_il0[1]=rax;}{{{{{f64 _fv=((({pax=&_il0[0];bits_to_f64(*pax);})*({pax=&_il0[0];bits_to_f64(*pax);}))+(({pax=&_il0[1];bits_to_f64(*pax);})*({pax=&_il0[1];bits_to_f64(*pax);})));pax=&_il0[2];*pax=f64_to_bits(_fv);}}{pax=&_il0[2];rax=flt_to_any(bits_to_f64(*pax));goto _ie0;}}}}_ie0:;}any_to_f64(rax);});pax=&ars[3];*pax=f64_to_bits(_fv);}}{{pax=&ars[0];rax=*pax;i64 _br=rax;static i64 _bf1;i64 rbx;p64 pbx=0;if(_bf1)rbx=_bf1;else{rbx=_br;pbx=any_to_obj(rbx,1);rax=str_to_any(_s1);static i64 rsi;p64 slt;rax=any_to_key(rax,rbx,&slt,pbx,&rsi,rsi,0);pax=slt;_bf1=rax;rbx=rax;}{i64 _sv1=call_recv_get();call_recv_set(_br);i64 rsi=0;i64 rdi=3;p64 rbp=0;p64 rsp=arv+4;{{{{pax=&ars[3];rax=flt_to_any(bits_to_f64(*pax));}rsp[0]=rax;}{{{i64 _il2[3]={0};{rax=any_to_dec(5,-1);rax=f64_to_bits(any_to_f64(rax));_il2[0]=rax;}{rax=any_to_dec(5,-1);rax=f64_to_bits(any_to_f64(rax));_il2[1]=rax;}{{{{{f64 _fv=((({pax=&_il2[0];bits_to_f64(*pax);})*({pax=&_il2[0];bits_to_f64(*pax);}))+(({pax=&_il2[1];bits_to_f64(*pax);})*({pax=&_il2[1];bits_to_f64(*pax);})));pax=&_il2[2];*pax=f64_to_bits(_fv);}}{pax=&_il2[2];rax=flt_to_any(bits_to_f64(*pax));goto _ie2;}}}}_ie2:;}}rsp[1]=rax;}{{{i64 _il3[2]={0};{rax=any_to_dec(15,-1);rax=f64_to_bits(any_to_f64(rax));_il3[0]=rax;}{rax=any_to_dec(4,0);_il3[1]=rax;}{{{{{f64 _fl=({pax=&_il3[0];bits_to_f64(*pax);});f64 _fr=({pax=&_il3[1];rax=*pax;any_to_f64(rax);});rax=flt_to_any(_fl*_fr);}goto _ie3;}}}}_ie3:;}}rsp[2]=rax;}}}pbx=any_to_obj(rbx,1);rax=fun_to_get(pbx,x64)(rdi,rsp,pbx);call_recv_set(_sv1);}}}{{pax=&ars[0];rax=*pax;i64 _br=rax;static i64 _bf4;i64 rbx;p64 pbx=0;if(_bf4)rbx=_bf4;else{rbx=_br;pbx=any_to_obj(rbx,1);rax=str_to_any(_s1);static i64 rsi;p64 slt;rax=any_to_key(rax,rbx,&slt,pbx,&rsi,rsi,0);pax=slt;_bf4=rax;rbx=rax;}{i64 _sv4=call_recv_get();call_recv_set(_br);i64 rsi=0;i64 rdi=3;p64 rbp=0;p64 rsp=arv+4;{{{{{i64 rbx=rax;p64 pbx=pax;{pax=&ars[3];rax=flt_to_any(bits_to_f64(*pax));rax=any_to_tof(rax,0);}}}rsp[0]=rax;}{{{f64 _fl=({pax=&ars[3];bits_to_f64(*pax);});f64 _fr=(0x1.9p+4);rax=var_to_any(_fl==_fr);}}rsp[1]=rax;}{{{f64 _fl=({pax=&ars[3];bits_to_f64(*pax);});f64 _fr=(0x1.88p+4);rax=var_to_any(_fl>_fr);}}rsp[2]=rax;}}}pbx=any_to_obj(rbx,1);rax=fun_to_get(pbx,x64)(rdi,rsp,pbx);call_recv_set(_sv4);}}}}}}while(0);ally_loop_drain();return 0;}