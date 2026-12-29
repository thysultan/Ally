#include "runtime.h"
static i64 _re[1];
static i64 _rs[8388608];
static c32 _c0[]={99,111,110,115,111,108,101,0};static i64 _s0[4]={0,(i64)_c0,(i64)(sizeof(_c0)/sizeof(c32)-1),(i64)&fun_of_str};
static c32 _c1[]={110,111,119,0};static i64 _s1[4]={0,(i64)_c1,(i64)(sizeof(_c1)/sizeof(c32)-1),(i64)&fun_of_str};
static c32 _c2[]={71,71,67,67,71,71,71,67,71,67,71,71,84,71,71,67,84,67,65,67,71,67,67,84,71,84,65,65,84,67,67,67,65,71,67,65,67,84,84,84,71,71,71,65,71,71,67,67,71,65,71,71,67,71,71,71,67,71,71,65,84,67,65,67,67,84,71,65,71,71,84,67,65,71,71,65,71,84,84,67,71,65,71,65,67,67,65,71,67,67,84,71,71,67,67,65,65,67,65,84,71,71,84,71,65,65,65,67,67,67,67,71,84,67,84,67,84,65,67,84,65,65,65,65,65,84,65,67,65,65,65,65,65,84,84,65,71,67,67,71,71,71,67,71,84,71,71,84,71,71,67,71,67,71,67,71,67,67,84,71,84,65,65,84,67,67,67,65,71,67,84,65,67,84,67,71,71,71,65,71,71,67,84,71,65,71,71,67,65,71,71,65,71,65,65,84,67,71,67,84,84,71,65,65,67,67,67,71,71,71,65,71,71,67,71,71,65,71,71,84,84,71,67,65,71,84,71,65,71,67,67,71,65,71,65,84,67,71,67,71,67,67,65,67,84,71,67,65,67,84,67,67,65,71,67,67,84,71,71,71,67,71,65,67,65,71,65,71,67,71,65,71,65,67,84,67,67,71,84,67,84,67,65,65,65,65,65,0};static i64 _s2[4]={0,(i64)_c2,(i64)(sizeof(_c2)/sizeof(c32)-1),(i64)&fun_of_str};
static c32 _c3[]={0};static i64 _s3[4]={0,(i64)_c3,(i64)(sizeof(_c3)/sizeof(c32)-1),(i64)&fun_of_str};
static c32 _c4[]={112,114,105,110,116,0};static i64 _s4[4]={0,(i64)_c4,(i64)(sizeof(_c4)/sizeof(c32)-1),(i64)&fun_of_str};
static c32 _c5[]={97,0};static i64 _s5[4]={0,(i64)_c5,(i64)(sizeof(_c5)/sizeof(c32)-1),(i64)&fun_of_str};
static c32 _c6[]={99,0};static i64 _s6[4]={0,(i64)_c6,(i64)(sizeof(_c6)/sizeof(c32)-1),(i64)&fun_of_str};
static c32 _c7[]={103,0};static i64 _s7[4]={0,(i64)_c7,(i64)(sizeof(_c7)/sizeof(c32)-1),(i64)&fun_of_str};
static c32 _c8[]={116,0};static i64 _s8[4]={0,(i64)_c8,(i64)(sizeof(_c8)/sizeof(c32)-1),(i64)&fun_of_str};
static c32 _c9[]={66,0};static i64 _s9[4]={0,(i64)_c9,(i64)(sizeof(_c9)/sizeof(c32)-1),(i64)&fun_of_str};
static c32 _c10[]={68,0};static i64 _s10[4]={0,(i64)_c10,(i64)(sizeof(_c10)/sizeof(c32)-1),(i64)&fun_of_str};
static c32 _c11[]={72,0};static i64 _s11[4]={0,(i64)_c11,(i64)(sizeof(_c11)/sizeof(c32)-1),(i64)&fun_of_str};
static c32 _c12[]={75,0};static i64 _s12[4]={0,(i64)_c12,(i64)(sizeof(_c12)/sizeof(c32)-1),(i64)&fun_of_str};
static c32 _c13[]={77,0};static i64 _s13[4]={0,(i64)_c13,(i64)(sizeof(_c13)/sizeof(c32)-1),(i64)&fun_of_str};
static c32 _c14[]={78,0};static i64 _s14[4]={0,(i64)_c14,(i64)(sizeof(_c14)/sizeof(c32)-1),(i64)&fun_of_str};
static c32 _c15[]={82,0};static i64 _s15[4]={0,(i64)_c15,(i64)(sizeof(_c15)/sizeof(c32)-1),(i64)&fun_of_str};
static c32 _c16[]={83,0};static i64 _s16[4]={0,(i64)_c16,(i64)(sizeof(_c16)/sizeof(c32)-1),(i64)&fun_of_str};
static c32 _c17[]={86,0};static i64 _s17[4]={0,(i64)_c17,(i64)(sizeof(_c17)/sizeof(c32)-1),(i64)&fun_of_str};
static c32 _c18[]={87,0};static i64 _s18[4]={0,(i64)_c18,(i64)(sizeof(_c18)/sizeof(c32)-1),(i64)&fun_of_str};
static c32 _c19[]={89,0};static i64 _s19[4]={0,(i64)_c19,(i64)(sizeof(_c19)/sizeof(c32)-1),(i64)&fun_of_str};
static c32 _c20[]={62,79,78,69,32,72,111,109,111,32,115,97,112,105,101,110,115,32,97,108,117,0};static i64 _s20[4]={0,(i64)_c20,(i64)(sizeof(_c20)/sizeof(c32)-1),(i64)&fun_of_str};
static c32 _c21[]={62,84,87,79,32,73,85,66,32,97,109,98,105,103,117,105,116,121,32,99,111,100,101,115,0};static i64 _s21[4]={0,(i64)_c21,(i64)(sizeof(_c21)/sizeof(c32)-1),(i64)&fun_of_str};
static c32 _c22[]={62,84,72,82,69,69,32,72,111,109,111,32,115,97,112,105,101,110,115,32,102,114,101,113,117,101,110,99,121,0};static i64 _s22[4]={0,(i64)_c22,(i64)(sizeof(_c22)/sizeof(c32)-1),(i64)&fun_of_str};
static c32 _c23[]={99,108,98,103,45,101,108,97,112,115,101,100,45,109,115,0};static i64 _s23[4]={0,(i64)_c23,(i64)(sizeof(_c23)/sizeof(c32)-1),(i64)&fun_of_str};
static i64 fun0(i64,p64,p64);static i64 fun0_i(i64,p64,p64);static i64 fun1(i64,p64,p64);static i64 fun1_i(i64,p64,p64);static i64 fun2(i64,p64,p64);static i64 fun2_i(i64,p64,p64);static i64 fun0_r(i64,p64,p64);static i64 fun0_ri(i64,p64,p64);static i64 fun1_r(i64,p64,p64);static i64 fun1_ri(i64,p64,p64);static i64 fun2_r(i64,p64,p64);static i64 fun2_ri(i64,p64,p64);static inline __attribute__((always_inline)) i64 fun0_b(i64 arc,p64 arv,p64 art,i64 _raw){art=env_to_get(art,p64);i64 rax=0;p64 pax=0;i08 eax=0;do{{{{p64 agv=arv;{{{rax=0<arc?agv[0]:null;if(_raw){pax=&arv[0];*pax=agv[0];}else{pax=&arv[0];*pax=f64_to_bits(any_to_f64(rax));}}}}}_ts1:;{{{{{i64 _iv=int_mod((i64)((u64)((i64)((u64)(({pax=&ars[8];*pax;}))*(u64)(({pax=&ars[6];*pax;}))))+(u64)(({pax=&ars[7];*pax;}))),({pax=&ars[5];*pax;}));pax=&ars[8];*pax=_iv;}}{{f64 _fl=(({pax=&arv[0];bits_to_f64(*pax);})*((f64)({pax=&ars[8];*pax;})));f64 _fr=((f64)({pax=&ars[5];*pax;}));rax=flt_to_any(_fl/_fr);}return rax;}}}}}}}while(0);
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
static inline __attribute__((always_inline)) i64 fun1_b(i64 arc,p64 arv,p64 art,i64 _raw){art=env_to_get(art,p64);i64 rax=0;p64 pax=0;i08 eax=0;do{i64 rsi=0;i64 rdi=4;i64 f1[10]={0};p64 rbp=f1;p64 rsp=rbp+6;{{{p64 agv=arv;{{{rax=0<arc?agv[0]:null;pax=&f1[6];*pax=rax;}{rax=1<arc?agv[1]:null;if(_raw){pax=&f1[7];*pax=agv[1];}else{pax=&f1[7];*pax=any_to_int(rax);}}}}}_ts2:;{{{{{i64 _iv=({{i64 rbx=rax;p64 pbx=pax;{pax=&f1[6];rax=*pax;rax=any_to_len(rbx,rax);}}any_to_int(rax);});pax=&f1[8];*pax=_iv;}}{{i64 _iv=(0LL);pax=&f1[9];*pax=_iv;}}{i64 rsi=0;i64 rdi=4;i64 f2[10]={0};p64 rbp=f2;p64 rsp=rbp+6;{{{while(1){{i64 _il=({pax=&f1[7];*pax;});i64 _ir=(0LL);rax=var_to_any(_il>_ir);}i64 zfg=any_to_bit(rax,i64);if(!zfg)break;{i64 rsi=0;i64 rdi=6;i64 f3[12]={0};p64 rbp=f3;p64 rsp=rbp+6;{{{{i64 _iv=({pax=&ars[4];*pax;});pax=&f3[10];*pax=_iv;}}{i64 rsi=0;i64 rdi=5;i64 f4[11]={0};p64 rbp=f4;p64 rsp=rbp+6;{{{{i64 _il=({pax=&f1[7];*pax;});i64 _ir=({pax=&ars[4];*pax;});rax=var_to_any(_il<_ir);}i64 zfg=any_to_bit(rax,i64);if(zfg){{{{{i64 _iv=({pax=&f1[7];*pax;});pax=&f3[10];*pax=_iv;rax=int_to_any(_iv);}}}}}}}}}{{pax=&f3[11];*pax=rax;i64 rbx=rax;p64 pbx=pax;{rax=str_to_any(_s3);*pbx=rax;}}}{i64 rsi=0;i64 rdi=7;i64 f5[13]={0};p64 rbp=f5;p64 rsp=rbp+6;{{{{i64 _lg=1;i64 _lv0_0=f5[12];i64 _lv0_1=f3[10];i64 _lv0_2=f3[11];i64 _lv0_3=f1[6];p64 _la0_3=0;u64 _ln0_3=0;u64 _lc0_3=0;if(!any_is_mem(_lv0_3)||arr_is_f64(any_to_val(_lv0_3,p64)))_lg=0;i64 _lv0_4=f1[9];i64 _lv0_5=f1[8];if(_lg){i64 _lk=1;if(!arr_int_ready(_lv0_3))_lk=0;if(_lk){{p64 _lo=any_to_val(_lv0_3,p64);_la0_3=mem_to_get(_lo,p64);_ln0_3=arr_raw_len(_lo);_lc0_3=arr_slot_cap(_la0_3);}_lv0_0=(0LL);{
#if defined(__clang__)
#pragma clang loop unroll_count(8)
#endif
while(((_lv0_0)<(_lv0_1))){_lv0_2=any_to_add(_lv0_2,({i64 _li0=_lv0_4;(__builtin_expect((u64)_li0<_ln0_3,1)?cof_to_dec(_la0_3[_li0]):idx_get_i(_lv0_3,_li0));}));_lv0_4=(i64)((u64)(_lv0_4)+(u64)(1LL));if(((_lv0_4)==(_lv0_5))){_lv0_4=(0LL);}_lv0_0=(i64)((u64)(_lv0_0)+(u64)(1LL));}}goto _ld0_0;}arr_plain(any_to_val(_lv0_3,p64));{p64 _lo=any_to_val(_lv0_3,p64);_la0_3=mem_to_get(_lo,p64);_ln0_3=len_to_get(_lo,u64);_lc0_3=arr_slot_cap(_la0_3);}_lv0_0=(0LL);{
#if defined(__clang__)
#pragma clang loop unroll_count(8)
#endif
while(((_lv0_0)<(_lv0_1))){_lv0_2=any_to_add(_lv0_2,({i64 _li1=_lv0_4;(__builtin_expect((u64)_li1<_ln0_3,1)?(_la0_3[_li1]):idx_get_i(_lv0_3,_li1));}));_lv0_4=(i64)((u64)(_lv0_4)+(u64)(1LL));if(((_lv0_4)==(_lv0_5))){_lv0_4=(0LL);}_lv0_0=(i64)((u64)(_lv0_0)+(u64)(1LL));}}_ld0_0:;f5[12]=_lv0_0;f3[10]=_lv0_1;f3[11]=_lv0_2;f1[9]=_lv0_4;f1[8]=_lv0_5;rax=false;}else{{i64 rsi=0;i64 rdi=0;p64 rbp=0;{i64 _iv=(0LL);pax=&f5[12];*pax=_iv;}while(1){{i64 _il=({pax=&f5[12];*pax;});i64 _ir=({pax=&f3[10];*pax;});rax=var_to_any(_il<_ir);}i64 zfg=any_to_bit(rax,i64);if(!zfg)break;{i64 rsi=0;i64 rdi=7;i64 f6[13]={0};p64 rbp=f6;p64 rsp=rbp+6;{{{{pax=&f3[11];rax=*pax;i64 rbx=rax;p64 pbx=pax;{{pax=&f1[6];rax=*pax;i64 rbx=rax;p64 pbx=pax;{i64 _ii=({pax=&f1[9];*pax;});p64 slt;rax=any_to_idx_i(_ii,rbx,&slt,0);pax=slt;}}rax=any_to_add(rbx,rax);*pbx=rax;}}}{{i64 _iv=1LL;pax=&f1[9];_iv=(i64)((u64)(*pax)+(u64)(_iv));*pax=_iv;}}{i64 rsi=0;i64 rdi=7;i64 f7[13]={0};p64 rbp=f7;p64 rsp=rbp+6;{{{{i64 _il=({pax=&f1[9];*pax;});i64 _ir=({pax=&f1[8];*pax;});rax=var_to_any(_il==_ir);}i64 zfg=any_to_bit(rax,i64);if(zfg){{{{{i64 _iv=(0LL);pax=&f1[9];*pax=_iv;rax=int_to_any(_iv);}}}}}}}}}}}}{i64 _iv=1LL;pax=&f5[12];_iv=(i64)((u64)(*pax)+(u64)(_iv));*pax=_iv;}}}}}}}}}{{pax=&ars[0];rax=*pax;i64 _br=rax;static i64 _bf1;i64 rbx;p64 pbx=0;if(_bf1)rbx=_bf1;else{rbx=_br;pbx=any_to_obj(rbx,1);rax=str_to_any(_s4);static i64 rsi;p64 slt;rax=any_to_key(rax,rbx,&slt,pbx,&rsi,rsi,0);pax=slt;_bf1=rax;rbx=rax;}{i64 _sv1=call_recv_get();call_recv_set(_br);i64 rsi=0;i64 rdi=1;p64 rbp=0;p64 rsp=arv+6;{{{{pax=&f3[11];rax=*pax;}rsp[0]=rax;}}}pbx=any_to_obj(rbx,1);rax=fun_to_get(pbx,x64)(rdi,rsp,pbx);call_recv_set(_sv1);}}}{{i64 _iv=({pax=&f3[10];*pax;});pax=&f1[7];_iv=(i64)((u64)(*pax)-(u64)(_iv));*pax=_iv;}}}}}}}}}}}}}}}}while(0);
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
static inline __attribute__((always_inline)) i64 fun2_b(i64 arc,p64 arv,p64 art,i64 _raw){art=env_to_get(art,p64);i64 rax=0;p64 pax=0;i08 eax=0;do{i64 rsi=0;i64 rdi=6;i64 f8[12]={0};p64 rbp=f8;p64 rsp=rbp+6;{{{p64 agv=arv;{{{rax=0<arc?agv[0]:null;pax=&f8[6];*pax=rax;}{rax=1<arc?agv[1]:null;pax=&f8[7];*pax=rax;}{rax=2<arc?agv[2]:null;if(_raw){pax=&f8[8];*pax=agv[2];}else{pax=&f8[8];*pax=any_to_int(rax);}}}}}_ts3:;{{{{{i64 _iv=({{i64 rbx=rax;p64 pbx=pax;{pax=&f8[6];rax=*pax;rax=any_to_len(rbx,rax);}}any_to_int(rax);});pax=&f8[9];*pax=_iv;}}{{pax=&f8[10];*pax=rax;i64 rbx=rax;p64 pbx=pax;{i64 rsi=0;i64 rdi=0;p64 rsp;p64 rbp=arr_empty_new(8,&rsp);len_to_set(rbp,rdi);{{}rax=mem_to_any(rbp);}*pbx=rax;}}}{{f64 _fv=(0x0p+0);pax=&f8[11];*pax=f64_to_bits(_fv);}}{i64 rsi=0;i64 rdi=7;i64 f9[13]={0};p64 rbp=f9;p64 rsp=rbp+6;{{{{i64 rsi=0;i64 rdi=0;p64 rbp=0;{i64 _iv=(0LL);pax=&f9[12];*pax=_iv;}while(1){{i64 _il=({pax=&f9[12];*pax;});i64 _ir=({pax=&f8[9];*pax;});rax=var_to_any(_il<_ir);}i64 zfg=any_to_bit(rax,i64);if(!zfg)break;{{{{{f64 _fv=({pax=&f8[7];rax=*pax;i64 _ao0=rax;pax=&f9[12];rax=int_to_any(*pax);idx_get_f64(rax,_ao0);});pax=&f8[11];*pax=f64_to_bits(bits_to_f64(*pax)+_fv);}}{{pax=&f8[10];rax=*pax;i64 _ao=rax;pax=&f9[12];rax=int_to_any(*pax);i64 _ai=rax;f64 _fv=({pax=&f8[11];bits_to_f64(*pax);});idx_set_f64(_ai,_ao,_fv);}}}}}{i64 _iv=1LL;pax=&f9[12];_iv=(i64)((u64)(*pax)+(u64)(_iv));*pax=_iv;}}}}}}}{i64 rsi=0;i64 rdi=6;i64 f10[12]={0};p64 rbp=f10;p64 rsp=rbp+6;{{{while(1){{i64 _il=({pax=&f8[8];*pax;});i64 _ir=(0LL);rax=var_to_any(_il>_ir);}i64 zfg=any_to_bit(rax,i64);if(!zfg)break;{i64 rsi=0;i64 rdi=8;i64 f11[14]={0};p64 rbp=f11;p64 rsp=rbp+6;{{{{i64 _iv=({pax=&ars[4];*pax;});pax=&f11[12];*pax=_iv;}}{i64 rsi=0;i64 rdi=7;i64 f12[13]={0};p64 rbp=f12;p64 rsp=rbp+6;{{{{i64 _il=({pax=&f8[8];*pax;});i64 _ir=({pax=&ars[4];*pax;});rax=var_to_any(_il<_ir);}i64 zfg=any_to_bit(rax,i64);if(zfg){{{{{i64 _iv=({pax=&f8[8];*pax;});pax=&f11[12];*pax=_iv;rax=int_to_any(_iv);}}}}}}}}}{{pax=&f11[13];*pax=rax;i64 rbx=rax;p64 pbx=pax;{rax=str_to_any(_s3);*pbx=rax;}}}{i64 rsi=0;i64 rdi=9;i64 f13[15]={0};p64 rbp=f13;p64 rsp=rbp+6;{{{{i64 rsi=0;i64 rdi=0;p64 rbp=0;{i64 _iv=(0LL);pax=&f13[14];*pax=_iv;}while(1){{i64 _il=({pax=&f13[14];*pax;});i64 _ir=({pax=&f11[12];*pax;});rax=var_to_any(_il<_ir);}i64 zfg=any_to_bit(rax,i64);if(!zfg)break;{i64 rsi=0;i64 rdi=11;i64 f14[17]={0};p64 rbp=f14;p64 rsp=rbp+6;{{{{f64 _fv=({{i64 _il2[1]={0};{rax=any_to_dec(1,0);rax=f64_to_bits(any_to_f64(rax));_il2[0]=rax;}{{{{{i64 _iv=int_mod((i64)((u64)((i64)((u64)(({pax=&ars[8];*pax;}))*(u64)(({pax=&ars[6];*pax;}))))+(u64)(({pax=&ars[7];*pax;}))),({pax=&ars[5];*pax;}));pax=&ars[8];*pax=_iv;}}{{f64 _fl=(({pax=&_il2[0];bits_to_f64(*pax);})*((f64)({pax=&ars[8];*pax;})));f64 _fr=((f64)({pax=&ars[5];*pax;}));rax=flt_to_any(_fl/_fr);}goto _ie2;}}}}_ie2:;}any_to_f64(rax);});pax=&f14[15];*pax=f64_to_bits(_fv);}}{{i64 _iv=(0LL);pax=&f14[16];*pax=_iv;}}{i64 rsi=0;i64 rdi=11;i64 f15[17]={0};p64 rbp=f15;p64 rsp=rbp+6;{{{while(1){{{i64 _il=({pax=&f14[16];*pax;});i64 _ir=(i64)((u64)(({pax=&f8[9];*pax;}))-(u64)((1LL)));rax=var_to_any(_il<_ir);}i64 rbx=rax;p64 pbx=pax;{if(any_to_bit(rax,i64)){f64 _fl=({pax=&f14[15];bits_to_f64(*pax);});f64 _fr=({pax=&f8[10];rax=*pax;i64 _ao1=rax;pax=&f14[16];rax=int_to_any(*pax);idx_get_f64(rax,_ao1);});rax=var_to_any(_fl>=_fr);}}}i64 zfg=any_to_bit(rax,i64);if(!zfg)break;{{{{{i64 _iv=1LL;pax=&f14[16];_iv=(i64)((u64)(*pax)+(u64)(_iv));*pax=_iv;}}}}}}}}}}{{pax=&f11[13];rax=*pax;i64 rbx=rax;p64 pbx=pax;{{pax=&f8[6];rax=*pax;i64 rbx=rax;p64 pbx=pax;{i64 _ii=({pax=&f14[16];*pax;});p64 slt;rax=any_to_idx_i(_ii,rbx,&slt,0);pax=slt;}}rax=any_to_add(rbx,rax);*pbx=rax;}}}}}}{i64 _iv=1LL;pax=&f13[14];_iv=(i64)((u64)(*pax)+(u64)(_iv));*pax=_iv;}}}}}}}{{pax=&ars[0];rax=*pax;i64 _br=rax;static i64 _bf3;i64 rbx;p64 pbx=0;if(_bf3)rbx=_bf3;else{rbx=_br;pbx=any_to_obj(rbx,1);rax=str_to_any(_s4);static i64 rsi;p64 slt;rax=any_to_key(rax,rbx,&slt,pbx,&rsi,rsi,0);pax=slt;_bf3=rax;rbx=rax;}{i64 _sv3=call_recv_get();call_recv_set(_br);i64 rsi=0;i64 rdi=1;p64 rbp=0;p64 rsp=arv+8;{{{{pax=&f11[13];rax=*pax;}rsp[0]=rax;}}}pbx=any_to_obj(rbx,1);rax=fun_to_get(pbx,x64)(rdi,rsp,pbx);call_recv_set(_sv3);}}}{{i64 _iv=({pax=&f11[12];*pax;});pax=&f8[8];_iv=(i64)((u64)(*pax)-(u64)(_iv));*pax=_iv;}}}}}}}}}}}}}}}}while(0);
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

#include "runtime-noinline.h"
int main(int argc, char** argv){i64 rax=0;p64 pax=0;i08 eax=0;_argc=argc;_argv=argv;art=(p64)_re;ars=(p64)_rs;ars_end=ars+sizeof(_rs)/sizeof(i64);are=(p64)_re;arv=ars+1041;do{{{{{i64 mod_v=mod_sys();p64 pbx=&mod_v;{p64 mod=any_to_obj(*pbx,1);rax=str_to_any(_s0);static i64 rsi;p64 slt;rax=any_to_key(rax,*pbx,&slt,mod,&rsi,rsi,0);pax=slt;pax=&ars[0];*pax=rax;}}}{{i64 mod_v=mod_performance();p64 pbx=&mod_v;rax=*pbx;pax=&ars[1];*pax=rax;}}{{pax=&ars[2];*pax=rax;i64 rbx=rax;p64 pbx=pax;{{pax=&ars[1];rax=*pax;i64 _br=rax;static i64 _bf0;i64 rbx;p64 pbx=0;if(_bf0)rbx=_bf0;else{rbx=_br;pbx=any_to_obj(rbx,1);rax=str_to_any(_s1);static i64 rsi;p64 slt;rax=any_to_key(rax,rbx,&slt,pbx,&rsi,rsi,0);pax=slt;_bf0=rax;rbx=rax;}{i64 _sv0=call_recv_get();call_recv_set(_br);i64 rsi=0;i64 rdi=0;p64 rbp=0;p64 rsp=arv+3;{{}}pbx=any_to_obj(rbx,1);rax=fun_to_get(pbx,x64)(rdi,rsp,pbx);call_recv_set(_sv0);}}*pbx=rax;}}}{{i64 _iv=(250000LL);pax=&ars[3];*pax=_iv;}}{{i64 _iv=(60LL);pax=&ars[4];*pax=_iv;}}{{i64 _iv=(139968LL);pax=&ars[5];*pax=_iv;}}{{i64 _iv=(3877LL);pax=&ars[6];*pax=_iv;}}{{i64 _iv=(29573LL);pax=&ars[7];*pax=_iv;}}{{i64 _iv=(42LL);pax=&ars[8];*pax=_iv;}}{{pax=&ars[9];*pax=rax;i64 rbx=rax;p64 pbx=pax;{rax=str_to_any(_s2);*pbx=rax;}}}{{pax=&ars[10];*pax=rax;i64 rbx=rax;p64 pbx=pax;{{static i64 rbp[4];fun_to_set(rbp,&fun0);len_to_set(rbp,1);env_to_set(rbp,art);rax=fun_to_any(rbp);}*pbx=rax;}}}{{pax=&ars[11];*pax=rax;i64 rbx=rax;p64 pbx=pax;{{p64 rbp=new_to_get(0,8);blk_kind_set(rbp,KIND_FUN);fun_to_set(rbp,&fun1);len_to_set(rbp,2);env_to_set(rbp,art);rax=fun_to_any(rbp);}*pbx=rax;}}}{{pax=&ars[12];*pax=rax;i64 rbx=rax;p64 pbx=pax;{{p64 rbp=new_to_get(0,8);blk_kind_set(rbp,KIND_FUN);fun_to_set(rbp,&fun2);len_to_set(rbp,3);env_to_set(rbp,art);rax=fun_to_any(rbp);}*pbx=rax;}}}{{pax=&ars[13];*pax=rax;i64 rbx=rax;p64 pbx=pax;{i64 rsi=0;i64 rdi=15;p64 rsp;p64 rbp=arr_lit_new(rdi,&rsp);len_to_set(rbp,rdi);{{{{rax=str_to_any(_s5);}rsp[0]=rax;}{{rax=str_to_any(_s6);}rsp[1]=rax;}{{rax=str_to_any(_s7);}rsp[2]=rax;}{{rax=str_to_any(_s8);}rsp[3]=rax;}{{rax=str_to_any(_s9);}rsp[4]=rax;}{{rax=str_to_any(_s10);}rsp[5]=rax;}{{rax=str_to_any(_s11);}rsp[6]=rax;}{{rax=str_to_any(_s12);}rsp[7]=rax;}{{rax=str_to_any(_s13);}rsp[8]=rax;}{{rax=str_to_any(_s14);}rsp[9]=rax;}{{rax=str_to_any(_s15);}rsp[10]=rax;}{{rax=str_to_any(_s16);}rsp[11]=rax;}{{rax=str_to_any(_s17);}rsp[12]=rax;}{{rax=str_to_any(_s18);}rsp[13]=rax;}{{rax=str_to_any(_s19);}rsp[14]=rax;}}rax=mem_to_any(rbp);}*pbx=rax;}}}{{pax=&ars[14];*pax=rax;i64 rbx=rax;p64 pbx=pax;{i64 rsi=0;i64 rdi=15;p64 rsp;p64 rbp=arr_lit_new(rdi,&rsp);len_to_set(rbp,rdi);{{{{rax=any_to_dec(27,-2);}rsp[0]=rax;}{{rax=any_to_dec(12,-2);}rsp[1]=rax;}{{rax=any_to_dec(12,-2);}rsp[2]=rax;}{{rax=any_to_dec(27,-2);}rsp[3]=rax;}{{rax=any_to_dec(2,-2);}rsp[4]=rax;}{{rax=any_to_dec(2,-2);}rsp[5]=rax;}{{rax=any_to_dec(2,-2);}rsp[6]=rax;}{{rax=any_to_dec(2,-2);}rsp[7]=rax;}{{rax=any_to_dec(2,-2);}rsp[8]=rax;}{{rax=any_to_dec(2,-2);}rsp[9]=rax;}{{rax=any_to_dec(2,-2);}rsp[10]=rax;}{{rax=any_to_dec(2,-2);}rsp[11]=rax;}{{rax=any_to_dec(2,-2);}rsp[12]=rax;}{{rax=any_to_dec(2,-2);}rsp[13]=rax;}{{rax=any_to_dec(2,-2);}rsp[14]=rax;}}rax=mem_to_any(rbp);}*pbx=rax;}}}{{pax=&ars[15];*pax=rax;i64 rbx=rax;p64 pbx=pax;{i64 rsi=0;i64 rdi=4;p64 rsp;p64 rbp=arr_lit_new(rdi,&rsp);len_to_set(rbp,rdi);{{{{rax=str_to_any(_s5);}rsp[0]=rax;}{{rax=str_to_any(_s6);}rsp[1]=rax;}{{rax=str_to_any(_s7);}rsp[2]=rax;}{{rax=str_to_any(_s8);}rsp[3]=rax;}}rax=mem_to_any(rbp);}*pbx=rax;}}}{{pax=&ars[16];*pax=rax;i64 rbx=rax;p64 pbx=pax;{i64 rsi=0;i64 rdi=4;p64 rsp;p64 rbp=arr_lit_new(rdi,&rsp);len_to_set(rbp,rdi);{{{{rax=any_to_dec(302954942668,-12);}rsp[0]=rax;}{{rax=any_to_dec(1979883004921,-13);}rsp[1]=rax;}{{rax=any_to_dec(1975473066391,-13);}rsp[2]=rax;}{{rax=any_to_dec(3015094502008,-13);}rsp[3]=rax;}}rax=mem_to_any(rbp);}*pbx=rax;}}}{{pax=&ars[0];rax=*pax;i64 _br=rax;static i64 _bf4;i64 rbx;p64 pbx=0;if(_bf4)rbx=_bf4;else{rbx=_br;pbx=any_to_obj(rbx,1);rax=str_to_any(_s4);static i64 rsi;p64 slt;rax=any_to_key(rax,rbx,&slt,pbx,&rsi,rsi,0);pax=slt;_bf4=rax;rbx=rax;}{i64 _sv4=call_recv_get();call_recv_set(_br);i64 rsi=0;i64 rdi=1;p64 rbp=0;p64 rsp=arv+17;{{{{rax=str_to_any(_s20);}rsp[0]=rax;}}}pbx=any_to_obj(rbx,1);rax=fun_to_get(pbx,x64)(rdi,rsp,pbx);call_recv_set(_sv4);}}}{{pax=&ars[11];rax=*pax;i64 rbx=rax;p64 pbx=0;{i64 rsi=0;i64 rdi=2;p64 rbp=0;p64 rsp=arv+17;{{{{pax=&ars[9];rax=*pax;}rsp[0]=rax;}{{rsp[1]=any_to_int(int_to_any((i64)((u64)((2LL))*(u64)(({pax=&ars[3];*pax;})))));}}}}pbx=any_to_obj(rbx,1);rax=fun1_ri(rdi,rsp,pbx);
#if !defined(__clang__) || defined(__TINYC__)
rax=ally_tail_finish(rax);
#endif
}}}{{pax=&ars[0];rax=*pax;i64 _br=rax;static i64 _bf5;i64 rbx;p64 pbx=0;if(_bf5)rbx=_bf5;else{rbx=_br;pbx=any_to_obj(rbx,1);rax=str_to_any(_s4);static i64 rsi;p64 slt;rax=any_to_key(rax,rbx,&slt,pbx,&rsi,rsi,0);pax=slt;_bf5=rax;rbx=rax;}{i64 _sv5=call_recv_get();call_recv_set(_br);i64 rsi=0;i64 rdi=1;p64 rbp=0;p64 rsp=arv+17;{{{{rax=str_to_any(_s21);}rsp[0]=rax;}}}pbx=any_to_obj(rbx,1);rax=fun_to_get(pbx,x64)(rdi,rsp,pbx);call_recv_set(_sv5);}}}{{pax=&ars[12];rax=*pax;i64 rbx=rax;p64 pbx=0;{i64 rsi=0;i64 rdi=3;p64 rbp=0;p64 rsp=arv+17;{{{{pax=&ars[13];rax=*pax;}rsp[0]=rax;}{{pax=&ars[14];rax=*pax;}rsp[1]=rax;}{{rsp[2]=any_to_int(int_to_any((i64)((u64)((3LL))*(u64)(({pax=&ars[3];*pax;})))));}}}}pbx=any_to_obj(rbx,1);rax=fun2_ri(rdi,rsp,pbx);
#if !defined(__clang__) || defined(__TINYC__)
rax=ally_tail_finish(rax);
#endif
}}}{{pax=&ars[0];rax=*pax;i64 _br=rax;static i64 _bf6;i64 rbx;p64 pbx=0;if(_bf6)rbx=_bf6;else{rbx=_br;pbx=any_to_obj(rbx,1);rax=str_to_any(_s4);static i64 rsi;p64 slt;rax=any_to_key(rax,rbx,&slt,pbx,&rsi,rsi,0);pax=slt;_bf6=rax;rbx=rax;}{i64 _sv6=call_recv_get();call_recv_set(_br);i64 rsi=0;i64 rdi=1;p64 rbp=0;p64 rsp=arv+17;{{{{rax=str_to_any(_s22);}rsp[0]=rax;}}}pbx=any_to_obj(rbx,1);rax=fun_to_get(pbx,x64)(rdi,rsp,pbx);call_recv_set(_sv6);}}}{{pax=&ars[12];rax=*pax;i64 rbx=rax;p64 pbx=0;{i64 rsi=0;i64 rdi=3;p64 rbp=0;p64 rsp=arv+17;{{{{pax=&ars[15];rax=*pax;}rsp[0]=rax;}{{pax=&ars[16];rax=*pax;}rsp[1]=rax;}{{rsp[2]=any_to_int(int_to_any((i64)((u64)((5LL))*(u64)(({pax=&ars[3];*pax;})))));}}}}pbx=any_to_obj(rbx,1);rax=fun2_ri(rdi,rsp,pbx);
#if !defined(__clang__) || defined(__TINYC__)
rax=ally_tail_finish(rax);
#endif
}}}{{pax=&ars[0];rax=*pax;i64 _br=rax;static i64 _bf7;i64 rbx;p64 pbx=0;if(_bf7)rbx=_bf7;else{rbx=_br;pbx=any_to_obj(rbx,1);rax=str_to_any(_s4);static i64 rsi;p64 slt;rax=any_to_key(rax,rbx,&slt,pbx,&rsi,rsi,0);pax=slt;_bf7=rax;rbx=rax;}{i64 _sv7=call_recv_get();call_recv_set(_br);i64 rsi=0;i64 rdi=2;p64 rbp=0;p64 rsp=arv+17;{{{{rax=str_to_any(_s23);}rsp[0]=rax;}{{{{pax=&ars[1];rax=*pax;i64 _br=rax;static i64 _bf9;i64 rbx;p64 pbx=0;if(_bf9)rbx=_bf9;else{rbx=_br;pbx=any_to_obj(rbx,1);rax=str_to_any(_s1);static i64 rsi;p64 slt;rax=any_to_key(rax,rbx,&slt,pbx,&rsi,rsi,0);pax=slt;_bf9=rax;rbx=rax;}{i64 _sv9=call_recv_get();call_recv_set(_br);i64 rsi=0;i64 rdi=0;p64 rbp=0;p64 rsp=arv+19;{{}}pbx=any_to_obj(rbx,1);rax=fun_to_get(pbx,x64)(rdi,rsp,pbx);call_recv_set(_sv9);}}i64 rbx=rax;p64 pbx=pax;{pax=&ars[2];rax=*pax;rax=any_to_sub(rbx,rax);}}}rsp[1]=rax;}}}pbx=any_to_obj(rbx,1);rax=fun_to_get(pbx,x64)(rdi,rsp,pbx);call_recv_set(_sv7);}}}}}}while(0);ally_loop_drain();return 0;}