#include "runtime.h"
static i64 _re[1];
static i64 _rs[8388608];
static c32 _c0[]={99,111,110,115,111,108,101,0};static i64 _s0[4]={0,(i64)_c0,(i64)(sizeof(_c0)/sizeof(c32)-1),(i64)&fun_of_str};
static c32 _c1[]={110,0};static i64 _s1[4]={0,(i64)_c1,(i64)(sizeof(_c1)/sizeof(c32)-1),(i64)&fun_of_str};
static c32 _c2[]={115,109,97,108,108,0};static i64 _s2[4]={0,(i64)_c2,(i64)(sizeof(_c2)/sizeof(c32)-1),(i64)&fun_of_str};
static c32 _c3[]={102,105,110,0};static i64 _s3[4]={0,(i64)_c3,(i64)(sizeof(_c3)/sizeof(c32)-1),(i64)&fun_of_str};
static c32 _c4[]={105,110,110,101,114,0};static i64 _s4[4]={0,(i64)_c4,(i64)(sizeof(_c4)/sizeof(c32)-1),(i64)&fun_of_str};
static c32 _c5[]={120,0};static i64 _s5[4]={0,(i64)_c5,(i64)(sizeof(_c5)/sizeof(c32)-1),(i64)&fun_of_str};
static c32 _c6[]={105,110,0};static i64 _s6[4]={0,(i64)_c6,(i64)(sizeof(_c6)/sizeof(c32)-1),(i64)&fun_of_str};
static c32 _c7[]={99,97,117,103,104,116,32,0};static i64 _s7[4]={0,(i64)_c7,(i64)(sizeof(_c7)/sizeof(c32)-1),(i64)&fun_of_str};
static c32 _c8[]={111,117,116,0};static i64 _s8[4]={0,(i64)_c8,(i64)(sizeof(_c8)/sizeof(c32)-1),(i64)&fun_of_str};
static c32 _c9[]={101,110,100,0};static i64 _s9[4]={0,(i64)_c9,(i64)(sizeof(_c9)/sizeof(c32)-1),(i64)&fun_of_str};
static c32 _c10[]={103,0};static i64 _s10[4]={0,(i64)_c10,(i64)(sizeof(_c10)/sizeof(c32)-1),(i64)&fun_of_str};
static c32 _c11[]={100,0};static i64 _s11[4]={0,(i64)_c11,(i64)(sizeof(_c11)/sizeof(c32)-1),(i64)&fun_of_str};
static c32 _c12[]={112,114,105,110,116,0};static i64 _s12[4]={0,(i64)_c12,(i64)(sizeof(_c12)/sizeof(c32)-1),(i64)&fun_of_str};
static c32 _c13[]={97,0};static i64 _s13[4]={0,(i64)_c13,(i64)(sizeof(_c13)/sizeof(c32)-1),(i64)&fun_of_str};
static c32 _c14[]={114,101,45,0};static i64 _s14[4]={0,(i64)_c14,(i64)(sizeof(_c14)/sizeof(c32)-1),(i64)&fun_of_str};
static c32 _c15[]={102,50,105,110,0};static i64 _s15[4]={0,(i64)_c15,(i64)(sizeof(_c15)/sizeof(c32)-1),(i64)&fun_of_str};
static c32 _c16[]={98,105,103,0};static i64 _s16[4]={0,(i64)_c16,(i64)(sizeof(_c16)/sizeof(c32)-1),(i64)&fun_of_str};
static c32 _c17[]={102,51,0};static i64 _s17[4]={0,(i64)_c17,(i64)(sizeof(_c17)/sizeof(c32)-1),(i64)&fun_of_str};
static c32 _c18[]={117,110,114,101,97,99,104,101,100,0};static i64 _s18[4]={0,(i64)_c18,(i64)(sizeof(_c18)/sizeof(c32)-1),(i64)&fun_of_str};
static c32 _c19[]={111,117,116,101,114,32,99,97,117,103,104,116,0};static i64 _s19[4]={0,(i64)_c19,(i64)(sizeof(_c19)/sizeof(c32)-1),(i64)&fun_of_str};
static i64 fun0(i64,p64,p64);static i64 fun0_i(i64,p64,p64);static i64 fun1(i64,p64,p64);static i64 fun1_i(i64,p64,p64);static i64 fun2(i64,p64,p64);static i64 fun2_i(i64,p64,p64);static i64 fun3(i64,p64,p64);static i64 fun3_i(i64,p64,p64);static i64 fun4(i64,p64,p64);static i64 fun4_i(i64,p64,p64);static i64 fun5(i64,p64,p64);static i64 fun5_i(i64,p64,p64);static i64 fun6(i64,p64,p64);static i64 fun6_i(i64,p64,p64);static i64 fun7(i64,p64,p64);static i64 fun7_i(i64,p64,p64);static i64 fun0_i(i64 arc,p64 arv,p64 art){art=env_to_get(art,p64);do{i64 rsi=0;i64 rdi=1;i64 f1[10]={0};p64 rbp=f1;rbp[4]=32;p64 rsp=rbp+6;mem_to_set(rbp,rsp);len_to_set(rbp,rdi);env_to_set(rbp,art);p64 art=rbp;{{{p64 agv=arv;{{{rax=0<arc?agv[0]:null;pax=art;eax=0;while(eax--)pax=env_to_get(pax,p64);pax=&mem_to_get(pax,p64)[0];*pax=rax;rax=str_to_any(_s1);pax[sub_cap(art)]=rax;}}}}{{{{i64 rsi=0;i64 rdi=2;i64 f2[8]={0};p64 rbp=f2;rbp[4]=16;p64 rsp=rbp+6;mem_to_set(rbp,rsp);len_to_set(rbp,rdi);env_to_set(rbp,art);p64 art=rbp;{{{{i64 tfg;volatile i64 tst=0;j64 tj1;j64 *tjp=ally_jmp;ally_jmp=&tj1;
#undef return
#define return rcx=rax;ally_longjmp(tj1,-1);
i64 tcr1=call_recv_get();switch(ally_setjmp(tj1)){case -1:tfg=-1;break;case 0:tfg=0;break;case 1:tfg=1;}if(tfg)call_recv_set(tcr1);if(!tst){tst=1;if(!tfg){i64 rsi=0;i64 rdi=0;i64 f3[6]={0};p64 rbp=f3;p64 rsp=rbp+6;{{{i64 rsi=0;i64 rdi=0;i64 f4[6]={0};p64 rbp=f4;p64 rsp=rbp+6;{{{{pax=art;eax=1;while(eax--)pax=env_to_get(pax,p64);pax=&mem_to_get(pax,p64)[0];rax=*pax;i64 rbx=rax;p64 pbx=pax;{rax=any_to_dec(1,0);rax=any_to_gtn(rbx,rax);}}i64 zfg=any_to_bit(rax,i64);if(zfg){{{{{pax=art;eax=1;while(eax--)pax=env_to_get(pax,p64);pax=&mem_to_get(pax,p64)[0];rax=*pax;i64 rbx=rax;p64 pbx=pax;{rax=any_to_dec(2,0);rax=any_to_mul(rbx,rax);}}return rax;}}}}}}}}{rax=str_to_any(_s2);ally_throw(rax);}}}}}if(tst==1){tst=2;if(tfg>0){rax=ally_err;pax=art;eax=0;while(eax--)pax=env_to_get(pax,p64);pax=&mem_to_get(pax,p64)[1];*pax=rax;tfg=0;{{{{rax=0;i64 rbx=rax;p64 pbx=pax;{rax=any_to_dec(1,0);rax=any_to_sub(rbx,rax);}}return rax;}}}}}
#undef return
ally_jmp=tjp;if(tfg>0)ally_throw(ally_err);if(tfg<0){rax=rcx;return rax;}}}}}}}}}}rbp=frame_to_heap(rbp);rax=sub_to_any(rbp);}fun_to_set(rbp,&fun0);}while(0);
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
static i64 fun1_i(i64 arc,p64 arv,p64 art){art=env_to_get(art,p64);do{i64 rsi=0;i64 rdi=1;i64 f5[10]={0};p64 rbp=f5;rbp[4]=32;p64 rsp=rbp+6;mem_to_set(rbp,rsp);len_to_set(rbp,rdi);env_to_set(rbp,art);p64 art=rbp;{{{p64 agv=arv;{{{rax=0<arc?agv[0]:null;pax=art;eax=0;while(eax--)pax=env_to_get(pax,p64);pax=&mem_to_get(pax,p64)[0];*pax=rax;rax=str_to_any(_s1);pax[sub_cap(art)]=rax;}}}}{{{{i64 rsi=0;i64 rdi=1;i64 f6[7]={0};p64 rbp=f6;rbp[4]=8;p64 rsp=rbp+6;mem_to_set(rbp,rsp);len_to_set(rbp,rdi);env_to_set(rbp,art);p64 art=rbp;{{{{i64 tfg;volatile i64 tst=0;j64 tj1;j64 *tjp=ally_jmp;ally_jmp=&tj1;
#undef return
#define return rcx=rax;ally_longjmp(tj1,-1);
i64 tcr1=call_recv_get();switch(ally_setjmp(tj1)){case -1:tfg=-1;break;case 0:tfg=0;break;case 1:tfg=1;}if(tfg)call_recv_set(tcr1);if(!tst){tst=1;if(!tfg){{{{{pax=art;eax=1;while(eax--)pax=env_to_get(pax,p64);pax=&mem_to_get(pax,p64)[0];rax=*pax;i64 rbx=rax;p64 pbx=pax;{rax=any_to_dec(1,0);rax=any_to_add(rbx,rax);}}return rax;}}}}}
#undef return
ally_jmp=tjp;{{{{{pax=&ars[1];rax=*pax;i64 rbx=rax;p64 pbx=pax;{{i64 rbx=rax;p64 pbx=pax;{pax=&ars[1];rax=*pax;rax=any_to_len(rbx,rax);}}{p64 slt;rax=any_to_idx(rax,rbx,&slt,pbx);pax=slt;}}}i64 rbx=rax;p64 pbx=pax;{{rax=str_to_any(_s3);i64 rbx=rax;p64 pbx=pax;{pax=art;eax=1;while(eax--)pax=env_to_get(pax,p64);pax=&mem_to_get(pax,p64)[0];rax=*pax;rax=any_to_add(rbx,rax);}}*pbx=rax;}}}}}if(tfg>0)ally_throw(ally_err);if(tfg<0){rax=rcx;return rax;}}}}}}{rax=any_to_dec(0,0);return rax;}}}}}rbp=frame_to_heap(rbp);rax=sub_to_any(rbp);}fun_to_set(rbp,&fun1);}while(0);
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
static i64 fun2_i(i64 arc,p64 arv,p64 art){art=env_to_get(art,p64);do{i64 rsi=0;i64 rdi=1;i64 f7[10]={0};p64 rbp=f7;rbp[4]=32;p64 rsp=rbp+6;mem_to_set(rbp,rsp);len_to_set(rbp,rdi);env_to_set(rbp,art);p64 art=rbp;{{{p64 agv=arv;{{{rax=0<arc?agv[0]:null;pax=art;eax=0;while(eax--)pax=env_to_get(pax,p64);pax=&mem_to_get(pax,p64)[0];*pax=rax;rax=str_to_any(_s1);pax[sub_cap(art)]=rax;}}}}{{{{i64 rsi=0;i64 rdi=2;i64 f8[8]={0};p64 rbp=f8;rbp[4]=16;p64 rsp=rbp+6;mem_to_set(rbp,rsp);len_to_set(rbp,rdi);env_to_set(rbp,art);p64 art=rbp;{{{{i64 tfg;volatile i64 tst=0;j64 tj1;j64 *tjp=ally_jmp;ally_jmp=&tj1;
#undef return
#define return rcx=rax;ally_longjmp(tj1,-1);
i64 tcr1=call_recv_get();switch(ally_setjmp(tj1)){case -1:tfg=-1;break;case 0:tfg=0;break;case 1:tfg=1;}if(tfg)call_recv_set(tcr1);if(!tst){tst=1;if(!tfg){i64 rsi=0;i64 rdi=0;i64 f9[6]={0};p64 rbp=f9;len_to_set(rbp,rdi);env_to_set(rbp,art);p64 art=rbp;{{{i64 rsi=0;i64 rdi=0;i64 f10[6]={0};p64 rbp=f10;len_to_set(rbp,rdi);env_to_set(rbp,art);p64 art=rbp;{{{{i64 tfg;volatile i64 tst=0;j64 tj2;j64 *tjp=ally_jmp;ally_jmp=&tj2;
#undef return
#define return rcx=rax;ally_longjmp(tj2,-1);
i64 tcr2=call_recv_get();switch(ally_setjmp(tj2)){case -1:tfg=-1;break;case 0:tfg=0;break;case 1:tfg=1;}if(tfg)call_recv_set(tcr2);if(!tst){tst=1;if(!tfg){i64 rsi=0;i64 rdi=0;i64 f11[6]={0};p64 rbp=f11;p64 rsp=rbp+6;{{{{{{{pax=art;eax=3;while(eax--)pax=env_to_get(pax,p64);pax=&mem_to_get(pax,p64)[0];rax=*pax;i64 rbx=rax;p64 pbx=pax;{rax=any_to_dec(1,0);rax=any_to_cmp(rbx,rax);}}i64 zfg=any_to_bit(rax,i64);if(zfg){{{{rax=str_to_any(_s4);return rax;}}}}}}}}{rax=str_to_any(_s5);ally_throw(rax);}}}}}
#undef return
#define return rcx=rax;ally_longjmp(tj1,-1);
ally_jmp=tjp;{{{{{pax=&ars[1];rax=*pax;i64 rbx=rax;p64 pbx=pax;{{i64 rbx=rax;p64 pbx=pax;{pax=&ars[1];rax=*pax;rax=any_to_len(rbx,rax);}}{p64 slt;rax=any_to_idx(rax,rbx,&slt,pbx);pax=slt;}}}i64 rbx=rax;p64 pbx=pax;{rax=str_to_any(_s6);*pbx=rax;}}}}}if(tfg>0)ally_throw(ally_err);if(tfg<0){rax=rcx;return rax;}}}}}}}}}}if(tst==1){tst=2;if(tfg>0){rax=ally_err;pax=art;eax=0;while(eax--)pax=env_to_get(pax,p64);pax=&mem_to_get(pax,p64)[1];*pax=rax;tfg=0;{{{{rax=str_to_any(_s7);i64 rbx=rax;p64 pbx=pax;{pax=art;eax=0;while(eax--)pax=env_to_get(pax,p64);pax=&mem_to_get(pax,p64)[1];rax=*pax;rax=any_to_add(rbx,rax);}}return rax;}}}}}
#undef return
ally_jmp=tjp;{{{{{pax=&ars[1];rax=*pax;i64 rbx=rax;p64 pbx=pax;{{i64 rbx=rax;p64 pbx=pax;{pax=&ars[1];rax=*pax;rax=any_to_len(rbx,rax);}}{p64 slt;rax=any_to_idx(rax,rbx,&slt,pbx);pax=slt;}}}i64 rbx=rax;p64 pbx=pax;{rax=str_to_any(_s8);*pbx=rax;}}}}}if(tfg>0)ally_throw(ally_err);if(tfg<0){rax=rcx;return rax;}}}}}}{rax=str_to_any(_s9);return rax;}}}}}rbp=frame_to_heap(rbp);rax=sub_to_any(rbp);}fun_to_set(rbp,&fun2);}while(0);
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
static i64 fun3_i(i64 arc,p64 arv,p64 art){art=env_to_get(art,p64);do{i64 rsi=0;i64 rdi=0;p64 rbp=new_to_get(0,8);blk_kind_set(rbp,KIND_ARR);p64 rsp=0;len_to_set(rbp,rdi);env_to_set(rbp,art);p64 art=rbp;{{{p64 agv=arv;{{}}}{{{{{{{{i64 tfg;volatile i64 tst=0;j64 tj1;j64 *tjp=ally_jmp;ally_jmp=&tj1;
#undef return
#define return rcx=rax;ally_longjmp(tj1,-1);
i64 tcr1=call_recv_get();switch(ally_setjmp(tj1)){case -1:tfg=-1;break;case 0:tfg=0;break;case 1:tfg=1;}if(tfg)call_recv_set(tcr1);if(!tst){tst=1;if(!tfg){{{{{pax=&arv[0];*pax=rax;i64 rbx=rax;p64 pbx=pax;{{p64 rbp=new_to_get(0,8);blk_kind_set(rbp,KIND_FUN);fun_to_set(rbp,&fun4);len_to_set(rbp,1);env_to_set(rbp,art);rax=fun_to_any(rbp);}*pbx=rax;}}}{{pax=&arv[0];rax=*pax;i64 rbx=rax;p64 pbx=0;{i64 rsi=0;i64 rdi=1;p64 rbp=0;p64 rsp=arv+1;{{{{rax=any_to_dec(4,0);}rsp[0]=rax;}}}pbx=any_to_obj(rbx,1);rax=fun4_i(rdi,rsp,pbx);
#if !defined(__clang__) || defined(__TINYC__)
rax=ally_tail_finish(rax);
#endif
}}return rax;}}}}}
#undef return
ally_jmp=tjp;{{{{{pax=&ars[1];rax=*pax;i64 rbx=rax;p64 pbx=pax;{{i64 rbx=rax;p64 pbx=pax;{pax=&ars[1];rax=*pax;rax=any_to_len(rbx,rax);}}{p64 slt;rax=any_to_idx(rax,rbx,&slt,pbx);pax=slt;}}}i64 rbx=rax;p64 pbx=pax;{rax=str_to_any(_s11);*pbx=rax;}}}}}if(tfg>0)ally_throw(ally_err);if(tfg<0){rax=rcx;return rax;}}}}}}}}}}sub_close(rbp);rax=sub_to_any(rbp);}fun_to_set(rbp,&fun3);}while(0);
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
static i64 fun4_i(i64 arc,p64 arv,p64 art){art=env_to_get(art,p64);do{i64 rsi=0;i64 rdi=1;i64 f12[7]={0};p64 rbp=f12;rbp[4]=8;p64 rsp=rbp+6;mem_to_set(rbp,rsp);len_to_set(rbp,rdi);env_to_set(rbp,art);p64 art=rbp;{{{p64 agv=arv;{{{rax=0<arc?agv[0]:null;pax=art;eax=0;while(eax--)pax=env_to_get(pax,p64);pax=&mem_to_get(pax,p64)[0];*pax=rax;}}}}{{{{i64 rsi=0;i64 rdi=1;i64 f13[7]={0};p64 rbp=f13;rbp[4]=8;p64 rsp=rbp+6;mem_to_set(rbp,rsp);len_to_set(rbp,rdi);env_to_set(rbp,art);p64 art=rbp;{{{{i64 tfg;volatile i64 tst=0;j64 tj1;j64 *tjp=ally_jmp;ally_jmp=&tj1;
#undef return
#define return rcx=rax;ally_longjmp(tj1,-1);
i64 tcr1=call_recv_get();switch(ally_setjmp(tj1)){case -1:tfg=-1;break;case 0:tfg=0;break;case 1:tfg=1;}if(tfg)call_recv_set(tcr1);if(!tst){tst=1;if(!tfg){{{{{pax=art;eax=1;while(eax--)pax=env_to_get(pax,p64);pax=&mem_to_get(pax,p64)[0];rax=*pax;i64 rbx=rax;p64 pbx=pax;{rax=any_to_dec(3,0);rax=any_to_mul(rbx,rax);}}return rax;}}}}}
#undef return
ally_jmp=tjp;{{{{{pax=&ars[1];rax=*pax;i64 rbx=rax;p64 pbx=pax;{{i64 rbx=rax;p64 pbx=pax;{pax=&ars[1];rax=*pax;rax=any_to_len(rbx,rax);}}{p64 slt;rax=any_to_idx(rax,rbx,&slt,pbx);pax=slt;}}}i64 rbx=rax;p64 pbx=pax;{rax=str_to_any(_s10);*pbx=rax;}}}}}if(tfg>0)ally_throw(ally_err);if(tfg<0){rax=rcx;return rax;}}}}}}}}}}}}while(0);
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
static i64 fun5_i(i64 arc,p64 arv,p64 art){art=env_to_get(art,p64);do{i64 rsi=0;i64 rdi=0;i64 f14[10]={0};p64 rbp=f14;rbp[4]=32;p64 rsp=rbp+6;mem_to_set(rbp,rsp);len_to_set(rbp,rdi);env_to_set(rbp,art);p64 art=rbp;{{{p64 agv=arv;{{}}}{{{{{{{{i64 tfg;volatile i64 tst=0;j64 tj1;j64 *tjp=ally_jmp;ally_jmp=&tj1;
#undef return
#define return rcx=rax;ally_longjmp(tj1,-1);
i64 tcr1=call_recv_get();switch(ally_setjmp(tj1)){case -1:tfg=-1;break;case 0:tfg=0;break;case 1:tfg=1;}if(tfg)call_recv_set(tcr1);if(!tst){tst=1;if(!tfg){{{{{pax=&arv[0];*pax=rax;i64 rbx=rax;p64 pbx=pax;{rax=any_to_dec(1,0);*pbx=rax;}}}}}}}if(tst==1){tst=2;if(tfg>0){rax=ally_err;pax=&arv[0];*pax=rax;tfg=0;{{{rax=any_to_dec(9,0);return rax;}}}}}
#undef return
ally_jmp=tjp;if(tfg>0)ally_throw(ally_err);if(tfg<0){rax=rcx;return rax;}}}}}}{rax=any_to_dec(5,0);return rax;}}}}}rbp=frame_to_heap(rbp);rax=sub_to_any(rbp);}fun_to_set(rbp,&fun5);}while(0);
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
static i64 fun6_i(i64 arc,p64 arv,p64 art){art=env_to_get(art,p64);do{i64 rsi=0;i64 rdi=0;i64 f15[10]={0};p64 rbp=f15;rbp[4]=32;p64 rsp=rbp+6;mem_to_set(rbp,rsp);len_to_set(rbp,rdi);env_to_set(rbp,art);p64 art=rbp;{{{p64 agv=arv;{{}}}{{{{i64 rsi=0;i64 rdi=1;i64 f16[7]={0};p64 rbp=f16;rbp[4]=8;p64 rsp=rbp+6;mem_to_set(rbp,rsp);len_to_set(rbp,rdi);env_to_set(rbp,art);p64 art=rbp;{{{{i64 tfg;volatile i64 tst=0;j64 tj1;j64 *tjp=ally_jmp;ally_jmp=&tj1;
#undef return
#define return rcx=rax;ally_longjmp(tj1,-1);
i64 tcr1=call_recv_get();switch(ally_setjmp(tj1)){case -1:tfg=-1;break;case 0:tfg=0;break;case 1:tfg=1;}if(tfg)call_recv_set(tcr1);if(!tst){tst=1;if(!tfg){{{{i64 rsi=0;i64 rdi=1;i64 f17[7]={0};p64 rbp=f17;rbp[4]=8;p64 rsp=rbp+6;mem_to_set(rbp,rsp);len_to_set(rbp,rdi);env_to_set(rbp,art);p64 art=rbp;{{{{i64 tfg;volatile i64 tst=0;j64 tj2;j64 *tjp=ally_jmp;ally_jmp=&tj2;
#undef return
#define return rcx=rax;ally_longjmp(tj2,-1);
i64 tcr2=call_recv_get();switch(ally_setjmp(tj2)){case -1:tfg=-1;break;case 0:tfg=0;break;case 1:tfg=1;}if(tfg)call_recv_set(tcr2);if(!tst){tst=1;if(!tfg){{{{rax=str_to_any(_s13);ally_throw(rax);}}}}}if(tst==1){tst=2;if(tfg>0){rax=ally_err;pax=art;eax=0;while(eax--)pax=env_to_get(pax,p64);pax=&mem_to_get(pax,p64)[0];*pax=rax;tfg=0;{{{{rax=str_to_any(_s14);i64 rbx=rax;p64 pbx=pax;{pax=art;eax=0;while(eax--)pax=env_to_get(pax,p64);pax=&mem_to_get(pax,p64)[0];rax=*pax;rax=any_to_add(rbx,rax);}}ally_throw(rax);}}}}}
#undef return
#define return rcx=rax;ally_longjmp(tj1,-1);
ally_jmp=tjp;{{{{{pax=&ars[1];rax=*pax;i64 rbx=rax;p64 pbx=pax;{{i64 rbx=rax;p64 pbx=pax;{pax=&ars[1];rax=*pax;rax=any_to_len(rbx,rax);}}{p64 slt;rax=any_to_idx(rax,rbx,&slt,pbx);pax=slt;}}}i64 rbx=rax;p64 pbx=pax;{rax=str_to_any(_s15);*pbx=rax;}}}}}if(tfg>0)ally_throw(ally_err);if(tfg<0){rax=rcx;return rax;}}}}}}}}}}if(tst==1){tst=2;if(tfg>0){rax=ally_err;pax=art;eax=0;while(eax--)pax=env_to_get(pax,p64);pax=&mem_to_get(pax,p64)[0];*pax=rax;tfg=0;{{{pax=art;eax=0;while(eax--)pax=env_to_get(pax,p64);pax=&mem_to_get(pax,p64)[0];rax=*pax;return rax;}}}}}
#undef return
ally_jmp=tjp;if(tfg>0)ally_throw(ally_err);if(tfg<0){rax=rcx;return rax;}}}}}}}}}}rbp=frame_to_heap(rbp);rax=sub_to_any(rbp);}fun_to_set(rbp,&fun6);}while(0);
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
static i64 fun7_i(i64 arc,p64 arv,p64 art){art=env_to_get(art,p64);do{i64 rsi=0;i64 rdi=0;i64 f18[10]={0};p64 rbp=f18;rbp[4]=32;p64 rsp=rbp+6;mem_to_set(rbp,rsp);len_to_set(rbp,rdi);env_to_set(rbp,art);p64 art=rbp;{{{p64 agv=arv;{{}}}{{{{i64 rsi=0;i64 rdi=1;i64 f19[7]={0};p64 rbp=f19;rbp[4]=8;p64 rsp=rbp+6;mem_to_set(rbp,rsp);len_to_set(rbp,rdi);env_to_set(rbp,art);p64 art=rbp;{{{{i64 tfg;volatile i64 tst=0;j64 tj1;j64 *tjp=ally_jmp;ally_jmp=&tj1;
#undef return
#define return rcx=rax;ally_longjmp(tj1,-1);
i64 tcr1=call_recv_get();switch(ally_setjmp(tj1)){case -1:tfg=-1;break;case 0:tfg=0;break;case 1:tfg=1;}if(tfg)call_recv_set(tcr1);if(!tst){tst=1;if(!tfg){{{{rax=any_to_dec(5,0);ally_throw(rax);}}}}}if(tst==1){tst=2;if(tfg>0){rax=ally_err;pax=art;eax=0;while(eax--)pax=env_to_get(pax,p64);pax=&mem_to_get(pax,p64)[0];*pax=rax;{{pax=art;eax=0;while(eax--)pax=env_to_get(pax,p64);pax=&mem_to_get(pax,p64)[0];rax=*pax;i64 rbx=rax;p64 pbx=pax;{rax=any_to_dec(10,0);rax=any_to_gtn(rbx,rax);}}if(any_to_bit(rax,i64)){tfg=0;{{{rax=str_to_any(_s16);return rax;}}}}}}}
#undef return
ally_jmp=tjp;{{{{{pax=&ars[1];rax=*pax;i64 rbx=rax;p64 pbx=pax;{{i64 rbx=rax;p64 pbx=pax;{pax=&ars[1];rax=*pax;rax=any_to_len(rbx,rax);}}{p64 slt;rax=any_to_idx(rax,rbx,&slt,pbx);pax=slt;}}}i64 rbx=rax;p64 pbx=pax;{rax=str_to_any(_s17);*pbx=rax;}}}}}if(tfg>0)ally_throw(ally_err);if(tfg<0){rax=rcx;return rax;}}}}}}{rax=str_to_any(_s18);return rax;}}}}}rbp=frame_to_heap(rbp);rax=sub_to_any(rbp);}fun_to_set(rbp,&fun7);}while(0);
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
int main(int argc, char** argv){_argc=argc;_argv=argv;art=(p64)_re;ars=(p64)_rs;ars_end=ars+sizeof(_rs)/sizeof(i64);are=(p64)_re;arv=ars+1033;do{{{{{i64 mod_v=mod_sys();p64 pbx=&mod_v;{p64 mod=any_to_obj(*pbx,1);rax=str_to_any(_s0);static i64 rsi;p64 slt;rax=any_to_key(rax,*pbx,&slt,mod,&rsi,rsi,0);pax=slt;pax=&ars[0];*pax=rax;}}}{{pax=&ars[1];*pax=rax;i64 rbx=rax;p64 pbx=pax;{i64 rsi=0;i64 rdi=0;p64 rsp;p64 rbp=arr_empty_new(8,&rsp);len_to_set(rbp,rdi);{{}rax=mem_to_any(rbp);}*pbx=rax;}}}{{pax=&ars[2];*pax=rax;i64 rbx=rax;p64 pbx=pax;{{p64 rbp=new_to_get(0,8);blk_kind_set(rbp,KIND_FUN);fun_to_set(rbp,&fun0);len_to_set(rbp,1);env_to_set(rbp,art);rax=fun_to_any(rbp);}*pbx=rax;}}}{{pax=&ars[3];*pax=rax;i64 rbx=rax;p64 pbx=pax;{{p64 rbp=new_to_get(0,8);blk_kind_set(rbp,KIND_FUN);fun_to_set(rbp,&fun1);len_to_set(rbp,1);env_to_set(rbp,art);rax=fun_to_any(rbp);}*pbx=rax;}}}{{pax=&ars[4];*pax=rax;i64 rbx=rax;p64 pbx=pax;{{p64 rbp=new_to_get(0,8);blk_kind_set(rbp,KIND_FUN);fun_to_set(rbp,&fun2);len_to_set(rbp,1);env_to_set(rbp,art);rax=fun_to_any(rbp);}*pbx=rax;}}}{{pax=&ars[5];*pax=rax;i64 rbx=rax;p64 pbx=pax;{{p64 rbp=new_to_get(0,8);blk_kind_set(rbp,KIND_FUN);fun_to_set(rbp,&fun3);len_to_set(rbp,0);env_to_set(rbp,art);rax=fun_to_any(rbp);}*pbx=rax;}}}{{pax=&ars[6];*pax=rax;i64 rbx=rax;p64 pbx=pax;{{p64 rbp=new_to_get(0,8);blk_kind_set(rbp,KIND_FUN);fun_to_set(rbp,&fun5);len_to_set(rbp,0);env_to_set(rbp,art);rax=fun_to_any(rbp);}*pbx=rax;}}}{{pax=&ars[0];rax=*pax;i64 _br=rax;static i64 _bf4;i64 rbx;p64 pbx=0;if(_bf4)rbx=_bf4;else{rbx=_br;pbx=any_to_obj(rbx,1);rax=str_to_any(_s12);static i64 rsi;p64 slt;rax=any_to_key(rax,rbx,&slt,pbx,&rsi,rsi,0);pax=slt;_bf4=rax;rbx=rax;}{i64 _sv4=call_recv_get();call_recv_set(_br);i64 rsi=0;i64 rdi=7;p64 rbp=0;p64 rsp=arv+7;{{{{{pax=&ars[2];rax=*pax;i64 rbx=rax;p64 pbx=0;{i64 rsi=0;i64 rdi=1;p64 rbp=0;p64 rsp=arv+14;{{{{rax=any_to_dec(5,0);}rsp[0]=rax;}}}pbx=any_to_obj(rbx,1);rax=fun0_i(rdi,rsp,pbx);
#if !defined(__clang__) || defined(__TINYC__)
rax=ally_tail_finish(rax);
#endif
}}}rsp[0]=rax;}{{{pax=&ars[2];rax=*pax;i64 rbx=rax;p64 pbx=0;{i64 rsi=0;i64 rdi=1;p64 rbp=0;p64 rsp=arv+14;{{{{rax=any_to_dec(0,0);}rsp[0]=rax;}}}pbx=any_to_obj(rbx,1);rax=fun0_i(rdi,rsp,pbx);
#if !defined(__clang__) || defined(__TINYC__)
rax=ally_tail_finish(rax);
#endif
}}}rsp[1]=rax;}{{{pax=&ars[3];rax=*pax;i64 rbx=rax;p64 pbx=0;{i64 rsi=0;i64 rdi=1;p64 rbp=0;p64 rsp=arv+14;{{{{rax=any_to_dec(3,0);}rsp[0]=rax;}}}pbx=any_to_obj(rbx,1);rax=fun1_i(rdi,rsp,pbx);
#if !defined(__clang__) || defined(__TINYC__)
rax=ally_tail_finish(rax);
#endif
}}}rsp[2]=rax;}{{{pax=&ars[4];rax=*pax;i64 rbx=rax;p64 pbx=0;{i64 rsi=0;i64 rdi=1;p64 rbp=0;p64 rsp=arv+14;{{{{rax=any_to_dec(1,0);}rsp[0]=rax;}}}pbx=any_to_obj(rbx,1);rax=fun2_i(rdi,rsp,pbx);
#if !defined(__clang__) || defined(__TINYC__)
rax=ally_tail_finish(rax);
#endif
}}}rsp[3]=rax;}{{{pax=&ars[4];rax=*pax;i64 rbx=rax;p64 pbx=0;{i64 rsi=0;i64 rdi=1;p64 rbp=0;p64 rsp=arv+14;{{{{rax=any_to_dec(2,0);}rsp[0]=rax;}}}pbx=any_to_obj(rbx,1);rax=fun2_i(rdi,rsp,pbx);
#if !defined(__clang__) || defined(__TINYC__)
rax=ally_tail_finish(rax);
#endif
}}}rsp[4]=rax;}{{{pax=&ars[5];rax=*pax;i64 rbx=rax;p64 pbx=0;{i64 rsi=0;i64 rdi=0;p64 rbp=0;p64 rsp=arv+14;{{}}pbx=any_to_obj(rbx,1);rax=fun3_i(rdi,rsp,pbx);
#if !defined(__clang__) || defined(__TINYC__)
rax=ally_tail_finish(rax);
#endif
}}}rsp[5]=rax;}{{{pax=&ars[6];rax=*pax;i64 rbx=rax;p64 pbx=0;{i64 rsi=0;i64 rdi=0;p64 rbp=0;p64 rsp=arv+14;{{}}pbx=any_to_obj(rbx,1);rax=fun5_i(rdi,rsp,pbx);
#if !defined(__clang__) || defined(__TINYC__)
rax=ally_tail_finish(rax);
#endif
}}}rsp[6]=rax;}}}pbx=any_to_obj(rbx,1);rax=fun_to_get(pbx,x64)(rdi,rsp,pbx);call_recv_set(_sv4);}}}{{pax=&ars[0];rax=*pax;i64 _br=rax;static i64 _bf5;i64 rbx;p64 pbx=0;if(_bf5)rbx=_bf5;else{rbx=_br;pbx=any_to_obj(rbx,1);rax=str_to_any(_s12);static i64 rsi;p64 slt;rax=any_to_key(rax,rbx,&slt,pbx,&rsi,rsi,0);pax=slt;_bf5=rax;rbx=rax;}{i64 _sv5=call_recv_get();call_recv_set(_br);i64 rsi=0;i64 rdi=1;p64 rbp=0;p64 rsp=arv+7;{{{{pax=&ars[1];rax=*pax;}rsp[0]=rax;}}}pbx=any_to_obj(rbx,1);rax=fun_to_get(pbx,x64)(rdi,rsp,pbx);call_recv_set(_sv5);}}}{{pax=&ars[7];*pax=rax;i64 rbx=rax;p64 pbx=pax;{{p64 rbp=new_to_get(0,8);blk_kind_set(rbp,KIND_FUN);fun_to_set(rbp,&fun6);len_to_set(rbp,0);env_to_set(rbp,art);rax=fun_to_any(rbp);}*pbx=rax;}}}{{pax=&ars[8];*pax=rax;i64 rbx=rax;p64 pbx=pax;{{p64 rbp=new_to_get(0,8);blk_kind_set(rbp,KIND_FUN);fun_to_set(rbp,&fun7);len_to_set(rbp,0);env_to_set(rbp,art);rax=fun_to_any(rbp);}*pbx=rax;}}}{{pax=&ars[0];rax=*pax;i64 _br=rax;static i64 _bf7;i64 rbx;p64 pbx=0;if(_bf7)rbx=_bf7;else{rbx=_br;pbx=any_to_obj(rbx,1);rax=str_to_any(_s12);static i64 rsi;p64 slt;rax=any_to_key(rax,rbx,&slt,pbx,&rsi,rsi,0);pax=slt;_bf7=rax;rbx=rax;}{i64 _sv7=call_recv_get();call_recv_set(_br);i64 rsi=0;i64 rdi=1;p64 rbp=0;p64 rsp=arv+9;{{{{{pax=&ars[7];rax=*pax;i64 rbx=rax;p64 pbx=0;{i64 rsi=0;i64 rdi=0;p64 rbp=0;p64 rsp=arv+10;{{}}pbx=any_to_obj(rbx,1);rax=fun6_i(rdi,rsp,pbx);
#if !defined(__clang__) || defined(__TINYC__)
rax=ally_tail_finish(rax);
#endif
}}}rsp[0]=rax;}}}pbx=any_to_obj(rbx,1);rax=fun_to_get(pbx,x64)(rdi,rsp,pbx);call_recv_set(_sv7);}}}{i64 rsi=0;i64 rdi=10;i64 f20[16]={0};p64 rbp=f20;rbp[4]=80;p64 rsp=rbp+6;mem_to_set(rbp,rsp);len_to_set(rbp,rdi);env_to_set(rbp,art);p64 art=rbp;{{{{i64 tfg;volatile i64 tst=0;j64 tj1;j64 *tjp=ally_jmp;ally_jmp=&tj1;
#undef return
#define return rcx=rax;ally_longjmp(tj1,-1);
i64 tcr1=call_recv_get();switch(ally_setjmp(tj1)){case -1:tfg=-1;break;case 0:tfg=0;break;case 1:tfg=1;}if(tfg)call_recv_set(tcr1);if(!tst){tst=1;if(!tfg){{{{{pax=&ars[0];rax=*pax;i64 _br=rax;static i64 _bf8;i64 rbx;p64 pbx=0;if(_bf8)rbx=_bf8;else{rbx=_br;pbx=any_to_obj(rbx,1);rax=str_to_any(_s12);static i64 rsi;p64 slt;rax=any_to_key(rax,rbx,&slt,pbx,&rsi,rsi,0);pax=slt;_bf8=rax;rbx=rax;}{i64 _sv8=call_recv_get();call_recv_set(_br);i64 rsi=0;i64 rdi=1;p64 rbp=0;p64 rsp=arv+0;{{{{{pax=&ars[8];rax=*pax;i64 rbx=rax;p64 pbx=0;{i64 rsi=0;i64 rdi=0;p64 rbp=0;p64 rsp=arv+1;{{}}pbx=any_to_obj(rbx,1);rax=fun7_i(rdi,rsp,pbx);
#if !defined(__clang__) || defined(__TINYC__)
rax=ally_tail_finish(rax);
#endif
}}}rsp[0]=rax;}}}pbx=any_to_obj(rbx,1);rax=fun_to_get(pbx,x64)(rdi,rsp,pbx);call_recv_set(_sv8);}}}}}}}if(tst==1){tst=2;if(tfg>0){rax=ally_err;pax=art;eax=0;while(eax--)pax=env_to_get(pax,p64);pax=&mem_to_get(pax,p64)[9];*pax=rax;tfg=0;{{{{pax=&ars[0];rax=*pax;i64 _br=rax;static i64 _bf9;i64 rbx;p64 pbx=0;if(_bf9)rbx=_bf9;else{rbx=_br;pbx=any_to_obj(rbx,1);rax=str_to_any(_s12);static i64 rsi;p64 slt;rax=any_to_key(rax,rbx,&slt,pbx,&rsi,rsi,0);pax=slt;_bf9=rax;rbx=rax;}{i64 _sv9=call_recv_get();call_recv_set(_br);i64 rsi=0;i64 rdi=2;p64 rbp=0;p64 rsp=arv+10;{{{{rax=str_to_any(_s19);}rsp[0]=rax;}{{pax=art;eax=0;while(eax--)pax=env_to_get(pax,p64);pax=&mem_to_get(pax,p64)[9];rax=*pax;}rsp[1]=rax;}}}pbx=any_to_obj(rbx,1);rax=fun_to_get(pbx,x64)(rdi,rsp,pbx);call_recv_set(_sv9);}}}}}}}
#undef return
ally_jmp=tjp;if(tfg>0)ally_throw(ally_err);if(tfg<0){rax=rcx;return rax;}}}}}}{{pax=&ars[0];rax=*pax;i64 _br=rax;static i64 _bf10;i64 rbx;p64 pbx=0;if(_bf10)rbx=_bf10;else{rbx=_br;pbx=any_to_obj(rbx,1);rax=str_to_any(_s12);static i64 rsi;p64 slt;rax=any_to_key(rax,rbx,&slt,pbx,&rsi,rsi,0);pax=slt;_bf10=rax;rbx=rax;}{i64 _sv10=call_recv_get();call_recv_set(_br);i64 rsi=0;i64 rdi=1;p64 rbp=0;p64 rsp=arv+9;{{{{pax=&ars[1];rax=*pax;}rsp[0]=rax;}}}pbx=any_to_obj(rbx,1);rax=fun_to_get(pbx,x64)(rdi,rsp,pbx);call_recv_set(_sv10);}}}}}}while(0);ally_loop_drain();return 0;}