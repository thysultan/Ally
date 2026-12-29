#include "runtime.h"
static i64 _re[1];
static i64 _rs[8388608];
static c32 _c0[]={99,111,110,115,111,108,101,0};static i64 _s0[4]={0,(i64)_c0,(i64)(sizeof(_c0)/sizeof(c32)-1),(i64)&fun_of_str};
static c32 _c1[]={110,111,119,0};static i64 _s1[4]={0,(i64)_c1,(i64)(sizeof(_c1)/sizeof(c32)-1),(i64)&fun_of_str};
static c32 _c2[]={112,114,105,110,116,0};static i64 _s2[4]={0,(i64)_c2,(i64)(sizeof(_c2)/sizeof(c32)-1),(i64)&fun_of_str};
static c32 _c3[]={99,108,98,103,45,101,108,97,112,115,101,100,45,109,115,0};static i64 _s3[4]={0,(i64)_c3,(i64)(sizeof(_c3)/sizeof(c32)-1),(i64)&fun_of_str};
static i64 fun0(i64,p64,p64);static i64 fun0_i(i64,p64,p64);static i64 fun1(i64,p64,p64);static i64 fun1_i(i64,p64,p64);static i64 fun2(i64,p64,p64);static i64 fun2_i(i64,p64,p64);static i64 fun3(i64,p64,p64);static i64 fun3_i(i64,p64,p64);static i64 fun4(i64,p64,p64);static i64 fun4_i(i64,p64,p64);static i64 fun0_r(i64,p64,p64);static i64 fun0_ri(i64,p64,p64);static inline __attribute__((always_inline)) i64 fun0_b(i64 arc,p64 arv,p64 art,i64 _raw){art=env_to_get(art,p64);i64 rax=0;p64 pax=0;i08 eax=0;do{{{{p64 agv=arv;{{{rax=0<arc?agv[0]:null;if(_raw){pax=&arv[0];*pax=agv[0];}else{pax=&arv[0];*pax=f64_to_bits(any_to_f64(rax));}}{rax=1<arc?agv[1]:null;if(_raw){pax=&arv[1];*pax=agv[1];}else{pax=&arv[1];*pax=f64_to_bits(any_to_f64(rax));}}}}}_ts1:;{{{{{f64 _fl=(0x1p+0);f64 _fr=(((((({pax=&arv[0];bits_to_f64(*pax);})+({pax=&arv[1];bits_to_f64(*pax);}))*((({pax=&arv[0];bits_to_f64(*pax);})+({pax=&arv[1];bits_to_f64(*pax);}))+(0x1p+0)))/(0x1p+1))+({pax=&arv[0];bits_to_f64(*pax);}))+(0x1p+0));rax=flt_to_any(_fl/_fr);}return rax;}}}}}}}while(0);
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
static f64 fun0_f(f64 a0,f64 a1){i64 arv[2];p64 pax=0;(void)pax;arv[0]=f64_to_bits(a0);arv[1]=f64_to_bits(a1);return ((0x1p+0)/(((((({pax=&arv[0];bits_to_f64(*pax);})+({pax=&arv[1];bits_to_f64(*pax);}))*((({pax=&arv[0];bits_to_f64(*pax);})+({pax=&arv[1];bits_to_f64(*pax);}))+(0x1p+0)))/(0x1p+1))+({pax=&arv[0];bits_to_f64(*pax);}))+(0x1p+0)));}static i64 fun1_i(i64 arc,p64 arv,p64 art){art=env_to_get(art,p64);i64 rax=0;p64 pax=0;i08 eax=0;do{i64 rsi=0;i64 rdi=2;i64 f1[8]={0};p64 rbp=f1;p64 rsp=rbp+6;{{{p64 agv=arv;{{{rax=0<arc?agv[0]:null;pax=&f1[6];*pax=rax;}{rax=1<arc?agv[1]:null;pax=&f1[7];*pax=rax;}}}}_ts2:;{{{{i64 rsi=0;i64 rdi=3;i64 f2[9]={0};p64 rbp=f2;p64 rsp=rbp+6;{{{{i64 rsi=0;i64 rdi=0;p64 rbp=0;{i64 _iv=(0LL);pax=&f2[8];*pax=_iv;}while(1){{i64 _il=({pax=&f2[8];*pax;});i64 _ir=({pax=&ars[4];*pax;});rax=var_to_any(_il<_ir);}i64 zfg=any_to_bit(rax,i64);if(!zfg)break;{i64 rsi=0;i64 rdi=4;i64 f3[10]={0};p64 rbp=f3;p64 rsp=rbp+6;{{{{f64 _fv=(0x0p+0);pax=&f3[9];*pax=f64_to_bits(_fv);}}{i64 rsi=0;i64 rdi=5;i64 f4[11]={0};p64 rbp=f4;p64 rsp=rbp+6;{{{{i64 rsi=0;i64 rdi=0;p64 rbp=0;{i64 _iv=(0LL);pax=&f4[10];*pax=_iv;}while(1){{i64 _il=({pax=&f4[10];*pax;});i64 _ir=({pax=&ars[4];*pax;});rax=var_to_any(_il<_ir);}i64 zfg=any_to_bit(rax,i64);if(!zfg)break;{{{{{f64 _fv=(fun0_f(((f64)({pax=&f2[8];*pax;})),((f64)({pax=&f4[10];*pax;})))*({pax=&f1[6];rax=*pax;i64 _ao0=rax;pax=&f4[10];rax=int_to_any(*pax);idx_get_f64(rax,_ao0);}));pax=&f3[9];*pax=f64_to_bits(bits_to_f64(*pax)+_fv);}}}}}{i64 _iv=1LL;pax=&f4[10];_iv=(i64)((u64)(*pax)+(u64)(_iv));*pax=_iv;}}}}}}}{{pax=&f1[7];rax=*pax;i64 _ao=rax;pax=&f2[8];rax=int_to_any(*pax);i64 _ai=rax;f64 _fv=({pax=&f3[9];bits_to_f64(*pax);});idx_set_f64(_ai,_ao,_fv);}}}}}{i64 _iv=1LL;pax=&f2[8];_iv=(i64)((u64)(*pax)+(u64)(_iv));*pax=_iv;}}}}}}}}}}}}}while(0);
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
static i64 fun2_i(i64 arc,p64 arv,p64 art){art=env_to_get(art,p64);i64 rax=0;p64 pax=0;i08 eax=0;do{i64 rsi=0;i64 rdi=2;i64 f5[8]={0};p64 rbp=f5;p64 rsp=rbp+6;{{{p64 agv=arv;{{{rax=0<arc?agv[0]:null;pax=&f5[6];*pax=rax;}{rax=1<arc?agv[1]:null;pax=&f5[7];*pax=rax;}}}}_ts3:;{{{{i64 rsi=0;i64 rdi=3;i64 f6[9]={0};p64 rbp=f6;p64 rsp=rbp+6;{{{{i64 rsi=0;i64 rdi=0;p64 rbp=0;{i64 _iv=(0LL);pax=&f6[8];*pax=_iv;}while(1){{i64 _il=({pax=&f6[8];*pax;});i64 _ir=({pax=&ars[4];*pax;});rax=var_to_any(_il<_ir);}i64 zfg=any_to_bit(rax,i64);if(!zfg)break;{i64 rsi=0;i64 rdi=4;i64 f7[10]={0};p64 rbp=f7;p64 rsp=rbp+6;{{{{f64 _fv=(0x0p+0);pax=&f7[9];*pax=f64_to_bits(_fv);}}{i64 rsi=0;i64 rdi=5;i64 f8[11]={0};p64 rbp=f8;p64 rsp=rbp+6;{{{{i64 rsi=0;i64 rdi=0;p64 rbp=0;{i64 _iv=(0LL);pax=&f8[10];*pax=_iv;}while(1){{i64 _il=({pax=&f8[10];*pax;});i64 _ir=({pax=&ars[4];*pax;});rax=var_to_any(_il<_ir);}i64 zfg=any_to_bit(rax,i64);if(!zfg)break;{{{{{f64 _fv=(fun0_f(((f64)({pax=&f8[10];*pax;})),((f64)({pax=&f6[8];*pax;})))*({pax=&f5[6];rax=*pax;i64 _ao1=rax;pax=&f8[10];rax=int_to_any(*pax);idx_get_f64(rax,_ao1);}));pax=&f7[9];*pax=f64_to_bits(bits_to_f64(*pax)+_fv);}}}}}{i64 _iv=1LL;pax=&f8[10];_iv=(i64)((u64)(*pax)+(u64)(_iv));*pax=_iv;}}}}}}}{{pax=&f5[7];rax=*pax;i64 _ao=rax;pax=&f6[8];rax=int_to_any(*pax);i64 _ai=rax;f64 _fv=({pax=&f7[9];bits_to_f64(*pax);});idx_set_f64(_ai,_ao,_fv);}}}}}{i64 _iv=1LL;pax=&f6[8];_iv=(i64)((u64)(*pax)+(u64)(_iv));*pax=_iv;}}}}}}}}}}}}}while(0);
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
static i64 fun3_i(i64 arc,p64 arv,p64 art){art=env_to_get(art,p64);i64 rax=0;p64 pax=0;i08 eax=0;do{{{{p64 agv=arv;{{{rax=0<arc?agv[0]:null;pax=&arv[0];*pax=rax;}{rax=1<arc?agv[1]:null;pax=&arv[1];*pax=rax;}{rax=2<arc?agv[2]:null;pax=&arv[2];*pax=rax;}}}}_ts4:;{{{{{pax=&ars[6];rax=*pax;i64 rbx=rax;p64 pbx=0;{i64 rsi=0;i64 rdi=2;p64 rbp=0;p64 rsp=arv+3;{{{{pax=&arv[0];rax=*pax;}rsp[0]=rax;}{{pax=&arv[2];rax=*pax;}rsp[1]=rax;}}}pbx=any_to_obj(rbx,1);rax=fun1_i(rdi,rsp,pbx);
#if !defined(__clang__) || defined(__TINYC__)
rax=ally_tail_finish(rax);
#endif
}}}{{pax=&ars[7];rax=*pax;i64 rbx=rax;p64 pbx=0;{i64 rsi=0;i64 rdi=2;p64 rbp=0;p64 rsp=arv+3;{{{{pax=&arv[2];rax=*pax;}rsp[0]=rax;}{{pax=&arv[1];rax=*pax;}rsp[1]=rax;}}}pbx=any_to_obj(rbx,1);rax=fun2_i(rdi,rsp,pbx);
#if !defined(__clang__) || defined(__TINYC__)
rax=ally_tail_finish(rax);
#endif
}}}}}}}}}while(0);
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
static i64 fun4_i(i64 arc,p64 arv,p64 art){art=env_to_get(art,p64);i64 rax=0;p64 pax=0;i08 eax=0;do{i64 rsi=0;i64 rdi=5;i64 f9[11]={0};p64 rbp=f9;p64 rsp=rbp+6;{{{p64 agv=arv;{{}}}_ts5:;{{{{{pax=&f9[6];*pax=rax;i64 rbx=rax;p64 pbx=pax;{i64 rsi=0;i64 rdi=0;p64 rsp;p64 rbp=arr_empty_new(8,&rsp);len_to_set(rbp,rdi);{{}rax=mem_to_any(rbp);}*pbx=rax;}}}{{pax=&f9[7];*pax=rax;i64 rbx=rax;p64 pbx=pax;{i64 rsi=0;i64 rdi=0;p64 rsp;p64 rbp=arr_empty_new(8,&rsp);len_to_set(rbp,rdi);{{}rax=mem_to_any(rbp);}*pbx=rax;}}}{{pax=&f9[8];*pax=rax;i64 rbx=rax;p64 pbx=pax;{i64 rsi=0;i64 rdi=0;p64 rsp;p64 rbp=arr_empty_new(8,&rsp);len_to_set(rbp,rdi);{{}rax=mem_to_any(rbp);}*pbx=rax;}}}{i64 rsi=0;i64 rdi=4;i64 f10[10]={0};p64 rbp=f10;p64 rsp=rbp+6;{{{{i64 rsi=0;i64 rdi=0;p64 rbp=0;{i64 _iv=(0LL);pax=&f10[9];*pax=_iv;}while(1){{i64 _il=({pax=&f10[9];*pax;});i64 _ir=({pax=&ars[4];*pax;});rax=var_to_any(_il<_ir);}i64 zfg=any_to_bit(rax,i64);if(!zfg)break;{{{{{pax=&f9[6];rax=*pax;i64 _ao=rax;pax=&f10[9];rax=int_to_any(*pax);i64 _ai=rax;f64 _fv=(0x1p+0);idx_set_f64(_ai,_ao,_fv);}}{{pax=&f9[7];rax=*pax;i64 _ao=rax;pax=&f10[9];rax=int_to_any(*pax);i64 _ai=rax;f64 _fv=(0x0p+0);idx_set_f64(_ai,_ao,_fv);}}{{pax=&f9[8];rax=*pax;i64 _ao=rax;pax=&f10[9];rax=int_to_any(*pax);i64 _ai=rax;f64 _fv=(0x0p+0);idx_set_f64(_ai,_ao,_fv);}}}}}{i64 _iv=1LL;pax=&f10[9];_iv=(i64)((u64)(*pax)+(u64)(_iv));*pax=_iv;}}}}}}}{i64 rsi=0;i64 rdi=4;i64 f11[10]={0};p64 rbp=f11;p64 rsp=rbp+6;{{{{i64 rsi=0;i64 rdi=0;p64 rbp=0;{i64 _iv=(0LL);pax=&f11[9];*pax=_iv;}while(1){{i64 _il=({pax=&f11[9];*pax;});i64 _ir=(10LL);rax=var_to_any(_il<_ir);}i64 zfg=any_to_bit(rax,i64);if(!zfg)break;{{{{{pax=&ars[8];rax=*pax;i64 rbx=rax;p64 pbx=0;{i64 rsi=0;i64 rdi=3;p64 rbp=0;p64 rsp=arv+4;{{{{pax=&f9[6];rax=*pax;}rsp[0]=rax;}{{pax=&f9[7];rax=*pax;}rsp[1]=rax;}{{pax=&f9[8];rax=*pax;}rsp[2]=rax;}}}pbx=any_to_obj(rbx,1);rax=fun3_i(rdi,rsp,pbx);
#if !defined(__clang__) || defined(__TINYC__)
rax=ally_tail_finish(rax);
#endif
}}}{{pax=&ars[8];rax=*pax;i64 rbx=rax;p64 pbx=0;{i64 rsi=0;i64 rdi=3;p64 rbp=0;p64 rsp=arv+4;{{{{pax=&f9[7];rax=*pax;}rsp[0]=rax;}{{pax=&f9[6];rax=*pax;}rsp[1]=rax;}{{pax=&f9[8];rax=*pax;}rsp[2]=rax;}}}pbx=any_to_obj(rbx,1);rax=fun3_i(rdi,rsp,pbx);
#if !defined(__clang__) || defined(__TINYC__)
rax=ally_tail_finish(rax);
#endif
}}}}}}{i64 _iv=1LL;pax=&f11[9];_iv=(i64)((u64)(*pax)+(u64)(_iv));*pax=_iv;}}}}}}}{{f64 _fv=(0x0p+0);pax=&f9[9];*pax=f64_to_bits(_fv);}}{{f64 _fv=(0x0p+0);pax=&f9[10];*pax=f64_to_bits(_fv);}}{i64 rsi=0;i64 rdi=6;i64 f12[12]={0};p64 rbp=f12;p64 rsp=rbp+6;{{{{i64 rsi=0;i64 rdi=0;p64 rbp=0;{i64 _iv=(0LL);pax=&f12[11];*pax=_iv;}while(1){{i64 _il=({pax=&f12[11];*pax;});i64 _ir=({pax=&ars[4];*pax;});rax=var_to_any(_il<_ir);}i64 zfg=any_to_bit(rax,i64);if(!zfg)break;{{{{{f64 _fv=(({pax=&f9[6];rax=*pax;i64 _ao2=rax;pax=&f12[11];rax=int_to_any(*pax);idx_get_f64(rax,_ao2);})*({pax=&f9[7];rax=*pax;i64 _ao3=rax;pax=&f12[11];rax=int_to_any(*pax);idx_get_f64(rax,_ao3);}));pax=&f9[9];*pax=f64_to_bits(bits_to_f64(*pax)+_fv);}}{{f64 _fv=(({pax=&f9[7];rax=*pax;i64 _ao4=rax;pax=&f12[11];rax=int_to_any(*pax);idx_get_f64(rax,_ao4);})*({pax=&f9[7];rax=*pax;i64 _ao5=rax;pax=&f12[11];rax=int_to_any(*pax);idx_get_f64(rax,_ao5);}));pax=&f9[10];*pax=f64_to_bits(bits_to_f64(*pax)+_fv);}}}}}{i64 _iv=1LL;pax=&f12[11];_iv=(i64)((u64)(*pax)+(u64)(_iv));*pax=_iv;}}}}}}}{{pax=&ars[0];rax=*pax;i64 _br=rax;static i64 _bf1;i64 rbx;p64 pbx=0;if(_bf1)rbx=_bf1;else{rbx=_br;pbx=any_to_obj(rbx,1);rax=str_to_any(_s2);static i64 rsi;p64 slt;rax=any_to_key(rax,rbx,&slt,pbx,&rsi,rsi,0);pax=slt;_bf1=rax;rbx=rax;}{i64 _sv1=call_recv_get();call_recv_set(_br);i64 rsi=0;i64 rdi=1;p64 rbp=0;p64 rsp=arv+5;{{{{{{i64 rsi=0;i64 rdi=2;p64 rbp=0;p64 rsp=arv+6;{{{{{{f64 _fl=({pax=&f9[9];bits_to_f64(*pax);});f64 _fr=({pax=&f9[10];bits_to_f64(*pax);});rax=flt_to_any(_fl/_fr);}rax=ally_math_sqrt(rax);}}rsp[0]=rax;}{{rax=any_to_dec(9,0);}rsp[1]=rax;}}}rax=typ_num_toFixed(rdi,rsp);}}}rsp[0]=rax;}}}pbx=any_to_obj(rbx,1);rax=fun_to_get(pbx,x64)(rdi,rsp,pbx);call_recv_set(_sv1);}}}}}}}}}while(0);
#if defined(__clang__) && !defined(__TINYC__)
return rax;
#else
return ally_tail_finish(rax);
#endif
}static i64 fun4_i(i64,p64,p64);
static i64 fun4(i64 arc,p64 arv,p64 art){if(ally_tail_body()){
#if defined(__clang__) && !defined(__TINYC__)
ally_musttail return fun4_i(arc,arv,art);
#else
return fun4_i(arc,arv,art);
#endif
}return ally_enter(fun4_i,arc,arv,art);}

#include "runtime-noinline.h"
int main(int argc, char** argv){i64 rax=0;p64 pax=0;i08 eax=0;_argc=argc;_argv=argv;art=(p64)_re;ars=(p64)_rs;ars_end=ars+sizeof(_rs)/sizeof(i64);are=(p64)_re;arv=ars+1034;do{{{{{i64 mod_v=mod_sys();p64 pbx=&mod_v;{p64 mod=any_to_obj(*pbx,1);rax=str_to_any(_s0);static i64 rsi;p64 slt;rax=any_to_key(rax,*pbx,&slt,mod,&rsi,rsi,0);pax=slt;pax=&ars[0];*pax=rax;}}}{{i64 mod_v=mod_math();p64 pbx=&mod_v;rax=*pbx;pax=&ars[1];*pax=rax;}}{{i64 mod_v=mod_performance();p64 pbx=&mod_v;rax=*pbx;pax=&ars[2];*pax=rax;}}{{pax=&ars[3];*pax=rax;i64 rbx=rax;p64 pbx=pax;{{pax=&ars[2];rax=*pax;i64 _br=rax;static i64 _bf0;i64 rbx;p64 pbx=0;if(_bf0)rbx=_bf0;else{rbx=_br;pbx=any_to_obj(rbx,1);rax=str_to_any(_s1);static i64 rsi;p64 slt;rax=any_to_key(rax,rbx,&slt,pbx,&rsi,rsi,0);pax=slt;_bf0=rax;rbx=rax;}{i64 _sv0=call_recv_get();call_recv_set(_br);i64 rsi=0;i64 rdi=0;p64 rbp=0;p64 rsp=arv+4;{{}}pbx=any_to_obj(rbx,1);rax=fun_to_get(pbx,x64)(rdi,rsp,pbx);call_recv_set(_sv0);}}*pbx=rax;}}}{{i64 _iv=(1000LL);pax=&ars[4];*pax=_iv;}}{{pax=&ars[5];*pax=rax;i64 rbx=rax;p64 pbx=pax;{{static i64 rbp[4];fun_to_set(rbp,&fun0);len_to_set(rbp,2);env_to_set(rbp,art);rax=fun_to_any(rbp);}*pbx=rax;}}}{{pax=&ars[6];*pax=rax;i64 rbx=rax;p64 pbx=pax;{{p64 rbp=new_to_get(0,8);blk_kind_set(rbp,KIND_FUN);fun_to_set(rbp,&fun1);len_to_set(rbp,2);env_to_set(rbp,art);rax=fun_to_any(rbp);}*pbx=rax;}}}{{pax=&ars[7];*pax=rax;i64 rbx=rax;p64 pbx=pax;{{p64 rbp=new_to_get(0,8);blk_kind_set(rbp,KIND_FUN);fun_to_set(rbp,&fun2);len_to_set(rbp,2);env_to_set(rbp,art);rax=fun_to_any(rbp);}*pbx=rax;}}}{{pax=&ars[8];*pax=rax;i64 rbx=rax;p64 pbx=pax;{{static i64 rbp[4];fun_to_set(rbp,&fun3);len_to_set(rbp,3);env_to_set(rbp,art);rax=fun_to_any(rbp);}*pbx=rax;}}}{{pax=&ars[9];*pax=rax;i64 rbx=rax;p64 pbx=pax;{{p64 rbp=new_to_get(0,8);blk_kind_set(rbp,KIND_FUN);fun_to_set(rbp,&fun4);len_to_set(rbp,0);env_to_set(rbp,art);rax=fun_to_any(rbp);}*pbx=rax;}}}{{pax=&ars[9];rax=*pax;i64 rbx=rax;p64 pbx=0;{i64 rsi=0;i64 rdi=0;p64 rbp=0;p64 rsp=arv+10;{{}}pbx=any_to_obj(rbx,1);rax=fun4_i(rdi,rsp,pbx);
#if !defined(__clang__) || defined(__TINYC__)
rax=ally_tail_finish(rax);
#endif
}}}{{pax=&ars[0];rax=*pax;i64 _br=rax;static i64 _bf2;i64 rbx;p64 pbx=0;if(_bf2)rbx=_bf2;else{rbx=_br;pbx=any_to_obj(rbx,1);rax=str_to_any(_s2);static i64 rsi;p64 slt;rax=any_to_key(rax,rbx,&slt,pbx,&rsi,rsi,0);pax=slt;_bf2=rax;rbx=rax;}{i64 _sv2=call_recv_get();call_recv_set(_br);i64 rsi=0;i64 rdi=2;p64 rbp=0;p64 rsp=arv+10;{{{{rax=str_to_any(_s3);}rsp[0]=rax;}{{{{pax=&ars[2];rax=*pax;i64 _br=rax;static i64 _bf4;i64 rbx;p64 pbx=0;if(_bf4)rbx=_bf4;else{rbx=_br;pbx=any_to_obj(rbx,1);rax=str_to_any(_s1);static i64 rsi;p64 slt;rax=any_to_key(rax,rbx,&slt,pbx,&rsi,rsi,0);pax=slt;_bf4=rax;rbx=rax;}{i64 _sv4=call_recv_get();call_recv_set(_br);i64 rsi=0;i64 rdi=0;p64 rbp=0;p64 rsp=arv+12;{{}}pbx=any_to_obj(rbx,1);rax=fun_to_get(pbx,x64)(rdi,rsp,pbx);call_recv_set(_sv4);}}i64 rbx=rax;p64 pbx=pax;{pax=&ars[3];rax=*pax;rax=any_to_sub(rbx,rax);}}}rsp[1]=rax;}}}pbx=any_to_obj(rbx,1);rax=fun_to_get(pbx,x64)(rdi,rsp,pbx);call_recv_set(_sv2);}}}}}}while(0);ally_loop_drain();return 0;}