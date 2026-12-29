#include "runtime.h"
static i64 _re[1];
static i64 _rs[8388608];
static c32 _c0[]={99,111,110,115,111,108,101,0};static i64 _s0[4]={0,(i64)_c0,(i64)(sizeof(_c0)/sizeof(c32)-1),(i64)&fun_of_str};
static c32 _c1[]={110,97,109,101,0};static i64 _s1[4]={0,(i64)_c1,(i64)(sizeof(_c1)/sizeof(c32)-1),(i64)&fun_of_str};
static c32 _c2[]={98,111,100,121,0};static i64 _s2[4]={0,(i64)_c2,(i64)(sizeof(_c2)/sizeof(c32)-1),(i64)&fun_of_str};
static c32 _c3[]={115,116,97,114,116,0};static i64 _s3[4]={0,(i64)_c3,(i64)(sizeof(_c3)/sizeof(c32)-1),(i64)&fun_of_str};
static c32 _c4[]={110,111,119,0};static i64 _s4[4]={0,(i64)_c4,(i64)(sizeof(_c4)/sizeof(c32)-1),(i64)&fun_of_str};
static c32 _c5[]={114,101,115,117,108,116,0};static i64 _s5[4]={0,(i64)_c5,(i64)(sizeof(_c5)/sizeof(c32)-1),(i64)&fun_of_str};
static c32 _c6[]={112,114,105,110,116,0};static i64 _s6[4]={0,(i64)_c6,(i64)(sizeof(_c6)/sizeof(c32)-1),(i64)&fun_of_str};
static c32 _c7[]={109,115,0};static i64 _s7[4]={0,(i64)_c7,(i64)(sizeof(_c7)/sizeof(c32)-1),(i64)&fun_of_str};
static c32 _c8[]={108,111,111,112,0};static i64 _s8[4]={0,(i64)_c8,(i64)(sizeof(_c8)/sizeof(c32)-1),(i64)&fun_of_str};
static c32 _c9[]={100,101,99,105,109,97,108,0};static i64 _s9[4]={0,(i64)_c9,(i64)(sizeof(_c9)/sizeof(c32)-1),(i64)&fun_of_str};
static c32 _c10[]={100,101,99,105,109,97,108,48,51,0};static i64 _s10[4]={0,(i64)_c10,(i64)(sizeof(_c10)/sizeof(c32)-1),(i64)&fun_of_str};
static c32 _c11[]={102,105,98,0};static i64 _s11[4]={0,(i64)_c11,(i64)(sizeof(_c11)/sizeof(c32)-1),(i64)&fun_of_str};
static c32 _c12[]={102,105,98,105,110,116,0};static i64 _s12[4]={0,(i64)_c12,(i64)(sizeof(_c12)/sizeof(c32)-1),(i64)&fun_of_str};
static c32 _c13[]={99,108,111,115,117,114,101,0};static i64 _s13[4]={0,(i64)_c13,(i64)(sizeof(_c13)/sizeof(c32)-1),(i64)&fun_of_str};
static c32 _c14[]={97,114,114,97,121,0};static i64 _s14[4]={0,(i64)_c14,(i64)(sizeof(_c14)/sizeof(c32)-1),(i64)&fun_of_str};
static c32 _c15[]={111,98,106,101,99,116,0};static i64 _s15[4]={0,(i64)_c15,(i64)(sizeof(_c15)/sizeof(c32)-1),(i64)&fun_of_str};
static c32 _c16[]={120,0};static i64 _s16[4]={0,(i64)_c16,(i64)(sizeof(_c16)/sizeof(c32)-1),(i64)&fun_of_str};
static c32 _c17[]={121,0};static i64 _s17[4]={0,(i64)_c17,(i64)(sizeof(_c17)/sizeof(c32)-1),(i64)&fun_of_str};
static c32 _c18[]={115,116,114,105,110,103,0};static i64 _s18[4]={0,(i64)_c18,(i64)(sizeof(_c18)/sizeof(c32)-1),(i64)&fun_of_str};
static c32 _c19[]={0};static i64 _s19[4]={0,(i64)_c19,(i64)(sizeof(_c19)/sizeof(c32)-1),(i64)&fun_of_str};
static c32 _c20[]={109,97,116,104,0};static i64 _s20[4]={0,(i64)_c20,(i64)(sizeof(_c20)/sizeof(c32)-1),(i64)&fun_of_str};
static c32 _c21[]={100,105,99,116,105,111,110,97,114,121,0};static i64 _s21[4]={0,(i64)_c21,(i64)(sizeof(_c21)/sizeof(c32)-1),(i64)&fun_of_str};
static c32 _c22[]={107,0};static i64 _s22[4]={0,(i64)_c22,(i64)(sizeof(_c22)/sizeof(c32)-1),(i64)&fun_of_str};
static i64 fun0(i64,p64,p64);static i64 fun0_i(i64,p64,p64);static i64 fun1(i64,p64,p64);static i64 fun1_i(i64,p64,p64);static i64 fun2(i64,p64,p64);static i64 fun2_i(i64,p64,p64);static i64 fun3(i64,p64,p64);static i64 fun3_i(i64,p64,p64);static i64 fun4(i64,p64,p64);static i64 fun4_i(i64,p64,p64);static i64 fun5(i64,p64,p64);static i64 fun5_i(i64,p64,p64);static i64 fun6(i64,p64,p64);static i64 fun6_i(i64,p64,p64);static i64 fun7(i64,p64,p64);static i64 fun7_i(i64,p64,p64);static i64 fun8(i64,p64,p64);static i64 fun8_i(i64,p64,p64);static i64 fun9(i64,p64,p64);static i64 fun9_i(i64,p64,p64);static i64 fun10(i64,p64,p64);static i64 fun10_i(i64,p64,p64);static i64 fun11(i64,p64,p64);static i64 fun11_i(i64,p64,p64);static i64 fun12(i64,p64,p64);static i64 fun12_i(i64,p64,p64);static i64 fun13(i64,p64,p64);static i64 fun13_i(i64,p64,p64);static i64 fun14(i64,p64,p64);static i64 fun14_i(i64,p64,p64);static i64 fun2_r(i64,p64,p64);static i64 fun2_ri(i64,p64,p64);static i64 fun9_r(i64,p64,p64);static i64 fun9_ri(i64,p64,p64);static i64 _fq0_0[4];static i64 _fq0_1[4];static i64 _fh0_0[4]={-1,-1,-1,-1};static i64 _fk0_0;static i64 _ls0;static i64 fun0_i(i64 arc,p64 arv,p64 art){art=env_to_get(art,p64);i64 rax=0;p64 pax=0;i08 eax=0;do{i64 rsi=0;i64 rdi=4;i64 f1[14]={0};p64 rbp=f1;p64 rsp=rbp+6;{{{p64 agv=arv;{{{rax=0<arc?agv[0]:null;pax=&f1[6];*pax=rax;rax=str_to_any(_s1);pax[4]=rax;}{rax=1<arc?agv[1]:null;pax=&f1[7];*pax=rax;rax=str_to_any(_s2);pax[4]=rax;}}}}{{{{{pax=&f1[8];*pax=rax;rax=str_to_any(_s3);pax[4]=rax;i64 rbx=rax;p64 pbx=pax;{{pax=&ars[1];rax=*pax;i64 _br=rax;static i64 _bf0;i64 rbx;p64 pbx=0;if(_bf0)rbx=_bf0;else{rbx=_br;pbx=any_to_obj(rbx,1);rax=str_to_any(_s4);static i64 rsi;p64 slt;rax=any_to_key(rax,rbx,&slt,pbx,&rsi,rsi,0);pax=slt;_bf0=rax;rbx=rax;}{i64 _sv0=call_recv_get();call_recv_set(_br);i64 rsi=0;i64 rdi=0;p64 rbp=0;p64 rsp=arv+3;{{}}pbx=any_to_obj(rbx,1);rax=fun_to_get(pbx,x64)(rdi,rsp,pbx);call_recv_set(_sv0);}}*pbx=rax;}}}{{pax=&f1[9];*pax=rax;rax=str_to_any(_s5);pax[4]=rax;i64 rbx=rax;p64 pbx=pax;{{pax=&f1[7];rax=*pax;i64 rbx=rax;p64 pbx=pax;{i64 rsi=0;i64 rdi=0;p64 rbp=0;p64 rsp=arv+4;{{}}pbx=any_to_obj(rbx,1);rax=fun_to_get(pbx,x64)(rdi,rsp,pbx);}}*pbx=rax;}}}{{pax=&ars[0];rax=*pax;i64 _br=rax;static i64 _bf1;i64 rbx;p64 pbx=0;if(_bf1)rbx=_bf1;else{rbx=_br;pbx=any_to_obj(rbx,1);rax=str_to_any(_s6);static i64 rsi;p64 slt;rax=any_to_key(rax,rbx,&slt,pbx,&rsi,rsi,0);pax=slt;_bf1=rax;rbx=rax;}{i64 _sv1=call_recv_get();call_recv_set(_br);i64 rsi=0;i64 rdi=4;p64 rbp=0;p64 rsp=arv+4;{{{{pax=&f1[6];rax=*pax;}rsp[0]=rax;}{{{{pax=&ars[1];rax=*pax;i64 _br=rax;static i64 _bf3;i64 rbx;p64 pbx=0;if(_bf3)rbx=_bf3;else{rbx=_br;pbx=any_to_obj(rbx,1);rax=str_to_any(_s4);static i64 rsi;p64 slt;rax=any_to_key(rax,rbx,&slt,pbx,&rsi,rsi,0);pax=slt;_bf3=rax;rbx=rax;}{i64 _sv3=call_recv_get();call_recv_set(_br);i64 rsi=0;i64 rdi=0;p64 rbp=0;p64 rsp=arv+8;{{}}pbx=any_to_obj(rbx,1);rax=fun_to_get(pbx,x64)(rdi,rsp,pbx);call_recv_set(_sv3);}}i64 rbx=rax;p64 pbx=pax;{pax=&f1[8];rax=*pax;rax=any_to_sub(rbx,rax);}}}rsp[1]=rax;}{{rax=str_to_any(_s7);}rsp[2]=rax;}{{pax=&f1[9];rax=*pax;}rsp[3]=rax;}}}pbx=any_to_obj(rbx,1);rax=fun_to_get(pbx,x64)(rdi,rsp,pbx);call_recv_set(_sv1);}}}}}}}rbp[4]=64;mem_to_set(rbp,rbp+6);len_to_set(rbp,4);env_to_set(rbp,art);rbp=frame_to_heap(rbp);rax=sub_to_any(rbp);}fun_to_set(rbp,&fun0);}while(0);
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
static i64 fun1_i(i64 arc,p64 arv,p64 art){art=env_to_get(art,p64);i64 rax=0;p64 pax=0;i08 eax=0;do{i64 rsi=0;i64 rdi=1;i64 f2[7]={0};p64 rbp=f2;p64 rsp=rbp+6;{{{p64 agv=arv;{{{rax=0<arc?agv[0]:null;pax=&f2[6];*pax=rax;}}}}_ts1:;{{{{i64 rsi=0;i64 rdi=1;i64 f3[7]={0};p64 rbp=f3;p64 rsp=rbp+6;{{{{pax=&f2[6];rax=*pax;i64 rbx=rax;p64 pbx=pax;{rax=any_to_dec(2,0);rax=any_to_ltn(rbx,rax);}}i64 zfg=any_to_bit(rax,i64);if(zfg){{{{pax=&f2[6];rax=*pax;return rax;}}}}}}}}{{{i64 _il5[1]={0};{{pax=&f2[6];rax=*pax;i64 rbx=rax;p64 pbx=pax;{rax=any_to_dec(1,0);rax=any_to_sub(rbx,rax);}}_il5[0]=rax;}if(memo_load(1,_il5[0],0,1,&rax));else{p64 _iv5=arv;i64 _ia5[2];arv=_ia5;{{{{i64 rsi=0;i64 rdi=1;i64 f4[7]={0};p64 rbp=f4;p64 rsp=rbp+6;{{{{pax=&_il5[0];rax=*pax;i64 rbx=rax;p64 pbx=pax;{rax=any_to_dec(2,0);rax=any_to_ltn(rbx,rax);}}i64 zfg=any_to_bit(rax,i64);if(zfg){{{{pax=&_il5[0];rax=*pax;goto _ie5;}}}}}}}}{{{pax=&ars[4];rax=*pax;i64 rbx=rax;p64 pbx=0;{i64 rsi=0;i64 rdi=1;p64 rbp=0;p64 rsp=arv+1;{{{{{pax=&_il5[0];rax=*pax;i64 rbx=rax;p64 pbx=pax;{rax=any_to_dec(1,0);rax=any_to_sub(rbx,rax);}}}rsp[0]=rax;}}}pbx=any_to_obj(rbx,1);rax=fun1_i(rdi,rsp,pbx);
#if !defined(__clang__) || defined(__TINYC__)
rax=ally_tail_finish(rax);
#endif
}}i64 rbx=rax;p64 pbx=pax;{{pax=&ars[4];rax=*pax;i64 rbx=rax;p64 pbx=0;{i64 rsi=0;i64 rdi=1;p64 rbp=0;p64 rsp=arv+1;{{{{{pax=&_il5[0];rax=*pax;i64 rbx=rax;p64 pbx=pax;{rax=any_to_dec(2,0);rax=any_to_sub(rbx,rax);}}}rsp[0]=rax;}}}pbx=any_to_obj(rbx,1);rax=fun1_i(rdi,rsp,pbx);
#if !defined(__clang__) || defined(__TINYC__)
rax=ally_tail_finish(rax);
#endif
}}rax=any_to_add(rbx,rax);}}goto _ie5;}}}}_ie5:;arv=_iv5;}memo_save(1,_il5[0],0,1,rax);}i64 rbx=rax;p64 pbx=pax;{{i64 _il10[1]={0};{{pax=&f2[6];rax=*pax;i64 rbx=rax;p64 pbx=pax;{rax=any_to_dec(2,0);rax=any_to_sub(rbx,rax);}}_il10[0]=rax;}if(memo_load(1,_il10[0],0,1,&rax));else{p64 _iv10=arv;i64 _ia10[2];arv=_ia10;{{{{i64 rsi=0;i64 rdi=1;i64 f5[7]={0};p64 rbp=f5;p64 rsp=rbp+6;{{{{pax=&_il10[0];rax=*pax;i64 rbx=rax;p64 pbx=pax;{rax=any_to_dec(2,0);rax=any_to_ltn(rbx,rax);}}i64 zfg=any_to_bit(rax,i64);if(zfg){{{{pax=&_il10[0];rax=*pax;goto _ie10;}}}}}}}}{{{pax=&ars[4];rax=*pax;i64 rbx=rax;p64 pbx=0;{i64 rsi=0;i64 rdi=1;p64 rbp=0;p64 rsp=arv+1;{{{{{pax=&_il10[0];rax=*pax;i64 rbx=rax;p64 pbx=pax;{rax=any_to_dec(1,0);rax=any_to_sub(rbx,rax);}}}rsp[0]=rax;}}}pbx=any_to_obj(rbx,1);rax=fun1_i(rdi,rsp,pbx);
#if !defined(__clang__) || defined(__TINYC__)
rax=ally_tail_finish(rax);
#endif
}}i64 rbx=rax;p64 pbx=pax;{{pax=&ars[4];rax=*pax;i64 rbx=rax;p64 pbx=0;{i64 rsi=0;i64 rdi=1;p64 rbp=0;p64 rsp=arv+1;{{{{{pax=&_il10[0];rax=*pax;i64 rbx=rax;p64 pbx=pax;{rax=any_to_dec(2,0);rax=any_to_sub(rbx,rax);}}}rsp[0]=rax;}}}pbx=any_to_obj(rbx,1);rax=fun1_i(rdi,rsp,pbx);
#if !defined(__clang__) || defined(__TINYC__)
rax=ally_tail_finish(rax);
#endif
}}rax=any_to_add(rbx,rax);}}goto _ie10;}}}}_ie10:;arv=_iv10;}memo_save(1,_il10[0],0,1,rax);}rax=any_to_add(rbx,rax);}}return rax;}}}}}}}while(0);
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
static inline __attribute__((always_inline)) i64 fun2_b(i64 arc,p64 arv,p64 art,i64 _raw){art=env_to_get(art,p64);i64 rax=0;p64 pax=0;i08 eax=0;do{i64 rsi=0;i64 rdi=1;i64 f6[7]={0};p64 rbp=f6;p64 rsp=rbp+6;{{{p64 agv=arv;{{{rax=0<arc?agv[0]:null;if(_raw){pax=&f6[6];*pax=agv[0];}else{pax=&f6[6];*pax=any_to_int(rax);}}}}}_ts2:;{{{{i64 rsi=0;i64 rdi=1;i64 f7[7]={0};p64 rbp=f7;p64 rsp=rbp+6;{{{{i64 _il=({pax=&f6[6];*pax;});i64 _ir=(2LL);rax=var_to_any(_il<_ir);}i64 zfg=any_to_bit(rax,i64);if(zfg){{{{pax=&f6[6];rax=int_to_any(*pax);return rax;}}}}}}}}{{{i64 _il16[1]={0};{{i64 _il=({pax=&f6[6];*pax;});i64 _ir=(1LL);rax=int_to_any((i64)((u64)(_il)-(u64)(_ir)));}rax=any_to_int(rax);_il16[0]=rax;}p64 _iv16=arv;i64 _ia16[2];arv=_ia16;{{{{i64 rsi=0;i64 rdi=1;i64 f8[7]={0};p64 rbp=f8;p64 rsp=rbp+6;{{{{i64 _il=({pax=&_il16[0];*pax;});i64 _ir=(2LL);rax=var_to_any(_il<_ir);}i64 zfg=any_to_bit(rax,i64);if(zfg){{{{pax=&_il16[0];rax=int_to_any(*pax);goto _ie16;}}}}}}}}{{{pax=&ars[5];rax=*pax;i64 rbx=rax;p64 pbx=0;{i64 rsi=0;i64 rdi=1;p64 rbp=0;p64 rsp=arv+1;{{{{rsp[0]=any_to_int(int_to_any((i64)((u64)(({pax=&_il16[0];*pax;}))-(u64)((1LL)))));}}}}pbx=any_to_obj(rbx,1);rax=fun2_ri(rdi,rsp,pbx);
#if !defined(__clang__) || defined(__TINYC__)
rax=ally_tail_finish(rax);
#endif
}}i64 rbx=rax;p64 pbx=pax;{{pax=&ars[5];rax=*pax;i64 rbx=rax;p64 pbx=0;{i64 rsi=0;i64 rdi=1;p64 rbp=0;p64 rsp=arv+1;{{{{rsp[0]=any_to_int(int_to_any((i64)((u64)(({pax=&_il16[0];*pax;}))-(u64)((2LL)))));}}}}pbx=any_to_obj(rbx,1);rax=fun2_ri(rdi,rsp,pbx);
#if !defined(__clang__) || defined(__TINYC__)
rax=ally_tail_finish(rax);
#endif
}}rax=any_to_add(rbx,rax);}}goto _ie16;}}}}_ie16:;arv=_iv16;}i64 rbx=rax;p64 pbx=pax;{{i64 _il18[1]={0};{{i64 _il=({pax=&f6[6];*pax;});i64 _ir=(2LL);rax=int_to_any((i64)((u64)(_il)-(u64)(_ir)));}rax=any_to_int(rax);_il18[0]=rax;}p64 _iv18=arv;i64 _ia18[2];arv=_ia18;{{{{i64 rsi=0;i64 rdi=1;i64 f9[7]={0};p64 rbp=f9;p64 rsp=rbp+6;{{{{i64 _il=({pax=&_il18[0];*pax;});i64 _ir=(2LL);rax=var_to_any(_il<_ir);}i64 zfg=any_to_bit(rax,i64);if(zfg){{{{pax=&_il18[0];rax=int_to_any(*pax);goto _ie18;}}}}}}}}{{{pax=&ars[5];rax=*pax;i64 rbx=rax;p64 pbx=0;{i64 rsi=0;i64 rdi=1;p64 rbp=0;p64 rsp=arv+1;{{{{rsp[0]=any_to_int(int_to_any((i64)((u64)(({pax=&_il18[0];*pax;}))-(u64)((1LL)))));}}}}pbx=any_to_obj(rbx,1);rax=fun2_ri(rdi,rsp,pbx);
#if !defined(__clang__) || defined(__TINYC__)
rax=ally_tail_finish(rax);
#endif
}}i64 rbx=rax;p64 pbx=pax;{{pax=&ars[5];rax=*pax;i64 rbx=rax;p64 pbx=0;{i64 rsi=0;i64 rdi=1;p64 rbp=0;p64 rsp=arv+1;{{{{rsp[0]=any_to_int(int_to_any((i64)((u64)(({pax=&_il18[0];*pax;}))-(u64)((2LL)))));}}}}pbx=any_to_obj(rbx,1);rax=fun2_ri(rdi,rsp,pbx);
#if !defined(__clang__) || defined(__TINYC__)
rax=ally_tail_finish(rax);
#endif
}}rax=any_to_add(rbx,rax);}}goto _ie18;}}}}_ie18:;arv=_iv18;}rax=any_to_add(rbx,rax);}}return rax;}}}}}}}while(0);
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
static i64 fun3_i(i64 arc,p64 arv,p64 art){art=env_to_get(art,p64);i64 rax=0;p64 pax=0;i08 eax=0;do{i64 rsi=0;i64 rdi=1;i64 f10[7]={0};p64 rbp=f10;p64 rsp=rbp+6;{{{p64 agv=arv;{{}}}_ts3:;{{{{{pax=&f10[6];*pax=rax;i64 rbx=rax;p64 pbx=pax;{rax=any_to_dec(0,0);*pbx=rax;}}}{i64 rsi=0;i64 rdi=2;i64 f11[8]={0};p64 rbp=f11;p64 rsp=rbp+6;{{{{i64 _lv0_0=f11[7];i64 _lv0_1=f10[6];_lv0_0=any_to_dec(0,0);i64 _lwok=1;if((_lv0_0&255)!=0)_lwok=0;if((_lv0_1&255)!=0)_lwok=0;if(_lwok){i64 _lc0_0=_lv0_0>>8;i64 _lc0_1=_lv0_1>>8;{_lc0_0=({i64 _wf=(0LL);if(_wf>36028797018963967LL||_wf<-36028797018963968LL){_lv0_0=_lc0_0<<8;_lv0_1=_lc0_1<<8;goto _lw0;}_wf;});
#if defined(__clang__)
#pragma clang loop unroll_count(8)
#endif
while((((_lc0_0)<((60000000LL))))){_lc0_1=({i64 _wa=_lc0_1,_wb=_lc0_0,_wr;if(__builtin_add_overflow(_wa,_wb,&_wr)||_wr>36028797018963967LL||_wr<-36028797018963968LL){_lv0_0=_lc0_0<<8;_lv0_1=_lc0_1<<8;goto _lw0;}_wr;});_lc0_0=({i64 _wa=_lc0_0,_wb=1LL,_wr;if(__builtin_add_overflow(_wa,_wb,&_wr)||_wr>36028797018963967LL||_wr<-36028797018963968LL){_lv0_0=_lc0_0<<8;_lv0_1=_lc0_1<<8;goto _lw0;}_wr;});}}_lv0_0=_lc0_0<<8;_lv0_1=_lc0_1<<8;goto _ld0;}_lw0:;if(1&&(i08)_lv0_0!=-128&&(i08)_lv0_1!=-128&&(_lv0_0&255)==0){i64 _li=_lv0_0>>8;i64 _ll=60000000;{
#if defined(__clang__)
#pragma clang loop unroll_count(8)
#endif
while((_li<_ll)){_lv0_1=({i64 _na=_lv0_1,_nb=cof_to_dec(_li);((i08)_na!=-128&&(i08)_nb!=-128)?num_add(_na,_nb,1):any_to_add(_na,_nb);});if(_li>=36028797018963967LL){_lv0_0=cof_to_dec(_li);_lv0_0=any_to_add(_lv0_0,any_to_dec(1,0));goto _ln0;}_li++;}}_lv0_0=cof_to_dec(_li);goto _ld0;}_ln0:;{
#if defined(__clang__)
#pragma clang loop unroll_count(8)
#endif
while((val_order(_lv0_0,any_to_dec(60000000,0))<0)){_lv0_1=any_to_add(_lv0_1,_lv0_0);_lv0_0=any_to_add(_lv0_0,any_to_dec(1,0));}}_ld0:;f11[7]=_lv0_0;f10[6]=_lv0_1;}}}}}{pax=&f10[6];rax=*pax;return rax;}}}}}}}while(0);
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
static i64 fun4_i(i64 arc,p64 arv,p64 art){art=env_to_get(art,p64);i64 rax=0;p64 pax=0;i08 eax=0;do{i64 rsi=0;i64 rdi=1;i64 f12[7]={0};p64 rbp=f12;p64 rsp=rbp+6;{{{p64 agv=arv;{{}}}_ts4:;{{{{{pax=&f12[6];*pax=rax;i64 rbx=rax;p64 pbx=pax;{rax=any_to_dec(0,0);*pbx=rax;}}}{i64 rsi=0;i64 rdi=2;i64 f13[8]={0};p64 rbp=f13;p64 rsp=rbp+6;{{{{i64 _lv1_0=f13[7];i64 _lv1_1=f12[6];_lv1_0=any_to_dec(0,0);if(1&&(i08)_lv1_0!=-128&&(i08)_lv1_1!=-128&&(_lv1_0&255)==0){i64 _li=_lv1_0>>8;i64 _ll=25000000;if(_lv1_1==0||(i08)_lv1_1==-1){i64 _sc=_lv1_1?_lv1_1>>8:0,_sd=1LL;{i64 _ln=_ll-_li,_sp,_hi,_lo;if(_ln>0&&!__builtin_mul_overflow(_ln,_sd<0?-_sd:_sd,&_sp)&&!__builtin_add_overflow(_sc,_sp,&_hi)&&!__builtin_sub_overflow(_sc,_sp,&_lo)&&_hi<=36028797018963967LL&&_lo>=-36028797018963968LL){while(_ln--){_sc+=_sd;_li++;}}else while((_li<_ll)){i64 _sn;if(__builtin_add_overflow(_sc,_sd,&_sn)||_sn>36028797018963967LL||_sn<-36028797018963968LL||_li>=36028797018963967LL){_lv1_1=_sc?any_to_dec(_sc,-1):0;_lv1_0=cof_to_dec(_li);goto _ln1;}_sc=_sn;_li++;}}_lv1_1=_sc?any_to_dec(_sc,-1):0;_lv1_0=cof_to_dec(_li);goto _ld1;}{
#if defined(__clang__)
#pragma clang loop unroll_count(8)
#endif
while((_li<_ll)){_lv1_1=({i64 _na=_lv1_1,_nb=any_to_dec(1,-1);((i08)_na!=-128&&(i08)_nb!=-128)?num_add(_na,_nb,1):any_to_add(_na,_nb);});if(_li>=36028797018963967LL){_lv1_0=cof_to_dec(_li);_lv1_0=any_to_add(_lv1_0,any_to_dec(1,0));goto _ln1;}_li++;}}_lv1_0=cof_to_dec(_li);goto _ld1;}_ln1:;{
#if defined(__clang__)
#pragma clang loop unroll_count(8)
#endif
while((val_order(_lv1_0,any_to_dec(25000000,0))<0)){_lv1_1=any_to_add(_lv1_1,any_to_dec(1,-1));_lv1_0=any_to_add(_lv1_0,any_to_dec(1,0));}}_ld1:;f13[7]=_lv1_0;f12[6]=_lv1_1;}}}}}{pax=&f12[6];rax=*pax;return rax;}}}}}}}while(0);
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
static i64 fun5_i(i64 arc,p64 arv,p64 art){art=env_to_get(art,p64);i64 rax=0;p64 pax=0;i08 eax=0;do{i64 rsi=0;i64 rdi=1;i64 f14[7]={0};p64 rbp=f14;p64 rsp=rbp+6;{{{p64 agv=arv;{{}}}_ts5:;{{{{{pax=&f14[6];*pax=rax;i64 rbx=rax;p64 pbx=pax;{rax=any_to_dec(100000003,-1);*pbx=rax;}}}{i64 rsi=0;i64 rdi=2;i64 f15[8]={0};p64 rbp=f15;p64 rsp=rbp+6;{{{{i64 _lv2_0=f15[7];i64 _lv2_1=f14[6];_lv2_0=any_to_dec(0,0);i64 _lwok=1;if((_lv2_0&255)!=0)_lwok=0;if((_lv2_1&255)!=0)_lwok=0;if(_lwok){i64 _lc2_0=_lv2_0>>8;i64 _lc2_1=_lv2_1>>8;{_lc2_0=({i64 _wf=(0LL);if(_wf>36028797018963967LL||_wf<-36028797018963968LL){_lv2_0=_lc2_0<<8;_lv2_1=_lc2_1<<8;goto _lw2;}_wf;});
#if defined(__clang__)
#pragma clang loop unroll_count(8)
#endif
while((((_lc2_0)<((10000000LL))))){_lc2_1=({i64 _wa=_lc2_1,_wb=(1LL),_wr;if(__builtin_sub_overflow(_wa,_wb,&_wr)||_wr>36028797018963967LL||_wr<-36028797018963968LL){_lv2_0=_lc2_0<<8;_lv2_1=_lc2_1<<8;goto _lw2;}_wr;});_lc2_0=({i64 _wa=_lc2_0,_wb=1LL,_wr;if(__builtin_add_overflow(_wa,_wb,&_wr)||_wr>36028797018963967LL||_wr<-36028797018963968LL){_lv2_0=_lc2_0<<8;_lv2_1=_lc2_1<<8;goto _lw2;}_wr;});}}_lv2_0=_lc2_0<<8;_lv2_1=_lc2_1<<8;goto _ld2;}_lw2:;if(1&&(i08)_lv2_0!=-128&&(i08)_lv2_1!=-128&&(_lv2_0&255)==0){i64 _li=_lv2_0>>8;i64 _ll=10000000;if(_lv2_1==0||(i08)_lv2_1==0){i64 _sc=_lv2_1?_lv2_1>>8:0,_sd=-1LL;{i64 _ln=_ll-_li,_sp,_hi,_lo;if(_ln>0&&!__builtin_mul_overflow(_ln,_sd<0?-_sd:_sd,&_sp)&&!__builtin_add_overflow(_sc,_sp,&_hi)&&!__builtin_sub_overflow(_sc,_sp,&_lo)&&_hi<=36028797018963967LL&&_lo>=-36028797018963968LL){while(_ln--){_sc+=_sd;_li++;}}else while((_li<_ll)){i64 _sn;if(__builtin_add_overflow(_sc,_sd,&_sn)||_sn>36028797018963967LL||_sn<-36028797018963968LL||_li>=36028797018963967LL){_lv2_1=_sc?any_to_dec(_sc,0):0;_lv2_0=cof_to_dec(_li);goto _ln2;}_sc=_sn;_li++;}}_lv2_1=_sc?any_to_dec(_sc,0):0;_lv2_0=cof_to_dec(_li);goto _ld2;}{
#if defined(__clang__)
#pragma clang loop unroll_count(8)
#endif
while((_li<_ll)){_lv2_1=({i64 _na=_lv2_1,_nb=any_to_dec(1,0);((i08)_na!=-128&&(i08)_nb!=-128)?num_add(_na,_nb,-1):any_to_sub(_na,_nb);});if(_li>=36028797018963967LL){_lv2_0=cof_to_dec(_li);_lv2_0=any_to_add(_lv2_0,any_to_dec(1,0));goto _ln2;}_li++;}}_lv2_0=cof_to_dec(_li);goto _ld2;}_ln2:;{
#if defined(__clang__)
#pragma clang loop unroll_count(8)
#endif
while((val_order(_lv2_0,any_to_dec(10000000,0))<0)){_lv2_1=any_to_sub(_lv2_1,any_to_dec(1,0));_lv2_0=any_to_add(_lv2_0,any_to_dec(1,0));}}_ld2:;f15[7]=_lv2_0;f14[6]=_lv2_1;}}}}}{pax=&f14[6];rax=*pax;return rax;}}}}}}}while(0);
#if defined(__clang__) && !defined(__TINYC__)
return rax;
#else
return ally_tail_finish(rax);
#endif
}static i64 fun5_i(i64,p64,p64);
static i64 fun5(i64 arc,p64 arv,p64 art){if(ally_tail_body()){
#if defined(__clang__) && !defined(__TINYC__)
ally_musttail return fun5_i(arc,arv,art);
#else
return fun5_i(arc,arv,art);
#endif
}return ally_enter(fun5_i,arc,arv,art);}
static i64 fun6_i(i64 arc,p64 arv,p64 art){art=env_to_get(art,p64);i64 rax=0;p64 pax=0;i08 eax=0;do{{{{p64 agv=arv;{{}}}_ts6:;{{{{{pax=&ars[4];rax=*pax;i64 rbx=rax;p64 pbx=0;{i64 rsi=0;i64 rdi=1;p64 rbp=0;p64 rsp=arv+0;{{{{rax=any_to_dec(35,0);}rsp[0]=rax;}}}pbx=any_to_obj(rbx,1);rax=fun1_i(rdi,rsp,pbx);
#if !defined(__clang__) || defined(__TINYC__)
rax=ally_tail_finish(rax);
#endif
}}return rax;}}}}}}}while(0);
#if defined(__clang__) && !defined(__TINYC__)
return rax;
#else
return ally_tail_finish(rax);
#endif
}static i64 fun6_i(i64,p64,p64);
static i64 fun6(i64 arc,p64 arv,p64 art){if(ally_tail_body()){
#if defined(__clang__) && !defined(__TINYC__)
ally_musttail return fun6_i(arc,arv,art);
#else
return fun6_i(arc,arv,art);
#endif
}return ally_enter(fun6_i,arc,arv,art);}
static i64 fun7_i(i64 arc,p64 arv,p64 art){art=env_to_get(art,p64);i64 rax=0;p64 pax=0;i08 eax=0;do{{{{p64 agv=arv;{{}}}_ts7:;{{{{{pax=&ars[5];rax=*pax;i64 rbx=rax;p64 pbx=0;{i64 rsi=0;i64 rdi=1;p64 rbp=0;p64 rsp=arv+0;{{{{rsp[0]=({rax=any_to_dec(35,0);any_to_int(rax);});}}}}pbx=any_to_obj(rbx,1);rax=fun2_ri(rdi,rsp,pbx);
#if !defined(__clang__) || defined(__TINYC__)
rax=ally_tail_finish(rax);
#endif
}}return rax;}}}}}}}while(0);
#if defined(__clang__) && !defined(__TINYC__)
return rax;
#else
return ally_tail_finish(rax);
#endif
}static i64 fun7_i(i64,p64,p64);
static i64 fun7(i64 arc,p64 arv,p64 art){if(ally_tail_body()){
#if defined(__clang__) && !defined(__TINYC__)
ally_musttail return fun7_i(arc,arv,art);
#else
return fun7_i(arc,arv,art);
#endif
}return ally_enter(fun7_i,arc,arv,art);}
static i64 fun8_i(i64 arc,p64 arv,p64 art){art=env_to_get(art,p64);i64 rax=0;p64 pax=0;i08 eax=0;do{i64 rsi=0;i64 rdi=2;p64 rsp;p64 rbp=arr_lit_new(rdi,&rsp);len_to_set(rbp,rdi);env_to_set(rbp,art);p64 art=rbp;{{{p64 agv=arv;{{}}}{{{{{i64 _iv=(0LL);pax=art;eax=0;while(eax--)pax=env_to_get(pax,p64);pax=&mem_to_get(pax,p64)[0];*pax=_iv;}}{{pax=art;eax=0;while(eax--)pax=env_to_get(pax,p64);pax=&mem_to_get(pax,p64)[1];*pax=rax;i64 rbx=rax;p64 pbx=pax;{{p64 rbp=new_to_get(0,8);blk_kind_set(rbp,KIND_FUN);fun_to_set(rbp,&fun9);len_to_set(rbp,1);env_to_set(rbp,art);rax=fun_to_any(rbp);}*pbx=rax;}}}{i64 rsi=0;i64 rdi=3;i64 f16[9]={0};p64 rbp=f16;p64 rsp=rbp+6;{{{{i64 rsi=0;i64 rdi=0;p64 rbp=0;{i64 _iv=(0LL);pax=&f16[8];*pax=_iv;}while(1){{i64 _il=({pax=&f16[8];*pax;});i64 _ir=(30000000LL);rax=var_to_any(_il<_ir);}i64 zfg=any_to_bit(rax,i64);if(!zfg)break;{{{{{i64 _il20[1]={0};{rax=any_to_dec(1,0);rax=any_to_int(rax);_il20[0]=rax;}{{{{{i64 _iv=({pax=&_il20[0];*pax;});pax=art;eax=0;while(eax--)pax=env_to_get(pax,p64);pax=&mem_to_get(pax,p64)[0];_iv=(i64)((u64)(*pax)+(u64)(_iv));*pax=_iv;rax=int_to_any(_iv);}}}}}_ie20:;}}}}}{i64 _iv=1LL;pax=&f16[8];_iv=(i64)((u64)(*pax)+(u64)(_iv));*pax=_iv;}}}}}}}{pax=art;eax=0;while(eax--)pax=env_to_get(pax,p64);pax=&mem_to_get(pax,p64)[0];rax=int_to_any(*pax);return rax;}}}}}}}while(0);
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
static inline __attribute__((always_inline)) i64 fun9_b(i64 arc,p64 arv,p64 art,i64 _raw){art=env_to_get(art,p64);i64 rax=0;p64 pax=0;i08 eax=0;do{{{{p64 agv=arv;{{{rax=0<arc?agv[0]:null;if(_raw){pax=&arv[0];*pax=agv[0];}else{pax=&arv[0];*pax=any_to_int(rax);}}}}}_ts8:;{{{{{i64 _iv=({pax=&arv[0];*pax;});pax=art;eax=0;while(eax--)pax=env_to_get(pax,p64);pax=&mem_to_get(pax,p64)[0];_iv=(i64)((u64)(*pax)+(u64)(_iv));*pax=_iv;rax=int_to_any(_iv);}}}}}}}}while(0);
#if defined(__clang__) && !defined(__TINYC__)
return rax;
#else
return ally_tail_finish(rax);
#endif
}static i64 fun9_i(i64,p64,p64);
static i64 fun9_i(i64 arc,p64 arv,p64 art){return fun9_b(arc,arv,art,0);}
static i64 fun9_ri(i64 arc,p64 arv,p64 art){return fun9_b(arc,arv,art,1);}
static i64 fun9(i64 arc,p64 arv,p64 art){if(ally_tail_body()){
#if defined(__clang__) && !defined(__TINYC__)
ally_musttail return fun9_i(arc,arv,art);
#else
return fun9_i(arc,arv,art);
#endif
}return ally_enter(fun9_i,arc,arv,art);}
static i64 fun9_r(i64 arc,p64 arv,p64 art){if(ally_tail_body()){
#if defined(__clang__) && !defined(__TINYC__)
ally_musttail return fun9_ri(arc,arv,art);
#else
return fun9_ri(arc,arv,art);
#endif
}return ally_enter(fun9_ri,arc,arv,art);}
static i64 fun10_i(i64 arc,p64 arv,p64 art){art=env_to_get(art,p64);i64 rax=0;p64 pax=0;i08 eax=0;do{i64 rsi=0;i64 rdi=1;i64 f17[7]={0};p64 rbp=f17;p64 rsp=rbp+6;{{{p64 agv=arv;{{}}}_ts9:;{{{{{pax=&f17[6];*pax=rax;i64 rbx=rax;p64 pbx=pax;{rax=any_to_dec(0,0);*pbx=rax;}}}{i64 rsi=0;i64 rdi=2;i64 f18[8]={0};p64 rbp=f18;p64 rsp=rbp+6;{{{{i64 rsi=0;i64 rdi=0;p64 rbp=0;{pax=&f18[7];*pax=rax;i64 rbx=rax;p64 pbx=pax;{rax=any_to_dec(0,0);*pbx=rax;}}while(1){{pax=&f18[7];rax=*pax;i64 rbx=rax;p64 pbx=pax;{rax=any_to_dec(24,0);rax=any_to_ltn(rbx,rax);}}i64 zfg=any_to_bit(rax,i64);if(!zfg)break;{i64 rsi=0;i64 rdi=3;i64 f19[9]={0};p64 rbp=f19;p64 rsp=rbp+6;{{{{pax=&f19[8];*pax=rax;i64 rbx=rax;p64 pbx=pax;{i64 rsi=0;i64 rdi=0;p64 rsp;p64 rbp=arr_empty_new(8,&rsp);len_to_set(rbp,rdi);{{}rax=mem_to_any(rbp);}*pbx=rax;}}}{i64 rsi=0;i64 rdi=4;i64 f20[10]={0};p64 rbp=f20;p64 rsp=rbp+6;{{{{i64 _lg=1;i64 _lv3_0=f20[9];i64 _lv3_1=f19[8];p64 _la3_1=0;u64 _ln3_1=0;u64 _lc3_1=0;if(!any_is_mem(_lv3_1)||arr_is_f64(any_to_val(_lv3_1,p64)))_lg=0;if(_lg){i64 _lk=1;if(!arr_int_ready(_lv3_1))_lk=0;if(_lk){{p64 _lo=any_to_val(_lv3_1,p64);_la3_1=mem_to_get(_lo,p64);_ln3_1=arr_raw_len(_lo);_lc3_1=arr_slot_cap(_la3_1);}i64 _icok=1;if((_lv3_0&255)!=0)_icok=0;if(_icok){i64 _lc3_0=_lv3_0>>8;{_lc3_0=({i64 _wf=(0LL);if(_wf>36028797018963967LL||_wf<-36028797018963968LL){_lv3_0=_lc3_0<<8;goto _lico3;}_wf;});
#if defined(__clang__)
#pragma clang loop unroll_count(8)
#endif
while(((_lc3_0)<((800000LL)))){{i64 _lq0=_lc3_0,_lw=({i64 _wa=_lc3_0,_wb=(2LL),_wr;if(__builtin_mul_overflow(_wa,_wb,&_wr)||_wr>36028797018963967LL||_wr<-36028797018963968LL){_lv3_0=_lc3_0<<8;goto _lico3;}_wr;});if(__builtin_expect((u64)_lq0<_ln3_1,1))_la3_1[_lq0]=_lw;else if(_lq0==(i64)_ln3_1&&(u64)_lq0<_lc3_1){_la3_1[_lq0]=_lw;_ln3_1++;any_to_val(_lv3_1,p64)[0]=(i64)((_ln3_1<<2)|3);}else if(idx_put_raw_i(_lv3_1,_lq0,_lw)){{p64 _lo=any_to_val(_lv3_1,p64);_la3_1=mem_to_get(_lo,p64);_ln3_1=arr_raw_len(_lo);_lc3_1=arr_slot_cap(_la3_1);}}else{_lv3_0=_lc3_0<<8;goto _lico3;}}_lc3_0=({i64 _wa=_lc3_0,_wb=1LL,_wr;if(__builtin_add_overflow(_wa,_wb,&_wr)||_wr>36028797018963967LL||_wr<-36028797018963968LL){_lv3_0=_lc3_0<<8;goto _lico3;}_wr;});}}_lv3_0=_lc3_0<<8;goto _ld3_0;}_lico3:;{p64 _lo=any_to_val(_lv3_1,p64);_la3_1=mem_to_get(_lo,p64);_ln3_1=arr_raw_len(_lo);_lc3_1=arr_slot_cap(_la3_1);}_lv3_0=any_to_dec(0,0);{
#if defined(__clang__)
#pragma clang loop unroll_count(8)
#endif
while((val_order(_lv3_0,any_to_dec(800000,0))<0)){{i64 _li1=({i64 _ix=_lv3_0;((_ix&255)==0)?_ix>>8:any_to_int(_ix);});i64 _lx1=0,_lw;int _lz;_lx1=any_to_mul(_lv3_0,any_to_dec(2,0));_lz=any_to_exo(_lx1)==0;_lw=_lx1>>8;if(__builtin_expect(_lz&&(u64)_li1<_ln3_1,1))_la3_1[_li1]=_lw;else if(_lz&&_li1==(i64)_ln3_1&&(u64)_li1<_lc3_1){_la3_1[_li1]=_lw;_ln3_1++;any_to_val(_lv3_1,p64)[0]=(i64)((_ln3_1<<2)|3);}else if(_lz&&idx_put_raw_i(_lv3_1,_li1,_lw)){{p64 _lo=any_to_val(_lv3_1,p64);_la3_1=mem_to_get(_lo,p64);_ln3_1=arr_raw_len(_lo);_lc3_1=arr_slot_cap(_la3_1);}}else{if(_lz)_lx1=cof_to_dec(_lw);arr_plain(any_to_val(_lv3_1,p64));idx_put_i(_lv3_1,_li1,_lx1);{p64 _lo=any_to_val(_lv3_1,p64);_la3_1=mem_to_get(_lo,p64);_ln3_1=len_to_get(_lo,u64);_lc3_1=arr_slot_cap(_la3_1);}goto _lp3_0;}}_lv3_0=any_to_add(_lv3_0,any_to_dec(1,0));}}goto _ld3_0;}arr_plain(any_to_val(_lv3_1,p64));{p64 _lo=any_to_val(_lv3_1,p64);_la3_1=mem_to_get(_lo,p64);_ln3_1=len_to_get(_lo,u64);_lc3_1=arr_slot_cap(_la3_1);}_lv3_0=any_to_dec(0,0);{
#if defined(__clang__)
#pragma clang loop unroll_count(8)
#endif
while((val_order(_lv3_0,any_to_dec(800000,0))<0)){{i64 _li2=({i64 _ix=_lv3_0;((_ix&255)==0)?_ix>>8:any_to_int(_ix);});i64 _lx2=any_to_mul(_lv3_0,any_to_dec(2,0));if(__builtin_expect((u64)_li2<_ln3_1,1))_la3_1[_li2]=_lx2;else{idx_put_i(_lv3_1,_li2,_lx2);{p64 _lo=any_to_val(_lv3_1,p64);_la3_1=mem_to_get(_lo,p64);_ln3_1=len_to_get(_lo,u64);_lc3_1=arr_slot_cap(_la3_1);}}}_lp3_0:;_lv3_0=any_to_add(_lv3_0,any_to_dec(1,0));}}_ld3_0:;f20[9]=_lv3_0;rax=false;}else{{i64 rsi=0;i64 rdi=0;p64 rbp=0;{pax=&f20[9];*pax=rax;i64 rbx=rax;p64 pbx=pax;{rax=any_to_dec(0,0);*pbx=rax;}}while(1){{pax=&f20[9];rax=*pax;i64 rbx=rax;p64 pbx=pax;{rax=any_to_dec(800000,0);rax=any_to_ltn(rbx,rax);}}i64 zfg=any_to_bit(rax,i64);if(!zfg)break;{{{{{{pax=&f19[8];rax=*pax;i64 rbx=rax;p64 pbx=pax;{pax=&f20[9];rax=*pax;{p64 slt;rax=any_to_idx(rax,rbx,&slt,pbx);pax=slt;}}}i64 rbx=rax;p64 pbx=pax;{{pax=&f20[9];rax=*pax;i64 rbx=rax;p64 pbx=pax;{rax=any_to_dec(2,0);rax=any_to_mul(rbx,rax);}}*pbx=rax;}}}}}}{pax=&f20[9];rax=*pax;i64 rbx=rax;p64 pbx=pax;{rbx=*pax=any_to_add(rbx,any_to_dec(1,0));}}}}}}}}}}{i64 rsi=0;i64 rdi=4;i64 f21[10]={0};p64 rbp=f21;p64 rsp=rbp+6;{{{{i64 _lg=1;i64 _lv4_0=f21[9];i64 _lv4_1=f17[6];i64 _lv4_2=f19[8];p64 _la4_2=0;u64 _ln4_2=0;u64 _lc4_2=0;if(!any_is_mem(_lv4_2)||arr_is_f64(any_to_val(_lv4_2,p64)))_lg=0;if(_lg){i64 _lk=1;if(!arr_int_ready(_lv4_2))_lk=0;if(_lk){{p64 _lo=any_to_val(_lv4_2,p64);_la4_2=mem_to_get(_lo,p64);_ln4_2=arr_raw_len(_lo);_lc4_2=arr_slot_cap(_la4_2);}i64 _icok=1;if((_lv4_0&255)!=0)_icok=0;if((_lv4_1&255)!=0)_icok=0;if(_icok){i64 _lc4_0=_lv4_0>>8;i64 _lc4_1=_lv4_1>>8;{_lc4_0=({i64 _wf=(0LL);if(_wf>36028797018963967LL||_wf<-36028797018963968LL){_lv4_0=_lc4_0<<8;_lv4_1=_lc4_1<<8;goto _lico4;}_wf;});
#if defined(__clang__)
#pragma clang loop unroll_count(8)
#endif
while(((_lc4_0)<((800000LL)))){_lc4_1=({i64 _wa=_lc4_1,_wb=({i64 _lq3=_lc4_0;if(__builtin_expect((u64)_lq3>=_ln4_2,0)){_lv4_0=_lc4_0<<8;_lv4_1=_lc4_1<<8;goto _lico4;}_la4_2[_lq3];}),_wr;if(__builtin_add_overflow(_wa,_wb,&_wr)||_wr>36028797018963967LL||_wr<-36028797018963968LL){_lv4_0=_lc4_0<<8;_lv4_1=_lc4_1<<8;goto _lico4;}_wr;});_lc4_0=({i64 _wa=_lc4_0,_wb=1LL,_wr;if(__builtin_add_overflow(_wa,_wb,&_wr)||_wr>36028797018963967LL||_wr<-36028797018963968LL){_lv4_0=_lc4_0<<8;_lv4_1=_lc4_1<<8;goto _lico4;}_wr;});}}_lv4_0=_lc4_0<<8;_lv4_1=_lc4_1<<8;goto _ld4_0;}_lico4:;{p64 _lo=any_to_val(_lv4_2,p64);_la4_2=mem_to_get(_lo,p64);_ln4_2=arr_raw_len(_lo);_lc4_2=arr_slot_cap(_la4_2);}_lv4_0=any_to_dec(0,0);{
#if defined(__clang__)
#pragma clang loop unroll_count(8)
#endif
while((val_order(_lv4_0,any_to_dec(800000,0))<0)){_lv4_1=any_to_add(_lv4_1,({i64 _li4=({i64 _ix=_lv4_0;((_ix&255)==0)?_ix>>8:any_to_int(_ix);});(__builtin_expect((u64)_li4<_ln4_2,1)?cof_to_dec(_la4_2[_li4]):idx_get_i(_lv4_2,_li4));}));_lv4_0=any_to_add(_lv4_0,any_to_dec(1,0));}}goto _ld4_0;}arr_plain(any_to_val(_lv4_2,p64));{p64 _lo=any_to_val(_lv4_2,p64);_la4_2=mem_to_get(_lo,p64);_ln4_2=len_to_get(_lo,u64);_lc4_2=arr_slot_cap(_la4_2);}_lv4_0=any_to_dec(0,0);{
#if defined(__clang__)
#pragma clang loop unroll_count(8)
#endif
while((val_order(_lv4_0,any_to_dec(800000,0))<0)){_lv4_1=any_to_add(_lv4_1,({i64 _li5=({i64 _ix=_lv4_0;((_ix&255)==0)?_ix>>8:any_to_int(_ix);});(__builtin_expect((u64)_li5<_ln4_2,1)?(_la4_2[_li5]):idx_get_i(_lv4_2,_li5));}));_lv4_0=any_to_add(_lv4_0,any_to_dec(1,0));}}_ld4_0:;f21[9]=_lv4_0;f17[6]=_lv4_1;rax=false;}else{{i64 rsi=0;i64 rdi=0;p64 rbp=0;{pax=&f21[9];*pax=rax;i64 rbx=rax;p64 pbx=pax;{rax=any_to_dec(0,0);*pbx=rax;}}while(1){{pax=&f21[9];rax=*pax;i64 rbx=rax;p64 pbx=pax;{rax=any_to_dec(800000,0);rax=any_to_ltn(rbx,rax);}}i64 zfg=any_to_bit(rax,i64);if(!zfg)break;{{{{{pax=&f17[6];rax=*pax;i64 rbx=rax;p64 pbx=pax;{{pax=&f19[8];rax=*pax;i64 rbx=rax;p64 pbx=pax;{pax=&f21[9];rax=*pax;{p64 slt;rax=any_to_idx(rax,rbx,&slt,0);pax=slt;}}}rax=any_to_add(rbx,rax);*pbx=rax;}}}}}}{pax=&f21[9];rax=*pax;i64 rbx=rax;p64 pbx=pax;{rbx=*pax=any_to_add(rbx,any_to_dec(1,0));}}}}}}}}}}}}}{pax=&f18[7];rax=*pax;i64 rbx=rax;p64 pbx=pax;{rbx=*pax=any_to_add(rbx,any_to_dec(1,0));}}}}}}}}{pax=&f17[6];rax=*pax;return rax;}}}}}}}while(0);
#if defined(__clang__) && !defined(__TINYC__)
return rax;
#else
return ally_tail_finish(rax);
#endif
}static i64 fun10_i(i64,p64,p64);
static i64 fun10(i64 arc,p64 arv,p64 art){if(ally_tail_body()){
#if defined(__clang__) && !defined(__TINYC__)
ally_musttail return fun10_i(arc,arv,art);
#else
return fun10_i(arc,arv,art);
#endif
}return ally_enter(fun10_i,arc,arv,art);}
static i64 fun11_i(i64 arc,p64 arv,p64 art){art=env_to_get(art,p64);i64 rax=0;p64 pax=0;i08 eax=0;do{i64 rsi=0;i64 rdi=1;i64 f22[7]={0};p64 rbp=f22;p64 rsp=rbp+6;{{{p64 agv=arv;{{}}}{{{{{pax=&f22[6];*pax=rax;i64 rbx=rax;p64 pbx=pax;{i64 rsi=0;i64 rdi=2;p64 rsp;p64 rbp=sub_lit_new(rdi,&rsp);env_to_set(rbp,art);p64 art=rbp;{{{{pax=&rsp[0];*pax=rax;rax=str_to_any(_s16);pax[2]=rax;i64 rbx=rax;p64 pbx=pax;{rax=any_to_dec(0,0);*pbx=rax;}}}{{pax=&rsp[1];*pax=rax;rax=str_to_any(_s17);pax[2]=rax;i64 rbx=rax;p64 pbx=pax;{rax=any_to_dec(0,0);*pbx=rax;}}}}env_to_set(rbp,0);rbp[0]=_ls0;rax=sub_to_any(rbp);}*pbx=rax;}}}{i64 rsi=0;i64 rdi=2;i64 f23[8]={0};p64 rbp=f23;p64 rsp=rbp+6;{{{{if(lf_float_values(f23[7])||lf_float_values(f22[6])){{i64 rsi=0;i64 rdi=0;p64 rbp=0;{pax=&f23[7];*pax=rax;i64 rbx=rax;p64 pbx=pax;{rax=any_to_dec(0,0);*pbx=rax;}}{i64 _vpr0=0,_vpn0=0;i64 _vr0=0;_vt0:;{i64 _fc0_0=_fh0_0[0];if(!_fk0_0)_fc0_0=-2;{i64 _fg=1;if(!_fg)goto _vg0;}p64 _fm0_0;{pax=&f22[6];rax=*pax;if(!any_is_sub(rax)||any_to_val(rax,p64)[0]!=_fc0_0)goto _vg0;_fm0_0=mem_to_get(any_to_val(rax,p64),p64);}while(1){{pax=&f23[7];rax=*pax;i64 rbx=rax;p64 pbx=pax;{rax=any_to_dec(4000000,0);rax=any_to_ltn(rbx,rax);}}i64 zfg=any_to_bit(rax,i64);if(!zfg)break;{{{{i64 _fg=1;if(!_fg)goto _vg0;{{{f64 _fv=bits_to_f64(_fm0_0[0])+((0x1p+0));_fm0_0[0]=f64_to_bits(_fv);}}{{f64 _fv=bits_to_f64(_fm0_0[1])+(bits_to_f64(_fm0_0[0]));_fm0_0[1]=f64_to_bits(_fv);}}}}}}}{pax=&f23[7];rax=*pax;i64 rbx=rax;p64 pbx=pax;{rbx=*pax=any_to_add(rbx,any_to_dec(1,0));}}}}goto _vd0;_vg0:;if(_vpn0<8&&(0||_fh0_0[1]!=-1||(_fh0_0[0]!=-1&&!_fk0_0)))goto _vp0;if(_vpn0<8)_vpr0=2;_vr0=(0||_fh0_0[0]==-1);if(_vr0)_vpr0=2;goto _vps0;_vp0:;{i64 _pok0=1;poly_vec _ph0_0=poly_shapes(_fh0_0);poly_vec _pp0_0=poly_pack(_fq0_0,_fq0_1,_fh0_0,&_pok0);if(!_pok0)goto _vpf0;{i64 _fg=1;if(!_fg)goto _vpf0;}p64 _fm0_0=0;poly_vec _pm0_0;{pax=&f22[6];rax=*pax;if(any_is_sub(rax)){p64 _po=any_to_val(rax,p64);_pm0_0=poly_match(_po[0],_ph0_0);if(poly_any(_pm0_0))_fm0_0=mem_to_get(_po,p64);else goto _vpf0;}else goto _vpf0;}u64 _pz0_0=poly_pick(_pm0_0,_pp0_0);i64 _fp0_0=(i64)(_pz0_0&0xffffffffULL);i64 _fp0_1=(i64)(_pz0_0>>32);while(1){{pax=&f23[7];rax=*pax;i64 rbx=rax;p64 pbx=pax;{rax=any_to_dec(4000000,0);rax=any_to_ltn(rbx,rax);}}i64 zfg=any_to_bit(rax,i64);if(!zfg)break;{{{{i64 _fg=1;if(!_fg)goto _vpf0;{{{f64 _fv=bits_to_f64(_fm0_0[_fp0_0])+((0x1p+0));_fm0_0[_fp0_0]=f64_to_bits(_fv);}}{{f64 _fv=bits_to_f64(_fm0_0[_fp0_1])+(bits_to_f64(_fm0_0[_fp0_0]));_fm0_0[_fp0_1]=f64_to_bits(_fv);}}}}}}}{pax=&f23[7];rax=*pax;i64 rbx=rax;p64 pbx=pax;{rbx=*pax=any_to_add(rbx,any_to_dec(1,0));}}}}goto _vd0;_vpf0:;_vpn0++;_vpr0=_vpn0<8?2:0;_vr0=0;_vps0:;while(1){if(_vpr0&&!--_vpr0){if(_vpn0<8&&(0||_fh0_0[1]!=-1||(_fh0_0[0]!=-1&&!_fk0_0)))goto _vp0;if(_vr0&&!(0||_fh0_0[0]==-1))goto _vt0;}{pax=&f23[7];rax=*pax;i64 rbx=rax;p64 pbx=pax;{rax=any_to_dec(4000000,0);rax=any_to_ltn(rbx,rax);}}i64 zfg=any_to_bit(rax,i64);if(!zfg)break;{{{{i64 _fg=1;p64 _fm0_0=0;i64 _fe0_0=0,_fs0_0=0;{pax=&f22[6];rax=*pax;if(any_is_sub(rax)){i64 _s=any_to_val(rax,p64)[0];p64 _h=_fh0_0;_fe0_0=_s==_h[0]?0:_s==_h[1]?1:_s==_h[2]?2:_s==_h[3]?3:-1;if(_fe0_0<0&&_h[3]!=-1&&(_s&1))_fs0_0=_s;if(_fe0_0>=0||_fs0_0)_fm0_0=mem_to_get(any_to_val(rax,p64),p64);else{_fe0_0=0;_fg=0;}}else _fg=0;}i64 _fp0_0=_fq0_0[_fe0_0<0?0:_fe0_0];if(_fe0_0<0&&(_fp0_0=pc_flt(_fs0_0,({rax=str_to_any(_s16);rax;})))<0)_fg=0;i64 _fp0_1=_fq0_1[_fe0_0<0?0:_fe0_0];if(_fe0_0<0&&(_fp0_1=pc_flt(_fs0_0,({rax=str_to_any(_s17);rax;})))<0)_fg=0;if(_fg){{{f64 _fv=bits_to_f64(_fm0_0[_fp0_0])+((0x1p+0));_fm0_0[_fp0_0]=f64_to_bits(_fv);}}{{f64 _fv=bits_to_f64(_fm0_0[_fp0_1])+(bits_to_f64(_fm0_0[_fp0_0]));_fm0_0[_fp0_1]=f64_to_bits(_fv);}}}else{{{{pax=&f22[6];rax=*pax;i64 rbx=rax;p64 pbx=pax;{rax=str_to_any(_s16);pbx=any_to_obj(rbx,1);static i64 rsi;p64 slt;rax=any_to_key(rax,rbx,&slt,pbx,&rsi,rsi,1);pax=slt;}}i64 rbx=rax;p64 pbx=pax;{rax=any_to_dec(1,0);rax=any_to_add(rbx,rax);*pbx=rax;}}}{{{pax=&f22[6];rax=*pax;i64 rbx=rax;p64 pbx=pax;{rax=str_to_any(_s17);pbx=any_to_obj(rbx,1);static i64 rsi;p64 slt;rax=any_to_key(rax,rbx,&slt,pbx,&rsi,rsi,1);pax=slt;}}i64 rbx=rax;p64 pbx=pax;{{pax=&f22[6];rax=*pax;i64 _so=rax;p64 _sm=0;i64 _sk=0;if(any_is_sub(_so)){p64 _sb=any_to_val(_so,p64);_sm=mem_to_get(_sb,p64);if(_sm&&0<len_to_get(_sb,i64))_sk=_sm[(_sm[-2]&GC_SIZE_MASK)/16+0];}if(_sm&&key_raw(_sk)==str_to_any(_s16))rax=key_is_flt(_sk)?flt_to_any(bits_to_f64(_sm[0])):_sm[0];else{i64 rbx=_so;p64 pbx=any_to_obj(rbx,1);rax=str_to_any(_s16);static i64 rsi;p64 slt;rax=any_to_key(rax,rbx,&slt,pbx,&rsi,rsi,0);}}rax=any_to_add(rbx,rax);*pbx=rax;}}}{pax=&f22[6];rax=*pax;i64 _fv=rax,_fk=1;i64 _lq0=0;{rax=str_to_any(_s16);_fk&=fast_learn(_fv,rax,&_lq0);}i64 _lq1=0;{rax=str_to_any(_s17);_fk&=fast_learn(_fv,rax,&_lq1);}if(_fk){i64 _s=any_to_val(_fv,p64)[0];p64 _h=_fh0_0;i64 _e=0;while(_e<3&&_h[_e]!=-1&&_h[_e]!=_s)_e++;_fq0_0[_e]=_lq0;_fq0_1[_e]=_lq1;_h[_e]=_s;if(_e==0)_fk0_0=1&&_lq0==0&&_lq1==1;}}}}}}}{pax=&f23[7];rax=*pax;i64 rbx=rax;p64 pbx=pax;{rbx=*pax=any_to_add(rbx,any_to_dec(1,0));}}}_vd0:;}}}else{i64 _lv5_0=f23[7];i64 _lv5_1=f22[6];_lv5_0=any_to_dec(0,0);{
#if defined(__clang__)
#pragma clang loop unroll_count(8)
#endif
while((val_order(_lv5_0,any_to_dec(4000000,0))<0)){{i64 _fo6=_lv5_1,_fv6=any_to_add(({i64 _fo8=_lv5_1;p64 _sm=0;i64 _sk=0, _sv=0;if(any_is_sub(_fo8)){p64 _sb=any_to_val(_fo8,p64);_sm=mem_to_get(_sb,p64);if(_sm&&0<len_to_get(_sb,i64))_sk=_sm[(_sm[-2]&GC_SIZE_MASK)/16+0];}if(_sm&&key_raw(_sk)==str_to_any(_s16))_sv=key_is_flt(_sk)?flt_to_any(bits_to_f64(_sm[0])):_sm[0];else{static i64 _lk8[2]={-1,0};_sv=fast_field_get(_fo8,str_to_any(_s16),_lk8);}_sv;}),any_to_dec(1,0));if(any_is_sub(_fo6)){p64 _sb=any_to_val(_fo6,p64);p64 _sm=mem_to_get(_sb,p64);if(_sm&&0<len_to_get(_sb,i64)&&_sm[(_sm[-2]&GC_SIZE_MASK)/16+0]==str_to_any(_s16))_sm[0]=_fv6;else{static i64 _lk6[2]={-1,0};fast_field_set(_fo6,str_to_any(_s16),_fv6,_lk6);}}else{static i64 _lk6[2]={-1,0};fast_field_set(_fo6,str_to_any(_s16),_fv6,_lk6);}}{i64 _fo9=_lv5_1,_fv9=any_to_add(({i64 _fo11=_lv5_1;p64 _sm=0;i64 _sk=0, _sv=0;if(any_is_sub(_fo11)){p64 _sb=any_to_val(_fo11,p64);_sm=mem_to_get(_sb,p64);if(_sm&&1<len_to_get(_sb,i64))_sk=_sm[(_sm[-2]&GC_SIZE_MASK)/16+1];}if(_sm&&key_raw(_sk)==str_to_any(_s17))_sv=key_is_flt(_sk)?flt_to_any(bits_to_f64(_sm[1])):_sm[1];else{static i64 _lk11[2]={-1,0};_sv=fast_field_get(_fo11,str_to_any(_s17),_lk11);}_sv;}),({i64 _fo12=_lv5_1;p64 _sm=0;i64 _sk=0, _sv=0;if(any_is_sub(_fo12)){p64 _sb=any_to_val(_fo12,p64);_sm=mem_to_get(_sb,p64);if(_sm&&0<len_to_get(_sb,i64))_sk=_sm[(_sm[-2]&GC_SIZE_MASK)/16+0];}if(_sm&&key_raw(_sk)==str_to_any(_s16))_sv=key_is_flt(_sk)?flt_to_any(bits_to_f64(_sm[0])):_sm[0];else{static i64 _lk12[2]={-1,0};_sv=fast_field_get(_fo12,str_to_any(_s16),_lk12);}_sv;}));if(any_is_sub(_fo9)){p64 _sb=any_to_val(_fo9,p64);p64 _sm=mem_to_get(_sb,p64);if(_sm&&1<len_to_get(_sb,i64)&&_sm[(_sm[-2]&GC_SIZE_MASK)/16+1]==str_to_any(_s17))_sm[1]=_fv9;else{static i64 _lk9[2]={-1,0};fast_field_set(_fo9,str_to_any(_s17),_fv9,_lk9);}}else{static i64 _lk9[2]={-1,0};fast_field_set(_fo9,str_to_any(_s17),_fv9,_lk9);}}_lv5_0=any_to_add(_lv5_0,any_to_dec(1,0));}}_ld5:;f23[7]=_lv5_0;f22[6]=_lv5_1;}}}}}}{{pax=&f22[6];rax=*pax;i64 _so=rax;p64 _sm=0;i64 _sk=0;if(any_is_sub(_so)){p64 _sb=any_to_val(_so,p64);_sm=mem_to_get(_sb,p64);if(_sm&&1<len_to_get(_sb,i64))_sk=_sm[(_sm[-2]&GC_SIZE_MASK)/16+1];}if(_sm&&key_raw(_sk)==str_to_any(_s17))rax=key_is_flt(_sk)?flt_to_any(bits_to_f64(_sm[1])):_sm[1];else{i64 rbx=_so;p64 pbx=any_to_obj(rbx,1);rax=str_to_any(_s17);static i64 rsi;p64 slt;rax=any_to_key(rax,rbx,&slt,pbx,&rsi,rsi,0);}}return rax;}}}}}}}while(0);
#if defined(__clang__) && !defined(__TINYC__)
return rax;
#else
return ally_tail_finish(rax);
#endif
}static i64 fun11_i(i64,p64,p64);
static i64 fun11(i64 arc,p64 arv,p64 art){if(ally_tail_body()){
#if defined(__clang__) && !defined(__TINYC__)
ally_musttail return fun11_i(arc,arv,art);
#else
return fun11_i(arc,arv,art);
#endif
}return ally_enter(fun11_i,arc,arv,art);}
static i64 fun12_i(i64 arc,p64 arv,p64 art){art=env_to_get(art,p64);i64 rax=0;p64 pax=0;i08 eax=0;do{i64 rsi=0;i64 rdi=1;i64 f24[7]={0};p64 rbp=f24;p64 rsp=rbp+6;{{{p64 agv=arv;{{}}}_ts10:;{{{{{pax=&f24[6];*pax=rax;i64 rbx=rax;p64 pbx=pax;{rax=any_to_dec(0,0);*pbx=rax;}}}{i64 rsi=0;i64 rdi=2;i64 f25[8]={0};p64 rbp=f25;p64 rsp=rbp+6;{{{{i64 rsi=0;i64 rdi=0;p64 rbp=0;{pax=&f25[7];*pax=rax;i64 rbx=rax;p64 pbx=pax;{rax=any_to_dec(0,0);*pbx=rax;}}while(1){{pax=&f25[7];rax=*pax;i64 rbx=rax;p64 pbx=pax;{rax=any_to_dec(5,0);rax=any_to_ltn(rbx,rax);}}i64 zfg=any_to_bit(rax,i64);if(!zfg)break;{i64 rsi=0;i64 rdi=3;i64 f26[9]={0};p64 rbp=f26;p64 rsp=rbp+6;{{{{pax=&f26[8];*pax=rax;i64 rbx=rax;p64 pbx=pax;{rax=str_to_any(_s19);*pbx=rax;}}}{i64 rsi=0;i64 rdi=4;i64 f27[10]={0};p64 rbp=f27;p64 rsp=rbp+6;{{{{i64 rsi=0;i64 rdi=0;p64 rbp=0;{pax=&f27[9];*pax=rax;i64 rbx=rax;p64 pbx=pax;{rax=any_to_dec(0,0);*pbx=rax;}}while(1){{pax=&f27[9];rax=*pax;i64 rbx=rax;p64 pbx=pax;{rax=any_to_dec(2000000,0);rax=any_to_ltn(rbx,rax);}}i64 zfg=any_to_bit(rax,i64);if(!zfg)break;{{{{{pax=&f26[8];rax=*pax;i64 rbx=rax;p64 pbx=pax;{rax=str_to_any(_s16);rax=any_to_add(rbx,rax);*pbx=rax;}}}}}}{pax=&f27[9];rax=*pax;i64 rbx=rax;p64 pbx=pax;{rbx=*pax=any_to_add(rbx,any_to_dec(1,0));}}}}}}}}{{pax=&f24[6];rax=*pax;i64 rbx=rax;p64 pbx=pax;{{i64 rbx=rax;p64 pbx=pax;{pax=&f26[8];rax=*pax;rax=any_to_len(rbx,rax);}}rax=any_to_add(rbx,rax);*pbx=rax;}}}}}}{pax=&f25[7];rax=*pax;i64 rbx=rax;p64 pbx=pax;{rbx=*pax=any_to_add(rbx,any_to_dec(1,0));}}}}}}}}{pax=&f24[6];rax=*pax;return rax;}}}}}}}while(0);
#if defined(__clang__) && !defined(__TINYC__)
return rax;
#else
return ally_tail_finish(rax);
#endif
}static i64 fun12_i(i64,p64,p64);
static i64 fun12(i64 arc,p64 arv,p64 art){if(ally_tail_body()){
#if defined(__clang__) && !defined(__TINYC__)
ally_musttail return fun12_i(arc,arv,art);
#else
return fun12_i(arc,arv,art);
#endif
}return ally_enter(fun12_i,arc,arv,art);}
static i64 fun13_i(i64 arc,p64 arv,p64 art){art=env_to_get(art,p64);i64 rax=0;p64 pax=0;i08 eax=0;do{i64 rsi=0;i64 rdi=1;i64 f28[7]={0};p64 rbp=f28;p64 rsp=rbp+6;{{{p64 agv=arv;{{}}}_ts11:;{{{{{f64 _fv=(0x0p+0);pax=&f28[6];*pax=f64_to_bits(_fv);}}{i64 rsi=0;i64 rdi=2;i64 f29[8]={0};p64 rbp=f29;p64 rsp=rbp+6;{{{{i64 rsi=0;i64 rdi=0;p64 rbp=0;{f64 _fv=(0x1p+0);pax=&f29[7];*pax=f64_to_bits(_fv);}{i64 _vr1=0;_vt1:;{while(1){{f64 _fl=({pax=&f29[7];bits_to_f64(*pax);});f64 _fr=(0x1.6e36p+20);rax=var_to_any(_fl<_fr);}i64 zfg=any_to_bit(rax,i64);if(!zfg)break;{{{{{f64 _fv=sqrt(({pax=&f29[7];bits_to_f64(*pax);}));pax=&f28[6];*pax=f64_to_bits(bits_to_f64(*pax)+_fv);}}}}}{pax=&f29[7];*pax=f64_to_bits(bits_to_f64(*pax)+1.0);}}}goto _vd1;_vg1:;_vr1=(0)?2:0;while(1){if(_vr1&&!--_vr1&&!(0))goto _vt1;{f64 _fl=({pax=&f29[7];bits_to_f64(*pax);});f64 _fr=(0x1.6e36p+20);rax=var_to_any(_fl<_fr);}i64 zfg=any_to_bit(rax,i64);if(!zfg)break;{{{{{f64 _fv=sqrt(({pax=&f29[7];bits_to_f64(*pax);}));pax=&f28[6];*pax=f64_to_bits(bits_to_f64(*pax)+_fv);}}}}}{pax=&f29[7];*pax=f64_to_bits(bits_to_f64(*pax)+1.0);}}_vd1:;}}}}}}{pax=&f28[6];rax=flt_to_any(bits_to_f64(*pax));return rax;}}}}}}}while(0);
#if defined(__clang__) && !defined(__TINYC__)
return rax;
#else
return ally_tail_finish(rax);
#endif
}static i64 fun13_i(i64,p64,p64);
static i64 fun13(i64 arc,p64 arv,p64 art){if(ally_tail_body()){
#if defined(__clang__) && !defined(__TINYC__)
ally_musttail return fun13_i(arc,arv,art);
#else
return fun13_i(arc,arv,art);
#endif
}return ally_enter(fun13_i,arc,arv,art);}
static i64 fun14_i(i64 arc,p64 arv,p64 art){art=env_to_get(art,p64);i64 rax=0;p64 pax=0;i08 eax=0;do{i64 rsi=0;i64 rdi=1;i64 f30[7]={0};p64 rbp=f30;p64 rsp=rbp+6;{{{p64 agv=arv;{{}}}{{{{{pax=&f30[6];*pax=rax;i64 rbx=rax;p64 pbx=pax;{rax=any_to_dec(0,0);*pbx=rax;}}}{i64 rsi=0;i64 rdi=2;i64 f31[8]={0};p64 rbp=f31;p64 rsp=rbp+6;{{{{i64 rsi=0;i64 rdi=0;p64 rbp=0;{pax=&f31[7];*pax=rax;i64 rbx=rax;p64 pbx=pax;{rax=any_to_dec(0,0);*pbx=rax;}}while(1){{pax=&f31[7];rax=*pax;i64 rbx=rax;p64 pbx=pax;{rax=any_to_dec(9,0);rax=any_to_ltn(rbx,rax);}}i64 zfg=any_to_bit(rax,i64);if(!zfg)break;{i64 rsi=0;i64 rdi=3;i64 f32[9]={0};p64 rbp=f32;p64 rsp=rbp+6;{{{{pax=&f32[8];*pax=rax;i64 rbx=rax;p64 pbx=pax;{i64 rsi=0;i64 rdi=0;p64 rsp;p64 rbp=sub_cap_new(rdi,1,&rsp);len_to_set(rbp,rdi);env_to_set(rbp,art);p64 art=rbp;{{}env_to_set(rbp,0);rax=sub_to_any(rbp);}*pbx=rax;}}}{i64 rsi=0;i64 rdi=4;i64 f33[10]={0};p64 rbp=f33;p64 rsp=rbp+6;{{{{i64 rsi=0;i64 rdi=0;p64 rbp=0;{pax=&f33[9];*pax=rax;i64 rbx=rax;p64 pbx=pax;{rax=any_to_dec(0,0);*pbx=rax;}}while(1){{pax=&f33[9];rax=*pax;i64 rbx=rax;p64 pbx=pax;{rax=any_to_dec(80000,0);rax=any_to_ltn(rbx,rax);}}i64 zfg=any_to_bit(rax,i64);if(!zfg)break;{{{{{{pax=&f32[8];rax=*pax;i64 rbx=rax;p64 pbx=pax;{{rax=str_to_any(_s22);i64 rbx=rax;p64 pbx=pax;{pax=&f33[9];rax=*pax;rax=any_to_add(rbx,rax);}}{p64 slt;rax=any_to_idx(rax,rbx,&slt,pbx);pax=slt;}}}i64 rbx=rax;p64 pbx=pax;{pax=&f33[9];rax=*pax;*pbx=rax;}}}}}}{pax=&f33[9];rax=*pax;i64 rbx=rax;p64 pbx=pax;{rbx=*pax=any_to_add(rbx,any_to_dec(1,0));}}}}}}}}{i64 rsi=0;i64 rdi=4;i64 f34[10]={0};p64 rbp=f34;p64 rsp=rbp+6;{{{{i64 rsi=0;i64 rdi=0;p64 rbp=0;{pax=&f34[9];*pax=rax;i64 rbx=rax;p64 pbx=pax;{rax=any_to_dec(0,0);*pbx=rax;}}while(1){{pax=&f34[9];rax=*pax;i64 rbx=rax;p64 pbx=pax;{rax=any_to_dec(80000,0);rax=any_to_ltn(rbx,rax);}}i64 zfg=any_to_bit(rax,i64);if(!zfg)break;{{{{{pax=&f30[6];rax=*pax;i64 rbx=rax;p64 pbx=pax;{{pax=&f32[8];rax=*pax;i64 rbx=rax;p64 pbx=pax;{{rax=str_to_any(_s22);i64 rbx=rax;p64 pbx=pax;{pax=&f34[9];rax=*pax;rax=any_to_add(rbx,rax);}}{p64 slt;rax=any_to_idx(rax,rbx,&slt,0);pax=slt;}}}rax=any_to_add(rbx,rax);*pbx=rax;}}}}}}{pax=&f34[9];rax=*pax;i64 rbx=rax;p64 pbx=pax;{rbx=*pax=any_to_add(rbx,any_to_dec(1,0));}}}}}}}}}}}{pax=&f31[7];rax=*pax;i64 rbx=rax;p64 pbx=pax;{rbx=*pax=any_to_add(rbx,any_to_dec(1,0));}}}}}}}}{pax=&f30[6];rax=*pax;return rax;}}}}}}}while(0);
#if defined(__clang__) && !defined(__TINYC__)
return rax;
#else
return ally_tail_finish(rax);
#endif
}static i64 fun14_i(i64,p64,p64);
static i64 fun14(i64 arc,p64 arv,p64 art){if(ally_tail_body()){
#if defined(__clang__) && !defined(__TINYC__)
ally_musttail return fun14_i(arc,arv,art);
#else
return fun14_i(arc,arv,art);
#endif
}return ally_enter(fun14_i,arc,arv,art);}

#include "runtime-noinline.h"
int main(int argc, char** argv){i64 rax=0;p64 pax=0;i08 eax=0;_argc=argc;_argv=argv;art=(p64)_re;ars=(p64)_rs;ars_end=ars+sizeof(_rs)/sizeof(i64);are=(p64)_re;arv=ars+1030;{i64 rdi=2;p64 rsp;p64 rbp=sub_lit_new(rdi,&rsp);rsp[2]=str_to_any(_s16);rsp[3]=str_to_any(_s17);_ls0=sub_shape_new(rbp);}do{{{{{i64 mod_v=mod_sys();p64 pbx=&mod_v;{p64 mod=any_to_obj(*pbx,1);rax=str_to_any(_s0);static i64 rsi;p64 slt;rax=any_to_key(rax,*pbx,&slt,mod,&rsi,rsi,0);pax=slt;pax=&ars[0];*pax=rax;}}}{{i64 mod_v=mod_performance();p64 pbx=&mod_v;rax=*pbx;pax=&ars[1];*pax=rax;}}{{i64 mod_v=mod_math();p64 pbx=&mod_v;rax=*pbx;pax=&ars[2];*pax=rax;}}{{pax=&ars[3];*pax=rax;i64 rbx=rax;p64 pbx=pax;{{p64 rbp=new_to_get(0,8);blk_kind_set(rbp,KIND_FUN);fun_to_set(rbp,&fun0);len_to_set(rbp,2);env_to_set(rbp,art);rax=fun_to_any(rbp);}*pbx=rax;}}}{{pax=&ars[4];*pax=rax;i64 rbx=rax;p64 pbx=pax;{{p64 rbp=new_to_get(0,8);blk_kind_set(rbp,KIND_FUN);fun_to_set(rbp,&fun1);len_to_set(rbp,1);env_to_set(rbp,art);rax=fun_to_any(rbp);}*pbx=rax;}}}{{pax=&ars[5];*pax=rax;i64 rbx=rax;p64 pbx=pax;{{p64 rbp=new_to_get(0,8);blk_kind_set(rbp,KIND_FUN);fun_to_set(rbp,&fun2);len_to_set(rbp,1);env_to_set(rbp,art);rax=fun_to_any(rbp);}*pbx=rax;}}}{{pax=&ars[3];rax=*pax;i64 rbx=rax;p64 pbx=0;{i64 rsi=0;i64 rdi=2;p64 rbp=0;p64 rsp=arv+6;{{{{rax=str_to_any(_s8);}rsp[0]=rax;}{{{p64 rbp=new_to_get(0,8);blk_kind_set(rbp,KIND_FUN);fun_to_set(rbp,&fun3);len_to_set(rbp,0);env_to_set(rbp,art);rax=fun_to_any(rbp);}}rsp[1]=rax;}}}pbx=any_to_obj(rbx,1);rax=fun0_i(rdi,rsp,pbx);
#if !defined(__clang__) || defined(__TINYC__)
rax=ally_tail_finish(rax);
#endif
}}}{{pax=&ars[3];rax=*pax;i64 rbx=rax;p64 pbx=0;{i64 rsi=0;i64 rdi=2;p64 rbp=0;p64 rsp=arv+6;{{{{rax=str_to_any(_s9);}rsp[0]=rax;}{{{p64 rbp=new_to_get(0,8);blk_kind_set(rbp,KIND_FUN);fun_to_set(rbp,&fun4);len_to_set(rbp,0);env_to_set(rbp,art);rax=fun_to_any(rbp);}}rsp[1]=rax;}}}pbx=any_to_obj(rbx,1);rax=fun0_i(rdi,rsp,pbx);
#if !defined(__clang__) || defined(__TINYC__)
rax=ally_tail_finish(rax);
#endif
}}}{{pax=&ars[3];rax=*pax;i64 rbx=rax;p64 pbx=0;{i64 rsi=0;i64 rdi=2;p64 rbp=0;p64 rsp=arv+6;{{{{rax=str_to_any(_s10);}rsp[0]=rax;}{{{p64 rbp=new_to_get(0,8);blk_kind_set(rbp,KIND_FUN);fun_to_set(rbp,&fun5);len_to_set(rbp,0);env_to_set(rbp,art);rax=fun_to_any(rbp);}}rsp[1]=rax;}}}pbx=any_to_obj(rbx,1);rax=fun0_i(rdi,rsp,pbx);
#if !defined(__clang__) || defined(__TINYC__)
rax=ally_tail_finish(rax);
#endif
}}}{{pax=&ars[3];rax=*pax;i64 rbx=rax;p64 pbx=0;{i64 rsi=0;i64 rdi=2;p64 rbp=0;p64 rsp=arv+6;{{{{rax=str_to_any(_s11);}rsp[0]=rax;}{{{static i64 rbp[4];fun_to_set(rbp,&fun6);len_to_set(rbp,0);env_to_set(rbp,art);rax=fun_to_any(rbp);}}rsp[1]=rax;}}}pbx=any_to_obj(rbx,1);rax=fun0_i(rdi,rsp,pbx);
#if !defined(__clang__) || defined(__TINYC__)
rax=ally_tail_finish(rax);
#endif
}}}{{pax=&ars[3];rax=*pax;i64 rbx=rax;p64 pbx=0;{i64 rsi=0;i64 rdi=2;p64 rbp=0;p64 rsp=arv+6;{{{{rax=str_to_any(_s12);}rsp[0]=rax;}{{{static i64 rbp[4];fun_to_set(rbp,&fun7);len_to_set(rbp,0);env_to_set(rbp,art);rax=fun_to_any(rbp);}}rsp[1]=rax;}}}pbx=any_to_obj(rbx,1);rax=fun0_i(rdi,rsp,pbx);
#if !defined(__clang__) || defined(__TINYC__)
rax=ally_tail_finish(rax);
#endif
}}}{{pax=&ars[3];rax=*pax;i64 rbx=rax;p64 pbx=0;{i64 rsi=0;i64 rdi=2;p64 rbp=0;p64 rsp=arv+6;{{{{rax=str_to_any(_s13);}rsp[0]=rax;}{{{p64 rbp=new_to_get(0,8);blk_kind_set(rbp,KIND_FUN);fun_to_set(rbp,&fun8);len_to_set(rbp,0);env_to_set(rbp,art);rax=fun_to_any(rbp);}}rsp[1]=rax;}}}pbx=any_to_obj(rbx,1);rax=fun0_i(rdi,rsp,pbx);
#if !defined(__clang__) || defined(__TINYC__)
rax=ally_tail_finish(rax);
#endif
}}}{{pax=&ars[3];rax=*pax;i64 rbx=rax;p64 pbx=0;{i64 rsi=0;i64 rdi=2;p64 rbp=0;p64 rsp=arv+6;{{{{rax=str_to_any(_s14);}rsp[0]=rax;}{{{p64 rbp=new_to_get(0,8);blk_kind_set(rbp,KIND_FUN);fun_to_set(rbp,&fun10);len_to_set(rbp,0);env_to_set(rbp,art);rax=fun_to_any(rbp);}}rsp[1]=rax;}}}pbx=any_to_obj(rbx,1);rax=fun0_i(rdi,rsp,pbx);
#if !defined(__clang__) || defined(__TINYC__)
rax=ally_tail_finish(rax);
#endif
}}}{{pax=&ars[3];rax=*pax;i64 rbx=rax;p64 pbx=0;{i64 rsi=0;i64 rdi=2;p64 rbp=0;p64 rsp=arv+6;{{{{rax=str_to_any(_s15);}rsp[0]=rax;}{{{p64 rbp=new_to_get(0,8);blk_kind_set(rbp,KIND_FUN);fun_to_set(rbp,&fun11);len_to_set(rbp,0);env_to_set(rbp,art);rax=fun_to_any(rbp);}}rsp[1]=rax;}}}pbx=any_to_obj(rbx,1);rax=fun0_i(rdi,rsp,pbx);
#if !defined(__clang__) || defined(__TINYC__)
rax=ally_tail_finish(rax);
#endif
}}}{{pax=&ars[3];rax=*pax;i64 rbx=rax;p64 pbx=0;{i64 rsi=0;i64 rdi=2;p64 rbp=0;p64 rsp=arv+6;{{{{rax=str_to_any(_s18);}rsp[0]=rax;}{{{p64 rbp=new_to_get(0,8);blk_kind_set(rbp,KIND_FUN);fun_to_set(rbp,&fun12);len_to_set(rbp,0);env_to_set(rbp,art);rax=fun_to_any(rbp);}}rsp[1]=rax;}}}pbx=any_to_obj(rbx,1);rax=fun0_i(rdi,rsp,pbx);
#if !defined(__clang__) || defined(__TINYC__)
rax=ally_tail_finish(rax);
#endif
}}}{{pax=&ars[3];rax=*pax;i64 rbx=rax;p64 pbx=0;{i64 rsi=0;i64 rdi=2;p64 rbp=0;p64 rsp=arv+6;{{{{rax=str_to_any(_s20);}rsp[0]=rax;}{{{p64 rbp=new_to_get(0,8);blk_kind_set(rbp,KIND_FUN);fun_to_set(rbp,&fun13);len_to_set(rbp,0);env_to_set(rbp,art);rax=fun_to_any(rbp);}}rsp[1]=rax;}}}pbx=any_to_obj(rbx,1);rax=fun0_i(rdi,rsp,pbx);
#if !defined(__clang__) || defined(__TINYC__)
rax=ally_tail_finish(rax);
#endif
}}}{{pax=&ars[3];rax=*pax;i64 rbx=rax;p64 pbx=0;{i64 rsi=0;i64 rdi=2;p64 rbp=0;p64 rsp=arv+6;{{{{rax=str_to_any(_s21);}rsp[0]=rax;}{{{p64 rbp=new_to_get(0,8);blk_kind_set(rbp,KIND_FUN);fun_to_set(rbp,&fun14);len_to_set(rbp,0);env_to_set(rbp,art);rax=fun_to_any(rbp);}}rsp[1]=rax;}}}pbx=any_to_obj(rbx,1);rax=fun0_i(rdi,rsp,pbx);
#if !defined(__clang__) || defined(__TINYC__)
rax=ally_tail_finish(rax);
#endif
}}}}}}while(0);ally_loop_drain();return 0;}