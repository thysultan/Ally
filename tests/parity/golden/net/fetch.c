#include "runtime.h"
static i64 _re[1];
static i64 _rs[8388608];
static unsigned char _c0[]={99,111,110,115,111,108,101,0};static i64 _s0[4]={0,(i64)_c0,(i64)(sizeof(_c0)-1),(i64)&fun_of_str};
static unsigned char _c1[]={102,101,116,99,104,0};static i64 _s1[4]={0,(i64)_c1,(i64)(sizeof(_c1)-1),(i64)&fun_of_str};
static unsigned char _c2[]={112,97,114,115,101,0};static i64 _s2[4]={0,(i64)_c2,(i64)(sizeof(_c2)-1),(i64)&fun_of_str};
static unsigned char _c3[]={112,114,105,110,116,0};static i64 _s3[4]={0,(i64)_c3,(i64)(sizeof(_c3)-1),(i64)&fun_of_str};
static unsigned char _c4[]={115,116,97,114,116,0};static i64 _s4[4]={0,(i64)_c4,(i64)(sizeof(_c4)-1),(i64)&fun_of_str};
static unsigned char _c5[]={102,105,108,101,58,47,47,47,116,109,112,47,108,111,99,97,108,46,97,108,108,121,0};static i64 _s5[4]={0,(i64)_c5,(i64)(sizeof(_c5)-1),(i64)&fun_of_str};
static unsigned char _c6[]={99,97,116,99,104,0};static i64 _s6[4]={0,(i64)_c6,(i64)(sizeof(_c6)-1),(i64)&fun_of_str};
static unsigned char _c7[]={99,97,117,103,104,116,0};static i64 _s7[4]={0,(i64)_c7,(i64)(sizeof(_c7)-1),(i64)&fun_of_str};
static unsigned char _c8[]={104,116,116,112,58,47,47,49,50,55,46,48,46,48,46,49,58,49,56,55,56,48,47,100,97,116,97,46,106,115,111,110,0};static i64 _s8[4]={0,(i64)_c8,(i64)(sizeof(_c8)-1),(i64)&fun_of_str};
static unsigned char _c9[]={116,104,101,110,0};static i64 _s9[4]={0,(i64)_c9,(i64)(sizeof(_c9)-1),(i64)&fun_of_str};
static unsigned char _c10[]={111,107,0};static i64 _s10[4]={0,(i64)_c10,(i64)(sizeof(_c10)-1),(i64)&fun_of_str};
static unsigned char _c11[]={115,116,97,116,117,115,0};static i64 _s11[4]={0,(i64)_c11,(i64)(sizeof(_c11)-1),(i64)&fun_of_str};
static unsigned char _c12[]={98,111,100,121,0};static i64 _s12[4]={0,(i64)_c12,(i64)(sizeof(_c12)-1),(i64)&fun_of_str};
static unsigned char _c13[]={110,0};static i64 _s13[4]={0,(i64)_c13,(i64)(sizeof(_c13)-1),(i64)&fun_of_str};
static unsigned char _c14[]={104,101,97,100,101,114,115,0};static i64 _s14[4]={0,(i64)_c14,(i64)(sizeof(_c14)-1),(i64)&fun_of_str};
static unsigned char _c15[]={99,111,110,116,101,110,116,45,116,121,112,101,0};static i64 _s15[4]={0,(i64)_c15,(i64)(sizeof(_c15)-1),(i64)&fun_of_str};
static unsigned char _c16[]={104,116,116,112,58,47,47,49,50,55,46,48,46,48,46,49,58,49,56,55,56,48,47,109,105,115,115,105,110,103,46,97,108,108,121,0};static i64 _s16[4]={0,(i64)_c16,(i64)(sizeof(_c16)-1),(i64)&fun_of_str};
static unsigned char _c17[]={104,116,116,112,58,47,47,49,50,55,46,48,46,48,46,49,58,49,56,55,56,48,47,101,99,104,111,0};static i64 _s17[4]={0,(i64)_c17,(i64)(sizeof(_c17)-1),(i64)&fun_of_str};
static unsigned char _c18[]={109,101,116,104,111,100,0};static i64 _s18[4]={0,(i64)_c18,(i64)(sizeof(_c18)-1),(i64)&fun_of_str};
static unsigned char _c19[]={80,79,83,84,0};static i64 _s19[4]={0,(i64)_c19,(i64)(sizeof(_c19)-1),(i64)&fun_of_str};
static unsigned char _c20[]={104,105,0};static i64 _s20[4]={0,(i64)_c20,(i64)(sizeof(_c20)-1),(i64)&fun_of_str};
static unsigned char _c21[]={65,99,99,101,112,116,0};static i64 _s21[4]={0,(i64)_c21,(i64)(sizeof(_c21)-1),(i64)&fun_of_str};
static unsigned char _c22[]={116,101,120,116,47,112,108,97,105,110,0};static i64 _s22[4]={0,(i64)_c22,(i64)(sizeof(_c22)-1),(i64)&fun_of_str};
static unsigned char _c23[]={104,116,116,112,115,58,47,47,49,50,55,46,48,46,48,46,49,58,49,56,55,56,49,47,100,97,116,97,46,106,115,111,110,0};static i64 _s23[4]={0,(i64)_c23,(i64)(sizeof(_c23)-1),(i64)&fun_of_str};
static unsigned char _c24[]={97,102,116,101,114,0};static i64 _s24[4]={0,(i64)_c24,(i64)(sizeof(_c24)-1),(i64)&fun_of_str};
static i64 _st0[16] __attribute__((section("__DATA,__allyst"), aligned(16)));
static i64 fun0(i64,p64,p64);static i64 fun0_i(i64,p64,p64);static i64 fun1(i64,p64,p64);static i64 fun1_i(i64,p64,p64);static i64 fun2(i64,p64,p64);static i64 fun2_i(i64,p64,p64);static i64 fun3(i64,p64,p64);static i64 fun3_i(i64,p64,p64);static i64 fun4(i64,p64,p64);static i64 fun4_i(i64,p64,p64);static i64 fun5(i64,p64,p64);static i64 fun5_i(i64,p64,p64);static i64 fun6(i64,p64,p64);static i64 fun6_i(i64,p64,p64);static i64 fun7(i64,p64,p64);static i64 fun7_i(i64,p64,p64);static i64 _ls0;static i64 _ls1;static i64 fun0_i(i64 arc,p64 arv,p64 art){art=env_to_get(art,p64);i64 rax=0;p64 pax=0;i08 eax=0;do{{{{p64 agv=arv;{{{rax=0<arc?agv[0]:null;pax=&arv[0];*pax=rax;}}}}_ts1:;{{{{{pax=&ars[0];rax=*pax;i64 _br=rax;static i64 _bf2;i64 rbx;p64 pbx=0;if(_bf2)rbx=_bf2;else{rbx=_br;pbx=any_to_obj(rbx,1);rax=str_to_any(_s3);static i64 rsi;p64 slt;rax=any_to_key(rax,rbx,&slt,pbx,&rsi,rsi,0);pax=slt;_bf2=rax;rbx=rax;}{i64 _sv2=call_recv_get();call_recv_set(_br);i64 rsi=0;i64 rdi=1;p64 rbp=0;p64 rsp=arv+1;{{{{rax=str_to_any(_s7);}rsp[0]=rax;}}}pbx=any_to_obj(rbx,1);rax=fun_to_get(pbx,x64)(rdi,rsp,pbx);call_recv_set(_sv2);}}}}}}}}}while(0);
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
static i64 fun1_i(i64 arc,p64 arv,p64 art){art=env_to_get(art,p64);i64 rax=0;p64 pax=0;i08 eax=0;do{{{{p64 agv=arv;{{{rax=0<arc?agv[0]:null;pax=&arv[0];*pax=rax;}}}}_ts2:;{{{{{pax=&ars[0];rax=*pax;i64 _br=rax;static i64 _bf4;i64 rbx;p64 pbx=0;if(_bf4)rbx=_bf4;else{rbx=_br;pbx=any_to_obj(rbx,1);rax=str_to_any(_s3);static i64 rsi;p64 slt;rax=any_to_key(rax,rbx,&slt,pbx,&rsi,rsi,0);pax=slt;_bf4=rax;rbx=rax;}{i64 _sv4=call_recv_get();call_recv_set(_br);i64 rsi=0;i64 rdi=1;p64 rbp=0;p64 rsp=arv+1;{{{{rax=str_to_any(_s7);}rsp[0]=rax;}}}pbx=any_to_obj(rbx,1);rax=fun_to_get(pbx,x64)(rdi,rsp,pbx);call_recv_set(_sv4);}}}}}}}}}while(0);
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
static i64 fun2_i(i64 arc,p64 arv,p64 art){art=env_to_get(art,p64);i64 rax=0;p64 pax=0;i08 eax=0;do{{{{p64 agv=arv;{{{rax=0<arc?agv[0]:null;pax=&arv[0];*pax=rax;}}}}_ts3:;{{{{{pax=&ars[0];rax=*pax;i64 _br=rax;static i64 _bf11;i64 rbx;p64 pbx=0;if(_bf11)rbx=_bf11;else{rbx=_br;pbx=any_to_obj(rbx,1);rax=str_to_any(_s3);static i64 rsi;p64 slt;rax=any_to_key(rax,rbx,&slt,pbx,&rsi,rsi,0);pax=slt;_bf11=rax;rbx=rax;}{i64 _sv11=call_recv_get();call_recv_set(_br);i64 rsi=0;i64 rdi=3;p64 rbp=0;p64 rsp=arv+1;{{{{{pax=&arv[0];rax=*pax;i64 rbx=rax;p64 pbx=pax;{rax=str_to_any(_s10);pbx=any_to_obj(rbx,1);static i64 rsi;p64 slt;rax=any_to_key(rax,rbx,&slt,pbx,&rsi,rsi,0);pax=slt;}}}rsp[0]=rax;}{{{pax=&arv[0];rax=*pax;i64 rbx=rax;p64 pbx=pax;{rax=str_to_any(_s11);pbx=any_to_obj(rbx,1);static i64 rsi;p64 slt;rax=any_to_key(rax,rbx,&slt,pbx,&rsi,rsi,0);pax=slt;}}}rsp[1]=rax;}{{{{pax=&ars[2];rax=*pax;i64 rbx=rax;p64 pbx=pax;{i64 rsi=0;i64 rdi=1;p64 rbp=0;p64 rsp=arv+4;{{{{{pax=&arv[0];rax=*pax;i64 rbx=rax;p64 pbx=pax;{rax=str_to_any(_s12);pbx=any_to_obj(rbx,1);static i64 rsi;p64 slt;rax=any_to_key(rax,rbx,&slt,pbx,&rsi,rsi,0);pax=slt;}}}rsp[0]=rax;}}}pbx=any_to_obj(rbx,1);rax=fun_to_get(pbx,x64)(rdi,rsp,pbx);}}i64 rbx=rax;p64 pbx=pax;{rax=str_to_any(_s13);pbx=any_to_obj(rbx,1);static i64 rsi;p64 slt;rax=any_to_key(rax,rbx,&slt,pbx,&rsi,rsi,0);pax=slt;}}}rsp[2]=rax;}}}pbx=any_to_obj(rbx,1);rax=fun_to_get(pbx,x64)(rdi,rsp,pbx);call_recv_set(_sv11);}}}{{pax=&ars[0];rax=*pax;i64 _br=rax;static i64 _bf12;i64 rbx;p64 pbx=0;if(_bf12)rbx=_bf12;else{rbx=_br;pbx=any_to_obj(rbx,1);rax=str_to_any(_s3);static i64 rsi;p64 slt;rax=any_to_key(rax,rbx,&slt,pbx,&rsi,rsi,0);pax=slt;_bf12=rax;rbx=rax;}{i64 _sv12=call_recv_get();call_recv_set(_br);i64 rsi=0;i64 rdi=1;p64 rbp=0;p64 rsp=arv+1;{{{{{{pax=&arv[0];rax=*pax;i64 rbx=rax;p64 pbx=pax;{rax=str_to_any(_s14);pbx=any_to_obj(rbx,1);static i64 rsi;p64 slt;rax=any_to_key(rax,rbx,&slt,pbx,&rsi,rsi,0);pax=slt;}}i64 rbx=rax;p64 pbx=pax;{rax=str_to_any(_s15);{p64 slt;rax=any_to_idx(rax,rbx,&slt,0);pax=slt;}}}}rsp[0]=rax;}}}pbx=any_to_obj(rbx,1);rax=fun_to_get(pbx,x64)(rdi,rsp,pbx);call_recv_set(_sv12);}}}{{pax=&ars[1];rax=*pax;i64 rbx=rax;p64 pbx=pax;{i64 rsi=0;i64 rdi=1;p64 rbp=0;p64 rsp=arv+1;{{{{rax=str_to_any(_s16);}rsp[0]=rax;}}}pbx=any_to_obj(rbx,1);rax=fun_to_get(pbx,x64)(rdi,rsp,pbx);}}return rax;}}}}}}}while(0);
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
static i64 fun3_i(i64 arc,p64 arv,p64 art){art=env_to_get(art,p64);i64 rax=0;p64 pax=0;i08 eax=0;do{{{{p64 agv=arv;{{{rax=0<arc?agv[0]:null;pax=&arv[0];*pax=rax;}}}}{{{{{pax=&ars[0];rax=*pax;i64 _br=rax;static i64 _bf13;i64 rbx;p64 pbx=0;if(_bf13)rbx=_bf13;else{rbx=_br;pbx=any_to_obj(rbx,1);rax=str_to_any(_s3);static i64 rsi;p64 slt;rax=any_to_key(rax,rbx,&slt,pbx,&rsi,rsi,0);pax=slt;_bf13=rax;rbx=rax;}{i64 _sv13=call_recv_get();call_recv_set(_br);i64 rsi=0;i64 rdi=2;p64 rbp=0;p64 rsp=arv+1;{{{{{pax=&arv[0];rax=*pax;i64 rbx=rax;p64 pbx=pax;{rax=str_to_any(_s10);pbx=any_to_obj(rbx,1);static i64 rsi;p64 slt;rax=any_to_key(rax,rbx,&slt,pbx,&rsi,rsi,0);pax=slt;}}}rsp[0]=rax;}{{{pax=&arv[0];rax=*pax;i64 rbx=rax;p64 pbx=pax;{rax=str_to_any(_s11);pbx=any_to_obj(rbx,1);static i64 rsi;p64 slt;rax=any_to_key(rax,rbx,&slt,pbx,&rsi,rsi,0);pax=slt;}}}rsp[1]=rax;}}}pbx=any_to_obj(rbx,1);rax=fun_to_get(pbx,x64)(rdi,rsp,pbx);call_recv_set(_sv13);}}}{{pax=&ars[1];rax=*pax;i64 rbx=rax;p64 pbx=pax;{i64 rsi=0;i64 rdi=2;p64 rbp=0;p64 rsp=arv+1;{{{{rax=str_to_any(_s17);}rsp[0]=rax;}{{i64 rsi=0;i64 rdi=3;p64 rbp=_st0+2;p64 rsp=rbp+6;len_to_set(rbp,rdi);env_to_set(rbp,art);p64 art=rbp;{{{{pax=&rsp[0];*pax=rax;rax=str_to_any(_s18);pax[3]=rax;i64 rbx=rax;p64 pbx=pax;{rax=str_to_any(_s19);*pbx=rax;}}}{{pax=&rsp[1];*pax=rax;rax=str_to_any(_s12);pax[3]=rax;i64 rbx=rax;p64 pbx=pax;{rax=str_to_any(_s20);*pbx=rax;}}}{{pax=&rsp[2];*pax=rax;rax=str_to_any(_s14);pax[3]=rax;i64 rbx=rax;p64 pbx=pax;{i64 rsi=0;i64 rdi=1;p64 rsp;p64 rbp=sub_lit_new(rdi,&rsp);env_to_set(rbp,art);p64 art=rbp;{{{{pax=&rsp[0];*pax=rax;rax=str_to_any(_s21);pax[2]=rax;i64 rbx=rax;p64 pbx=pax;{rax=str_to_any(_s22);*pbx=rax;}}}}env_to_set(rbp,0);rbp[0]=_ls0;rax=sub_to_any(rbp);}*pbx=rax;}}}}env_to_set(rbp,0);rbp[0]=_ls1;rax=sub_to_any(rbp);}}rsp[1]=rax;}}}pbx=any_to_obj(rbx,1);rax=fun_to_get(pbx,x64)(rdi,rsp,pbx);}}return rax;}}}}}}}while(0);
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
static i64 fun4_i(i64 arc,p64 arv,p64 art){art=env_to_get(art,p64);i64 rax=0;p64 pax=0;i08 eax=0;do{{{{p64 agv=arv;{{{rax=0<arc?agv[0]:null;pax=&arv[0];*pax=rax;}}}}_ts4:;{{{{{pax=&ars[0];rax=*pax;i64 _br=rax;static i64 _bf14;i64 rbx;p64 pbx=0;if(_bf14)rbx=_bf14;else{rbx=_br;pbx=any_to_obj(rbx,1);rax=str_to_any(_s3);static i64 rsi;p64 slt;rax=any_to_key(rax,rbx,&slt,pbx,&rsi,rsi,0);pax=slt;_bf14=rax;rbx=rax;}{i64 _sv14=call_recv_get();call_recv_set(_br);i64 rsi=0;i64 rdi=2;p64 rbp=0;p64 rsp=arv+1;{{{{{pax=&arv[0];rax=*pax;i64 rbx=rax;p64 pbx=pax;{rax=str_to_any(_s10);pbx=any_to_obj(rbx,1);static i64 rsi;p64 slt;rax=any_to_key(rax,rbx,&slt,pbx,&rsi,rsi,0);pax=slt;}}}rsp[0]=rax;}{{{pax=&arv[0];rax=*pax;i64 rbx=rax;p64 pbx=pax;{rax=str_to_any(_s12);pbx=any_to_obj(rbx,1);static i64 rsi;p64 slt;rax=any_to_key(rax,rbx,&slt,pbx,&rsi,rsi,0);pax=slt;}}}rsp[1]=rax;}}}pbx=any_to_obj(rbx,1);rax=fun_to_get(pbx,x64)(rdi,rsp,pbx);call_recv_set(_sv14);}}}{{pax=&ars[1];rax=*pax;i64 rbx=rax;p64 pbx=pax;{i64 rsi=0;i64 rdi=1;p64 rbp=0;p64 rsp=arv+1;{{{{rax=str_to_any(_s23);}rsp[0]=rax;}}}pbx=any_to_obj(rbx,1);rax=fun_to_get(pbx,x64)(rdi,rsp,pbx);}}return rax;}}}}}}}while(0);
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
static i64 fun5_i(i64 arc,p64 arv,p64 art){art=env_to_get(art,p64);i64 rax=0;p64 pax=0;i08 eax=0;do{{{{p64 agv=arv;{{{rax=0<arc?agv[0]:null;pax=&arv[0];*pax=rax;}}}}_ts5:;{{{{{pax=&ars[0];rax=*pax;i64 _br=rax;static i64 _bf15;i64 rbx;p64 pbx=0;if(_bf15)rbx=_bf15;else{rbx=_br;pbx=any_to_obj(rbx,1);rax=str_to_any(_s3);static i64 rsi;p64 slt;rax=any_to_key(rax,rbx,&slt,pbx,&rsi,rsi,0);pax=slt;_bf15=rax;rbx=rax;}{i64 _sv15=call_recv_get();call_recv_set(_br);i64 rsi=0;i64 rdi=2;p64 rbp=0;p64 rsp=arv+1;{{{{{pax=&arv[0];rax=*pax;i64 rbx=rax;p64 pbx=pax;{rax=str_to_any(_s10);pbx=any_to_obj(rbx,1);static i64 rsi;p64 slt;rax=any_to_key(rax,rbx,&slt,pbx,&rsi,rsi,0);pax=slt;}}}rsp[0]=rax;}{{{{pax=&ars[2];rax=*pax;i64 rbx=rax;p64 pbx=pax;{i64 rsi=0;i64 rdi=1;p64 rbp=0;p64 rsp=arv+3;{{{{{pax=&arv[0];rax=*pax;i64 rbx=rax;p64 pbx=pax;{rax=str_to_any(_s12);pbx=any_to_obj(rbx,1);static i64 rsi;p64 slt;rax=any_to_key(rax,rbx,&slt,pbx,&rsi,rsi,0);pax=slt;}}}rsp[0]=rax;}}}pbx=any_to_obj(rbx,1);rax=fun_to_get(pbx,x64)(rdi,rsp,pbx);}}i64 rbx=rax;p64 pbx=pax;{rax=str_to_any(_s13);pbx=any_to_obj(rbx,1);static i64 rsi;p64 slt;rax=any_to_key(rax,rbx,&slt,pbx,&rsi,rsi,0);pax=slt;}}}rsp[1]=rax;}}}pbx=any_to_obj(rbx,1);rax=fun_to_get(pbx,x64)(rdi,rsp,pbx);call_recv_set(_sv15);}}}{{pax=&ars[3];rax=*pax;i64 _br=rax;static i64 _bf16;i64 rbx;p64 pbx=0;if(_bf16)rbx=_bf16;else{rbx=_br;pbx=any_to_obj(rbx,1);rax=str_to_any(_s1);static i64 rsi;p64 slt;rax=any_to_key(rax,rbx,&slt,pbx,&rsi,rsi,0);pax=slt;_bf16=rax;rbx=rax;}{i64 _sv16=call_recv_get();call_recv_set(_br);i64 rsi=0;i64 rdi=1;p64 rbp=0;p64 rsp=arv+1;{{{{rax=str_to_any(_s8);}rsp[0]=rax;}}}pbx=any_to_obj(rbx,1);rax=fun_to_get(pbx,x64)(rdi,rsp,pbx);call_recv_set(_sv16);}}return rax;}}}}}}}while(0);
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
static i64 fun6_i(i64 arc,p64 arv,p64 art){art=env_to_get(art,p64);i64 rax=0;p64 pax=0;i08 eax=0;do{{{{p64 agv=arv;{{{rax=0<arc?agv[0]:null;pax=&arv[0];*pax=rax;}}}}_ts6:;{{{{{pax=&arv[0];rax=*pax;i64 rbx=rax;p64 pbx=pax;{rax=str_to_any(_s11);pbx=any_to_obj(rbx,1);static i64 rsi;p64 slt;rax=any_to_key(rax,rbx,&slt,pbx,&rsi,rsi,0);pax=slt;}}return rax;}}}}}}}while(0);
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
static i64 fun7_i(i64 arc,p64 arv,p64 art){art=env_to_get(art,p64);i64 rax=0;p64 pax=0;i08 eax=0;do{{{{p64 agv=arv;{{{rax=0<arc?agv[0]:null;pax=&arv[0];*pax=rax;}}}}_ts7:;{{{{{pax=&ars[0];rax=*pax;i64 _br=rax;static i64 _bf17;i64 rbx;p64 pbx=0;if(_bf17)rbx=_bf17;else{rbx=_br;pbx=any_to_obj(rbx,1);rax=str_to_any(_s3);static i64 rsi;p64 slt;rax=any_to_key(rax,rbx,&slt,pbx,&rsi,rsi,0);pax=slt;_bf17=rax;rbx=rax;}{i64 _sv17=call_recv_get();call_recv_set(_br);i64 rsi=0;i64 rdi=1;p64 rbp=0;p64 rsp=arv+1;{{{{pax=&arv[0];rax=*pax;}rsp[0]=rax;}}}pbx=any_to_obj(rbx,1);rax=fun_to_get(pbx,x64)(rdi,rsp,pbx);call_recv_set(_sv17);}}}}}}}}}while(0);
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

#include "runtime-noinline.h"
int main(int argc, char** argv){i64 rax=0;p64 pax=0;i08 eax=0;_argc=argc;_argv=argv;art=(p64)_re;ars=(p64)_rs;ars_end=ars+sizeof(_rs)/sizeof(i64);are=(p64)_re;arv=ars+1028;{i64 rdi=1;p64 rsp;p64 rbp=sub_lit_new(rdi,&rsp);rsp[2]=str_to_any(_s21);_ls0=sub_shape_new(rbp);}{i64 rdi=3;p64 rsp;p64 rbp=sub_lit_new(rdi,&rsp);rsp[3]=str_to_any(_s18);rsp[4]=str_to_any(_s12);rsp[5]=str_to_any(_s14);_ls1=sub_shape_new(rbp);}sub_static_obj(_st0,3);do{{{{{i64 mod_v=mod_sys();p64 pbx=&mod_v;{p64 mod=any_to_obj(*pbx,1);rax=str_to_any(_s0);static i64 rsi;p64 slt;rax=any_to_key(rax,*pbx,&slt,mod,&rsi,rsi,0);pax=slt;pax=&ars[0];*pax=rax;}}}{{i64 mod_v=mod_net();p64 pbx=&mod_v;{p64 mod=any_to_obj(*pbx,1);rax=str_to_any(_s1);static i64 rsi;p64 slt;rax=any_to_key(rax,*pbx,&slt,mod,&rsi,rsi,0);pax=slt;pax=&ars[1];*pax=rax;}{p64 mod=any_to_obj(*pbx,1);rax=str_to_any(_s2);static i64 rsi;p64 slt;rax=any_to_key(rax,*pbx,&slt,mod,&rsi,rsi,0);pax=slt;pax=&ars[2];*pax=rax;}}}{{i64 mod_v=mod_net();p64 pbx=&mod_v;rax=*pbx;pax=&ars[3];*pax=rax;}}{{pax=&ars[0];rax=*pax;i64 _br=rax;static i64 _bf0;i64 rbx;p64 pbx=0;if(_bf0)rbx=_bf0;else{rbx=_br;pbx=any_to_obj(rbx,1);rax=str_to_any(_s3);static i64 rsi;p64 slt;rax=any_to_key(rax,rbx,&slt,pbx,&rsi,rsi,0);pax=slt;_bf0=rax;rbx=rax;}{i64 _sv0=call_recv_get();call_recv_set(_br);i64 rsi=0;i64 rdi=1;p64 rbp=0;p64 rsp=arv+4;{{{{rax=str_to_any(_s4);}rsp[0]=rax;}}}pbx=any_to_obj(rbx,1);rax=fun_to_get(pbx,x64)(rdi,rsp,pbx);call_recv_set(_sv0);}}}{{{pax=&ars[1];rax=*pax;i64 rbx=rax;p64 pbx=pax;{i64 rsi=0;i64 rdi=1;p64 rbp=0;p64 rsp=arv+4;{{{{rax=str_to_any(_s5);}rsp[0]=rax;}}}pbx=any_to_obj(rbx,1);rax=fun_to_get(pbx,x64)(rdi,rsp,pbx);}}i64 _br=rax;static i64 _bf1;static i64 _bp1=-1;i64 rbx;p64 pbx=0;if(call_kept(_br,_bf1,_bp1))rbx=_bf1;else{rbx=_br;pbx=any_to_obj(rbx,1);rax=str_to_any(_s6);static i64 rsi;p64 slt;rax=any_to_key(rax,rbx,&slt,pbx,&rsi,rsi,0);pax=slt;rbx=call_keep(rax,slt,_br,&_bf1,&_bp1);}{i64 _sv1=call_recv_get();call_recv_set(_br);i64 rsi=0;i64 rdi=1;p64 rbp=0;p64 rsp=arv+4;{{{{{static i64 rbp[4];fun_to_set(rbp,&fun0);len_to_set(rbp,1);env_to_set(rbp,art);rax=fun_to_any(rbp);}}rsp[0]=rax;}}}pbx=any_to_obj(rbx,1);rax=fun_to_get(pbx,x64)(rdi,rsp,pbx);call_recv_set(_sv1);}}}{{{pax=&ars[1];rax=*pax;i64 rbx=rax;p64 pbx=pax;{i64 rsi=0;i64 rdi=1;p64 rbp=0;p64 rsp=arv+4;{{{{rax=any_to_dec(1,0);}rsp[0]=rax;}}}pbx=any_to_obj(rbx,1);rax=fun_to_get(pbx,x64)(rdi,rsp,pbx);}}i64 _br=rax;static i64 _bf3;static i64 _bp3=-1;i64 rbx;p64 pbx=0;if(call_kept(_br,_bf3,_bp3))rbx=_bf3;else{rbx=_br;pbx=any_to_obj(rbx,1);rax=str_to_any(_s6);static i64 rsi;p64 slt;rax=any_to_key(rax,rbx,&slt,pbx,&rsi,rsi,0);pax=slt;rbx=call_keep(rax,slt,_br,&_bf3,&_bp3);}{i64 _sv3=call_recv_get();call_recv_set(_br);i64 rsi=0;i64 rdi=1;p64 rbp=0;p64 rsp=arv+4;{{{{{static i64 rbp[4];fun_to_set(rbp,&fun1);len_to_set(rbp,1);env_to_set(rbp,art);rax=fun_to_any(rbp);}}rsp[0]=rax;}}}pbx=any_to_obj(rbx,1);rax=fun_to_get(pbx,x64)(rdi,rsp,pbx);call_recv_set(_sv3);}}}{{{{{{{{pax=&ars[1];rax=*pax;i64 rbx=rax;p64 pbx=pax;{i64 rsi=0;i64 rdi=1;p64 rbp=0;p64 rsp=arv+4;{{{{rax=str_to_any(_s8);}rsp[0]=rax;}}}pbx=any_to_obj(rbx,1);rax=fun_to_get(pbx,x64)(rdi,rsp,pbx);}}i64 _br=rax;static i64 _bf10;static i64 _bp10=-1;i64 rbx;p64 pbx=0;if(call_kept(_br,_bf10,_bp10))rbx=_bf10;else{rbx=_br;pbx=any_to_obj(rbx,1);rax=str_to_any(_s9);static i64 rsi;p64 slt;rax=any_to_key(rax,rbx,&slt,pbx,&rsi,rsi,0);pax=slt;rbx=call_keep(rax,slt,_br,&_bf10,&_bp10);}{i64 _sv10=call_recv_get();call_recv_set(_br);i64 rsi=0;i64 rdi=1;p64 rbp=0;p64 rsp=arv+4;{{{{{static i64 rbp[4];fun_to_set(rbp,&fun2);len_to_set(rbp,1);env_to_set(rbp,art);rax=fun_to_any(rbp);}}rsp[0]=rax;}}}pbx=any_to_obj(rbx,1);rax=fun_to_get(pbx,x64)(rdi,rsp,pbx);call_recv_set(_sv10);}}i64 _br=rax;static i64 _bf9;static i64 _bp9=-1;i64 rbx;p64 pbx=0;if(call_kept(_br,_bf9,_bp9))rbx=_bf9;else{rbx=_br;pbx=any_to_obj(rbx,1);rax=str_to_any(_s9);static i64 rsi;p64 slt;rax=any_to_key(rax,rbx,&slt,pbx,&rsi,rsi,0);pax=slt;rbx=call_keep(rax,slt,_br,&_bf9,&_bp9);}{i64 _sv9=call_recv_get();call_recv_set(_br);i64 rsi=0;i64 rdi=1;p64 rbp=0;p64 rsp=arv+4;{{{{{static i64 rbp[4];fun_to_set(rbp,&fun3);len_to_set(rbp,1);env_to_set(rbp,art);rax=fun_to_any(rbp);}}rsp[0]=rax;}}}pbx=any_to_obj(rbx,1);rax=fun_to_get(pbx,x64)(rdi,rsp,pbx);call_recv_set(_sv9);}}i64 _br=rax;static i64 _bf8;static i64 _bp8=-1;i64 rbx;p64 pbx=0;if(call_kept(_br,_bf8,_bp8))rbx=_bf8;else{rbx=_br;pbx=any_to_obj(rbx,1);rax=str_to_any(_s9);static i64 rsi;p64 slt;rax=any_to_key(rax,rbx,&slt,pbx,&rsi,rsi,0);pax=slt;rbx=call_keep(rax,slt,_br,&_bf8,&_bp8);}{i64 _sv8=call_recv_get();call_recv_set(_br);i64 rsi=0;i64 rdi=1;p64 rbp=0;p64 rsp=arv+4;{{{{{static i64 rbp[4];fun_to_set(rbp,&fun4);len_to_set(rbp,1);env_to_set(rbp,art);rax=fun_to_any(rbp);}}rsp[0]=rax;}}}pbx=any_to_obj(rbx,1);rax=fun_to_get(pbx,x64)(rdi,rsp,pbx);call_recv_set(_sv8);}}i64 _br=rax;static i64 _bf7;static i64 _bp7=-1;i64 rbx;p64 pbx=0;if(call_kept(_br,_bf7,_bp7))rbx=_bf7;else{rbx=_br;pbx=any_to_obj(rbx,1);rax=str_to_any(_s9);static i64 rsi;p64 slt;rax=any_to_key(rax,rbx,&slt,pbx,&rsi,rsi,0);pax=slt;rbx=call_keep(rax,slt,_br,&_bf7,&_bp7);}{i64 _sv7=call_recv_get();call_recv_set(_br);i64 rsi=0;i64 rdi=1;p64 rbp=0;p64 rsp=arv+4;{{{{{static i64 rbp[4];fun_to_set(rbp,&fun5);len_to_set(rbp,1);env_to_set(rbp,art);rax=fun_to_any(rbp);}}rsp[0]=rax;}}}pbx=any_to_obj(rbx,1);rax=fun_to_get(pbx,x64)(rdi,rsp,pbx);call_recv_set(_sv7);}}i64 _br=rax;static i64 _bf6;static i64 _bp6=-1;i64 rbx;p64 pbx=0;if(call_kept(_br,_bf6,_bp6))rbx=_bf6;else{rbx=_br;pbx=any_to_obj(rbx,1);rax=str_to_any(_s9);static i64 rsi;p64 slt;rax=any_to_key(rax,rbx,&slt,pbx,&rsi,rsi,0);pax=slt;rbx=call_keep(rax,slt,_br,&_bf6,&_bp6);}{i64 _sv6=call_recv_get();call_recv_set(_br);i64 rsi=0;i64 rdi=1;p64 rbp=0;p64 rsp=arv+4;{{{{{static i64 rbp[4];fun_to_set(rbp,&fun6);len_to_set(rbp,1);env_to_set(rbp,art);rax=fun_to_any(rbp);}}rsp[0]=rax;}}}pbx=any_to_obj(rbx,1);rax=fun_to_get(pbx,x64)(rdi,rsp,pbx);call_recv_set(_sv6);}}i64 _br=rax;static i64 _bf5;static i64 _bp5=-1;i64 rbx;p64 pbx=0;if(call_kept(_br,_bf5,_bp5))rbx=_bf5;else{rbx=_br;pbx=any_to_obj(rbx,1);rax=str_to_any(_s9);static i64 rsi;p64 slt;rax=any_to_key(rax,rbx,&slt,pbx,&rsi,rsi,0);pax=slt;rbx=call_keep(rax,slt,_br,&_bf5,&_bp5);}{i64 _sv5=call_recv_get();call_recv_set(_br);i64 rsi=0;i64 rdi=1;p64 rbp=0;p64 rsp=arv+4;{{{{{static i64 rbp[4];fun_to_set(rbp,&fun7);len_to_set(rbp,1);env_to_set(rbp,art);rax=fun_to_any(rbp);}}rsp[0]=rax;}}}pbx=any_to_obj(rbx,1);rax=fun_to_get(pbx,x64)(rdi,rsp,pbx);call_recv_set(_sv5);}}}{{pax=&ars[0];rax=*pax;i64 _br=rax;static i64 _bf18;i64 rbx;p64 pbx=0;if(_bf18)rbx=_bf18;else{rbx=_br;pbx=any_to_obj(rbx,1);rax=str_to_any(_s3);static i64 rsi;p64 slt;rax=any_to_key(rax,rbx,&slt,pbx,&rsi,rsi,0);pax=slt;_bf18=rax;rbx=rax;}{i64 _sv18=call_recv_get();call_recv_set(_br);i64 rsi=0;i64 rdi=1;p64 rbp=0;p64 rsp=arv+4;{{{{rax=str_to_any(_s24);}rsp[0]=rax;}}}pbx=any_to_obj(rbx,1);rax=fun_to_get(pbx,x64)(rdi,rsp,pbx);call_recv_set(_sv18);}}}}}}while(0);ally_loop_drain();return 0;}