#include "runtime.h"
static i64 _re[1];
static i64 _rs[8388608];
static c32 _c0[]={99,111,110,115,111,108,101,0};static i64 _s0[4]={0,(i64)_c0,(i64)(sizeof(_c0)/sizeof(c32)-1),(i64)&fun_of_str};
static c32 _c1[]={97,0};static i64 _s1[4]={0,(i64)_c1,(i64)(sizeof(_c1)/sizeof(c32)-1),(i64)&fun_of_str};
static c32 _c2[]={98,0};static i64 _s2[4]={0,(i64)_c2,(i64)(sizeof(_c2)/sizeof(c32)-1),(i64)&fun_of_str};
static c32 _c3[]={99,0};static i64 _s3[4]={0,(i64)_c3,(i64)(sizeof(_c3)/sizeof(c32)-1),(i64)&fun_of_str};
static c32 _c4[]={115,0};static i64 _s4[4]={0,(i64)_c4,(i64)(sizeof(_c4)/sizeof(c32)-1),(i64)&fun_of_str};
static c32 _c5[]={118,0};static i64 _s5[4]={0,(i64)_c5,(i64)(sizeof(_c5)/sizeof(c32)-1),(i64)&fun_of_str};
static c32 _c6[]={110,97,109,101,0};static i64 _s6[4]={0,(i64)_c6,(i64)(sizeof(_c6)/sizeof(c32)-1),(i64)&fun_of_str};
static c32 _c7[]={104,101,108,100,0};static i64 _s7[4]={0,(i64)_c7,(i64)(sizeof(_c7)/sizeof(c32)-1),(i64)&fun_of_str};
static c32 _c8[]={112,114,105,110,116,0};static i64 _s8[4]={0,(i64)_c8,(i64)(sizeof(_c8)/sizeof(c32)-1),(i64)&fun_of_str};
static c32 _c9[]={105,0};static i64 _s9[4]={0,(i64)_c9,(i64)(sizeof(_c9)/sizeof(c32)-1),(i64)&fun_of_str};
static c32 _c10[]={0};static i64 _s10[4]={0,(i64)_c10,(i64)(sizeof(_c10)/sizeof(c32)-1),(i64)&fun_of_str};
static c32 _c11[]={97,98,0};static i64 _s11[4]={0,(i64)_c11,(i64)(sizeof(_c11)/sizeof(c32)-1),(i64)&fun_of_str};
static c32 _c12[]={107,0};static i64 _s12[4]={0,(i64)_c12,(i64)(sizeof(_c12)/sizeof(c32)-1),(i64)&fun_of_str};
static c32 _c13[]={107,48,0};static i64 _s13[4]={0,(i64)_c13,(i64)(sizeof(_c13)/sizeof(c32)-1),(i64)&fun_of_str};
static c32 _c14[]={107,49,0};static i64 _s14[4]={0,(i64)_c14,(i64)(sizeof(_c14)/sizeof(c32)-1),(i64)&fun_of_str};
static c32 _c15[]={107,50,0};static i64 _s15[4]={0,(i64)_c15,(i64)(sizeof(_c15)/sizeof(c32)-1),(i64)&fun_of_str};
static c32 _c16[]={107,51,0};static i64 _s16[4]={0,(i64)_c16,(i64)(sizeof(_c16)/sizeof(c32)-1),(i64)&fun_of_str};
static c32 _c17[]={107,52,0};static i64 _s17[4]={0,(i64)_c17,(i64)(sizeof(_c17)/sizeof(c32)-1),(i64)&fun_of_str};
static c32 _c18[]={107,53,0};static i64 _s18[4]={0,(i64)_c18,(i64)(sizeof(_c18)/sizeof(c32)-1),(i64)&fun_of_str};
static c32 _c19[]={107,54,0};static i64 _s19[4]={0,(i64)_c19,(i64)(sizeof(_c19)/sizeof(c32)-1),(i64)&fun_of_str};
static c32 _c20[]={107,55,0};static i64 _s20[4]={0,(i64)_c20,(i64)(sizeof(_c20)/sizeof(c32)-1),(i64)&fun_of_str};
static c32 _c21[]={107,56,0};static i64 _s21[4]={0,(i64)_c21,(i64)(sizeof(_c21)/sizeof(c32)-1),(i64)&fun_of_str};
static c32 _c22[]={107,57,0};static i64 _s22[4]={0,(i64)_c22,(i64)(sizeof(_c22)/sizeof(c32)-1),(i64)&fun_of_str};
static c32 _c23[]={107,49,48,0};static i64 _s23[4]={0,(i64)_c23,(i64)(sizeof(_c23)/sizeof(c32)-1),(i64)&fun_of_str};
static c32 _c24[]={102,108,111,111,114,0};static i64 _s24[4]={0,(i64)_c24,(i64)(sizeof(_c24)/sizeof(c32)-1),(i64)&fun_of_str};
static c32 _c25[]={120,0};static i64 _s25[4]={0,(i64)_c25,(i64)(sizeof(_c25)/sizeof(c32)-1),(i64)&fun_of_str};
static c32 _c26[]={121,0};static i64 _s26[4]={0,(i64)_c26,(i64)(sizeof(_c26)/sizeof(c32)-1),(i64)&fun_of_str};
static i64 fun0(i64,p64,p64);static i64 fun0_i(i64,p64,p64);static i64 fun1(i64,p64,p64);static i64 fun1_i(i64,p64,p64);static i64 fun2(i64,p64,p64);static i64 fun2_i(i64,p64,p64);static i64 fun3(i64,p64,p64);static i64 fun3_i(i64,p64,p64);static i64 fun4(i64,p64,p64);static i64 fun4_i(i64,p64,p64);static i64 fun5(i64,p64,p64);static i64 fun5_i(i64,p64,p64);static i64 fun0_r(i64,p64,p64);static i64 fun0_ri(i64,p64,p64);static i64 fun3_r(i64,p64,p64);static i64 fun3_ri(i64,p64,p64);static i64 fun4_r(i64,p64,p64);static i64 fun4_ri(i64,p64,p64);static i64 fun5_r(i64,p64,p64);static i64 fun5_ri(i64,p64,p64);static i64 _fq0_0[4];static i64 _fq0_1[4];static i64 _fh0_0[4]={-1,-1,-1,-1};static i64 _fk0_0;static i64 _ls0;static i64 _ls2;static i64 _ls3;static i64 _ls4;static i64 _ls5;static i64 _ls6;static i64 _ls7;static inline __attribute__((always_inline)) i64 fun0_b(i64 arc,p64 arv,p64 art,i64 _raw){art=env_to_get(art,p64);i64 rax=0;p64 pax=0;i08 eax=0;do{i64 rsi=0;i64 rdi=2;i64 f1[8]={0};p64 rbp=f1;p64 rsp=rbp+6;{{{p64 agv=arv;{{{rax=0<arc?agv[0]:null;if(_raw){pax=&f1[6];*pax=agv[0];}else{pax=&f1[6];*pax=any_to_int(rax);}}}}}{{{{{f64 _fv=(0x0p+0);pax=&f1[7];*pax=f64_to_bits(_fv);}}{i64 rsi=0;i64 rdi=3;i64 f2[9]={0};p64 rbp=f2;p64 rsp=rbp+6;{{{{i64 rsi=0;i64 rdi=0;p64 rbp=0;{i64 _iv=(0LL);pax=&f2[8];*pax=_iv;}while(1){{i64 _il=({pax=&f2[8];*pax;});i64 _ir=({pax=&f1[6];*pax;});rax=var_to_any(_il<_ir);}i64 zfg=any_to_bit(rax,i64);if(!zfg)break;{i64 rsi=0;i64 rdi=4;i64 f3[10]={0};p64 rbp=f3;p64 rsp=rbp+6;{{{{pax=&f3[9];*pax=rax;i64 rbx=rax;p64 pbx=pax;{i64 rsi=0;i64 rdi=3;p64 rsp;p64 rbp=sub_lit_new(rdi,&rsp);env_to_set(rbp,art);p64 art=rbp;{{{{pax=&rsp[0];*pax=rax;rax=str_to_any(_s1);pax[3]=rax;i64 rbx=rax;p64 pbx=pax;{pax=&f2[8];rax=int_to_any(*pax);*pbx=rax;}}}{{pax=&rsp[1];*pax=rax;rax=str_to_any(_s2);pax[3]=rax;i64 rbx=rax;p64 pbx=pax;{i64 rsi=0;i64 rdi=2;p64 rsp;p64 rbp=arr_lit_new(rdi,&rsp);len_to_set(rbp,rdi);{{{{pax=&f2[8];rax=int_to_any(*pax);}rsp[0]=rax;}{{{i64 _il=({pax=&f2[8];*pax;});i64 _ir=(1LL);rax=int_to_any((i64)((u64)(_il)+(u64)(_ir)));}}rsp[1]=rax;}}rax=mem_to_any(rbp);}*pbx=rax;}}}{{pax=&rsp[2];*pax=rax;rax=str_to_any(_s3);pax[3]=rax;i64 rbx=rax;p64 pbx=pax;{{rax=str_to_any(_s4);i64 rbx=rax;p64 pbx=pax;{pax=&f2[8];rax=int_to_any(*pax);rax=any_to_add(rbx,rax);}}*pbx=rax;}}}}env_to_set(rbp,0);rbp[0]=_ls0;rax=sub_to_any(rbp);}*pbx=rax;}}}{{f64 _fv=({{pax=&f3[9];rax=*pax;i64 _so=rax;p64 _sm=0;i64 _sk=0;if(any_is_sub(_so)){p64 _sb=any_to_val(_so,p64);_sm=mem_to_get(_sb,p64);if(_sm&&1<len_to_get(_sb,i64))_sk=_sm[(_sm[-2]&GC_SIZE_MASK)/16+1];}if(_sm&&key_raw(_sk)==str_to_any(_s2))rax=key_is_flt(_sk)?flt_to_any(bits_to_f64(_sm[1])):_sm[1];else{i64 rbx=_so;p64 pbx=any_to_obj(rbx,1);rax=str_to_any(_s2);static i64 rsi;p64 slt;rax=any_to_key(rax,rbx,&slt,pbx,&rsi,rsi,0);}}i64 _ao1=rax;rax=any_to_dec(1,0);idx_get_f64(rax,_ao1);});pax=&f1[7];*pax=f64_to_bits(bits_to_f64(*pax)+_fv);}}}}}{i64 _iv=1LL;pax=&f2[8];_iv=(i64)((u64)(*pax)+(u64)(_iv));*pax=_iv;}}}}}}}{pax=&f1[7];rax=flt_to_any(bits_to_f64(*pax));return rax;}}}}}}}while(0);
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
static i64 fun1_i(i64 arc,p64 arv,p64 art){art=env_to_get(art,p64);i64 rax=0;p64 pax=0;i08 eax=0;do{i64 rsi=0;i64 rdi=1;p64 rsp;p64 rbp=arr_lit_new(rdi,&rsp);len_to_set(rbp,rdi);env_to_set(rbp,art);p64 art=rbp;{{{p64 agv=arv;{{}}}{{{{{pax=art;eax=0;while(eax--)pax=env_to_get(pax,p64);pax=&mem_to_get(pax,p64)[0];*pax=rax;i64 rbx=rax;p64 pbx=pax;{i64 rsi=0;i64 rdi=2;p64 rsp;p64 rbp=sub_lit_new(rdi,&rsp);env_to_set(rbp,art);p64 art=rbp;{{{{pax=&rsp[0];*pax=rax;rax=str_to_any(_s5);pax[2]=rax;i64 rbx=rax;p64 pbx=pax;{rax=any_to_dec(41,0);*pbx=rax;}}}{{pax=&rsp[1];*pax=rax;rax=str_to_any(_s6);pax[2]=rax;i64 rbx=rax;p64 pbx=pax;{rax=str_to_any(_s7);*pbx=rax;}}}}env_to_set(rbp,0);rbp[0]=_ls2;rax=sub_to_any(rbp);}*pbx=rax;}}}{{p64 rbp=new_to_get(0,8);blk_kind_set(rbp,KIND_FUN);fun_to_set(rbp,&fun2);len_to_set(rbp,0);env_to_set(rbp,art);rax=fun_to_any(rbp);}return rax;}}}}}}}while(0);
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
static i64 fun2_i(i64 arc,p64 arv,p64 art){art=env_to_get(art,p64);i64 rax=0;p64 pax=0;i08 eax=0;do{{{{p64 agv=arv;{{}}}_ts1:;{{{{{{pax=art;eax=0;while(eax--)pax=env_to_get(pax,p64);pax=&mem_to_get(pax,p64)[0];rax=*pax;i64 _so=rax;p64 _sm=0;i64 _sk=0;if(any_is_sub(_so)){p64 _sb=any_to_val(_so,p64);_sm=mem_to_get(_sb,p64);if(_sm&&0<len_to_get(_sb,i64))_sk=_sm[(_sm[-2]&GC_SIZE_MASK)/16+0];}if(_sm&&key_raw(_sk)==str_to_any(_s5))rax=key_is_flt(_sk)?flt_to_any(bits_to_f64(_sm[0])):_sm[0];else{i64 rbx=_so;p64 pbx=any_to_obj(rbx,1);rax=str_to_any(_s5);static i64 rsi;p64 slt;rax=any_to_key(rax,rbx,&slt,pbx,&rsi,rsi,0);}}i64 rbx=rax;p64 pbx=pax;{rax=any_to_dec(1,0);rax=any_to_add(rbx,rax);}}return rax;}}}}}}}while(0);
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
static inline __attribute__((always_inline)) i64 fun3_b(i64 arc,p64 arv,p64 art,i64 _raw){art=env_to_get(art,p64);i64 rax=0;p64 pax=0;i08 eax=0;do{i64 rsi=0;i64 rdi=3;i64 f9[9]={0};p64 rbp=f9;p64 rsp=rbp+6;{{{p64 agv=arv;{{{rax=0<arc?agv[0]:null;pax=&f9[6];*pax=rax;}{rax=1<arc?agv[1]:null;pax=&f9[7];*pax=rax;}{rax=2<arc?agv[2]:null;if(_raw){pax=&f9[8];*pax=agv[2];}else{pax=&f9[8];*pax=any_to_int(rax);}}}}}{{{{i64 rsi=0;i64 rdi=3;i64 f10[9]={0};p64 rbp=f10;p64 rsp=rbp+6;{{{{i64 _il=({pax=&f9[8];*pax;});i64 _ir=(0LL);rax=var_to_any(_il==_ir);}i64 zfg=any_to_bit(rax,i64);if(zfg){{{{{pax=&ars[2];rax=*pax;i64 rbx=rax;p64 pbx=0;{i64 rsi=0;i64 rdi=1;p64 rbp=0;p64 rsp=arv+3;{{{{rsp[0]=({rax=any_to_dec(100000,0);any_to_int(rax);});}}}}pbx=any_to_obj(rbx,1);rax=fun0_ri(rdi,rsp,pbx);
#if !defined(__clang__) || defined(__TINYC__)
rax=ally_tail_finish(rax);
#endif
}}}{{{pax=&f9[6];rax=*pax;i64 rbx=rax;p64 pbx=pax;{rax=str_to_any(_s12);pbx=any_to_obj(rbx,1);static i64 rsi;p64 slt;rax=any_to_key(rax,rbx,&slt,pbx,&rsi,rsi,0);pax=slt;}}i64 rbx=rax;p64 pbx=pax;{{pax=&f9[7];rax=*pax;i64 rbx=rax;p64 pbx=pax;{i64 _ii=(0LL);p64 slt;rax=any_to_idx_i(_ii,rbx,&slt,0);pax=slt;}}rax=any_to_add(rbx,rax);}}return rax;}}}}}}}}{{i64 _tt7[3];{i64 rsi=0;i64 rdi=1;p64 rsp;p64 rbp=sub_lit_new(rdi,&rsp);env_to_set(rbp,art);p64 art=rbp;{{{{pax=&rsp[0];*pax=rax;rax=str_to_any(_s12);pax[2]=rax;i64 rbx=rax;p64 pbx=pax;{{{pax=&f9[6];rax=*pax;i64 rbx=rax;p64 pbx=pax;{rax=str_to_any(_s12);pbx=any_to_obj(rbx,1);static i64 rsi;p64 slt;rax=any_to_key(rax,rbx,&slt,pbx,&rsi,rsi,0);pax=slt;}}i64 rbx=rax;p64 pbx=pax;{rax=any_to_dec(1,0);rax=any_to_add(rbx,rax);}}*pbx=rax;}}}}env_to_set(rbp,0);rbp[0]=_ls4;rax=sub_to_any(rbp);}_tt7[0]=rax;}{i64 rsi=0;i64 rdi=1;p64 rsp;p64 rbp=arr_lit_new(rdi,&rsp);len_to_set(rbp,rdi);{{{{{{pax=&f9[7];rax=*pax;i64 rbx=rax;p64 pbx=pax;{i64 _ii=(0LL);p64 slt;rax=any_to_idx_i(_ii,rbx,&slt,0);pax=slt;}}i64 rbx=rax;p64 pbx=pax;{rax=any_to_dec(1,0);rax=any_to_add(rbx,rax);}}}rsp[0]=rax;}}rax=mem_to_any(rbp);}_tt7[1]=rax;}{{i64 _il=({pax=&f9[8];*pax;});i64 _ir=(1LL);rax=int_to_any((i64)((u64)(_il)-(u64)(_ir)));}_tt7[2]=rax;}pax=&ars[8];rax=*pax;i64 _tc7=rax;p64 _tp7=any_to_obj(_tc7,1);{p64 _tb7=ally_tail_buf();_tb7[0]=_tt7[0];_tb7[1]=_tt7[1];_tb7[2]=_tt7[2];_tb7[2]=any_to_int(_tb7[2]);
#if defined(__clang__) && !defined(__TINYC__)
ally_tail_start(3,_tp7,fun3_ri);return 0;
#else
ally_tail_start(3,_tp7,fun3_ri);return 0;
#endif
}}}}}}}}}while(0);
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
static inline __attribute__((always_inline)) i64 fun4_b(i64 arc,p64 arv,p64 art,i64 _raw){art=env_to_get(art,p64);i64 rax=0;p64 pax=0;i08 eax=0;do{i64 rsi=0;i64 rdi=2;i64 f12[8]={0};p64 rbp=f12;p64 rsp=rbp+6;{{{p64 agv=arv;{{{rax=0<arc?agv[0]:null;if(_raw){pax=&f12[6];*pax=agv[0];}else{pax=&f12[6];*pax=any_to_int(rax);}}}}}{{{{{pax=&f12[7];*pax=rax;i64 rbx=rax;p64 pbx=pax;{i64 rsi=0;i64 rdi=0;p64 rsp;p64 rbp=arr_empty_new(8,&rsp);len_to_set(rbp,rdi);{{}rax=mem_to_any(rbp);}*pbx=rax;}}}{i64 rsi=0;i64 rdi=3;i64 f13[9]={0};p64 rbp=f13;p64 rsp=rbp+6;{{{{i64 rsi=0;i64 rdi=0;p64 rbp=0;{i64 _iv=(0LL);pax=&f13[8];*pax=_iv;}while(1){{i64 _il=({pax=&f13[8];*pax;});i64 _ir=({pax=&f12[6];*pax;});rax=var_to_any(_il<_ir);}i64 zfg=any_to_bit(rax,i64);if(!zfg)break;{i64 rsi=0;i64 rdi=3;i64 f14[9]={0};p64 rbp=f14;p64 rsp=rbp+6;{{{{{pax=&f12[7];rax=*pax;i64 rbx=rax;p64 pbx=pax;{{i64 rbx=rax;p64 pbx=pax;{pax=&f12[7];rax=*pax;rax=any_to_len(rbx,rax);}}{p64 slt;rax=any_to_idx(rax,rbx,&slt,pbx);pax=slt;}}}i64 rbx=rax;p64 pbx=pax;{i64 rsi=0;i64 rdi=2;p64 rsp;p64 rbp=sub_lit_new(rdi,&rsp);env_to_set(rbp,art);p64 art=rbp;{{{{pax=&rsp[0];*pax=rax;rax=str_to_any(_s25);pax[2]=rax;i64 rbx=rax;p64 pbx=pax;{{pax=&f13[8];rax=int_to_any(*pax);i64 rbx=rax;p64 pbx=pax;{rax=any_to_dec(5,-1);rax=any_to_mul(rbx,rax);}}*pbx=rax;}}}{{pax=&rsp[1];*pax=rax;rax=str_to_any(_s26);pax[2]=rax;i64 rbx=rax;p64 pbx=pax;{{pax=&f13[8];rax=int_to_any(*pax);i64 rbx=rax;p64 pbx=pax;{rax=any_to_dec(25,-2);rax=any_to_mul(rbx,rax);}}*pbx=rax;}}}}env_to_set(rbp,0);rbp[0]=_ls7;rax=sub_to_any(rbp);}*pbx=rax;}}}}}}{i64 _iv=1LL;pax=&f13[8];_iv=(i64)((u64)(*pax)+(u64)(_iv));*pax=_iv;}}}}}}}{pax=&f12[7];rax=*pax;return rax;}}}}}}}while(0);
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
static inline __attribute__((always_inline)) i64 fun5_b(i64 arc,p64 arv,p64 art,i64 _raw){art=env_to_get(art,p64);i64 rax=0;p64 pax=0;i08 eax=0;do{i64 rsi=0;i64 rdi=3;i64 f15[9]={0};p64 rbp=f15;p64 rsp=rbp+6;{{{p64 agv=arv;{{{rax=0<arc?agv[0]:null;pax=&f15[6];*pax=rax;}{rax=1<arc?agv[1]:null;if(_raw){pax=&f15[7];*pax=agv[1];}else{pax=&f15[7];*pax=any_to_int(rax);}}}}}_ts2:;{{{{{f64 _fv=(0x0p+0);pax=&f15[8];*pax=f64_to_bits(_fv);}}{i64 rsi=0;i64 rdi=4;i64 f16[10]={0};p64 rbp=f16;p64 rsp=rbp+6;{{{{i64 rsi=0;i64 rdi=0;p64 rbp=0;{i64 _iv=(0LL);pax=&f16[9];*pax=_iv;}while(1){{i64 _il=({pax=&f16[9];*pax;});i64 _ir=({pax=&f15[7];*pax;});rax=var_to_any(_il<_ir);}i64 zfg=any_to_bit(rax,i64);if(!zfg)break;{i64 rsi=0;i64 rdi=4;i64 f17[10]={0};p64 rbp=f17;p64 rsp=rbp+6;{{{i64 rsi=0;i64 rdi=5;i64 f18[11]={0};p64 rbp=f18;p64 rsp=rbp+6;{{{{i64 rsi=0;i64 rdi=0;p64 rbp=0;{i64 _iv=(0LL);pax=&f18[10];*pax=_iv;}while(1){{pax=&f18[10];rax=int_to_any(*pax);i64 rbx=rax;p64 pbx=pax;{{i64 rbx=rax;p64 pbx=pax;{pax=&f15[6];rax=*pax;rax=any_to_len(rbx,rax);}}rax=any_to_ltn(rbx,rax);}}i64 zfg=any_to_bit(rax,i64);if(!zfg)break;{{{{{pax=&arv[5];*pax=rax;i64 rbx=rax;p64 pbx=pax;{{pax=&f15[6];rax=*pax;i64 rbx=rax;p64 pbx=pax;{i64 _ii=({pax=&f18[10];*pax;});p64 slt;rax=any_to_idx_i(_ii,rbx,&slt,0);pax=slt;}}*pbx=rax;}}}{i64 _fg=1;p64 _fm0_0=0;i64 _fe0_0=0,_fs0_0=0;{pax=&arv[5];rax=*pax;if(any_is_sub(rax)){i64 _s=any_to_val(rax,p64)[0];p64 _h=_fh0_0;_fe0_0=_s==_h[0]?0:_s==_h[1]?1:_s==_h[2]?2:_s==_h[3]?3:-1;if(_fe0_0<0&&_h[3]!=-1&&(_s&1))_fs0_0=_s;if(_fe0_0>=0||_fs0_0)_fm0_0=mem_to_get(any_to_val(rax,p64),p64);else{_fe0_0=0;_fg=0;}}else _fg=0;}i64 _fp0_0=_fq0_0[_fe0_0<0?0:_fe0_0];if(_fe0_0<0&&(_fp0_0=pc_flt(_fs0_0,({rax=str_to_any(_s25);rax;})))<0)_fg=0;i64 _fp0_1=_fq0_1[_fe0_0<0?0:_fe0_0];if(_fe0_0<0&&(_fp0_1=pc_flt(_fs0_0,({rax=str_to_any(_s26);rax;})))<0)_fg=0;if(_fg){f64 _fl0_0=({pax=&f15[8];bits_to_f64(*pax);});{{f64 _fv=(bits_to_f64(_fm0_0[_fp0_0])+bits_to_f64(_fm0_0[_fp0_1]));_fm0_0[_fp0_0]=f64_to_bits(_fv);}}{{f64 _fv=bits_to_f64(_fm0_0[_fp0_0]);_fl0_0=_fl0_0+_fv;}}{pax=&f15[8];*pax=f64_to_bits(_fl0_0);}}else{{{{pax=&arv[5];rax=*pax;i64 rbx=rax;p64 pbx=pax;{rax=str_to_any(_s25);pbx=any_to_obj(rbx,1);static i64 rsi;p64 slt;rax=any_to_key(rax,rbx,&slt,pbx,&rsi,rsi,1);pax=slt;}}i64 rbx=rax;p64 pbx=pax;{{{pax=&arv[5];rax=*pax;i64 rbx=rax;p64 pbx=pax;{rax=str_to_any(_s25);pbx=any_to_obj(rbx,1);static i64 rsi;p64 slt;rax=any_to_key(rax,rbx,&slt,pbx,&rsi,rsi,0);pax=slt;}}i64 rbx=rax;p64 pbx=pax;{{pax=&arv[5];rax=*pax;i64 rbx=rax;p64 pbx=pax;{rax=str_to_any(_s26);pbx=any_to_obj(rbx,1);static i64 rsi;p64 slt;rax=any_to_key(rax,rbx,&slt,pbx,&rsi,rsi,0);pax=slt;}}rax=any_to_add(rbx,rax);}}*pbx=rax;}}}{{f64 _fv=({pax=&arv[5];rax=*pax;i64 _ko8=rax;rax=str_to_any(_s25);static fsite _kp8={-1};key_get_f64(rax,_ko8,&_kp8);});pax=&f15[8];*pax=f64_to_bits(bits_to_f64(*pax)+_fv);}}{pax=&arv[5];rax=*pax;i64 _fv=rax,_fk=1;i64 _lq0=0;{rax=str_to_any(_s25);_fk&=fast_learn(_fv,rax,&_lq0);}i64 _lq1=0;{rax=str_to_any(_s26);_fk&=fast_learn(_fv,rax,&_lq1);}if(_fk){i64 _s=any_to_val(_fv,p64)[0];p64 _h=_fh0_0;i64 _e=0;while(_e<3&&_h[_e]!=-1&&_h[_e]!=_s)_e++;_fq0_0[_e]=_lq0;_fq0_1[_e]=_lq1;_h[_e]=_s;if(_e==0)_fk0_0=1&&_lq0==0&&_lq1==1;}}}}}}}{i64 _iv=1LL;pax=&f18[10];_iv=(i64)((u64)(*pax)+(u64)(_iv));*pax=_iv;}}}}}}}{{pax=&ars[2];rax=*pax;i64 rbx=rax;p64 pbx=0;{i64 rsi=0;i64 rdi=1;p64 rbp=0;p64 rsp=arv+4;{{{{rsp[0]=({rax=any_to_dec(2000,0);any_to_int(rax);});}}}}pbx=any_to_obj(rbx,1);rax=fun0_ri(rdi,rsp,pbx);
#if !defined(__clang__) || defined(__TINYC__)
rax=ally_tail_finish(rax);
#endif
}}}}}}{i64 _iv=1LL;pax=&f16[9];_iv=(i64)((u64)(*pax)+(u64)(_iv));*pax=_iv;}}}}}}}{pax=&f15[8];rax=flt_to_any(bits_to_f64(*pax));return rax;}}}}}}}while(0);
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

#include "runtime-noinline.h"
int main(int argc, char** argv){i64 rax=0;p64 pax=0;i08 eax=0;_argc=argc;_argv=argv;art=(p64)_re;ars=(p64)_rs;ars_end=ars+sizeof(_rs)/sizeof(i64);are=(p64)_re;arv=ars+1038;{i64 rdi=3;p64 rsp;p64 rbp=sub_lit_new(rdi,&rsp);rsp[3]=str_to_any(_s1);rsp[4]=str_to_any(_s2);rsp[5]=str_to_any(_s3);_ls0=sub_shape_new(rbp);}{i64 rdi=2;p64 rsp;p64 rbp=sub_lit_new(rdi,&rsp);rsp[2]=str_to_any(_s5);rsp[3]=str_to_any(_s6);_ls2=sub_shape_new(rbp);}{i64 rdi=1;p64 rsp;p64 rbp=sub_lit_new(rdi,&rsp);rsp[2]=str_to_any(_s9);_ls3=sub_shape_new(rbp);}{i64 rdi=1;p64 rsp;p64 rbp=sub_lit_new(rdi,&rsp);rsp[2]=str_to_any(_s12);_ls4=sub_shape_new(rbp);}{i64 rdi=1;p64 rsp;p64 rbp=sub_lit_new(rdi,&rsp);rsp[2]=str_to_any(_s12);_ls5=sub_shape_new(rbp);}{i64 rdi=10;p64 rsp;p64 rbp=sub_cap_new(rdi,11,&rsp);rsp[11]=str_to_any(_s13);rsp[12]=str_to_any(_s14);rsp[13]=str_to_any(_s15);rsp[14]=str_to_any(_s16);rsp[15]=str_to_any(_s17);rsp[16]=str_to_any(_s18);rsp[17]=str_to_any(_s19);rsp[18]=str_to_any(_s20);rsp[19]=str_to_any(_s21);rsp[20]=str_to_any(_s22);_ls6=sub_shape_new(rbp);}{i64 rdi=2;p64 rsp;p64 rbp=sub_lit_new(rdi,&rsp);rsp[2]=str_to_any(_s25);rsp[3]=str_to_any(_s26);_ls7=sub_shape_new(rbp);}do{{{{{i64 mod_v=mod_sys();p64 pbx=&mod_v;{p64 mod=any_to_obj(*pbx,1);rax=str_to_any(_s0);static i64 rsi;p64 slt;rax=any_to_key(rax,*pbx,&slt,mod,&rsi,rsi,0);pax=slt;pax=&ars[0];*pax=rax;}}}{{i64 mod_v=mod_math();p64 pbx=&mod_v;rax=*pbx;pax=&ars[1];*pax=rax;}}{{pax=&ars[2];*pax=rax;i64 rbx=rax;p64 pbx=pax;{{p64 rbp=new_to_get(0,8);blk_kind_set(rbp,KIND_FUN);fun_to_set(rbp,&fun0);len_to_set(rbp,1);env_to_set(rbp,art);rax=fun_to_any(rbp);}*pbx=rax;}}}{{pax=&ars[3];*pax=rax;i64 rbx=rax;p64 pbx=pax;{{p64 rbp=new_to_get(0,8);blk_kind_set(rbp,KIND_FUN);fun_to_set(rbp,&fun1);len_to_set(rbp,0);env_to_set(rbp,art);rax=fun_to_any(rbp);}*pbx=rax;}}}{{pax=&ars[4];*pax=rax;i64 rbx=rax;p64 pbx=pax;{{pax=&ars[3];rax=*pax;i64 rbx=rax;p64 pbx=0;{i64 rsi=0;i64 rdi=0;p64 rbp=0;p64 rsp=arv+5;{{}}pbx=any_to_obj(rbx,1);rax=fun1_i(rdi,rsp,pbx);
#if !defined(__clang__) || defined(__TINYC__)
rax=ally_tail_finish(rax);
#endif
}}*pbx=rax;}}}{{pax=&ars[2];rax=*pax;i64 rbx=rax;p64 pbx=0;{i64 rsi=0;i64 rdi=1;p64 rbp=0;p64 rsp=arv+5;{{{{rsp[0]=({rax=any_to_dec(300000,0);any_to_int(rax);});}}}}pbx=any_to_obj(rbx,1);rax=fun0_ri(rdi,rsp,pbx);
#if !defined(__clang__) || defined(__TINYC__)
rax=ally_tail_finish(rax);
#endif
}}}{{pax=&ars[0];rax=*pax;i64 _br=rax;static i64 _bf2;i64 rbx;p64 pbx=0;if(_bf2)rbx=_bf2;else{rbx=_br;pbx=any_to_obj(rbx,1);rax=str_to_any(_s8);static i64 rsi;p64 slt;rax=any_to_key(rax,rbx,&slt,pbx,&rsi,rsi,0);pax=slt;_bf2=rax;rbx=rax;}{i64 _sv2=call_recv_get();call_recv_set(_br);i64 rsi=0;i64 rdi=1;p64 rbp=0;p64 rsp=arv+5;{{{{{pax=&ars[4];rax=*pax;i64 rbx=rax;p64 pbx=pax;{i64 rsi=0;i64 rdi=0;p64 rbp=0;p64 rsp=arv+6;{{}}pbx=any_to_obj(rbx,1);rax=fun_to_get(pbx,x64)(rdi,rsp,pbx);}}}rsp[0]=rax;}}}pbx=any_to_obj(rbx,1);rax=fun_to_get(pbx,x64)(rdi,rsp,pbx);call_recv_set(_sv2);}}}{{pax=&ars[5];*pax=rax;i64 rbx=rax;p64 pbx=pax;{i64 rsi=0;i64 rdi=0;p64 rsp;p64 rbp=arr_empty_new(8,&rsp);len_to_set(rbp,rdi);{{}rax=mem_to_any(rbp);}*pbx=rax;}}}{i64 rsi=0;i64 rdi=7;i64 f4[13]={0};p64 rbp=f4;p64 rsp=rbp+6;{{{
#include "runtime-inline.h"
{i64 rsi=0;i64 rdi=0;p64 rbp=0;{i64 _iv=(0LL);pax=&f4[12];*pax=_iv;}while(1){{i64 _il=({pax=&f4[12];*pax;});i64 _ir=(200000LL);rax=var_to_any(_il<_ir);}i64 zfg=any_to_bit(rax,i64);if(!zfg)break;{i64 rsi=0;i64 rdi=7;i64 f5[13]={0};p64 rbp=f5;p64 rsp=rbp+6;{{{{{pax=&ars[5];rax=*pax;i64 rbx=rax;p64 pbx=pax;{{i64 rbx=rax;p64 pbx=pax;{pax=&ars[5];rax=*pax;rax=any_to_len(rbx,rax);}}{p64 slt;rax=any_to_idx(rax,rbx,&slt,pbx);pax=slt;}}}i64 rbx=rax;p64 pbx=pax;{i64 rsi=0;i64 rdi=1;p64 rsp;p64 rbp=sub_lit_new(rdi,&rsp);env_to_set(rbp,art);p64 art=rbp;{{{{pax=&rsp[0];*pax=rax;rax=str_to_any(_s9);pax[2]=rax;i64 rbx=rax;p64 pbx=pax;{pax=&f4[12];rax=int_to_any(*pax);*pbx=rax;}}}}env_to_set(rbp,0);rbp[0]=_ls3;rax=sub_to_any(rbp);}*pbx=rax;}}}{{{{{i64 _il=int_mod(({pax=&f4[12];*pax;}),(50000LL));i64 _ir=(0LL);rax=var_to_any(_il==_ir);}i64 zfg=any_to_bit(rax,i64);if(zfg){{{{{pax=&ars[2];rax=*pax;i64 rbx=rax;p64 pbx=0;{i64 rsi=0;i64 rdi=1;p64 rbp=0;p64 rsp=arv+7;{{{{rsp[0]=({rax=any_to_dec(20000,0);any_to_int(rax);});}}}}pbx=any_to_obj(rbx,1);rax=fun0_ri(rdi,rsp,pbx);
#if !defined(__clang__) || defined(__TINYC__)
rax=ally_tail_finish(rax);
#endif
}}}}}}}}}}}}}{i64 _iv=1LL;pax=&f4[12];_iv=(i64)((u64)(*pax)+(u64)(_iv));*pax=_iv;}}}
#include "runtime-noinline.h"
}}}}{{i64 _iv=(0LL);pax=&ars[6];*pax=_iv;}}{i64 rsi=0;i64 rdi=8;i64 f6[14]={0};p64 rbp=f6;p64 rsp=rbp+6;{{{
#include "runtime-inline.h"
{i64 rsi=0;i64 rdi=0;p64 rbp=0;{i64 _iv=(0LL);pax=&f6[13];*pax=_iv;}while(1){{pax=&f6[13];rax=int_to_any(*pax);i64 rbx=rax;p64 pbx=pax;{{i64 rbx=rax;p64 pbx=pax;{pax=&ars[5];rax=*pax;rax=any_to_len(rbx,rax);}}rax=any_to_ltn(rbx,rax);}}i64 zfg=any_to_bit(rax,i64);if(!zfg)break;{{{{{i64 _iv=({{{pax=&ars[5];rax=*pax;i64 rbx=rax;p64 pbx=pax;{i64 _ii=({pax=&f6[13];*pax;});p64 slt;rax=any_to_idx_i(_ii,rbx,&slt,0);pax=slt;}}i64 rbx=rax;p64 pbx=pax;{rax=str_to_any(_s9);pbx=any_to_obj(rbx,1);static i64 rsi;p64 slt;rax=any_to_key(rax,rbx,&slt,pbx,&rsi,rsi,0);pax=slt;}}any_to_int(rax);});pax=&ars[6];_iv=(i64)((u64)(*pax)+(u64)(_iv));*pax=_iv;}}}}}{i64 _iv=1LL;pax=&f6[13];_iv=(i64)((u64)(*pax)+(u64)(_iv));*pax=_iv;}}}
#include "runtime-noinline.h"
}}}}{{pax=&ars[0];rax=*pax;i64 _br=rax;static i64 _bf3;i64 rbx;p64 pbx=0;if(_bf3)rbx=_bf3;else{rbx=_br;pbx=any_to_obj(rbx,1);rax=str_to_any(_s8);static i64 rsi;p64 slt;rax=any_to_key(rax,rbx,&slt,pbx,&rsi,rsi,0);pax=slt;_bf3=rax;rbx=rax;}{i64 _sv3=call_recv_get();call_recv_set(_br);i64 rsi=0;i64 rdi=2;p64 rbp=0;p64 rsp=arv+7;{{{{{i64 rbx=rax;p64 pbx=pax;{pax=&ars[5];rax=*pax;rax=any_to_len(rbx,rax);}}}rsp[0]=rax;}{{pax=&ars[6];rax=int_to_any(*pax);}rsp[1]=rax;}}}pbx=any_to_obj(rbx,1);rax=fun_to_get(pbx,x64)(rdi,rsp,pbx);call_recv_set(_sv3);}}}{{pax=&ars[7];*pax=rax;i64 rbx=rax;p64 pbx=pax;{rax=str_to_any(_s10);*pbx=rax;}}}{i64 rsi=0;i64 rdi=9;i64 f7[15]={0};p64 rbp=f7;p64 rsp=rbp+6;{{{
#include "runtime-inline.h"
{i64 rsi=0;i64 rdi=0;p64 rbp=0;{i64 _iv=(0LL);pax=&f7[14];*pax=_iv;}while(1){{i64 _il=({pax=&f7[14];*pax;});i64 _ir=(3000LL);rax=var_to_any(_il<_ir);}i64 zfg=any_to_bit(rax,i64);if(!zfg)break;{i64 rsi=0;i64 rdi=9;i64 f8[15]={0};p64 rbp=f8;p64 rsp=rbp+6;{{{{pax=&ars[7];rax=*pax;i64 rbx=rax;p64 pbx=pax;{rax=str_to_any(_s11);rax=any_to_add(rbx,rax);*pbx=rax;}}}{{{{{i64 _il=int_mod(({pax=&f7[14];*pax;}),(500LL));i64 _ir=(0LL);rax=var_to_any(_il==_ir);}i64 zfg=any_to_bit(rax,i64);if(zfg){{{{{pax=&ars[2];rax=*pax;i64 rbx=rax;p64 pbx=0;{i64 rsi=0;i64 rdi=1;p64 rbp=0;p64 rsp=arv+9;{{{{rsp[0]=({rax=any_to_dec(20000,0);any_to_int(rax);});}}}}pbx=any_to_obj(rbx,1);rax=fun0_ri(rdi,rsp,pbx);
#if !defined(__clang__) || defined(__TINYC__)
rax=ally_tail_finish(rax);
#endif
}}}}}}}}}}}}}{i64 _iv=1LL;pax=&f7[14];_iv=(i64)((u64)(*pax)+(u64)(_iv));*pax=_iv;}}}
#include "runtime-noinline.h"
}}}}{{pax=&ars[0];rax=*pax;i64 _br=rax;static i64 _bf4;i64 rbx;p64 pbx=0;if(_bf4)rbx=_bf4;else{rbx=_br;pbx=any_to_obj(rbx,1);rax=str_to_any(_s8);static i64 rsi;p64 slt;rax=any_to_key(rax,rbx,&slt,pbx,&rsi,rsi,0);pax=slt;_bf4=rax;rbx=rax;}{i64 _sv4=call_recv_get();call_recv_set(_br);i64 rsi=0;i64 rdi=2;p64 rbp=0;p64 rsp=arv+8;{{{{{i64 rbx=rax;p64 pbx=pax;{pax=&ars[7];rax=*pax;rax=any_to_len(rbx,rax);}}}rsp[0]=rax;}{{{{i64 rsi=0;i64 rdi=3;p64 rbp=0;p64 rsp=arv+10;{{{{pax=&ars[7];rax=*pax;}rsp[0]=rax;}{{rax=any_to_dec(0,0);}rsp[1]=rax;}{{rax=any_to_dec(6,0);}rsp[2]=rax;}}}rax=typ_str_slice(rdi,rsp);}}}rsp[1]=rax;}}}pbx=any_to_obj(rbx,1);rax=fun_to_get(pbx,x64)(rdi,rsp,pbx);call_recv_set(_sv4);}}}{{pax=&ars[8];*pax=rax;i64 rbx=rax;p64 pbx=pax;{{p64 rbp=new_to_get(0,8);blk_kind_set(rbp,KIND_FUN);fun_to_set(rbp,&fun3);len_to_set(rbp,3);env_to_set(rbp,art);rax=fun_to_any(rbp);}*pbx=rax;}}}{{pax=&ars[0];rax=*pax;i64 _br=rax;static i64 _bf9;i64 rbx;p64 pbx=0;if(_bf9)rbx=_bf9;else{rbx=_br;pbx=any_to_obj(rbx,1);rax=str_to_any(_s8);static i64 rsi;p64 slt;rax=any_to_key(rax,rbx,&slt,pbx,&rsi,rsi,0);pax=slt;_bf9=rax;rbx=rax;}{i64 _sv9=call_recv_get();call_recv_set(_br);i64 rsi=0;i64 rdi=1;p64 rbp=0;p64 rsp=arv+9;{{{{{pax=&ars[8];rax=*pax;i64 rbx=rax;p64 pbx=0;{i64 rsi=0;i64 rdi=3;p64 rbp=0;p64 rsp=arv+10;{{{{i64 rsi=0;i64 rdi=1;p64 rsp;p64 rbp=sub_lit_new(rdi,&rsp);env_to_set(rbp,art);p64 art=rbp;{{{{pax=&rsp[0];*pax=rax;rax=str_to_any(_s12);pax[2]=rax;i64 rbx=rax;p64 pbx=pax;{rax=any_to_dec(0,0);*pbx=rax;}}}}env_to_set(rbp,0);rbp[0]=_ls5;rax=sub_to_any(rbp);}}rsp[0]=rax;}{{i64 rsi=0;i64 rdi=1;p64 rsp;p64 rbp=arr_lit_new(rdi,&rsp);len_to_set(rbp,rdi);{{{{rax=any_to_dec(0,0);}rsp[0]=rax;}}rax=mem_to_any(rbp);}}rsp[1]=rax;}{{rsp[2]=({rax=any_to_dec(50,0);any_to_int(rax);});}}}}pbx=any_to_obj(rbx,1);rax=fun3_ri(rdi,rsp,pbx);
#if !defined(__clang__) || defined(__TINYC__)
rax=ally_tail_finish(rax);
#endif
}}}rsp[0]=rax;}}}pbx=any_to_obj(rbx,1);rax=fun_to_get(pbx,x64)(rdi,rsp,pbx);call_recv_set(_sv9);}}}{{pax=&ars[9];*pax=rax;i64 rbx=rax;p64 pbx=pax;{i64 rsi=0;i64 rdi=10;p64 rsp;p64 rbp=sub_cap_new(rdi,11,&rsp);env_to_set(rbp,art);p64 art=rbp;{{{{pax=&rsp[0];*pax=rax;rax=str_to_any(_s13);pax[11]=rax;i64 rbx=rax;p64 pbx=pax;{rax=any_to_dec(0,0);*pbx=rax;}}}{{pax=&rsp[1];*pax=rax;rax=str_to_any(_s14);pax[11]=rax;i64 rbx=rax;p64 pbx=pax;{rax=any_to_dec(1,0);*pbx=rax;}}}{{pax=&rsp[2];*pax=rax;rax=str_to_any(_s15);pax[11]=rax;i64 rbx=rax;p64 pbx=pax;{rax=any_to_dec(2,0);*pbx=rax;}}}{{pax=&rsp[3];*pax=rax;rax=str_to_any(_s16);pax[11]=rax;i64 rbx=rax;p64 pbx=pax;{rax=any_to_dec(3,0);*pbx=rax;}}}{{pax=&rsp[4];*pax=rax;rax=str_to_any(_s17);pax[11]=rax;i64 rbx=rax;p64 pbx=pax;{rax=any_to_dec(4,0);*pbx=rax;}}}{{pax=&rsp[5];*pax=rax;rax=str_to_any(_s18);pax[11]=rax;i64 rbx=rax;p64 pbx=pax;{rax=any_to_dec(5,0);*pbx=rax;}}}{{pax=&rsp[6];*pax=rax;rax=str_to_any(_s19);pax[11]=rax;i64 rbx=rax;p64 pbx=pax;{rax=any_to_dec(6,0);*pbx=rax;}}}{{pax=&rsp[7];*pax=rax;rax=str_to_any(_s20);pax[11]=rax;i64 rbx=rax;p64 pbx=pax;{rax=any_to_dec(7,0);*pbx=rax;}}}{{pax=&rsp[8];*pax=rax;rax=str_to_any(_s21);pax[11]=rax;i64 rbx=rax;p64 pbx=pax;{rax=any_to_dec(8,0);*pbx=rax;}}}{{pax=&rsp[9];*pax=rax;rax=str_to_any(_s22);pax[11]=rax;i64 rbx=rax;p64 pbx=pax;{rax=any_to_dec(9,0);*pbx=rax;}}}}env_to_set(rbp,0);rbp[0]=_ls6;rax=sub_to_any(rbp);}*pbx=rax;}}}{{{pax=&ars[9];rax=*pax;i64 rbx=rax;p64 pbx=pax;{rax=str_to_any(_s23);pbx=any_to_obj(rbx,1);static i64 rsi;p64 slt;rax=any_to_key(rax,rbx,&slt,pbx,&rsi,rsi,1);pax=slt;}}i64 rbx=rax;p64 pbx=pax;{rax=any_to_dec(10,0);*pbx=rax;}}}{{{{
#include "runtime-inline.h"
{i64 rsi=0;i64 rdi=0;p64 rbp=0;{i64 _iv=(0LL);pax=&arv[10];*pax=_iv;}while(1){{i64 _il=({pax=&arv[10];*pax;});i64 _ir=(3LL);rax=var_to_any(_il<_ir);}i64 zfg=any_to_bit(rax,i64);if(!zfg)break;{{{{{pax=&ars[2];rax=*pax;i64 rbx=rax;p64 pbx=0;{i64 rsi=0;i64 rdi=1;p64 rbp=0;p64 rsp=arv+11;{{{{rsp[0]=({rax=any_to_dec(100000,0);any_to_int(rax);});}}}}pbx=any_to_obj(rbx,1);rax=fun0_ri(rdi,rsp,pbx);
#if !defined(__clang__) || defined(__TINYC__)
rax=ally_tail_finish(rax);
#endif
}}}}}}{i64 _iv=1LL;pax=&arv[10];_iv=(i64)((u64)(*pax)+(u64)(_iv));*pax=_iv;}}}
#include "runtime-noinline.h"
}}}}{{i64 _iv=(0LL);pax=&ars[10];*pax=_iv;}}{i64 rsi=0;i64 rdi=12;i64 f11[18]={0};p64 rbp=f11;p64 rsp=rbp+6;{{{
#include "runtime-inline.h"
{i64 rsi=0;i64 rdi=0;p64 rbp=0;while(1){{pax=&f11[17];*pax=rax;i64 rbx=rax;p64 pbx=pax;{if(rbp==0){{pax=&ars[9];rax=*pax;}rsi=rax;rbp=any_to_plain(rax);}if(rdi<len_to_get(rbp,i64)){rax=*pbx=key_in_obj(rbp,rdi++,rsi);}else{break;}}}{{{{{i64 _iv=({{pax=&ars[9];rax=*pax;i64 rbx=rax;p64 pbx=pax;{pax=&f11[17];rax=*pax;{p64 slt;rax=any_to_idx(rax,rbx,&slt,0);pax=slt;}}}any_to_int(rax);});pax=&ars[10];_iv=(i64)((u64)(*pax)+(u64)(_iv));*pax=_iv;rax=int_to_any(_iv);}}}}}}}
#include "runtime-noinline.h"
}}}}{{pax=&ars[0];rax=*pax;i64 _br=rax;static i64 _bf10;i64 rbx;p64 pbx=0;if(_bf10)rbx=_bf10;else{rbx=_br;pbx=any_to_obj(rbx,1);rax=str_to_any(_s8);static i64 rsi;p64 slt;rax=any_to_key(rax,rbx,&slt,pbx,&rsi,rsi,0);pax=slt;_bf10=rax;rbx=rax;}{i64 _sv10=call_recv_get();call_recv_set(_br);i64 rsi=0;i64 rdi=3;p64 rbp=0;p64 rsp=arv+11;{{{{pax=&ars[10];rax=int_to_any(*pax);}rsp[0]=rax;}{{{pax=&ars[9];rax=*pax;i64 _so=rax;p64 _sm=0;i64 _sk=0;if(any_is_sub(_so)){p64 _sb=any_to_val(_so,p64);_sm=mem_to_get(_sb,p64);if(_sm&&9<len_to_get(_sb,i64))_sk=_sm[(_sm[-2]&GC_SIZE_MASK)/16+9];}if(_sm&&key_raw(_sk)==str_to_any(_s22))rax=key_is_flt(_sk)?flt_to_any(bits_to_f64(_sm[9])):_sm[9];else{i64 rbx=_so;p64 pbx=any_to_obj(rbx,1);rax=str_to_any(_s22);static i64 rsi;p64 slt;rax=any_to_key(rax,rbx,&slt,pbx,&rsi,rsi,0);}}}rsp[1]=rax;}{{{pax=&ars[9];rax=*pax;i64 rbx=rax;p64 pbx=pax;{rax=str_to_any(_s23);pbx=any_to_obj(rbx,1);static i64 rsi;p64 slt;rax=any_to_key(rax,rbx,&slt,pbx,&rsi,rsi,0);pax=slt;}}}rsp[2]=rax;}}}pbx=any_to_obj(rbx,1);rax=fun_to_get(pbx,x64)(rdi,rsp,pbx);call_recv_set(_sv10);}}}{{pax=&ars[2];rax=*pax;i64 rbx=rax;p64 pbx=0;{i64 rsi=0;i64 rdi=1;p64 rbp=0;p64 rsp=arv+11;{{{{rsp[0]=({rax=any_to_dec(200000,0);any_to_int(rax);});}}}}pbx=any_to_obj(rbx,1);rax=fun0_ri(rdi,rsp,pbx);
#if !defined(__clang__) || defined(__TINYC__)
rax=ally_tail_finish(rax);
#endif
}}}{{pax=&ars[0];rax=*pax;i64 _br=rax;static i64 _bf11;i64 rbx;p64 pbx=0;if(_bf11)rbx=_bf11;else{rbx=_br;pbx=any_to_obj(rbx,1);rax=str_to_any(_s8);static i64 rsi;p64 slt;rax=any_to_key(rax,rbx,&slt,pbx,&rsi,rsi,0);pax=slt;_bf11=rax;rbx=rax;}{i64 _sv11=call_recv_get();call_recv_set(_br);i64 rsi=0;i64 rdi=1;p64 rbp=0;p64 rsp=arv+11;{{{{{pax=&ars[1];rax=*pax;i64 _br=rax;static i64 _bf12;i64 rbx;p64 pbx=0;if(_bf12)rbx=_bf12;else{rbx=_br;pbx=any_to_obj(rbx,1);rax=str_to_any(_s24);static i64 rsi;p64 slt;rax=any_to_key(rax,rbx,&slt,pbx,&rsi,rsi,0);pax=slt;_bf12=rax;rbx=rax;}{i64 _sv12=call_recv_get();call_recv_set(_br);i64 rsi=0;i64 rdi=1;p64 rbp=0;p64 rsp=arv+12;{{{{{rax=any_to_dec(1700,0);rax=ally_math_sqrt(rax);}}rsp[0]=rax;}}}pbx=any_to_obj(rbx,1);rax=fun_to_get(pbx,x64)(rdi,rsp,pbx);call_recv_set(_sv12);}}}rsp[0]=rax;}}}pbx=any_to_obj(rbx,1);rax=fun_to_get(pbx,x64)(rdi,rsp,pbx);call_recv_set(_sv11);}}}{{pax=&ars[0];rax=*pax;i64 _br=rax;static i64 _bf13;i64 rbx;p64 pbx=0;if(_bf13)rbx=_bf13;else{rbx=_br;pbx=any_to_obj(rbx,1);rax=str_to_any(_s8);static i64 rsi;p64 slt;rax=any_to_key(rax,rbx,&slt,pbx,&rsi,rsi,0);pax=slt;_bf13=rax;rbx=rax;}{i64 _sv13=call_recv_get();call_recv_set(_br);i64 rsi=0;i64 rdi=1;p64 rbp=0;p64 rsp=arv+11;{{{{{pax=&ars[2];rax=*pax;i64 rbx=rax;p64 pbx=0;{i64 rsi=0;i64 rdi=1;p64 rbp=0;p64 rsp=arv+12;{{{{rsp[0]=({rax=any_to_dec(10,0);any_to_int(rax);});}}}}pbx=any_to_obj(rbx,1);rax=fun0_ri(rdi,rsp,pbx);
#if !defined(__clang__) || defined(__TINYC__)
rax=ally_tail_finish(rax);
#endif
}}}rsp[0]=rax;}}}pbx=any_to_obj(rbx,1);rax=fun_to_get(pbx,x64)(rdi,rsp,pbx);call_recv_set(_sv13);}}}{{pax=&ars[11];*pax=rax;i64 rbx=rax;p64 pbx=pax;{{p64 rbp=new_to_get(0,8);blk_kind_set(rbp,KIND_FUN);fun_to_set(rbp,&fun4);len_to_set(rbp,1);env_to_set(rbp,art);rax=fun_to_any(rbp);}*pbx=rax;}}}{{pax=&ars[12];*pax=rax;i64 rbx=rax;p64 pbx=pax;{{pax=&ars[11];rax=*pax;i64 rbx=rax;p64 pbx=0;{i64 rsi=0;i64 rdi=1;p64 rbp=0;p64 rsp=arv+13;{{{{rsp[0]=({rax=any_to_dec(1000,0);any_to_int(rax);});}}}}pbx=any_to_obj(rbx,1);rax=fun4_ri(rdi,rsp,pbx);
#if !defined(__clang__) || defined(__TINYC__)
rax=ally_tail_finish(rax);
#endif
}}*pbx=rax;}}}{{pax=&ars[13];*pax=rax;i64 rbx=rax;p64 pbx=pax;{{p64 rbp=new_to_get(0,8);blk_kind_set(rbp,KIND_FUN);fun_to_set(rbp,&fun5);len_to_set(rbp,2);env_to_set(rbp,art);rax=fun_to_any(rbp);}*pbx=rax;}}}{{pax=&ars[0];rax=*pax;i64 _br=rax;static i64 _bf15;i64 rbx;p64 pbx=0;if(_bf15)rbx=_bf15;else{rbx=_br;pbx=any_to_obj(rbx,1);rax=str_to_any(_s8);static i64 rsi;p64 slt;rax=any_to_key(rax,rbx,&slt,pbx,&rsi,rsi,0);pax=slt;_bf15=rax;rbx=rax;}{i64 _sv15=call_recv_get();call_recv_set(_br);i64 rsi=0;i64 rdi=1;p64 rbp=0;p64 rsp=arv+14;{{{{{{i64 rsi=0;i64 rdi=2;p64 rbp=0;p64 rsp=arv+15;{{{{{pax=&ars[13];rax=*pax;i64 rbx=rax;p64 pbx=0;{i64 rsi=0;i64 rdi=2;p64 rbp=0;p64 rsp=arv+17;{{{{pax=&ars[12];rax=*pax;}rsp[0]=rax;}{{rsp[1]=({rax=any_to_dec(20,0);any_to_int(rax);});}}}}pbx=any_to_obj(rbx,1);rax=fun5_ri(rdi,rsp,pbx);
#if !defined(__clang__) || defined(__TINYC__)
rax=ally_tail_finish(rax);
#endif
}}}rsp[0]=rax;}{{rax=any_to_dec(2,0);}rsp[1]=rax;}}}rax=typ_num_toFixed(rdi,rsp);}}}rsp[0]=rax;}}}pbx=any_to_obj(rbx,1);rax=fun_to_get(pbx,x64)(rdi,rsp,pbx);call_recv_set(_sv15);}}}}}}while(0);ally_loop_drain();return 0;}