#include "runtime.h"
static i64 _re[1];
static i64 _rs[8388608];
static unsigned char _c0[]={99,111,110,115,111,108,101,0};static i64 _s0[4]={0,(i64)_c0,(i64)(sizeof(_c0)-1),(i64)&fun_of_str};
static unsigned char _c1[]={112,114,105,110,116,0};static i64 _s1[4]={0,(i64)_c1,(i64)(sizeof(_c1)-1),(i64)&fun_of_str};
static unsigned char _c2[]={65,108,108,121,0};static i64 _s2[4]={0,(i64)_c2,(i64)(sizeof(_c2)-1),(i64)&fun_of_str};
static unsigned char _c3[]={50,48,50,54,0};static i64 _s3[4]={0,(i64)_c3,(i64)(sizeof(_c3)-1),(i64)&fun_of_str};
static unsigned char _c4[]={104,101,108,108,111,32,0};static i64 _s4[4]={0,(i64)_c4,(i64)(sizeof(_c4)-1),(i64)&fun_of_str};
static unsigned char _c5[]={44,32,98,111,114,110,32,105,110,32,0};static i64 _s5[4]={0,(i64)_c5,(i64)(sizeof(_c5)-1),(i64)&fun_of_str};
static unsigned char _c6[]={0};static i64 _s6[4]={0,(i64)_c6,(i64)(sizeof(_c6)-1),(i64)&fun_of_str};
static unsigned char _c7[]={97,0};static i64 _s7[4]={0,(i64)_c7,(i64)(sizeof(_c7)-1),(i64)&fun_of_str};
static unsigned char _c8[]={98,0};static i64 _s8[4]={0,(i64)_c8,(i64)(sizeof(_c8)-1),(i64)&fun_of_str};
static unsigned char _c9[]={97,98,99,0};static i64 _s9[4]={0,(i64)_c9,(i64)(sizeof(_c9)-1),(i64)&fun_of_str};
static unsigned char _c10[]={120,0};static i64 _s10[4]={0,(i64)_c10,(i64)(sizeof(_c10)-1),(i64)&fun_of_str};
static unsigned char _c11[]={121,0};static i64 _s11[4]={0,(i64)_c11,(i64)(sizeof(_c11)-1),(i64)&fun_of_str};
static unsigned char _c12[]={122,0};static i64 _s12[4]={0,(i64)_c12,(i64)(sizeof(_c12)-1),(i64)&fun_of_str};
static unsigned char _c13[]={109,101,109,111,114,121,0};static i64 _s13[4]={0,(i64)_c13,(i64)(sizeof(_c13)-1),(i64)&fun_of_str};
static unsigned char _c14[]={101,120,101,99,117,116,101,0};static i64 _s14[4]={0,(i64)_c14,(i64)(sizeof(_c14)-1),(i64)&fun_of_str};
static unsigned char _c15[]={99,0};static i64 _s15[4]={0,(i64)_c15,(i64)(sizeof(_c15)-1),(i64)&fun_of_str};
static unsigned char _c16[]={100,0};static i64 _s16[4]={0,(i64)_c16,(i64)(sizeof(_c16)-1),(i64)&fun_of_str};
static unsigned char _c17[]={45,45,45,0};static i64 _s17[4]={0,(i64)_c17,(i64)(sizeof(_c17)-1),(i64)&fun_of_str};
static i64 fun0(i64,p64,p64);static i64 fun0_i(i64,p64,p64);static i64 fun1(i64,p64,p64);static i64 fun1_i(i64,p64,p64);static i64 fun2(i64,p64,p64);static i64 fun2_i(i64,p64,p64);static i64 fun3(i64,p64,p64);static i64 fun3_i(i64,p64,p64);static i64 fun4(i64,p64,p64);static i64 fun4_i(i64,p64,p64);static i64 fun5(i64,p64,p64);static i64 fun5_i(i64,p64,p64);static i64 fun6(i64,p64,p64);static i64 fun6_i(i64,p64,p64);static i64 fun7(i64,p64,p64);static i64 fun7_i(i64,p64,p64);static i64 _ls0;static i64 _ls1;static i64 fun0_i(i64 arc,p64 arv,p64 art){art=env_to_get(art,p64);i64 rax=0;p64 pax=0;i08 eax=0;do{{{{p64 agv=arv;{{{rax=0<arc?agv[0]:null;pax=&arv[0];*pax=rax;}}}}_ts1:;{{{{{{pax=&arv[0];rax=*pax;i64 rbx=rax;p64 pbx=pax;{rax=any_to_dec(1,0);rax=any_to_lte(rbx,rax);}}i64 rbx=rax;p64 pbx=pax;{i64 zfg=any_to_bit(rax,i64);if(zfg){pax=&arv[0];rax=*pax;}if(!zfg){{{pax=&ars[20];rax=*pax;i64 rbx=rax;p64 pbx=pax;{i64 rsi=0;i64 rdi=1;p64 rbp=0;p64 rsp=arv+1;{{{{{pax=&arv[0];rax=*pax;i64 rbx=rax;p64 pbx=pax;{rax=any_to_dec(1,0);rax=any_to_sub(rbx,rax);}}}rsp[0]=rax;}}}pbx=any_to_obj(rbx,1);rax=fun_to_get(pbx,x64)(rdi,rsp,pbx);}}i64 rbx=rax;p64 pbx=pax;{{pax=&ars[20];rax=*pax;i64 rbx=rax;p64 pbx=pax;{i64 rsi=0;i64 rdi=1;p64 rbp=0;p64 rsp=arv+1;{{{{{pax=&arv[0];rax=*pax;i64 rbx=rax;p64 pbx=pax;{rax=any_to_dec(2,0);rax=any_to_sub(rbx,rax);}}}rsp[0]=rax;}}}pbx=any_to_obj(rbx,1);rax=fun_to_get(pbx,x64)(rdi,rsp,pbx);}}rax=any_to_add(rbx,rax);}}zfg=1;}}}return rax;}}}}}}}while(0);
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
static i64 fun1_i(i64 arc,p64 arv,p64 art){art=env_to_get(art,p64);i64 rax=0;p64 pax=0;i08 eax=0;do{i64 rsi=0;i64 rdi=1;i64 f1[7]={0};p64 rbp=f1;p64 rsp=rbp+6;{{{p64 agv=arv;{{{rax=0<arc?agv[0]:null;pax=&f1[6];*pax=rax;}}}}_ts2:;{{{{switch(0){default:pax=&f1[6];rax=*pax;i64 zfg=0;i64 cfg=0;i64 sfg=rax;if(!cfg){rax=any_to_dec(0,0);i64 rbx=sfg;rax=any_to_cmp(rbx,rax);if(rax==true)zfg=cfg=1;}if(cfg){{i64 rbx=rax;p64 pbx=pax;{rax=any_to_dec(0,0);break;}}break;}if(!cfg){rax=any_to_dec(1,0);i64 rbx=sfg;rax=any_to_cmp(rbx,rax);if(rax==true)zfg=cfg=1;}if(cfg){{i64 rbx=rax;p64 pbx=pax;{rax=any_to_dec(1,0);break;}}break;}if(!zfg){{{i64 _il0[1]={0};{{pax=&f1[6];rax=*pax;i64 rbx=rax;p64 pbx=pax;{rax=any_to_dec(1,0);rax=any_to_sub(rbx,rax);}}_il0[0]=rax;}if(memo_load(1,_il0[0],0,1,&rax));else{p64 _iv0=arv;i64 _ia0[2];arv=_ia0;{{{{switch(0){default:pax=&_il0[0];rax=*pax;i64 zfg=0;i64 cfg=0;i64 sfg=rax;if(!cfg){rax=any_to_dec(0,0);i64 rbx=sfg;rax=any_to_cmp(rbx,rax);if(rax==true)zfg=cfg=1;}if(cfg){{i64 rbx=rax;p64 pbx=pax;{rax=any_to_dec(0,0);break;}}break;}if(!cfg){rax=any_to_dec(1,0);i64 rbx=sfg;rax=any_to_cmp(rbx,rax);if(rax==true)zfg=cfg=1;}if(cfg){{i64 rbx=rax;p64 pbx=pax;{rax=any_to_dec(1,0);break;}}break;}if(!zfg){{{pax=&ars[20];rax=*pax;i64 rbx=rax;p64 pbx=0;{i64 rsi=0;i64 rdi=1;p64 rbp=0;p64 rsp=arv+1;{{{{{pax=&_il0[0];rax=*pax;i64 rbx=rax;p64 pbx=pax;{rax=any_to_dec(1,0);rax=any_to_sub(rbx,rax);}}}rsp[0]=rax;}}}pbx=any_to_obj(rbx,1);rax=fun1_i(rdi,rsp,pbx);
#if !defined(__clang__) || defined(__TINYC__)
rax=ally_tail_finish(rax);
#endif
}}i64 rbx=rax;p64 pbx=pax;{{pax=&ars[20];rax=*pax;i64 rbx=rax;p64 pbx=0;{i64 rsi=0;i64 rdi=1;p64 rbp=0;p64 rsp=arv+1;{{{{{pax=&_il0[0];rax=*pax;i64 rbx=rax;p64 pbx=pax;{rax=any_to_dec(2,0);rax=any_to_sub(rbx,rax);}}}rsp[0]=rax;}}}pbx=any_to_obj(rbx,1);rax=fun1_i(rdi,rsp,pbx);
#if !defined(__clang__) || defined(__TINYC__)
rax=ally_tail_finish(rax);
#endif
}}rax=any_to_add(rbx,rax);}}zfg=1;}if(!zfg)rax=null;}}}}}_ie0:;arv=_iv0;}memo_save(1,_il0[0],0,1,rax);}i64 rbx=rax;p64 pbx=pax;{{i64 _il1[1]={0};{{pax=&f1[6];rax=*pax;i64 rbx=rax;p64 pbx=pax;{rax=any_to_dec(2,0);rax=any_to_sub(rbx,rax);}}_il1[0]=rax;}if(memo_load(1,_il1[0],0,1,&rax));else{p64 _iv1=arv;i64 _ia1[2];arv=_ia1;{{{{switch(0){default:pax=&_il1[0];rax=*pax;i64 zfg=0;i64 cfg=0;i64 sfg=rax;if(!cfg){rax=any_to_dec(0,0);i64 rbx=sfg;rax=any_to_cmp(rbx,rax);if(rax==true)zfg=cfg=1;}if(cfg){{i64 rbx=rax;p64 pbx=pax;{rax=any_to_dec(0,0);break;}}break;}if(!cfg){rax=any_to_dec(1,0);i64 rbx=sfg;rax=any_to_cmp(rbx,rax);if(rax==true)zfg=cfg=1;}if(cfg){{i64 rbx=rax;p64 pbx=pax;{rax=any_to_dec(1,0);break;}}break;}if(!zfg){{{pax=&ars[20];rax=*pax;i64 rbx=rax;p64 pbx=0;{i64 rsi=0;i64 rdi=1;p64 rbp=0;p64 rsp=arv+1;{{{{{pax=&_il1[0];rax=*pax;i64 rbx=rax;p64 pbx=pax;{rax=any_to_dec(1,0);rax=any_to_sub(rbx,rax);}}}rsp[0]=rax;}}}pbx=any_to_obj(rbx,1);rax=fun1_i(rdi,rsp,pbx);
#if !defined(__clang__) || defined(__TINYC__)
rax=ally_tail_finish(rax);
#endif
}}i64 rbx=rax;p64 pbx=pax;{{pax=&ars[20];rax=*pax;i64 rbx=rax;p64 pbx=0;{i64 rsi=0;i64 rdi=1;p64 rbp=0;p64 rsp=arv+1;{{{{{pax=&_il1[0];rax=*pax;i64 rbx=rax;p64 pbx=pax;{rax=any_to_dec(2,0);rax=any_to_sub(rbx,rax);}}}rsp[0]=rax;}}}pbx=any_to_obj(rbx,1);rax=fun1_i(rdi,rsp,pbx);
#if !defined(__clang__) || defined(__TINYC__)
rax=ally_tail_finish(rax);
#endif
}}rax=any_to_add(rbx,rax);}}zfg=1;}if(!zfg)rax=null;}}}}}_ie1:;arv=_iv1;}memo_save(1,_il1[0],0,1,rax);}rax=any_to_add(rbx,rax);}}zfg=1;}if(!zfg)rax=null;}}}}}}}}while(0);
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
static i64 fun2_i(i64 arc,p64 arv,p64 art){art=env_to_get(art,p64);i64 rax=0;p64 pax=0;i08 eax=0;do{i64 rsi=0;i64 rdi=5;p64 rsp;p64 rbp=sub_cap_new(rdi,5,&rsp);len_to_set(rbp,rdi);env_to_set(rbp,art);p64 art=rbp;{{{p64 agv=arv;{{{rax=0<arc?agv[0]:null;pax=art;eax=0;while(eax--)pax=env_to_get(pax,p64);pax=&mem_to_get(pax,p64)[0];*pax=rax;rax=str_to_any(_s10);pax[sub_cap(art)]=rax;}{rax=1<arc?agv[1]:null;pax=art;eax=0;while(eax--)pax=env_to_get(pax,p64);pax=&mem_to_get(pax,p64)[1];*pax=rax;rax=str_to_any(_s11);pax[sub_cap(art)]=rax;}{rax=2<arc?agv[2]:null;pax=art;eax=0;while(eax--)pax=env_to_get(pax,p64);pax=&mem_to_get(pax,p64)[2];*pax=rax;rax=str_to_any(_s12);pax[sub_cap(art)]=rax;}}}}{{{{{pax=art;eax=0;while(eax--)pax=env_to_get(pax,p64);pax=&mem_to_get(pax,p64)[3];*pax=rax;rax=str_to_any(_s13);pax[sub_cap(art)]=rax;i64 rbx=rax;p64 pbx=pax;{{rax=any_to_dec(0,0);i64 rbx=rax;p64 pbx=pax;{rax=any_to_dec(1024,0);rax=any_to_gen(rbx,rax);}}*pbx=rax;}}}{{pax=art;eax=0;while(eax--)pax=env_to_get(pax,p64);pax=&mem_to_get(pax,p64)[4];*pax=rax;rax=str_to_any(_s14);pax[sub_cap(art)]=rax;i64 rbx=rax;p64 pbx=pax;{{p64 rbp=new_to_get(0,8);blk_kind_set(rbp,KIND_FUN);fun_to_set(rbp,&fun3);len_to_set(rbp,1);env_to_set(rbp,art);rax=fun_to_any(rbp);}*pbx=rax;}}}}}}}sub_close(rbp);rax=sub_to_any(rbp);}fun_to_set(rbp,&fun2);}while(0);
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
static i64 fun3_i(i64 arc,p64 arv,p64 art){art=env_to_get(art,p64);i64 rax=0;p64 pax=0;i08 eax=0;do{{{{p64 agv=arv;{{{rax=0<arc?agv[0]:null;{i64 rbx=rax;p64 pbx=pax;{{pax=&arv[0];*pax=rax;}rbx=any_to_pat(0,arc-0,agv);rax=*pax=rbx;}}}}}}{{{pax=art;eax=0;while(eax--)pax=env_to_get(pax,p64);pax=&mem_to_get(pax,p64)[3];rax=*pax;i64 rbx=rax;p64 pbx=pax;{i64 _ii=(1024LL);p64 slt;rax=any_to_idx_i(_ii,rbx,&slt,0);pax=slt;}}i64 rbx=rax;p64 pbx=pax;{rax=any_to_dec(4,0);rax=any_to_mul(rbx,rax);}}}}}}while(0);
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
static i64 fun4_i(i64 arc,p64 arv,p64 art){art=env_to_get(art,p64);i64 rax=0;p64 pax=0;i08 eax=0;do{{{{p64 agv=arv;{{{rax=0<arc?agv[0]:null;pax=&arv[0];*pax=rax;}{rax=1<arc?agv[1]:null;pax=&arv[1];*pax=rax;}}}}_ts3:;{{{{{{{{pax=&arv[0];rax=*pax;i64 rbx=rax;p64 pbx=pax;{rax=str_to_any(_s10);pbx=any_to_obj(rbx,1);static i64 rsi;p64 slt;rax=any_to_key(rax,rbx,&slt,pbx,&rsi,rsi,0);pax=slt;}}i64 rbx=rax;p64 pbx=pax;{{pax=&arv[1];rax=*pax;i64 rbx=rax;p64 pbx=pax;{rax=str_to_any(_s10);pbx=any_to_obj(rbx,1);static i64 rsi;p64 slt;rax=any_to_key(rax,rbx,&slt,pbx,&rsi,rsi,0);pax=slt;}}rax=any_to_mul(rbx,rax);}}i64 rbx=rax;p64 pbx=pax;{{{pax=&arv[0];rax=*pax;i64 rbx=rax;p64 pbx=pax;{rax=str_to_any(_s11);pbx=any_to_obj(rbx,1);static i64 rsi;p64 slt;rax=any_to_key(rax,rbx,&slt,pbx,&rsi,rsi,0);pax=slt;}}i64 rbx=rax;p64 pbx=pax;{{pax=&arv[1];rax=*pax;i64 rbx=rax;p64 pbx=pax;{rax=str_to_any(_s11);pbx=any_to_obj(rbx,1);static i64 rsi;p64 slt;rax=any_to_key(rax,rbx,&slt,pbx,&rsi,rsi,0);pax=slt;}}rax=any_to_mul(rbx,rax);}}rax=any_to_add(rbx,rax);}}i64 rbx=rax;p64 pbx=pax;{{{pax=&arv[0];rax=*pax;i64 rbx=rax;p64 pbx=pax;{rax=str_to_any(_s12);pbx=any_to_obj(rbx,1);static i64 rsi;p64 slt;rax=any_to_key(rax,rbx,&slt,pbx,&rsi,rsi,0);pax=slt;}}i64 rbx=rax;p64 pbx=pax;{{pax=&arv[1];rax=*pax;i64 rbx=rax;p64 pbx=pax;{rax=str_to_any(_s12);pbx=any_to_obj(rbx,1);static i64 rsi;p64 slt;rax=any_to_key(rax,rbx,&slt,pbx,&rsi,rsi,0);pax=slt;}}rax=any_to_mul(rbx,rax);}}rax=any_to_add(rbx,rax);}}return rax;}}}}}}}while(0);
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
static i64 fun5_i(i64 arc,p64 arv,p64 art){art=env_to_get(art,p64);i64 rax=0;p64 pax=0;i08 eax=0;do{{{{p64 agv=arv;{{{rax=0<arc?agv[0]:null;pax=&arv[0];*pax=rax;}{rax=1<arc?agv[1]:null;pax=&arv[1];*pax=rax;}}}}_ts4:;{{{}}}}}}while(0);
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
static i64 fun6_i(i64 arc,p64 arv,p64 art){art=env_to_get(art,p64);i64 rax=0;p64 pax=0;i08 eax=0;do{{{{p64 agv=arv;{{{rax=0<arc?agv[0]:null;pax=&arv[0];*pax=rax;}}}}_ts5:;{{{}}}}}}while(0);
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
static i64 fun7_i(i64 arc,p64 arv,p64 art){art=env_to_get(art,p64);i64 rax=0;p64 pax=0;i08 eax=0;do{{{{p64 agv=arv;{{{rax=0<arc?agv[0]:null;pax=&arv[0];*pax=rax;}}}}_ts6:;{{pax=&ars[1];rax=*pax;i64 rbx=rax;p64 pbx=pax;{i64 rsi=0;i64 rdi=1;p64 rbp=0;p64 rsp=arv+1;{{{{rax=any_to_dec(4,0);}rsp[0]=rax;}}}pbx=any_to_obj(rbx,1);rax=fun_to_get(pbx,x64)(rdi,rsp,pbx);}}}}}}while(0);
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
int main(int argc, char** argv){i64 ljc=0;i64 ljt=0;_argc=argc;_argv=argv;art=(p64)_re;ars=(p64)_rs;ars_end=ars+sizeof(_rs)/sizeof(i64);are=(p64)_re;arv=ars+1058;{i64 rdi=2;p64 rsp;p64 rbp=sub_lit_new(rdi,&rsp);rsp[2]=str_to_any(_s7);rsp[3]=str_to_any(_s8);_ls0=sub_shape_new(rbp);}{i64 rdi=3;p64 rsp;p64 rbp=sub_lit_new(rdi,&rsp);rsp[3]=str_to_any(_s7);rsp[4]=str_to_any(_s8);rsp[5]=str_to_any(_s15);_ls1=sub_shape_new(rbp);}do{{{{{i64 mod_v=mod_sys();p64 pbx=&mod_v;{p64 mod=any_to_obj(*pbx,1);rax=str_to_any(_s0);static i64 rsi;p64 slt;rax=any_to_key(rax,*pbx,&slt,mod,&rsi,rsi,0);pax=slt;pax=&ars[0];*pax=rax;}}}{{pax=&ars[1];*pax=rax;i64 rbx=rax;p64 pbx=pax;{{pax=&ars[0];rax=*pax;i64 rbx=rax;p64 pbx=pax;{rax=str_to_any(_s1);pbx=any_to_obj(rbx,1);static i64 rsi;p64 slt;rax=any_to_key(rax,rbx,&slt,pbx,&rsi,rsi,0);pax=slt;}}*pbx=rax;}}}{{pax=&ars[2];*pax=rax;i64 rbx=rax;p64 pbx=pax;{rax=str_to_any(_s2);*pbx=rax;}}}{{pax=&ars[3];*pax=rax;i64 rbx=rax;p64 pbx=pax;{rax=str_to_any(_s3);*pbx=rax;}}}{{pax=&ars[4];*pax=rax;i64 rbx=rax;p64 pbx=pax;{rax=any_to_dec(5,0);*pbx=rax;}}}{{pax=&ars[5];*pax=rax;i64 rbx=rax;p64 pbx=pax;{rax=any_to_dec(3,0);*pbx=rax;}}}{{pax=&ars[6];*pax=rax;i64 rbx=rax;p64 pbx=pax;{rax=any_to_dec(2,0);*pbx=rax;}}}{{pax=&ars[7];*pax=rax;i64 rbx=rax;p64 pbx=pax;{rax=any_to_dec(3,0);*pbx=rax;}}}{{pax=&ars[8];*pax=rax;i64 rbx=rax;p64 pbx=pax;{rax=any_to_dec(64000,0);*pbx=rax;}}}{{pax=&ars[9];*pax=rax;i64 rbx=rax;p64 pbx=pax;{rax=any_to_dec(64,0);*pbx=rax;}}}{{pax=&ars[10];*pax=rax;i64 rbx=rax;p64 pbx=pax;{rax=any_to_dec(64,0);*pbx=rax;}}}{{pax=&ars[11];*pax=rax;i64 rbx=rax;p64 pbx=pax;{rax=any_to_dec(10,0);*pbx=rax;}}}{{pax=&ars[12];*pax=rax;i64 rbx=rax;p64 pbx=pax;{rax=any_to_dec(1048321,0);*pbx=rax;}}}{{pax=&ars[13];*pax=rax;i64 rbx=rax;p64 pbx=pax;{{rax=str_to_any(_s4);i64 rbx=rax;p64 pbx=pax;{{{{{pax=&ars[2];rax=*pax;}}}i64 rbx=rax;p64 pbx=pax;{{rax=str_to_any(_s5);i64 rbx=rax;p64 pbx=pax;{{{{{pax=&ars[3];rax=*pax;}}}i64 rbx=rax;p64 pbx=pax;{rax=str_to_any(_s6);rax=any_to_add(rbx,rax);}}rax=any_to_add(rbx,rax);}}rax=any_to_add(rbx,rax);}}rax=any_to_add(rbx,rax);}}*pbx=rax;}}}{{pax=&ars[14];*pax=rax;i64 rbx=rax;p64 pbx=pax;{i64 rsi=0;i64 rdi=2;p64 rsp;p64 rbp=sub_cap_new(rdi,2,&rsp);len_to_set(rbp,rdi);env_to_set(rbp,art);p64 art=rbp;{{{{pax=art;eax=0;while(eax--)pax=env_to_get(pax,p64);pax=&mem_to_get(pax,p64)[0];*pax=rax;rax=str_to_any(_s7);pax[sub_cap(art)]=rax;i64 rbx=rax;p64 pbx=pax;{rax=any_to_dec(0,0);*pbx=rax;}}}{{pax=art;eax=0;while(eax--)pax=env_to_get(pax,p64);pax=&mem_to_get(pax,p64)[1];*pax=rax;rax=str_to_any(_s8);pax[sub_cap(art)]=rax;i64 rbx=rax;p64 pbx=pax;{rax=str_to_any(_s6);*pbx=rax;}}}}env_to_set(rbp,0);rax=sub_to_any(rbp);}*pbx=rax;}}}{{pax=&ars[15];*pax=rax;i64 rbx=rax;p64 pbx=pax;{i64 rsi=0;i64 rdi=2;p64 rsp;p64 rbp=sub_cap_new(rdi,2,&rsp);len_to_set(rbp,rdi);env_to_set(rbp,art);p64 art=rbp;{{{{pax=art;eax=0;while(eax--)pax=env_to_get(pax,p64);pax=&mem_to_get(pax,p64)[0];*pax=rax;rax=str_to_any(_s7);pax[sub_cap(art)]=rax;i64 rbx=rax;p64 pbx=pax;{rax=any_to_dec(0,0);*pbx=rax;}}}{{pax=art;eax=0;while(eax--)pax=env_to_get(pax,p64);pax=&mem_to_get(pax,p64)[1];*pax=rax;rax=str_to_any(_s8);pax[sub_cap(art)]=rax;i64 rbx=rax;p64 pbx=pax;{rax=str_to_any(_s6);*pbx=rax;}}}}env_to_set(rbp,0);rax=sub_to_any(rbp);}*pbx=rax;}}}{{pax=&ars[16];*pax=rax;i64 rbx=rax;p64 pbx=pax;{i64 rsi=0;i64 rdi=2;p64 rsp;p64 rbp=sub_lit_new(rdi,&rsp);env_to_set(rbp,art);p64 art=rbp;{{{{pax=&rsp[0];*pax=rax;rax=str_to_any(_s7);pax[2]=rax;i64 rbx=rax;p64 pbx=pax;{rax=any_to_dec(0,0);*pbx=rax;}}}{{pax=&rsp[1];*pax=rax;rax=str_to_any(_s8);pax[2]=rax;i64 rbx=rax;p64 pbx=pax;{rax=str_to_any(_s6);*pbx=rax;}}}}env_to_set(rbp,0);rbp[0]=_ls0;rax=sub_to_any(rbp);}*pbx=rax;}}}{{pax=&ars[17];*pax=rax;i64 rbx=rax;p64 pbx=pax;{i64 rsi=0;i64 rdi=1;p64 rsp;p64 rbp=arr_lit_new(rdi,&rsp);len_to_set(rbp,rdi);{{{{rax=str_to_any(_s9);}rsp[0]=rax;}}rax=mem_to_any(rbp);}*pbx=rax;}}}{{pax=&ars[18];*pax=rax;i64 rbx=rax;p64 pbx=pax;{i64 rsi=0;i64 rdi=1;p64 rsp;p64 rbp=arr_lit_new(rdi,&rsp);len_to_set(rbp,rdi);{{{{i64 rsi=0;i64 rdi=1;p64 rsp;p64 rbp=arr_lit_new(rdi,&rsp);len_to_set(rbp,rdi);{{{{rax=str_to_any(_s9);}rsp[0]=rax;}}rax=mem_to_any(rbp);}}rsp[0]=rax;}}rax=mem_to_any(rbp);}*pbx=rax;}}}{{pax=&ars[19];*pax=rax;i64 rbx=rax;p64 pbx=pax;{{static i64 rbp[4];fun_to_set(rbp,&fun0);len_to_set(rbp,1);env_to_set(rbp,art);rax=fun_to_any(rbp);}*pbx=rax;}}}{{pax=&ars[20];*pax=rax;i64 rbx=rax;p64 pbx=pax;{{p64 rbp=new_to_get(0,8);blk_kind_set(rbp,KIND_FUN);fun_to_set(rbp,&fun1);len_to_set(rbp,1);env_to_set(rbp,art);rax=fun_to_any(rbp);}*pbx=rax;}}}{{pax=&ars[21];*pax=rax;i64 rbx=rax;p64 pbx=pax;{{p64 rbp=new_to_get(0,8);blk_kind_set(rbp,KIND_FUN);fun_to_set(rbp,&fun2);len_to_set(rbp,3);env_to_set(rbp,art);rax=fun_to_any(rbp);}*pbx=rax;}}}{{pax=&ars[22];*pax=rax;i64 rbx=rax;p64 pbx=pax;{{static i64 rbp[4];fun_to_set(rbp,&fun4);len_to_set(rbp,2);env_to_set(rbp,art);rax=fun_to_any(rbp);}*pbx=rax;}}}{{i64 _il2[3]={0};{{pax=&ars[21];rax=*pax;i64 rbx=rax;p64 pbx=0;{i64 rsi=0;i64 rdi=3;p64 rbp=0;p64 rsp=arv+23;{{{{rax=any_to_dec(1,0);}rsp[0]=rax;}{{rax=any_to_dec(2,0);}rsp[1]=rax;}{{rax=any_to_dec(3,0);}rsp[2]=rax;}}}pbx=any_to_obj(rbx,1);rax=fun2_i(rdi,rsp,pbx);
#if !defined(__clang__) || defined(__TINYC__)
rax=ally_tail_finish(rax);
#endif
}}_il2[0]=rax;}{{pax=&ars[21];rax=*pax;i64 rbx=rax;p64 pbx=0;{i64 rsi=0;i64 rdi=3;p64 rbp=0;p64 rsp=arv+23;{{{{rax=any_to_dec(4,0);}rsp[0]=rax;}{{rax=any_to_dec(5,0);}rsp[1]=rax;}{{rax=any_to_dec(6,0);}rsp[2]=rax;}}}pbx=any_to_obj(rbx,1);rax=fun2_i(rdi,rsp,pbx);
#if !defined(__clang__) || defined(__TINYC__)
rax=ally_tail_finish(rax);
#endif
}}_il2[1]=rax;}{{{{{{{{pax=&_il2[0];rax=*pax;i64 rbx=rax;p64 pbx=pax;{rax=str_to_any(_s10);pbx=any_to_obj(rbx,1);static i64 rsi;p64 slt;rax=any_to_key(rax,rbx,&slt,pbx,&rsi,rsi,0);pax=slt;}}i64 rbx=rax;p64 pbx=pax;{{pax=&_il2[1];rax=*pax;i64 rbx=rax;p64 pbx=pax;{rax=str_to_any(_s10);pbx=any_to_obj(rbx,1);static i64 rsi;p64 slt;rax=any_to_key(rax,rbx,&slt,pbx,&rsi,rsi,0);pax=slt;}}rax=any_to_mul(rbx,rax);}}i64 rbx=rax;p64 pbx=pax;{{{pax=&_il2[0];rax=*pax;i64 rbx=rax;p64 pbx=pax;{rax=str_to_any(_s11);pbx=any_to_obj(rbx,1);static i64 rsi;p64 slt;rax=any_to_key(rax,rbx,&slt,pbx,&rsi,rsi,0);pax=slt;}}i64 rbx=rax;p64 pbx=pax;{{pax=&_il2[1];rax=*pax;i64 rbx=rax;p64 pbx=pax;{rax=str_to_any(_s11);pbx=any_to_obj(rbx,1);static i64 rsi;p64 slt;rax=any_to_key(rax,rbx,&slt,pbx,&rsi,rsi,0);pax=slt;}}rax=any_to_mul(rbx,rax);}}rax=any_to_add(rbx,rax);}}i64 rbx=rax;p64 pbx=pax;{{{pax=&_il2[0];rax=*pax;i64 rbx=rax;p64 pbx=pax;{rax=str_to_any(_s12);pbx=any_to_obj(rbx,1);static i64 rsi;p64 slt;rax=any_to_key(rax,rbx,&slt,pbx,&rsi,rsi,0);pax=slt;}}i64 rbx=rax;p64 pbx=pax;{{pax=&_il2[1];rax=*pax;i64 rbx=rax;p64 pbx=pax;{rax=str_to_any(_s12);pbx=any_to_obj(rbx,1);static i64 rsi;p64 slt;rax=any_to_key(rax,rbx,&slt,pbx,&rsi,rsi,0);pax=slt;}}rax=any_to_mul(rbx,rax);}}rax=any_to_add(rbx,rax);}}goto _ie2;}}}}_ie2:;}}{{{{
#include "runtime-inline.h"
{i64 rsi=0;i64 rdi=0;p64 rbp=0;{pax=&ars[7];rax=*pax;i64 rbx=rax;p64 pbx=pax;{rax=any_to_dec(0,0);*pbx=rax;}}{pax=&arv[23];*pax=rax;i64 rbx=rax;p64 pbx=pax;{rax=any_to_dec(0,0);*pbx=rax;}}{pax=&arv[24];*pax=rax;i64 rbx=rax;p64 pbx=pax;{rax=any_to_dec(0,0);*pbx=rax;}}while(1){{pax=&ars[7];rax=*pax;i64 rbx=rax;p64 pbx=pax;{rax=any_to_dec(10,0);rax=any_to_ltn(rbx,rax);}}i64 zfg=any_to_bit(rax,i64);if(!zfg)break;{{pax=&ars[1];rax=*pax;i64 rbx=rax;p64 pbx=pax;{i64 rsi=0;i64 rdi=3;p64 rbp=0;p64 rsp=arv+25;{{{{pax=&ars[7];rax=*pax;}rsp[0]=rax;}{{rax=any_to_dec(0,0);}rsp[1]=rax;}{{rax=any_to_dec(0,0);}rsp[2]=rax;}}}pbx=any_to_obj(rbx,1);rax=fun_to_get(pbx,x64)(rdi,rsp,pbx);}}}{pax=&ars[7];rax=*pax;i64 rbx=rax;p64 pbx=pax;{rbx=*pax=any_to_add(rbx,any_to_dec(1,0));}}}}
#include "runtime-noinline.h"
}}}}{{pax=&ars[23];*pax=rax;i64 rbx=rax;p64 pbx=pax;{{static i64 rbp[4];fun_to_set(rbp,&fun5);len_to_set(rbp,2);env_to_set(rbp,art);rax=fun_to_any(rbp);}*pbx=rax;}}}{{pax=&ars[24];*pax=rax;i64 rbx=rax;p64 pbx=pax;{{static i64 rbp[4];fun_to_set(rbp,&fun6);len_to_set(rbp,1);env_to_set(rbp,art);rax=fun_to_any(rbp);}*pbx=rax;}}}{{pax=&ars[25];*pax=rax;i64 rbx=rax;p64 pbx=pax;{i64 rsi=0;i64 rdi=4;p64 rsp;p64 rbp=sub_cap_new(rdi,4,&rsp);len_to_set(rbp,rdi);env_to_set(rbp,art);p64 art=rbp;{{{{pax=art;eax=0;while(eax--)pax=env_to_get(pax,p64);pax=&mem_to_get(pax,p64)[0];*pax=rax;rax=str_to_any(_s7);pax[sub_cap(art)]=rax;i64 rbx=rax;p64 pbx=pax;{rax=any_to_dec(1,0);*pbx=rax;}}}{{pax=art;eax=0;while(eax--)pax=env_to_get(pax,p64);pax=&mem_to_get(pax,p64)[1];*pax=rax;rax=str_to_any(_s8);pax[sub_cap(art)]=rax;i64 rbx=rax;p64 pbx=pax;{rax=any_to_dec(2,0);*pbx=rax;}}}{{pax=art;eax=0;while(eax--)pax=env_to_get(pax,p64);pax=&mem_to_get(pax,p64)[2];*pax=rax;rax=str_to_any(_s15);pax[sub_cap(art)]=rax;i64 rbx=rax;p64 pbx=pax;{rax=any_to_dec(3,0);*pbx=rax;}}}{{pax=art;eax=0;while(eax--)pax=env_to_get(pax,p64);pax=&mem_to_get(pax,p64)[3];*pax=rax;rax=str_to_any(_s16);pax[sub_cap(art)]=rax;i64 rbx=rax;p64 pbx=pax;{{p64 rbp=new_to_get(0,8);blk_kind_set(rbp,KIND_FUN);fun_to_set(rbp,&fun7);len_to_set(rbp,1);env_to_set(rbp,art);rax=fun_to_any(rbp);}*pbx=rax;}}}}sub_close(rbp);rax=sub_to_any(rbp);}*pbx=rax;}}}{{pax=&ars[26];*pax=rax;i64 rbx=rax;p64 pbx=pax;{{{{switch(0){default:rax=any_to_dec(3,0);i64 zfg=0;i64 cfg=0;i64 sfg=rax;{{{if(!cfg){rax=any_to_dec(0,0);i64 rbx=sfg;rax=any_to_cmp(rbx,rax);if(rax==true)zfg=cfg=1;}if(cfg){{i64 rbx=rax;p64 pbx=pax;{rax=any_to_dec(0,0);break;}}break;}if(!cfg){rax=any_to_dec(2,0);i64 rbx=sfg;rax=any_to_cmp(rbx,rax);if(rax==true)zfg=cfg=1;}if(cfg){{i64 rbx=rax;p64 pbx=pax;{{pax=&ars[0];rax=*pax;i64 _br=rax;static i64 _bf3;i64 rbx;p64 pbx=0;if(_bf3)rbx=_bf3;else{rbx=_br;pbx=any_to_obj(rbx,1);rax=str_to_any(_s1);static i64 rsi;p64 slt;rax=any_to_key(rax,rbx,&slt,pbx,&rsi,rsi,0);pax=slt;_bf3=rax;rbx=rax;}{i64 _sv3=call_recv_get();call_recv_set(_br);i64 rsi=0;i64 rdi=1;p64 rbp=0;p64 rsp=arv+27;{{{{rax=any_to_dec(2,0);}rsp[0]=rax;}}}pbx=any_to_obj(rbx,1);rax=fun_to_get(pbx,x64)(rdi,rsp,pbx);call_recv_set(_sv3);}}break;}}break;}if(!cfg){{{{if(!cfg){rax=any_to_dec(3,0);i64 rbx=sfg;rax=any_to_cmp(rbx,rax);if(rax==true)zfg=cfg=1;}}{if(!cfg){rax=any_to_dec(5,0);i64 rbx=sfg;rax=any_to_cmp(rbx,rax);if(rax==true)zfg=cfg=1;}}}}i64 rbx=sfg;rax=any_to_cmp(rbx,rax);if(rax==true)zfg=cfg=1;}if(cfg){{{{{pax=&ars[0];rax=*pax;i64 _br=rax;static i64 _bf4;i64 rbx;p64 pbx=0;if(_bf4)rbx=_bf4;else{rbx=_br;pbx=any_to_obj(rbx,1);rax=str_to_any(_s1);static i64 rsi;p64 slt;rax=any_to_key(rax,rbx,&slt,pbx,&rsi,rsi,0);pax=slt;_bf4=rax;rbx=rax;}{i64 _sv4=call_recv_get();call_recv_set(_br);i64 rsi=0;i64 rdi=1;p64 rbp=0;p64 rsp=arv+27;{{{{rax=any_to_dec(3,0);}rsp[0]=rax;}}}pbx=any_to_obj(rbx,1);rax=fun_to_get(pbx,x64)(rdi,rsp,pbx);call_recv_set(_sv4);}}break;}}}break;}if(!cfg){rax=any_to_dec(4,0);i64 rbx=sfg;rax=any_to_cmp(rbx,rax);if(rax==true)zfg=cfg=1;}if(cfg){{{{{pax=&ars[0];rax=*pax;i64 _br=rax;static i64 _bf5;i64 rbx;p64 pbx=0;if(_bf5)rbx=_bf5;else{rbx=_br;pbx=any_to_obj(rbx,1);rax=str_to_any(_s1);static i64 rsi;p64 slt;rax=any_to_key(rax,rbx,&slt,pbx,&rsi,rsi,0);pax=slt;_bf5=rax;rbx=rax;}{i64 _sv5=call_recv_get();call_recv_set(_br);i64 rsi=0;i64 rdi=1;p64 rbp=0;p64 rsp=arv+27;{{{{rax=any_to_dec(4,0);}rsp[0]=rax;}}}pbx=any_to_obj(rbx,1);rax=fun_to_get(pbx,x64)(rdi,rsp,pbx);call_recv_set(_sv5);}}}}}break;}}}}if(!zfg)rax=null;}}}}*pbx=rax;}}}{{{{switch(0){default:rax=true;i64 zfg=0;i64 cfg=0;i64 sfg=rax;{{{if(!cfg){rax=true;i64 rbx=sfg;rax=any_to_cmp(rbx,rax);if(rax==true)zfg=cfg=1;}if(cfg){{i64 rbx=rax;p64 pbx=pax;{rax=any_to_dec(1,0);break;}}break;}if(!cfg){rax=false;i64 rbx=sfg;rax=any_to_cmp(rbx,rax);if(rax==true)zfg=cfg=1;}if(cfg){{i64 rbx=rax;p64 pbx=pax;{rax=any_to_dec(2,0);break;}}break;}if(!cfg){rax=false;i64 rbx=sfg;rax=any_to_cmp(rbx,rax);if(rax==true)zfg=cfg=1;}if(cfg){{i64 rbx=rax;p64 pbx=pax;{rax=any_to_dec(3,0);break;}}break;}}}}if(!zfg)rax=null;}}}}}{{pax=&ars[27];*pax=rax;i64 rbx=rax;p64 pbx=pax;{{{{
#include "runtime-inline.h"
while(1){{pax=&ars[7];rax=*pax;i64 rbx=rax;p64 pbx=pax;{rax=any_to_dec(0,0);rax=any_to_gtn(rbx,rax);}}i64 zfg=any_to_bit(rax,i64);if(!zfg)break;{{{{{{{{{i64 rbx=rax;p64 pbx=pax;{pax=&ars[7];rax=*pax;rax=*pbx=any_to_sub(rax,any_to_dec(1,0));}}i64 rbx=rax;p64 pbx=pax;{rax=any_to_dec(0,0);rax=any_to_cmp(rbx,rax);}}i64 zfg=any_to_bit(rax,i64);if(zfg){{{{rax=any_to_dec(20,0);break;}}}}}}}}}}}}
#include "runtime-noinline.h"
}}}*pbx=rax;}}}{{i64 rsi=0;i64 rdi=3;p64 rsp;p64 rbp=sub_lit_new(rdi,&rsp);env_to_set(rbp,art);p64 art=rbp;{{{{pax=&rsp[0];*pax=rax;rax=str_to_any(_s7);pax[3]=rax;i64 rbx=rax;p64 pbx=pax;{rax=any_to_dec(1,0);*pbx=rax;}}}{{pax=&rsp[1];*pax=rax;rax=str_to_any(_s8);pax[3]=rax;i64 rbx=rax;p64 pbx=pax;{rax=any_to_dec(2,0);*pbx=rax;}}}{{pax=&rsp[2];*pax=rax;rax=str_to_any(_s15);pax[3]=rax;i64 rbx=rax;p64 pbx=pax;{rax=any_to_dec(3,0);*pbx=rax;}}}}env_to_set(rbp,0);rbp[0]=_ls1;rax=sub_to_any(rbp);}{p64 dsv=any_to_obj(rax,1);i64 dsc=len_to_get(dsv,i64);i64 rbx=rax;p64 pbx=dsv;{rax=str_to_any(_s7);static i64 rsi;p64 slt;rax=any_to_key(rax,rbx,&slt,pbx,&rsi,rsi,0);pax=slt;pax=&ars[28];*pax=rax;}{rax=str_to_any(_s8);static i64 rsi;p64 slt;rax=any_to_key(rax,rbx,&slt,pbx,&rsi,rsi,0);pax=slt;pax=&ars[29];*pax=rax;}{rax=str_to_any(_s15);static i64 rsi;p64 slt;rax=any_to_key(rax,rbx,&slt,pbx,&rsi,rsi,0);pax=slt;pax=&ars[30];*pax=rax;}}}}{{i64 rsi=0;i64 rdi=3;p64 rsp;p64 rbp=arr_lit_new(rdi,&rsp);len_to_set(rbp,rdi);{{{{rax=any_to_dec(1,0);}rsp[0]=rax;}{{rax=any_to_dec(2,0);}rsp[1]=rax;}{{rax=any_to_dec(3,0);}rsp[2]=rax;}}rax=mem_to_any(rbp);}{p64 dsv=any_to_obj(rax,1);i64 dsc=len_to_get(dsv,i64);i64 rbx=rax;p64 pbx=dsv;{rax=any_to_dec(0,0);{p64 slt;rax=any_to_idx(rax,rbx,&slt,0);pax=slt;}pax=&ars[31];*pax=rax;}{rax=any_to_dec(1,0);{p64 slt;rax=any_to_idx(rax,rbx,&slt,0);pax=slt;}pax=&ars[32];*pax=rax;}{rax=any_to_dec(2,0);{p64 slt;rax=any_to_idx(rax,rbx,&slt,0);pax=slt;}pax=&ars[33];*pax=rax;}}}}{{{{{pax=&ars[31];rax=*pax;i64 rbx=rax;p64 pbx=pax;{i64 _ii=(0LL);p64 slt;rax=any_to_idx_i(_ii,rbx,&slt,0);pax=slt;}}i64 rbx=rax;p64 pbx=pax;{i64 _ii=(1LL);p64 slt;rax=any_to_idx_i(_ii,rbx,&slt,0);pax=slt;}}i64 rbx=rax;p64 pbx=pax;{i64 _ii=(2LL);p64 slt;rax=any_to_idx_i(_ii,rbx,&slt,0);pax=slt;}}i64 rbx=rax;p64 pbx=pax;{{{{pax=&ars[31];rax=*pax;i64 rbx=rax;p64 pbx=pax;{i64 _ii=(0LL);p64 slt;rax=any_to_idx_i(_ii,rbx,&slt,0);pax=slt;}}i64 rbx=rax;p64 pbx=pax;{i64 _ii=(1LL);p64 slt;rax=any_to_idx_i(_ii,rbx,&slt,0);pax=slt;}}i64 rbx=rax;p64 pbx=pax;{i64 _ii=(2LL);p64 slt;rax=any_to_idx_i(_ii,rbx,&slt,0);pax=slt;}}rax=any_to_cmp(rbx,rax);}}}{i64 rsi=0;i64 rdi=37;i64 f2[43]={0};p64 rbp=f2;rbp[4]=296;p64 rsp=rbp+6;mem_to_set(rbp,rsp);len_to_set(rbp,rdi);env_to_set(rbp,art);p64 art=rbp;{{{{i64 tfg;volatile i64 tst=0;j64 tj1;j64 *tjp=ally_jmp;ally_jmp=&tj1;
#undef return
#define return rcx=rax;ally_longjmp(tj1,-1);
i64 tcr1=call_recv_get();switch(ally_setjmp(tj1)){case -1:tfg=-1;break;case 0:tfg=0;break;case 1:tfg=1;case 2:tfg=2;break;case 3:tfg=3;break;case 4:tfg=4;break;}if(tfg)call_recv_set(tcr1);if(!tst){tst=1;if(!tfg){{{{rax=any_to_dec(1,0);ally_throw(rax);}}}}}if(tst==1){tst=2;if(tfg>0){rax=ally_err;pax=art;eax=0;while(eax--)pax=env_to_get(pax,p64);pax=&mem_to_get(pax,p64)[34];*pax=rax;tfg=0;{{}}}if(tfg>0){if(ally_err==null){{pax=art;eax=0;while(eax--)pax=env_to_get(pax,p64);pax=&mem_to_get(pax,p64)[35];*pax=rax;i64 rbx=rax;p64 pbx=pax;{rax=any_to_dec(1,0);*pbx=rax;}}}else{rax=ally_err;pax=art;eax=0;while(eax--)pax=env_to_get(pax,p64);pax=&mem_to_get(pax,p64)[35];*pax=rax;}tfg=0;{{}}}if(tfg>0){rax=ally_err;pax=art;eax=0;while(eax--)pax=env_to_get(pax,p64);pax=&mem_to_get(pax,p64)[36];*pax=rax;{{pax=art;eax=0;while(eax--)pax=env_to_get(pax,p64);pax=&mem_to_get(pax,p64)[36];rax=*pax;i64 rbx=rax;p64 pbx=pax;{rax=any_to_dec(1,0);rax=any_to_gtn(rbx,rax);}}if(any_to_bit(rax,i64)){tfg=0;{{}}}}}}
#undef return
ally_jmp=tjp;if(tfg==2){if(ljt<0)ally_longjmp(*ally_jmp,2);else switch(ljc){}}if(tfg==3){if(ljt<0)ally_longjmp(*ally_jmp,3);else break;}if(tfg==4){if(ljt<0)ally_longjmp(*ally_jmp,4);else continue;}if(tfg>0)ally_throw(ally_err);if(tfg<0){rax=rcx;return rax;}}}}}}{{pax=&ars[1];rax=*pax;i64 rbx=rax;p64 pbx=pax;{i64 rsi=0;i64 rdi=1;p64 rbp=0;p64 rsp=arv+34;{{{{rax=str_to_any(_s17);}rsp[0]=rax;}}}pbx=any_to_obj(rbx,1);rax=fun_to_get(pbx,x64)(rdi,rsp,pbx);}}}{{pax=&ars[1];rax=*pax;i64 rbx=rax;p64 pbx=pax;{i64 rsi=0;i64 rdi=4;p64 rbp=0;p64 rsp=arv+34;{{{{pax=&ars[12];rax=*pax;}rsp[0]=rax;}{{pax=&ars[13];rax=*pax;}rsp[1]=rax;}{{pax=&ars[16];rax=*pax;}rsp[2]=rax;}{{pax=&ars[18];rax=*pax;}rsp[3]=rax;}}}pbx=any_to_obj(rbx,1);rax=fun_to_get(pbx,x64)(rdi,rsp,pbx);}}}{{pax=&ars[1];rax=*pax;i64 rbx=rax;p64 pbx=pax;{i64 rsi=0;i64 rdi=3;p64 rbp=0;p64 rsp=arv+34;{{{{{i64 _il6[1]={0};{rax=any_to_dec(10,0);_il6[0]=rax;}if(memo_load(1,_il6[0],0,1,&rax));else{p64 _iv6=arv;i64 _ia6[2];arv=_ia6;{{{{switch(0){default:pax=&_il6[0];rax=*pax;i64 zfg=0;i64 cfg=0;i64 sfg=rax;if(!cfg){rax=any_to_dec(0,0);i64 rbx=sfg;rax=any_to_cmp(rbx,rax);if(rax==true)zfg=cfg=1;}if(cfg){{i64 rbx=rax;p64 pbx=pax;{rax=any_to_dec(0,0);break;}}break;}if(!cfg){rax=any_to_dec(1,0);i64 rbx=sfg;rax=any_to_cmp(rbx,rax);if(rax==true)zfg=cfg=1;}if(cfg){{i64 rbx=rax;p64 pbx=pax;{rax=any_to_dec(1,0);break;}}break;}if(!zfg){{{pax=&ars[20];rax=*pax;i64 rbx=rax;p64 pbx=0;{i64 rsi=0;i64 rdi=1;p64 rbp=0;p64 rsp=arv+1;{{{{{pax=&_il6[0];rax=*pax;i64 rbx=rax;p64 pbx=pax;{rax=any_to_dec(1,0);rax=any_to_sub(rbx,rax);}}}rsp[0]=rax;}}}pbx=any_to_obj(rbx,1);rax=fun1_i(rdi,rsp,pbx);
#if !defined(__clang__) || defined(__TINYC__)
rax=ally_tail_finish(rax);
#endif
}}i64 rbx=rax;p64 pbx=pax;{{pax=&ars[20];rax=*pax;i64 rbx=rax;p64 pbx=0;{i64 rsi=0;i64 rdi=1;p64 rbp=0;p64 rsp=arv+1;{{{{{pax=&_il6[0];rax=*pax;i64 rbx=rax;p64 pbx=pax;{rax=any_to_dec(2,0);rax=any_to_sub(rbx,rax);}}}rsp[0]=rax;}}}pbx=any_to_obj(rbx,1);rax=fun1_i(rdi,rsp,pbx);
#if !defined(__clang__) || defined(__TINYC__)
rax=ally_tail_finish(rax);
#endif
}}rax=any_to_add(rbx,rax);}}zfg=1;}if(!zfg)rax=null;}}}}}_ie6:;arv=_iv6;}memo_save(1,_il6[0],0,1,rax);}}rsp[0]=rax;}{{{i64 _il7[3]={0};{{pax=&ars[21];rax=*pax;i64 rbx=rax;p64 pbx=0;{i64 rsi=0;i64 rdi=3;p64 rbp=0;p64 rsp=arv+37;{{{{rax=any_to_dec(1,0);}rsp[0]=rax;}{{rax=any_to_dec(2,0);}rsp[1]=rax;}{{rax=any_to_dec(3,0);}rsp[2]=rax;}}}pbx=any_to_obj(rbx,1);rax=fun2_i(rdi,rsp,pbx);
#if !defined(__clang__) || defined(__TINYC__)
rax=ally_tail_finish(rax);
#endif
}}_il7[0]=rax;}{{pax=&ars[21];rax=*pax;i64 rbx=rax;p64 pbx=0;{i64 rsi=0;i64 rdi=3;p64 rbp=0;p64 rsp=arv+37;{{{{rax=any_to_dec(4,0);}rsp[0]=rax;}{{rax=any_to_dec(5,0);}rsp[1]=rax;}{{rax=any_to_dec(6,0);}rsp[2]=rax;}}}pbx=any_to_obj(rbx,1);rax=fun2_i(rdi,rsp,pbx);
#if !defined(__clang__) || defined(__TINYC__)
rax=ally_tail_finish(rax);
#endif
}}_il7[1]=rax;}{{{{{{{{pax=&_il7[0];rax=*pax;i64 rbx=rax;p64 pbx=pax;{rax=str_to_any(_s10);pbx=any_to_obj(rbx,1);static i64 rsi;p64 slt;rax=any_to_key(rax,rbx,&slt,pbx,&rsi,rsi,0);pax=slt;}}i64 rbx=rax;p64 pbx=pax;{{pax=&_il7[1];rax=*pax;i64 rbx=rax;p64 pbx=pax;{rax=str_to_any(_s10);pbx=any_to_obj(rbx,1);static i64 rsi;p64 slt;rax=any_to_key(rax,rbx,&slt,pbx,&rsi,rsi,0);pax=slt;}}rax=any_to_mul(rbx,rax);}}i64 rbx=rax;p64 pbx=pax;{{{pax=&_il7[0];rax=*pax;i64 rbx=rax;p64 pbx=pax;{rax=str_to_any(_s11);pbx=any_to_obj(rbx,1);static i64 rsi;p64 slt;rax=any_to_key(rax,rbx,&slt,pbx,&rsi,rsi,0);pax=slt;}}i64 rbx=rax;p64 pbx=pax;{{pax=&_il7[1];rax=*pax;i64 rbx=rax;p64 pbx=pax;{rax=str_to_any(_s11);pbx=any_to_obj(rbx,1);static i64 rsi;p64 slt;rax=any_to_key(rax,rbx,&slt,pbx,&rsi,rsi,0);pax=slt;}}rax=any_to_mul(rbx,rax);}}rax=any_to_add(rbx,rax);}}i64 rbx=rax;p64 pbx=pax;{{{pax=&_il7[0];rax=*pax;i64 rbx=rax;p64 pbx=pax;{rax=str_to_any(_s12);pbx=any_to_obj(rbx,1);static i64 rsi;p64 slt;rax=any_to_key(rax,rbx,&slt,pbx,&rsi,rsi,0);pax=slt;}}i64 rbx=rax;p64 pbx=pax;{{pax=&_il7[1];rax=*pax;i64 rbx=rax;p64 pbx=pax;{rax=str_to_any(_s12);pbx=any_to_obj(rbx,1);static i64 rsi;p64 slt;rax=any_to_key(rax,rbx,&slt,pbx,&rsi,rsi,0);pax=slt;}}rax=any_to_mul(rbx,rax);}}rax=any_to_add(rbx,rax);}}goto _ie7;}}}}_ie7:;}}rsp[1]=rax;}{{{{pax=&ars[21];rax=*pax;i64 rbx=rax;p64 pbx=0;{i64 rsi=0;i64 rdi=3;p64 rbp=0;p64 rsp=arv+37;{{{{rax=any_to_dec(1,0);}rsp[0]=rax;}{{rax=any_to_dec(2,0);}rsp[1]=rax;}{{rax=any_to_dec(3,0);}rsp[2]=rax;}}}pbx=any_to_obj(rbx,1);rax=fun2_i(rdi,rsp,pbx);
#if !defined(__clang__) || defined(__TINYC__)
rax=ally_tail_finish(rax);
#endif
}}i64 _br=rax;static i64 _bf8;static i64 _bp8=-1;i64 rbx;p64 pbx=0;if(call_kept(_br,_bf8,_bp8))rbx=_bf8;else{rbx=_br;pbx=any_to_obj(rbx,1);rax=str_to_any(_s14);static i64 rsi;p64 slt;rax=any_to_key(rax,rbx,&slt,pbx,&rsi,rsi,0);pax=slt;rbx=call_keep(rax,slt,_br,&_bf8,&_bp8);}{i64 _sv8=call_recv_get();call_recv_set(_br);i64 rsi=0;i64 rdi=0;p64 rbp=0;p64 rsp=arv+37;{{}}pbx=any_to_obj(rbx,1);rax=fun_to_get(pbx,x64)(rdi,rsp,pbx);call_recv_set(_sv8);}}}rsp[2]=rax;}}}pbx=any_to_obj(rbx,1);rax=fun_to_get(pbx,x64)(rdi,rsp,pbx);}}}{{pax=&ars[1];rax=*pax;i64 rbx=rax;p64 pbx=pax;{i64 rsi=0;i64 rdi=7;p64 rbp=0;p64 rsp=arv+34;{{{{{pax=&ars[25];rax=*pax;i64 rbx=rax;p64 pbx=pax;{rax=str_to_any(_s7);pbx=any_to_obj(rbx,1);static i64 rsi;p64 slt;rax=any_to_key(rax,rbx,&slt,pbx,&rsi,rsi,0);pax=slt;}}}rsp[0]=rax;}{{{pax=&ars[25];rax=*pax;i64 rbx=rax;p64 pbx=pax;{rax=str_to_any(_s8);pbx=any_to_obj(rbx,1);static i64 rsi;p64 slt;rax=any_to_key(rax,rbx,&slt,pbx,&rsi,rsi,0);pax=slt;}}}rsp[1]=rax;}{{{pax=&ars[25];rax=*pax;i64 rbx=rax;p64 pbx=pax;{rax=str_to_any(_s15);pbx=any_to_obj(rbx,1);static i64 rsi;p64 slt;rax=any_to_key(rax,rbx,&slt,pbx,&rsi,rsi,0);pax=slt;}}}rsp[2]=rax;}{{pax=&ars[27];rax=*pax;}rsp[3]=rax;}{{pax=&ars[31];rax=*pax;}rsp[4]=rax;}{{pax=&ars[32];rax=*pax;}rsp[5]=rax;}{{pax=&ars[33];rax=*pax;}rsp[6]=rax;}}}pbx=any_to_obj(rbx,1);rax=fun_to_get(pbx,x64)(rdi,rsp,pbx);}}}{{pax=&ars[1];rax=*pax;i64 rbx=rax;p64 pbx=pax;{i64 rsi=0;i64 rdi=1;p64 rbp=0;p64 rsp=arv+34;{{{{{{{{pax=&ars[31];rax=*pax;i64 rbx=rax;p64 pbx=pax;{i64 _ii=(0LL);p64 slt;rax=any_to_idx_i(_ii,rbx,&slt,0);pax=slt;}}i64 rbx=rax;p64 pbx=pax;{i64 _ii=(1LL);p64 slt;rax=any_to_idx_i(_ii,rbx,&slt,0);pax=slt;}}i64 rbx=rax;p64 pbx=pax;{i64 _ii=(2LL);p64 slt;rax=any_to_idx_i(_ii,rbx,&slt,0);pax=slt;}}i64 rbx=rax;p64 pbx=pax;{{{{pax=&ars[31];rax=*pax;i64 rbx=rax;p64 pbx=pax;{i64 _ii=(0LL);p64 slt;rax=any_to_idx_i(_ii,rbx,&slt,0);pax=slt;}}i64 rbx=rax;p64 pbx=pax;{i64 _ii=(1LL);p64 slt;rax=any_to_idx_i(_ii,rbx,&slt,0);pax=slt;}}i64 rbx=rax;p64 pbx=pax;{i64 _ii=(2LL);p64 slt;rax=any_to_idx_i(_ii,rbx,&slt,0);pax=slt;}}rax=any_to_cmp(rbx,rax);}}}rsp[0]=rax;}}}pbx=any_to_obj(rbx,1);rax=fun_to_get(pbx,x64)(rdi,rsp,pbx);}}}}}}while(0);ally_loop_drain();return 0;}