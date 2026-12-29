#include "runtime.h"
static i64 _re[1];
static i64 _rs[8388608];
static c32 _c0[]={99,111,110,115,111,108,101,0};static i64 _s0[4]={0,(i64)_c0,(i64)(sizeof(_c0)/sizeof(c32)-1),(i64)&fun_of_str};
static c32 _c1[]={120,0};static i64 _s1[4]={0,(i64)_c1,(i64)(sizeof(_c1)/sizeof(c32)-1),(i64)&fun_of_str};
static c32 _c2[]={121,0};static i64 _s2[4]={0,(i64)_c2,(i64)(sizeof(_c2)/sizeof(c32)-1),(i64)&fun_of_str};
static c32 _c3[]={97,0};static i64 _s3[4]={0,(i64)_c3,(i64)(sizeof(_c3)/sizeof(c32)-1),(i64)&fun_of_str};
static c32 _c4[]={98,0};static i64 _s4[4]={0,(i64)_c4,(i64)(sizeof(_c4)/sizeof(c32)-1),(i64)&fun_of_str};
static c32 _c5[]={99,0};static i64 _s5[4]={0,(i64)_c5,(i64)(sizeof(_c5)/sizeof(c32)-1),(i64)&fun_of_str};
static c32 _c6[]={100,0};static i64 _s6[4]={0,(i64)_c6,(i64)(sizeof(_c6)/sizeof(c32)-1),(i64)&fun_of_str};
static c32 _c7[]={101,0};static i64 _s7[4]={0,(i64)_c7,(i64)(sizeof(_c7)/sizeof(c32)-1),(i64)&fun_of_str};
static c32 _c8[]={102,0};static i64 _s8[4]={0,(i64)_c8,(i64)(sizeof(_c8)/sizeof(c32)-1),(i64)&fun_of_str};
static c32 _c9[]={103,0};static i64 _s9[4]={0,(i64)_c9,(i64)(sizeof(_c9)/sizeof(c32)-1),(i64)&fun_of_str};
static c32 _c10[]={104,0};static i64 _s10[4]={0,(i64)_c10,(i64)(sizeof(_c10)/sizeof(c32)-1),(i64)&fun_of_str};
static c32 _c11[]={105,0};static i64 _s11[4]={0,(i64)_c11,(i64)(sizeof(_c11)/sizeof(c32)-1),(i64)&fun_of_str};
static c32 _c12[]={106,0};static i64 _s12[4]={0,(i64)_c12,(i64)(sizeof(_c12)/sizeof(c32)-1),(i64)&fun_of_str};
static c32 _c13[]={107,0};static i64 _s13[4]={0,(i64)_c13,(i64)(sizeof(_c13)/sizeof(c32)-1),(i64)&fun_of_str};
static c32 _c14[]={112,114,105,110,116,0};static i64 _s14[4]={0,(i64)_c14,(i64)(sizeof(_c14)/sizeof(c32)-1),(i64)&fun_of_str};
static i64 fun0(i64,p64,p64);static i64 fun0_i(i64,p64,p64);static i64 fun1(i64,p64,p64);static i64 fun1_i(i64,p64,p64);static i64 fun2(i64,p64,p64);static i64 fun2_i(i64,p64,p64);static i64 fun3(i64,p64,p64);static i64 fun3_i(i64,p64,p64);static i64 fun4(i64,p64,p64);static i64 fun4_i(i64,p64,p64);static i64 fun5(i64,p64,p64);static i64 fun5_i(i64,p64,p64);static i64 fun6(i64,p64,p64);static i64 fun6_i(i64,p64,p64);static i64 fun7(i64,p64,p64);static i64 fun7_i(i64,p64,p64);static i64 fun8(i64,p64,p64);static i64 fun8_i(i64,p64,p64);static i64 fun0_r(i64,p64,p64);static i64 fun0_ri(i64,p64,p64);static i64 fun1_r(i64,p64,p64);static i64 fun1_ri(i64,p64,p64);static i64 fun2_r(i64,p64,p64);static i64 fun2_ri(i64,p64,p64);static i64 fun3_r(i64,p64,p64);static i64 fun3_ri(i64,p64,p64);static i64 fun4_r(i64,p64,p64);static i64 fun4_ri(i64,p64,p64);static i64 fun5_r(i64,p64,p64);static i64 fun5_ri(i64,p64,p64);static i64 fun6_r(i64,p64,p64);static i64 fun6_ri(i64,p64,p64);static i64 fun7_r(i64,p64,p64);static i64 fun7_ri(i64,p64,p64);static i64 _fq0_0[4];static i64 _fq0_1[4];static i64 _fh0_0[4]={-1,-1,-1,-1};static i64 _fk0_0;static i64 _ls0;static i64 _ls1;static i64 _ls2;static i64 _ls3;static i64 _ls4;static i64 _ls5;static i64 _ls6;static i64 _ls7;static inline __attribute__((always_inline)) i64 fun0_b(i64 arc,p64 arv,p64 art,i64 _raw){art=env_to_get(art,p64);i64 rax=0;p64 pax=0;i08 eax=0;do{i64 rsi=0;i64 rdi=2;i64 f1[8]={0};p64 rbp=f1;p64 rsp=rbp+6;{{{p64 agv=arv;{{{rax=0<arc?agv[0]:null;if(_raw){pax=&f1[6];*pax=agv[0];}else{pax=&f1[6];*pax=f64_to_bits(any_to_f64(rax));}}{rax=1<arc?agv[1]:null;if(_raw){pax=&f1[7];*pax=agv[1];}else{pax=&f1[7];*pax=f64_to_bits(any_to_f64(rax));}}}}}{{{{i64 rsi=0;i64 rdi=2;p64 rsp;p64 rbp=sub_lit_new(rdi,&rsp);env_to_set(rbp,art);p64 art=rbp;{{{{f64 _fv=({pax=&f1[6];bits_to_f64(*pax);});pax=&rsp[0];*pax=rax;rax=str_to_any(_s1);pax[2]=rax;*pax=f64_to_bits(_fv);pax[2]=key_to_flt(rax);}}{{f64 _fv=({pax=&f1[7];bits_to_f64(*pax);});pax=&rsp[1];*pax=rax;rax=str_to_any(_s2);pax[2]=rax;*pax=f64_to_bits(_fv);pax[2]=key_to_flt(rax);}}}env_to_set(rbp,0);rbp[0]=_ls0;rax=sub_to_any(rbp);}return rax;}}}}}}}while(0);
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
static inline __attribute__((always_inline)) i64 fun1_b(i64 arc,p64 arv,p64 art,i64 _raw){art=env_to_get(art,p64);i64 rax=0;p64 pax=0;i08 eax=0;do{i64 rsi=0;i64 rdi=2;i64 f2[8]={0};p64 rbp=f2;p64 rsp=rbp+6;{{{p64 agv=arv;{{{rax=0<arc?agv[0]:null;if(_raw){pax=&f2[6];*pax=agv[0];}else{pax=&f2[6];*pax=f64_to_bits(any_to_f64(rax));}}{rax=1<arc?agv[1]:null;if(_raw){pax=&f2[7];*pax=agv[1];}else{pax=&f2[7];*pax=f64_to_bits(any_to_f64(rax));}}}}}{{{{i64 rsi=0;i64 rdi=2;p64 rsp;p64 rbp=sub_lit_new(rdi,&rsp);env_to_set(rbp,art);p64 art=rbp;{{{{f64 _fv=({pax=&f2[6];bits_to_f64(*pax);});pax=&rsp[0];*pax=rax;rax=str_to_any(_s2);pax[2]=rax;*pax=f64_to_bits(_fv);pax[2]=key_to_flt(rax);}}{{f64 _fv=({pax=&f2[7];bits_to_f64(*pax);});pax=&rsp[1];*pax=rax;rax=str_to_any(_s1);pax[2]=rax;*pax=f64_to_bits(_fv);pax[2]=key_to_flt(rax);}}}env_to_set(rbp,0);rbp[0]=_ls1;rax=sub_to_any(rbp);}return rax;}}}}}}}while(0);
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
static inline __attribute__((always_inline)) i64 fun2_b(i64 arc,p64 arv,p64 art,i64 _raw){art=env_to_get(art,p64);i64 rax=0;p64 pax=0;i08 eax=0;do{i64 rsi=0;i64 rdi=3;i64 f3[9]={0};p64 rbp=f3;p64 rsp=rbp+6;{{{p64 agv=arv;{{{rax=0<arc?agv[0]:null;if(_raw){pax=&f3[6];*pax=agv[0];}else{pax=&f3[6];*pax=f64_to_bits(any_to_f64(rax));}}{rax=1<arc?agv[1]:null;if(_raw){pax=&f3[7];*pax=agv[1];}else{pax=&f3[7];*pax=f64_to_bits(any_to_f64(rax));}}{rax=2<arc?agv[2]:null;if(_raw){pax=&f3[8];*pax=agv[2];}else{pax=&f3[8];*pax=f64_to_bits(any_to_f64(rax));}}}}}{{{{i64 rsi=0;i64 rdi=3;p64 rsp;p64 rbp=sub_lit_new(rdi,&rsp);env_to_set(rbp,art);p64 art=rbp;{{{{f64 _fv=({pax=&f3[6];bits_to_f64(*pax);});pax=&rsp[0];*pax=rax;rax=str_to_any(_s3);pax[3]=rax;*pax=f64_to_bits(_fv);pax[3]=key_to_flt(rax);}}{{f64 _fv=({pax=&f3[7];bits_to_f64(*pax);});pax=&rsp[1];*pax=rax;rax=str_to_any(_s1);pax[3]=rax;*pax=f64_to_bits(_fv);pax[3]=key_to_flt(rax);}}{{f64 _fv=({pax=&f3[8];bits_to_f64(*pax);});pax=&rsp[2];*pax=rax;rax=str_to_any(_s2);pax[3]=rax;*pax=f64_to_bits(_fv);pax[3]=key_to_flt(rax);}}}env_to_set(rbp,0);rbp[0]=_ls2;rax=sub_to_any(rbp);}return rax;}}}}}}}while(0);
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
static inline __attribute__((always_inline)) i64 fun3_b(i64 arc,p64 arv,p64 art,i64 _raw){art=env_to_get(art,p64);i64 rax=0;p64 pax=0;i08 eax=0;do{i64 rsi=0;i64 rdi=3;i64 f4[9]={0};p64 rbp=f4;p64 rsp=rbp+6;{{{p64 agv=arv;{{{rax=0<arc?agv[0]:null;if(_raw){pax=&f4[6];*pax=agv[0];}else{pax=&f4[6];*pax=f64_to_bits(any_to_f64(rax));}}{rax=1<arc?agv[1]:null;if(_raw){pax=&f4[7];*pax=agv[1];}else{pax=&f4[7];*pax=f64_to_bits(any_to_f64(rax));}}{rax=2<arc?agv[2]:null;if(_raw){pax=&f4[8];*pax=agv[2];}else{pax=&f4[8];*pax=f64_to_bits(any_to_f64(rax));}}}}}{{{{i64 rsi=0;i64 rdi=3;p64 rsp;p64 rbp=sub_lit_new(rdi,&rsp);env_to_set(rbp,art);p64 art=rbp;{{{{f64 _fv=({pax=&f4[6];bits_to_f64(*pax);});pax=&rsp[0];*pax=rax;rax=str_to_any(_s1);pax[3]=rax;*pax=f64_to_bits(_fv);pax[3]=key_to_flt(rax);}}{{f64 _fv=({pax=&f4[7];bits_to_f64(*pax);});pax=&rsp[1];*pax=rax;rax=str_to_any(_s4);pax[3]=rax;*pax=f64_to_bits(_fv);pax[3]=key_to_flt(rax);}}{{f64 _fv=({pax=&f4[8];bits_to_f64(*pax);});pax=&rsp[2];*pax=rax;rax=str_to_any(_s2);pax[3]=rax;*pax=f64_to_bits(_fv);pax[3]=key_to_flt(rax);}}}env_to_set(rbp,0);rbp[0]=_ls3;rax=sub_to_any(rbp);}return rax;}}}}}}}while(0);
#if defined(__clang__) && !defined(__TINYC__)
return rax;
#else
return ally_tail_finish(rax);
#endif
}static i64 fun3_i(i64,p64,p64);
static i64 fun3_i(i64 arc,p64 arv,p64 art){return fun3_b(arc,arv,art,0);}
static i64 fun3_ri(i64 arc,p64 arv,p64 art){return fun3_b(arc,arv,art,1);}
static i64 fun3(i64 arc,p64 arv,p64 art){if(ally_tail_body()){
#if defined(__clang__) && !defined(__TINYC__)
ally_musttail return fun3_i(arc,arv,art);
#else
return fun3_i(arc,arv,art);
#endif
}return ally_enter(fun3_i,arc,arv,art);}
static i64 fun3_r(i64 arc,p64 arv,p64 art){if(ally_tail_body()){
#if defined(__clang__) && !defined(__TINYC__)
ally_musttail return fun3_ri(arc,arv,art);
#else
return fun3_ri(arc,arv,art);
#endif
}return ally_enter(fun3_ri,arc,arv,art);}
static inline __attribute__((always_inline)) i64 fun4_b(i64 arc,p64 arv,p64 art,i64 _raw){art=env_to_get(art,p64);i64 rax=0;p64 pax=0;i08 eax=0;do{i64 rsi=0;i64 rdi=4;i64 f5[10]={0};p64 rbp=f5;p64 rsp=rbp+6;{{{p64 agv=arv;{{{rax=0<arc?agv[0]:null;if(_raw){pax=&f5[6];*pax=agv[0];}else{pax=&f5[6];*pax=f64_to_bits(any_to_f64(rax));}}{rax=1<arc?agv[1]:null;if(_raw){pax=&f5[7];*pax=agv[1];}else{pax=&f5[7];*pax=f64_to_bits(any_to_f64(rax));}}{rax=2<arc?agv[2]:null;if(_raw){pax=&f5[8];*pax=agv[2];}else{pax=&f5[8];*pax=f64_to_bits(any_to_f64(rax));}}{rax=3<arc?agv[3]:null;if(_raw){pax=&f5[9];*pax=agv[3];}else{pax=&f5[9];*pax=f64_to_bits(any_to_f64(rax));}}}}}{{{{i64 rsi=0;i64 rdi=4;p64 rsp;p64 rbp=sub_lit_new(rdi,&rsp);env_to_set(rbp,art);p64 art=rbp;{{{{f64 _fv=({pax=&f5[6];bits_to_f64(*pax);});pax=&rsp[0];*pax=rax;rax=str_to_any(_s5);pax[4]=rax;*pax=f64_to_bits(_fv);pax[4]=key_to_flt(rax);}}{{f64 _fv=({pax=&f5[7];bits_to_f64(*pax);});pax=&rsp[1];*pax=rax;rax=str_to_any(_s6);pax[4]=rax;*pax=f64_to_bits(_fv);pax[4]=key_to_flt(rax);}}{{f64 _fv=({pax=&f5[8];bits_to_f64(*pax);});pax=&rsp[2];*pax=rax;rax=str_to_any(_s1);pax[4]=rax;*pax=f64_to_bits(_fv);pax[4]=key_to_flt(rax);}}{{f64 _fv=({pax=&f5[9];bits_to_f64(*pax);});pax=&rsp[3];*pax=rax;rax=str_to_any(_s2);pax[4]=rax;*pax=f64_to_bits(_fv);pax[4]=key_to_flt(rax);}}}env_to_set(rbp,0);rbp[0]=_ls4;rax=sub_to_any(rbp);}return rax;}}}}}}}while(0);
#if defined(__clang__) && !defined(__TINYC__)
return rax;
#else
return ally_tail_finish(rax);
#endif
}static i64 fun4_i(i64,p64,p64);
static i64 fun4_i(i64 arc,p64 arv,p64 art){return fun4_b(arc,arv,art,0);}
static i64 fun4_ri(i64 arc,p64 arv,p64 art){return fun4_b(arc,arv,art,1);}
static i64 fun4(i64 arc,p64 arv,p64 art){if(ally_tail_body()){
#if defined(__clang__) && !defined(__TINYC__)
ally_musttail return fun4_i(arc,arv,art);
#else
return fun4_i(arc,arv,art);
#endif
}return ally_enter(fun4_i,arc,arv,art);}
static i64 fun4_r(i64 arc,p64 arv,p64 art){if(ally_tail_body()){
#if defined(__clang__) && !defined(__TINYC__)
ally_musttail return fun4_ri(arc,arv,art);
#else
return fun4_ri(arc,arv,art);
#endif
}return ally_enter(fun4_ri,arc,arv,art);}
static inline __attribute__((always_inline)) i64 fun5_b(i64 arc,p64 arv,p64 art,i64 _raw){art=env_to_get(art,p64);i64 rax=0;p64 pax=0;i08 eax=0;do{i64 rsi=0;i64 rdi=4;i64 f6[10]={0};p64 rbp=f6;p64 rsp=rbp+6;{{{p64 agv=arv;{{{rax=0<arc?agv[0]:null;if(_raw){pax=&f6[6];*pax=agv[0];}else{pax=&f6[6];*pax=f64_to_bits(any_to_f64(rax));}}{rax=1<arc?agv[1]:null;if(_raw){pax=&f6[7];*pax=agv[1];}else{pax=&f6[7];*pax=f64_to_bits(any_to_f64(rax));}}{rax=2<arc?agv[2]:null;if(_raw){pax=&f6[8];*pax=agv[2];}else{pax=&f6[8];*pax=f64_to_bits(any_to_f64(rax));}}{rax=3<arc?agv[3]:null;if(_raw){pax=&f6[9];*pax=agv[3];}else{pax=&f6[9];*pax=f64_to_bits(any_to_f64(rax));}}}}}{{{{i64 rsi=0;i64 rdi=4;p64 rsp;p64 rbp=sub_lit_new(rdi,&rsp);env_to_set(rbp,art);p64 art=rbp;{{{{f64 _fv=({pax=&f6[6];bits_to_f64(*pax);});pax=&rsp[0];*pax=rax;rax=str_to_any(_s7);pax[4]=rax;*pax=f64_to_bits(_fv);pax[4]=key_to_flt(rax);}}{{f64 _fv=({pax=&f6[7];bits_to_f64(*pax);});pax=&rsp[1];*pax=rax;rax=str_to_any(_s2);pax[4]=rax;*pax=f64_to_bits(_fv);pax[4]=key_to_flt(rax);}}{{f64 _fv=({pax=&f6[8];bits_to_f64(*pax);});pax=&rsp[2];*pax=rax;rax=str_to_any(_s8);pax[4]=rax;*pax=f64_to_bits(_fv);pax[4]=key_to_flt(rax);}}{{f64 _fv=({pax=&f6[9];bits_to_f64(*pax);});pax=&rsp[3];*pax=rax;rax=str_to_any(_s1);pax[4]=rax;*pax=f64_to_bits(_fv);pax[4]=key_to_flt(rax);}}}env_to_set(rbp,0);rbp[0]=_ls5;rax=sub_to_any(rbp);}return rax;}}}}}}}while(0);
#if defined(__clang__) && !defined(__TINYC__)
return rax;
#else
return ally_tail_finish(rax);
#endif
}static i64 fun5_i(i64,p64,p64);
static i64 fun5_i(i64 arc,p64 arv,p64 art){return fun5_b(arc,arv,art,0);}
static i64 fun5_ri(i64 arc,p64 arv,p64 art){return fun5_b(arc,arv,art,1);}
static i64 fun5(i64 arc,p64 arv,p64 art){if(ally_tail_body()){
#if defined(__clang__) && !defined(__TINYC__)
ally_musttail return fun5_i(arc,arv,art);
#else
return fun5_i(arc,arv,art);
#endif
}return ally_enter(fun5_i,arc,arv,art);}
static i64 fun5_r(i64 arc,p64 arv,p64 art){if(ally_tail_body()){
#if defined(__clang__) && !defined(__TINYC__)
ally_musttail return fun5_ri(arc,arv,art);
#else
return fun5_ri(arc,arv,art);
#endif
}return ally_enter(fun5_ri,arc,arv,art);}
static inline __attribute__((always_inline)) i64 fun6_b(i64 arc,p64 arv,p64 art,i64 _raw){art=env_to_get(art,p64);i64 rax=0;p64 pax=0;i08 eax=0;do{i64 rsi=0;i64 rdi=5;i64 f7[11]={0};p64 rbp=f7;p64 rsp=rbp+6;{{{p64 agv=arv;{{{rax=0<arc?agv[0]:null;if(_raw){pax=&f7[6];*pax=agv[0];}else{pax=&f7[6];*pax=f64_to_bits(any_to_f64(rax));}}{rax=1<arc?agv[1]:null;if(_raw){pax=&f7[7];*pax=agv[1];}else{pax=&f7[7];*pax=f64_to_bits(any_to_f64(rax));}}{rax=2<arc?agv[2]:null;if(_raw){pax=&f7[8];*pax=agv[2];}else{pax=&f7[8];*pax=f64_to_bits(any_to_f64(rax));}}{rax=3<arc?agv[3]:null;if(_raw){pax=&f7[9];*pax=agv[3];}else{pax=&f7[9];*pax=f64_to_bits(any_to_f64(rax));}}{rax=4<arc?agv[4]:null;if(_raw){pax=&f7[10];*pax=agv[4];}else{pax=&f7[10];*pax=f64_to_bits(any_to_f64(rax));}}}}}{{{{i64 rsi=0;i64 rdi=5;p64 rsp;p64 rbp=sub_lit_new(rdi,&rsp);env_to_set(rbp,art);p64 art=rbp;{{{{f64 _fv=({pax=&f7[6];bits_to_f64(*pax);});pax=&rsp[0];*pax=rax;rax=str_to_any(_s9);pax[5]=rax;*pax=f64_to_bits(_fv);pax[5]=key_to_flt(rax);}}{{f64 _fv=({pax=&f7[7];bits_to_f64(*pax);});pax=&rsp[1];*pax=rax;rax=str_to_any(_s10);pax[5]=rax;*pax=f64_to_bits(_fv);pax[5]=key_to_flt(rax);}}{{f64 _fv=({pax=&f7[8];bits_to_f64(*pax);});pax=&rsp[2];*pax=rax;rax=str_to_any(_s11);pax[5]=rax;*pax=f64_to_bits(_fv);pax[5]=key_to_flt(rax);}}{{f64 _fv=({pax=&f7[9];bits_to_f64(*pax);});pax=&rsp[3];*pax=rax;rax=str_to_any(_s1);pax[5]=rax;*pax=f64_to_bits(_fv);pax[5]=key_to_flt(rax);}}{{f64 _fv=({pax=&f7[10];bits_to_f64(*pax);});pax=&rsp[4];*pax=rax;rax=str_to_any(_s2);pax[5]=rax;*pax=f64_to_bits(_fv);pax[5]=key_to_flt(rax);}}}env_to_set(rbp,0);rbp[0]=_ls6;rax=sub_to_any(rbp);}return rax;}}}}}}}while(0);
#if defined(__clang__) && !defined(__TINYC__)
return rax;
#else
return ally_tail_finish(rax);
#endif
}static i64 fun6_i(i64,p64,p64);
static i64 fun6_i(i64 arc,p64 arv,p64 art){return fun6_b(arc,arv,art,0);}
static i64 fun6_ri(i64 arc,p64 arv,p64 art){return fun6_b(arc,arv,art,1);}
static i64 fun6(i64 arc,p64 arv,p64 art){if(ally_tail_body()){
#if defined(__clang__) && !defined(__TINYC__)
ally_musttail return fun6_i(arc,arv,art);
#else
return fun6_i(arc,arv,art);
#endif
}return ally_enter(fun6_i,arc,arv,art);}
static i64 fun6_r(i64 arc,p64 arv,p64 art){if(ally_tail_body()){
#if defined(__clang__) && !defined(__TINYC__)
ally_musttail return fun6_ri(arc,arv,art);
#else
return fun6_ri(arc,arv,art);
#endif
}return ally_enter(fun6_ri,arc,arv,art);}
static inline __attribute__((always_inline)) i64 fun7_b(i64 arc,p64 arv,p64 art,i64 _raw){art=env_to_get(art,p64);i64 rax=0;p64 pax=0;i08 eax=0;do{i64 rsi=0;i64 rdi=4;i64 f8[10]={0};p64 rbp=f8;p64 rsp=rbp+6;{{{p64 agv=arv;{{{rax=0<arc?agv[0]:null;if(_raw){pax=&f8[6];*pax=agv[0];}else{pax=&f8[6];*pax=f64_to_bits(any_to_f64(rax));}}{rax=1<arc?agv[1]:null;if(_raw){pax=&f8[7];*pax=agv[1];}else{pax=&f8[7];*pax=f64_to_bits(any_to_f64(rax));}}{rax=2<arc?agv[2]:null;if(_raw){pax=&f8[8];*pax=agv[2];}else{pax=&f8[8];*pax=f64_to_bits(any_to_f64(rax));}}{rax=3<arc?agv[3]:null;if(_raw){pax=&f8[9];*pax=agv[3];}else{pax=&f8[9];*pax=f64_to_bits(any_to_f64(rax));}}}}}{{{{i64 rsi=0;i64 rdi=4;p64 rsp;p64 rbp=sub_lit_new(rdi,&rsp);env_to_set(rbp,art);p64 art=rbp;{{{{f64 _fv=({pax=&f8[6];bits_to_f64(*pax);});pax=&rsp[0];*pax=rax;rax=str_to_any(_s12);pax[4]=rax;*pax=f64_to_bits(_fv);pax[4]=key_to_flt(rax);}}{{f64 _fv=({pax=&f8[7];bits_to_f64(*pax);});pax=&rsp[1];*pax=rax;rax=str_to_any(_s13);pax[4]=rax;*pax=f64_to_bits(_fv);pax[4]=key_to_flt(rax);}}{{f64 _fv=({pax=&f8[8];bits_to_f64(*pax);});pax=&rsp[2];*pax=rax;rax=str_to_any(_s2);pax[4]=rax;*pax=f64_to_bits(_fv);pax[4]=key_to_flt(rax);}}{{f64 _fv=({pax=&f8[9];bits_to_f64(*pax);});pax=&rsp[3];*pax=rax;rax=str_to_any(_s1);pax[4]=rax;*pax=f64_to_bits(_fv);pax[4]=key_to_flt(rax);}}}env_to_set(rbp,0);rbp[0]=_ls7;rax=sub_to_any(rbp);}return rax;}}}}}}}while(0);
#if defined(__clang__) && !defined(__TINYC__)
return rax;
#else
return ally_tail_finish(rax);
#endif
}static i64 fun7_i(i64,p64,p64);
static i64 fun7_i(i64 arc,p64 arv,p64 art){return fun7_b(arc,arv,art,0);}
static i64 fun7_ri(i64 arc,p64 arv,p64 art){return fun7_b(arc,arv,art,1);}
static i64 fun7(i64 arc,p64 arv,p64 art){if(ally_tail_body()){
#if defined(__clang__) && !defined(__TINYC__)
ally_musttail return fun7_i(arc,arv,art);
#else
return fun7_i(arc,arv,art);
#endif
}return ally_enter(fun7_i,arc,arv,art);}
static i64 fun7_r(i64 arc,p64 arv,p64 art){if(ally_tail_body()){
#if defined(__clang__) && !defined(__TINYC__)
ally_musttail return fun7_ri(arc,arv,art);
#else
return fun7_ri(arc,arv,art);
#endif
}return ally_enter(fun7_ri,arc,arv,art);}
static i64 fun8_i(i64 arc,p64 arv,p64 art){art=env_to_get(art,p64);i64 rax=0;p64 pax=0;i08 eax=0;do{i64 rsi=0;i64 rdi=1;i64 f9[7]={0};p64 rbp=f9;p64 rsp=rbp+6;{{{p64 agv=arv;{{}}}_ts1:;{{{{{f64 _fv=(0x0p+0);pax=&f9[6];*pax=f64_to_bits(_fv);}}{i64 rsi=0;i64 rdi=2;i64 f10[8]={0};p64 rbp=f10;p64 rsp=rbp+6;{{{{i64 rsi=0;i64 rdi=0;p64 rbp=0;{i64 _iv=(0LL);pax=&f10[7];*pax=_iv;}{i64 _vpr0=0,_vpn0=0;i64 _vr0=0;_vt0:;{i64 _fc0_0=_fh0_0[0];i64 _fp0_0=_fq0_0[0];i64 _fp0_1=_fq0_1[0];if(!_fk0_0)_fc0_0=-2;{i64 _fg=1;if(!_fg)goto _vg0;}i64 _lc0_0=f10[7];i64 _lc0_1=ars[1];i64 _lc0_2=arv[2];i64 _lc0_3=ars[10];i64 _lc0_4=f9[6];while(1){{i64 _il=({pax=&_lc0_0;*pax;});i64 _ir=({pax=&_lc0_1;*pax;});rax=var_to_any(_il<_ir);}i64 zfg=any_to_bit(rax,i64);if(!zfg)break;{{{{{pax=&_lc0_2;*pax=rax;i64 rbx=rax;p64 pbx=pax;{{pax=&_lc0_3;rax=*pax;i64 rbx=rax;p64 pbx=pax;{i64 _ii=((({pax=&_lc0_0;*pax;}))&((7LL)));p64 _vo=any_to_val(rbx,p64);if(__builtin_expect(!any_is_mem(rbx)||(u64)_ii>=len_to_get(_vo,u64),0)){f10[7]=_lc0_0;arv[2]=_lc0_2;f9[6]=_lc0_4;goto _vg0;}pax=&mem_to_get(_vo,p64)[_ii];rax=*pax;}}*pbx=rax;}}}{i64 _fg=1;p64 _fm0_0=0;{pax=&_lc0_2;rax=*pax;if(any_is_sub(rax)&&any_to_val(rax,p64)[0]==_fc0_0)_fm0_0=mem_to_get(any_to_val(rax,p64),p64);else _fg=0;}if(!_fg){f10[7]=_lc0_0;arv[2]=_lc0_2;f9[6]=_lc0_4;goto _vg0;}{f64 _fl0_0=({pax=&_lc0_4;bits_to_f64(*pax);});{{f64 _fv=(bits_to_f64(_fm0_0[_fp0_0])+bits_to_f64(_fm0_0[_fp0_1]));_fl0_0=_fl0_0+_fv;}}{pax=&_lc0_4;*pax=f64_to_bits(_fl0_0);}}}}}}{i64 _iv=1LL;pax=&_lc0_0;_iv=(i64)((u64)(*pax)+(u64)(_iv));*pax=_iv;}}f10[7]=_lc0_0;arv[2]=_lc0_2;f9[6]=_lc0_4;}goto _vd0;_vg0:;if(_vpn0<8&&(0||_fh0_0[1]!=-1||(_fh0_0[0]!=-1&&!_fk0_0)))goto _vp0;if(_vpn0<8)_vpr0=2;_vr0=(0||_fh0_0[0]==-1);if(_vr0)_vpr0=2;goto _vps0;_vp0:;{p64 _pa0_0=0;u64 _pn0_0=0;{pax=&ars[10];rax=*pax;if(!any_is_mem(rax))goto _vpf0;p64 _po=any_to_val(rax,p64);_pa0_0=mem_to_get(_po,p64);_pn0_0=len_to_get(_po,u64);}i64 _pok0=1;poly_vec _ph0_0=poly_shapes(_fh0_0);poly_vec _pp0_0=poly_pack(_fq0_0,_fq0_1,_fh0_0,&_pok0);if(!_pok0)goto _vpf0;{i64 _fg=1;if(!_fg)goto _vpf0;}i64 _lc0_0=f10[7];i64 _lc0_1=ars[1];i64 _lc0_2=arv[2];i64 _lc0_3=ars[10];i64 _lc0_4=f9[6];while(1){{i64 _il=({pax=&_lc0_0;*pax;});i64 _ir=({pax=&_lc0_1;*pax;});rax=var_to_any(_il<_ir);}i64 zfg=any_to_bit(rax,i64);if(!zfg)break;{{{{{pax=&_lc0_2;*pax=rax;i64 rbx=rax;p64 pbx=pax;{{pax=&_lc0_3;rax=*pax;i64 rbx=rax;p64 pbx=pax;{i64 _ii=((({pax=&_lc0_0;*pax;}))&((7LL)));if(__builtin_expect((u64)_ii>=_pn0_0,0)){f10[7]=_lc0_0;arv[2]=_lc0_2;f9[6]=_lc0_4;goto _vpf0;}pax=&_pa0_0[_ii];rax=*pax;}}*pbx=rax;}}}{i64 _fg=1;p64 _fm0_0=0;poly_vec _pm0_0;{pax=&_lc0_2;rax=*pax;if(any_is_sub(rax)){p64 _po=any_to_val(rax,p64);_pm0_0=poly_match(_po[0],_ph0_0);if(poly_any(_pm0_0))_fm0_0=mem_to_get(_po,p64);else _fg=0;}else{_fg=0;_pm0_0=poly_none();}}if(!_fg){f10[7]=_lc0_0;arv[2]=_lc0_2;f9[6]=_lc0_4;goto _vpf0;}u64 _pz0_0=poly_pick(_pm0_0,_pp0_0);i64 _fp0_0=(i64)(_pz0_0&0xffffffffULL);i64 _fp0_1=(i64)(_pz0_0>>32);{f64 _fl0_0=({pax=&_lc0_4;bits_to_f64(*pax);});{{f64 _fv=(bits_to_f64(_fm0_0[_fp0_0])+bits_to_f64(_fm0_0[_fp0_1]));_fl0_0=_fl0_0+_fv;}}{pax=&_lc0_4;*pax=f64_to_bits(_fl0_0);}}}}}}{i64 _iv=1LL;pax=&_lc0_0;_iv=(i64)((u64)(*pax)+(u64)(_iv));*pax=_iv;}}f10[7]=_lc0_0;arv[2]=_lc0_2;f9[6]=_lc0_4;}goto _vd0;_vpf0:;_vpn0++;_vpr0=_vpn0<8?2:0;_vr0=0;_vps0:;while(1){if(_vpr0&&!--_vpr0){if(_vpn0<8&&(0||_fh0_0[1]!=-1||(_fh0_0[0]!=-1&&!_fk0_0)))goto _vp0;if(_vr0&&!(0||_fh0_0[0]==-1))goto _vt0;}{i64 _il=({pax=&f10[7];*pax;});i64 _ir=({pax=&ars[1];*pax;});rax=var_to_any(_il<_ir);}i64 zfg=any_to_bit(rax,i64);if(!zfg)break;{{{{{pax=&arv[2];*pax=rax;i64 rbx=rax;p64 pbx=pax;{{pax=&ars[10];rax=*pax;i64 rbx=rax;p64 pbx=pax;{i64 _ii=((({pax=&f10[7];*pax;}))&((7LL)));p64 slt;rax=any_to_idx_i(_ii,rbx,&slt,0);pax=slt;}}*pbx=rax;}}}{i64 _fg=1;p64 _fm0_0=0;i64 _fe0_0=0,_fs0_0=0;{pax=&arv[2];rax=*pax;if(any_is_sub(rax)){i64 _s=any_to_val(rax,p64)[0];p64 _h=_fh0_0;_fe0_0=_s==_h[0]?0:_s==_h[1]?1:_s==_h[2]?2:_s==_h[3]?3:-1;if(_fe0_0<0&&_h[3]!=-1&&(_s&1))_fs0_0=_s;if(_fe0_0>=0||_fs0_0)_fm0_0=mem_to_get(any_to_val(rax,p64),p64);else{_fe0_0=0;_fg=0;}}else _fg=0;}i64 _fp0_0=_fq0_0[_fe0_0<0?0:_fe0_0];if(_fe0_0<0&&(_fp0_0=pc_flt(_fs0_0,({rax=str_to_any(_s1);rax;})))<0)_fg=0;i64 _fp0_1=_fq0_1[_fe0_0<0?0:_fe0_0];if(_fe0_0<0&&(_fp0_1=pc_flt(_fs0_0,({rax=str_to_any(_s2);rax;})))<0)_fg=0;if(_fg){f64 _fl0_0=({pax=&f9[6];bits_to_f64(*pax);});{{f64 _fv=(bits_to_f64(_fm0_0[_fp0_0])+bits_to_f64(_fm0_0[_fp0_1]));_fl0_0=_fl0_0+_fv;}}{pax=&f9[6];*pax=f64_to_bits(_fl0_0);}}else{{{f64 _fv=(({pax=&arv[2];rax=*pax;i64 _ko12=rax;rax=str_to_any(_s1);static fsite _kp12={-1};key_get_f64(rax,_ko12,&_kp12);})+({pax=&arv[2];rax=*pax;i64 _ko13=rax;rax=str_to_any(_s2);static fsite _kp13={-1};key_get_f64(rax,_ko13,&_kp13);}));pax=&f9[6];*pax=f64_to_bits(bits_to_f64(*pax)+_fv);}}{pax=&arv[2];rax=*pax;i64 _fv=rax,_fk=1;i64 _lq0=0;{rax=str_to_any(_s1);_fk&=fast_learn(_fv,rax,&_lq0);}i64 _lq1=0;{rax=str_to_any(_s2);_fk&=fast_learn(_fv,rax,&_lq1);}if(_fk){i64 _s=any_to_val(_fv,p64)[0];p64 _h=_fh0_0;i64 _e=0;while(_e<3&&_h[_e]!=-1&&_h[_e]!=_s)_e++;_fq0_0[_e]=_lq0;_fq0_1[_e]=_lq1;_h[_e]=_s;if(_e==0)_fk0_0=1;}}}}}}}{i64 _iv=1LL;pax=&f10[7];_iv=(i64)((u64)(*pax)+(u64)(_iv));*pax=_iv;}}_vd0:;}}}}}}{pax=&f9[6];rax=flt_to_any(bits_to_f64(*pax));return rax;}}}}}}}while(0);
#if defined(__clang__) && !defined(__TINYC__)
return rax;
#else
return ally_tail_finish(rax);
#endif
}static i64 fun8_i(i64,p64,p64);
static i64 fun8(i64 arc,p64 arv,p64 art){if(ally_tail_body()){
#if defined(__clang__) && !defined(__TINYC__)
ally_musttail return fun8_i(arc,arv,art);
#else
return fun8_i(arc,arv,art);
#endif
}return ally_enter(fun8_i,arc,arv,art);}

#include "runtime-noinline.h"
int main(int argc, char** argv){i64 rax=0;p64 pax=0;i08 eax=0;_argc=argc;_argv=argv;art=(p64)_re;ars=(p64)_rs;ars_end=ars+sizeof(_rs)/sizeof(i64);are=(p64)_re;arv=ars+1036;{i64 rdi=2;p64 rsp;p64 rbp=sub_lit_new(rdi,&rsp);rsp[2]=key_to_flt(str_to_any(_s1));rsp[3]=key_to_flt(str_to_any(_s2));_ls0=sub_shape_new(rbp);}{i64 rdi=2;p64 rsp;p64 rbp=sub_lit_new(rdi,&rsp);rsp[2]=key_to_flt(str_to_any(_s2));rsp[3]=key_to_flt(str_to_any(_s1));_ls1=sub_shape_new(rbp);}{i64 rdi=3;p64 rsp;p64 rbp=sub_lit_new(rdi,&rsp);rsp[3]=key_to_flt(str_to_any(_s3));rsp[4]=key_to_flt(str_to_any(_s1));rsp[5]=key_to_flt(str_to_any(_s2));_ls2=sub_shape_new(rbp);}{i64 rdi=3;p64 rsp;p64 rbp=sub_lit_new(rdi,&rsp);rsp[3]=key_to_flt(str_to_any(_s1));rsp[4]=key_to_flt(str_to_any(_s4));rsp[5]=key_to_flt(str_to_any(_s2));_ls3=sub_shape_new(rbp);}{i64 rdi=4;p64 rsp;p64 rbp=sub_lit_new(rdi,&rsp);rsp[4]=key_to_flt(str_to_any(_s5));rsp[5]=key_to_flt(str_to_any(_s6));rsp[6]=key_to_flt(str_to_any(_s1));rsp[7]=key_to_flt(str_to_any(_s2));_ls4=sub_shape_new(rbp);}{i64 rdi=4;p64 rsp;p64 rbp=sub_lit_new(rdi,&rsp);rsp[4]=key_to_flt(str_to_any(_s7));rsp[5]=key_to_flt(str_to_any(_s2));rsp[6]=key_to_flt(str_to_any(_s8));rsp[7]=key_to_flt(str_to_any(_s1));_ls5=sub_shape_new(rbp);}{i64 rdi=5;p64 rsp;p64 rbp=sub_lit_new(rdi,&rsp);rsp[5]=key_to_flt(str_to_any(_s9));rsp[6]=key_to_flt(str_to_any(_s10));rsp[7]=key_to_flt(str_to_any(_s11));rsp[8]=key_to_flt(str_to_any(_s1));rsp[9]=key_to_flt(str_to_any(_s2));_ls6=sub_shape_new(rbp);}{i64 rdi=4;p64 rsp;p64 rbp=sub_lit_new(rdi,&rsp);rsp[4]=key_to_flt(str_to_any(_s12));rsp[5]=key_to_flt(str_to_any(_s13));rsp[6]=key_to_flt(str_to_any(_s2));rsp[7]=key_to_flt(str_to_any(_s1));_ls7=sub_shape_new(rbp);}do{{{{{i64 mod_v=mod_sys();p64 pbx=&mod_v;{p64 mod=any_to_obj(*pbx,1);rax=str_to_any(_s0);static i64 rsi;p64 slt;rax=any_to_key(rax,*pbx,&slt,mod,&rsi,rsi,0);pax=slt;pax=&ars[0];*pax=rax;}}}{{i64 _iv=(10000000LL);pax=&ars[1];*pax=_iv;}}{{pax=&ars[2];*pax=rax;i64 rbx=rax;p64 pbx=pax;{{p64 rbp=new_to_get(0,8);blk_kind_set(rbp,KIND_FUN);fun_to_set(rbp,&fun0);len_to_set(rbp,2);env_to_set(rbp,art);rax=fun_to_any(rbp);}*pbx=rax;}}}{{pax=&ars[3];*pax=rax;i64 rbx=rax;p64 pbx=pax;{{p64 rbp=new_to_get(0,8);blk_kind_set(rbp,KIND_FUN);fun_to_set(rbp,&fun1);len_to_set(rbp,2);env_to_set(rbp,art);rax=fun_to_any(rbp);}*pbx=rax;}}}{{pax=&ars[4];*pax=rax;i64 rbx=rax;p64 pbx=pax;{{p64 rbp=new_to_get(0,8);blk_kind_set(rbp,KIND_FUN);fun_to_set(rbp,&fun2);len_to_set(rbp,3);env_to_set(rbp,art);rax=fun_to_any(rbp);}*pbx=rax;}}}{{pax=&ars[5];*pax=rax;i64 rbx=rax;p64 pbx=pax;{{p64 rbp=new_to_get(0,8);blk_kind_set(rbp,KIND_FUN);fun_to_set(rbp,&fun3);len_to_set(rbp,3);env_to_set(rbp,art);rax=fun_to_any(rbp);}*pbx=rax;}}}{{pax=&ars[6];*pax=rax;i64 rbx=rax;p64 pbx=pax;{{p64 rbp=new_to_get(0,8);blk_kind_set(rbp,KIND_FUN);fun_to_set(rbp,&fun4);len_to_set(rbp,4);env_to_set(rbp,art);rax=fun_to_any(rbp);}*pbx=rax;}}}{{pax=&ars[7];*pax=rax;i64 rbx=rax;p64 pbx=pax;{{p64 rbp=new_to_get(0,8);blk_kind_set(rbp,KIND_FUN);fun_to_set(rbp,&fun5);len_to_set(rbp,4);env_to_set(rbp,art);rax=fun_to_any(rbp);}*pbx=rax;}}}{{pax=&ars[8];*pax=rax;i64 rbx=rax;p64 pbx=pax;{{p64 rbp=new_to_get(0,8);blk_kind_set(rbp,KIND_FUN);fun_to_set(rbp,&fun6);len_to_set(rbp,5);env_to_set(rbp,art);rax=fun_to_any(rbp);}*pbx=rax;}}}{{pax=&ars[9];*pax=rax;i64 rbx=rax;p64 pbx=pax;{{p64 rbp=new_to_get(0,8);blk_kind_set(rbp,KIND_FUN);fun_to_set(rbp,&fun7);len_to_set(rbp,4);env_to_set(rbp,art);rax=fun_to_any(rbp);}*pbx=rax;}}}{{pax=&ars[10];*pax=rax;i64 rbx=rax;p64 pbx=pax;{i64 rsi=0;i64 rdi=8;p64 rsp;p64 rbp=arr_lit_new(rdi,&rsp);len_to_set(rbp,rdi);{{{{{pax=&ars[2];rax=*pax;i64 rbx=rax;p64 pbx=0;{i64 rsi=0;i64 rdi=2;p64 rbp=0;p64 rsp=arv+11;{{{{rsp[0]=f64_to_bits(0x1p+0);}}{{rsp[1]=f64_to_bits(0x1p+1);}}}}pbx=any_to_obj(rbx,1);rax=fun0_ri(rdi,rsp,pbx);
#if !defined(__clang__) || defined(__TINYC__)
rax=ally_tail_finish(rax);
#endif
}}}rsp[0]=rax;}{{{pax=&ars[3];rax=*pax;i64 rbx=rax;p64 pbx=0;{i64 rsi=0;i64 rdi=2;p64 rbp=0;p64 rsp=arv+11;{{{{rsp[0]=f64_to_bits(0x1.8p+1);}}{{rsp[1]=f64_to_bits(0x1p+2);}}}}pbx=any_to_obj(rbx,1);rax=fun1_ri(rdi,rsp,pbx);
#if !defined(__clang__) || defined(__TINYC__)
rax=ally_tail_finish(rax);
#endif
}}}rsp[1]=rax;}{{{pax=&ars[4];rax=*pax;i64 rbx=rax;p64 pbx=0;{i64 rsi=0;i64 rdi=3;p64 rbp=0;p64 rsp=arv+11;{{{{rsp[0]=f64_to_bits(0x0p+0);}}{{rsp[1]=f64_to_bits(0x1.4p+2);}}{{rsp[2]=f64_to_bits(0x1.8p+2);}}}}pbx=any_to_obj(rbx,1);rax=fun2_ri(rdi,rsp,pbx);
#if !defined(__clang__) || defined(__TINYC__)
rax=ally_tail_finish(rax);
#endif
}}}rsp[2]=rax;}{{{pax=&ars[5];rax=*pax;i64 rbx=rax;p64 pbx=0;{i64 rsi=0;i64 rdi=3;p64 rbp=0;p64 rsp=arv+11;{{{{rsp[0]=f64_to_bits(0x1.cp+2);}}{{rsp[1]=f64_to_bits(0x0p+0);}}{{rsp[2]=f64_to_bits(0x1p+3);}}}}pbx=any_to_obj(rbx,1);rax=fun3_ri(rdi,rsp,pbx);
#if !defined(__clang__) || defined(__TINYC__)
rax=ally_tail_finish(rax);
#endif
}}}rsp[3]=rax;}{{{pax=&ars[6];rax=*pax;i64 rbx=rax;p64 pbx=0;{i64 rsi=0;i64 rdi=4;p64 rbp=0;p64 rsp=arv+11;{{{{rsp[0]=f64_to_bits(0x0p+0);}}{{rsp[1]=f64_to_bits(0x0p+0);}}{{rsp[2]=f64_to_bits(0x1.2p+3);}}{{rsp[3]=f64_to_bits(0x1.4p+3);}}}}pbx=any_to_obj(rbx,1);rax=fun4_ri(rdi,rsp,pbx);
#if !defined(__clang__) || defined(__TINYC__)
rax=ally_tail_finish(rax);
#endif
}}}rsp[4]=rax;}{{{pax=&ars[7];rax=*pax;i64 rbx=rax;p64 pbx=0;{i64 rsi=0;i64 rdi=4;p64 rbp=0;p64 rsp=arv+11;{{{{rsp[0]=f64_to_bits(0x0p+0);}}{{rsp[1]=f64_to_bits(0x1.6p+3);}}{{rsp[2]=f64_to_bits(0x0p+0);}}{{rsp[3]=f64_to_bits(0x1.8p+3);}}}}pbx=any_to_obj(rbx,1);rax=fun5_ri(rdi,rsp,pbx);
#if !defined(__clang__) || defined(__TINYC__)
rax=ally_tail_finish(rax);
#endif
}}}rsp[5]=rax;}{{{pax=&ars[8];rax=*pax;i64 rbx=rax;p64 pbx=0;{i64 rsi=0;i64 rdi=5;p64 rbp=0;p64 rsp=arv+11;{{{{rsp[0]=f64_to_bits(0x0p+0);}}{{rsp[1]=f64_to_bits(0x0p+0);}}{{rsp[2]=f64_to_bits(0x0p+0);}}{{rsp[3]=f64_to_bits(0x1.ap+3);}}{{rsp[4]=f64_to_bits(0x1.cp+3);}}}}pbx=any_to_obj(rbx,1);rax=fun6_ri(rdi,rsp,pbx);
#if !defined(__clang__) || defined(__TINYC__)
rax=ally_tail_finish(rax);
#endif
}}}rsp[6]=rax;}{{{pax=&ars[9];rax=*pax;i64 rbx=rax;p64 pbx=0;{i64 rsi=0;i64 rdi=4;p64 rbp=0;p64 rsp=arv+11;{{{{rsp[0]=f64_to_bits(0x0p+0);}}{{rsp[1]=f64_to_bits(0x0p+0);}}{{rsp[2]=f64_to_bits(0x1.ep+3);}}{{rsp[3]=f64_to_bits(0x1p+4);}}}}pbx=any_to_obj(rbx,1);rax=fun7_ri(rdi,rsp,pbx);
#if !defined(__clang__) || defined(__TINYC__)
rax=ally_tail_finish(rax);
#endif
}}}rsp[7]=rax;}}rax=mem_to_any(rbp);}*pbx=rax;}}}{{pax=&ars[11];*pax=rax;i64 rbx=rax;p64 pbx=pax;{{p64 rbp=new_to_get(0,8);blk_kind_set(rbp,KIND_FUN);fun_to_set(rbp,&fun8);len_to_set(rbp,0);env_to_set(rbp,art);rax=fun_to_any(rbp);}*pbx=rax;}}}{{pax=&ars[0];rax=*pax;i64 _br=rax;static i64 _bf0;i64 rbx;p64 pbx=0;if(_bf0)rbx=_bf0;else{rbx=_br;pbx=any_to_obj(rbx,1);rax=str_to_any(_s14);static i64 rsi;p64 slt;rax=any_to_key(rax,rbx,&slt,pbx,&rsi,rsi,0);pax=slt;_bf0=rax;rbx=rax;}{i64 _sv0=call_recv_get();call_recv_set(_br);i64 rsi=0;i64 rdi=1;p64 rbp=0;p64 rsp=arv+12;{{{{{{i64 rsi=0;i64 rdi=2;p64 rbp=0;p64 rsp=arv+13;{{{{{i64 _il1[4]={0};p64 _iv1=arv;i64 _ia1[5];arv=_ia1;{{{{{f64 _fv=(0x0p+0);pax=&_il1[0];*pax=f64_to_bits(_fv);}}{i64 rsi=0;i64 rdi=2;i64 f11[8]={0};p64 rbp=f11;p64 rsp=rbp+6;{{{
#include "runtime-inline.h"
{i64 rsi=0;i64 rdi=0;p64 rbp=0;{i64 _iv=(0LL);pax=&_il1[1];*pax=_iv;}{i64 _vpr1=0,_vpn1=0;i64 _vr1=0;_vt1:;{i64 _fc0_0=_fh0_0[0];i64 _fp0_0=_fq0_0[0];i64 _fp0_1=_fq0_1[0];if(!_fk0_0)_fc0_0=-2;{i64 _fg=1;if(!_fg)goto _vg1;}i64 _lc1_0=ars[1];i64 _lc1_1=ars[10];while(1){{i64 _il=({pax=&_il1[1];*pax;});i64 _ir=({pax=&_lc1_0;*pax;});rax=var_to_any(_il<_ir);}i64 zfg=any_to_bit(rax,i64);if(!zfg)break;{{{{{pax=&_il1[2];*pax=rax;i64 rbx=rax;p64 pbx=pax;{{pax=&_lc1_1;rax=*pax;i64 rbx=rax;p64 pbx=pax;{i64 _ii=((({pax=&_il1[1];*pax;}))&((7LL)));p64 _vo=any_to_val(rbx,p64);if(__builtin_expect(!any_is_mem(rbx)||(u64)_ii>=len_to_get(_vo,u64),0)){goto _vg1;}pax=&mem_to_get(_vo,p64)[_ii];rax=*pax;}}*pbx=rax;}}}{i64 _fg=1;p64 _fm0_0=0;{pax=&_il1[2];rax=*pax;if(any_is_sub(rax)&&any_to_val(rax,p64)[0]==_fc0_0)_fm0_0=mem_to_get(any_to_val(rax,p64),p64);else _fg=0;}if(!_fg){goto _vg1;}{f64 _fl0_0=({pax=&_il1[0];bits_to_f64(*pax);});{{f64 _fv=(bits_to_f64(_fm0_0[_fp0_0])+bits_to_f64(_fm0_0[_fp0_1]));_fl0_0=_fl0_0+_fv;}}{pax=&_il1[0];*pax=f64_to_bits(_fl0_0);}}}}}}{i64 _iv=1LL;pax=&_il1[1];_iv=(i64)((u64)(*pax)+(u64)(_iv));*pax=_iv;}}}goto _vd1;_vg1:;if(_vpn1<8&&(0||_fh0_0[1]!=-1||(_fh0_0[0]!=-1&&!_fk0_0)))goto _vp1;if(_vpn1<8)_vpr1=2;_vr1=(0||_fh0_0[0]==-1);if(_vr1)_vpr1=2;goto _vps1;_vp1:;{p64 _pa1_0=0;u64 _pn1_0=0;{pax=&ars[10];rax=*pax;if(!any_is_mem(rax))goto _vpf1;p64 _po=any_to_val(rax,p64);_pa1_0=mem_to_get(_po,p64);_pn1_0=len_to_get(_po,u64);}i64 _pok0=1;poly_vec _ph0_0=poly_shapes(_fh0_0);poly_vec _pp0_0=poly_pack(_fq0_0,_fq0_1,_fh0_0,&_pok0);if(!_pok0)goto _vpf1;{i64 _fg=1;if(!_fg)goto _vpf1;}i64 _lc1_0=ars[1];i64 _lc1_1=ars[10];while(1){{i64 _il=({pax=&_il1[1];*pax;});i64 _ir=({pax=&_lc1_0;*pax;});rax=var_to_any(_il<_ir);}i64 zfg=any_to_bit(rax,i64);if(!zfg)break;{{{{{pax=&_il1[2];*pax=rax;i64 rbx=rax;p64 pbx=pax;{{pax=&_lc1_1;rax=*pax;i64 rbx=rax;p64 pbx=pax;{i64 _ii=((({pax=&_il1[1];*pax;}))&((7LL)));if(__builtin_expect((u64)_ii>=_pn1_0,0)){goto _vpf1;}pax=&_pa1_0[_ii];rax=*pax;}}*pbx=rax;}}}{i64 _fg=1;p64 _fm0_0=0;poly_vec _pm0_0;{pax=&_il1[2];rax=*pax;if(any_is_sub(rax)){p64 _po=any_to_val(rax,p64);_pm0_0=poly_match(_po[0],_ph0_0);if(poly_any(_pm0_0))_fm0_0=mem_to_get(_po,p64);else _fg=0;}else{_fg=0;_pm0_0=poly_none();}}if(!_fg){goto _vpf1;}u64 _pz0_0=poly_pick(_pm0_0,_pp0_0);i64 _fp0_0=(i64)(_pz0_0&0xffffffffULL);i64 _fp0_1=(i64)(_pz0_0>>32);{f64 _fl0_0=({pax=&_il1[0];bits_to_f64(*pax);});{{f64 _fv=(bits_to_f64(_fm0_0[_fp0_0])+bits_to_f64(_fm0_0[_fp0_1]));_fl0_0=_fl0_0+_fv;}}{pax=&_il1[0];*pax=f64_to_bits(_fl0_0);}}}}}}{i64 _iv=1LL;pax=&_il1[1];_iv=(i64)((u64)(*pax)+(u64)(_iv));*pax=_iv;}}}goto _vd1;_vpf1:;_vpn1++;_vpr1=_vpn1<8?2:0;_vr1=0;_vps1:;while(1){if(_vpr1&&!--_vpr1){if(_vpn1<8&&(0||_fh0_0[1]!=-1||(_fh0_0[0]!=-1&&!_fk0_0)))goto _vp1;if(_vr1&&!(0||_fh0_0[0]==-1))goto _vt1;}{i64 _il=({pax=&_il1[1];*pax;});i64 _ir=({pax=&ars[1];*pax;});rax=var_to_any(_il<_ir);}i64 zfg=any_to_bit(rax,i64);if(!zfg)break;{{{{{pax=&_il1[2];*pax=rax;i64 rbx=rax;p64 pbx=pax;{{pax=&ars[10];rax=*pax;i64 rbx=rax;p64 pbx=pax;{i64 _ii=((({pax=&_il1[1];*pax;}))&((7LL)));p64 slt;rax=any_to_idx_i(_ii,rbx,&slt,0);pax=slt;}}*pbx=rax;}}}{i64 _fg=1;p64 _fm0_0=0;i64 _fe0_0=0,_fs0_0=0;{pax=&_il1[2];rax=*pax;if(any_is_sub(rax)){i64 _s=any_to_val(rax,p64)[0];p64 _h=_fh0_0;_fe0_0=_s==_h[0]?0:_s==_h[1]?1:_s==_h[2]?2:_s==_h[3]?3:-1;if(_fe0_0<0&&_h[3]!=-1&&(_s&1))_fs0_0=_s;if(_fe0_0>=0||_fs0_0)_fm0_0=mem_to_get(any_to_val(rax,p64),p64);else{_fe0_0=0;_fg=0;}}else _fg=0;}i64 _fp0_0=_fq0_0[_fe0_0<0?0:_fe0_0];if(_fe0_0<0&&(_fp0_0=pc_flt(_fs0_0,({rax=str_to_any(_s1);rax;})))<0)_fg=0;i64 _fp0_1=_fq0_1[_fe0_0<0?0:_fe0_0];if(_fe0_0<0&&(_fp0_1=pc_flt(_fs0_0,({rax=str_to_any(_s2);rax;})))<0)_fg=0;if(_fg){f64 _fl0_0=({pax=&_il1[0];bits_to_f64(*pax);});{{f64 _fv=(bits_to_f64(_fm0_0[_fp0_0])+bits_to_f64(_fm0_0[_fp0_1]));_fl0_0=_fl0_0+_fv;}}{pax=&_il1[0];*pax=f64_to_bits(_fl0_0);}}else{{{f64 _fv=(({pax=&_il1[2];rax=*pax;i64 _ko18=rax;rax=str_to_any(_s1);static fsite _kp18={-1};key_get_f64(rax,_ko18,&_kp18);})+({pax=&_il1[2];rax=*pax;i64 _ko19=rax;rax=str_to_any(_s2);static fsite _kp19={-1};key_get_f64(rax,_ko19,&_kp19);}));pax=&_il1[0];*pax=f64_to_bits(bits_to_f64(*pax)+_fv);}}{pax=&_il1[2];rax=*pax;i64 _fv=rax,_fk=1;i64 _lq0=0;{rax=str_to_any(_s1);_fk&=fast_learn(_fv,rax,&_lq0);}i64 _lq1=0;{rax=str_to_any(_s2);_fk&=fast_learn(_fv,rax,&_lq1);}if(_fk){i64 _s=any_to_val(_fv,p64)[0];p64 _h=_fh0_0;i64 _e=0;while(_e<3&&_h[_e]!=-1&&_h[_e]!=_s)_e++;_fq0_0[_e]=_lq0;_fq0_1[_e]=_lq1;_h[_e]=_s;if(_e==0)_fk0_0=1;}}}}}}}{i64 _iv=1LL;pax=&_il1[1];_iv=(i64)((u64)(*pax)+(u64)(_iv));*pax=_iv;}}_vd1:;}}
#include "runtime-noinline.h"
}}}}{pax=&_il1[0];rax=flt_to_any(bits_to_f64(*pax));goto _ie1;}}}}_ie1:;arv=_iv1;}}rsp[0]=rax;}{{rax=any_to_dec(0,0);}rsp[1]=rax;}}}rax=typ_num_toFixed(rdi,rsp);}}}rsp[0]=rax;}}}pbx=any_to_obj(rbx,1);rax=fun_to_get(pbx,x64)(rdi,rsp,pbx);call_recv_set(_sv0);}}}}}}while(0);ally_loop_drain();return 0;}