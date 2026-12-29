#include "runtime.h"
static i64 _re[1];
static i64 _rs[8388608];
static c32 _c0[]={99,111,110,115,111,108,101,0};static i64 _s0[4]={0,(i64)_c0,(i64)(sizeof(_c0)/sizeof(c32)-1),(i64)&fun_of_str};
static c32 _c1[]={110,97,109,101,0};static i64 _s1[4]={0,(i64)_c1,(i64)(sizeof(_c1)/sizeof(c32)-1),(i64)&fun_of_str};
static c32 _c2[]={98,111,100,121,0};static i64 _s2[4]={0,(i64)_c2,(i64)(sizeof(_c2)/sizeof(c32)-1),(i64)&fun_of_str};
static c32 _c3[]={112,114,105,110,116,0};static i64 _s3[4]={0,(i64)_c3,(i64)(sizeof(_c3)/sizeof(c32)-1),(i64)&fun_of_str};
static c32 _c4[]={110,0};static i64 _s4[4]={0,(i64)_c4,(i64)(sizeof(_c4)/sizeof(c32)-1),(i64)&fun_of_str};
static c32 _c5[]={102,105,98,0};static i64 _s5[4]={0,(i64)_c5,(i64)(sizeof(_c5)/sizeof(c32)-1),(i64)&fun_of_str};
static c32 _c6[]={115,116,114,105,110,103,0};static i64 _s6[4]={0,(i64)_c6,(i64)(sizeof(_c6)/sizeof(c32)-1),(i64)&fun_of_str};
static c32 _c7[]={0};static i64 _s7[4]={0,(i64)_c7,(i64)(sizeof(_c7)/sizeof(c32)-1),(i64)&fun_of_str};
static c32 _c8[]={120,0};static i64 _s8[4]={0,(i64)_c8,(i64)(sizeof(_c8)/sizeof(c32)-1),(i64)&fun_of_str};
static c32 _c9[]={100,105,99,116,105,111,110,97,114,121,0};static i64 _s9[4]={0,(i64)_c9,(i64)(sizeof(_c9)/sizeof(c32)-1),(i64)&fun_of_str};
static c32 _c10[]={107,0};static i64 _s10[4]={0,(i64)_c10,(i64)(sizeof(_c10)/sizeof(c32)-1),(i64)&fun_of_str};
static i64 fun0(i64,p64,p64);static i64 fun0_i(i64,p64,p64);static i64 fun1(i64,p64,p64);static i64 fun1_i(i64,p64,p64);static i64 fun2(i64,p64,p64);static i64 fun2_i(i64,p64,p64);static i64 fun3(i64,p64,p64);static i64 fun3_i(i64,p64,p64);static i64 fun4(i64,p64,p64);static i64 fun4_i(i64,p64,p64);static i64 fun0_i(i64 arc,p64 arv,p64 art){art=env_to_get(art,p64);i64 rax=0;p64 pax=0;i08 eax=0;do{i64 rsi=0;i64 rdi=2;i64 f1[10]={0};p64 rbp=f1;p64 rsp=rbp+6;{{{p64 agv=arv;{{{rax=0<arc?agv[0]:null;pax=&f1[6];*pax=rax;rax=str_to_any(_s1);pax[2]=rax;}{rax=1<arc?agv[1]:null;pax=&f1[7];*pax=rax;rax=str_to_any(_s2);pax[2]=rax;}}}}{{{{{pax=&ars[0];rax=*pax;i64 _br=rax;static i64 _bf0;i64 rbx;p64 pbx=0;if(_bf0)rbx=_bf0;else{rbx=_br;pbx=any_to_obj(rbx,1);rax=str_to_any(_s3);static i64 rsi;p64 slt;rax=any_to_key(rax,rbx,&slt,pbx,&rsi,rsi,0);pax=slt;_bf0=rax;rbx=rax;}{i64 _sv0=call_recv_get();call_recv_set(_br);i64 rsi=0;i64 rdi=2;p64 rbp=0;p64 rsp=arv+2;{{{{pax=&f1[6];rax=*pax;}rsp[0]=rax;}{{{pax=&f1[7];rax=*pax;i64 rbx=rax;p64 pbx=pax;{i64 rsi=0;i64 rdi=0;p64 rbp=0;p64 rsp=arv+4;{{}}pbx=any_to_obj(rbx,1);rax=fun_to_get(pbx,x64)(rdi,rsp,pbx);}}}rsp[1]=rax;}}}pbx=any_to_obj(rbx,1);rax=fun_to_get(pbx,x64)(rdi,rsp,pbx);call_recv_set(_sv0);}}}}}}}rbp[4]=32;mem_to_set(rbp,rbp+6);len_to_set(rbp,2);env_to_set(rbp,art);rbp=frame_to_heap(rbp);rax=sub_to_any(rbp);}fun_to_set(rbp,&fun0);}while(0);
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
static i64 fun1_i(i64 arc,p64 arv,p64 art){art=env_to_get(art,p64);i64 rax=0;p64 pax=0;i08 eax=0;do{i64 rsi=0;i64 rdi=1;i64 f2[10]={0};p64 rbp=f2;p64 rsp=rbp+6;{{{p64 agv=arv;{{{rax=0<arc?agv[0]:null;pax=&f2[6];*pax=rax;rax=str_to_any(_s4);pax[2]=rax;}}}}{{{{i64 rsi=0;i64 rdi=1;i64 f3[7]={0};p64 rbp=f3;p64 rsp=rbp+6;{{{{pax=&f2[6];rax=*pax;i64 rbx=rax;p64 pbx=pax;{rax=any_to_dec(2,0);rax=any_to_ltn(rbx,rax);}}i64 zfg=any_to_bit(rax,i64);if(zfg){{{{pax=&f2[6];rax=*pax;return rax;}}}}}}}}{{{i64 _il2[1]={0};{{pax=&f2[6];rax=*pax;i64 rbx=rax;p64 pbx=pax;{rax=any_to_dec(1,0);rax=any_to_sub(rbx,rax);}}_il2[0]=rax;}if(memo_load(1,_il2[0],0,1,&rax));else{p64 _iv2=arv;i64 _ia2[2];arv=_ia2;{{{{i64 rsi=0;i64 rdi=1;i64 f4[7]={0};p64 rbp=f4;p64 rsp=rbp+6;{{{{pax=&_il2[0];rax=*pax;i64 rbx=rax;p64 pbx=pax;{rax=any_to_dec(2,0);rax=any_to_ltn(rbx,rax);}}i64 zfg=any_to_bit(rax,i64);if(zfg){{{{pax=&_il2[0];rax=*pax;goto _ie2;}}}}}}}}{{{pax=&ars[2];rax=*pax;i64 rbx=rax;p64 pbx=0;{i64 rsi=0;i64 rdi=1;p64 rbp=0;p64 rsp=arv+1;{{{{{pax=&_il2[0];rax=*pax;i64 rbx=rax;p64 pbx=pax;{rax=any_to_dec(1,0);rax=any_to_sub(rbx,rax);}}}rsp[0]=rax;}}}pbx=any_to_obj(rbx,1);rax=fun1_i(rdi,rsp,pbx);
#if !defined(__clang__) || defined(__TINYC__)
rax=ally_tail_finish(rax);
#endif
}}i64 rbx=rax;p64 pbx=pax;{{pax=&ars[2];rax=*pax;i64 rbx=rax;p64 pbx=0;{i64 rsi=0;i64 rdi=1;p64 rbp=0;p64 rsp=arv+1;{{{{{pax=&_il2[0];rax=*pax;i64 rbx=rax;p64 pbx=pax;{rax=any_to_dec(2,0);rax=any_to_sub(rbx,rax);}}}rsp[0]=rax;}}}pbx=any_to_obj(rbx,1);rax=fun1_i(rdi,rsp,pbx);
#if !defined(__clang__) || defined(__TINYC__)
rax=ally_tail_finish(rax);
#endif
}}rax=any_to_add(rbx,rax);}}goto _ie2;}}}}_ie2:;arv=_iv2;}memo_save(1,_il2[0],0,1,rax);}i64 rbx=rax;p64 pbx=pax;{{i64 _il7[1]={0};{{pax=&f2[6];rax=*pax;i64 rbx=rax;p64 pbx=pax;{rax=any_to_dec(2,0);rax=any_to_sub(rbx,rax);}}_il7[0]=rax;}if(memo_load(1,_il7[0],0,1,&rax));else{p64 _iv7=arv;i64 _ia7[2];arv=_ia7;{{{{i64 rsi=0;i64 rdi=1;i64 f5[7]={0};p64 rbp=f5;p64 rsp=rbp+6;{{{{pax=&_il7[0];rax=*pax;i64 rbx=rax;p64 pbx=pax;{rax=any_to_dec(2,0);rax=any_to_ltn(rbx,rax);}}i64 zfg=any_to_bit(rax,i64);if(zfg){{{{pax=&_il7[0];rax=*pax;goto _ie7;}}}}}}}}{{{pax=&ars[2];rax=*pax;i64 rbx=rax;p64 pbx=0;{i64 rsi=0;i64 rdi=1;p64 rbp=0;p64 rsp=arv+1;{{{{{pax=&_il7[0];rax=*pax;i64 rbx=rax;p64 pbx=pax;{rax=any_to_dec(1,0);rax=any_to_sub(rbx,rax);}}}rsp[0]=rax;}}}pbx=any_to_obj(rbx,1);rax=fun1_i(rdi,rsp,pbx);
#if !defined(__clang__) || defined(__TINYC__)
rax=ally_tail_finish(rax);
#endif
}}i64 rbx=rax;p64 pbx=pax;{{pax=&ars[2];rax=*pax;i64 rbx=rax;p64 pbx=0;{i64 rsi=0;i64 rdi=1;p64 rbp=0;p64 rsp=arv+1;{{{{{pax=&_il7[0];rax=*pax;i64 rbx=rax;p64 pbx=pax;{rax=any_to_dec(2,0);rax=any_to_sub(rbx,rax);}}}rsp[0]=rax;}}}pbx=any_to_obj(rbx,1);rax=fun1_i(rdi,rsp,pbx);
#if !defined(__clang__) || defined(__TINYC__)
rax=ally_tail_finish(rax);
#endif
}}rax=any_to_add(rbx,rax);}}goto _ie7;}}}}_ie7:;arv=_iv7;}memo_save(1,_il7[0],0,1,rax);}rax=any_to_add(rbx,rax);}}return rax;}}}}}rbp[4]=32;mem_to_set(rbp,rbp+6);len_to_set(rbp,1);env_to_set(rbp,art);rbp=frame_to_heap(rbp);rax=sub_to_any(rbp);}fun_to_set(rbp,&fun1);}while(0);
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
static i64 fun2_i(i64 arc,p64 arv,p64 art){art=env_to_get(art,p64);i64 rax=0;p64 pax=0;i08 eax=0;do{{{{p64 agv=arv;{{}}}_ts1:;{{{{{pax=&ars[2];rax=*pax;i64 rbx=rax;p64 pbx=0;{i64 rsi=0;i64 rdi=1;p64 rbp=0;p64 rsp=arv+0;{{{{rax=any_to_dec(35,0);}rsp[0]=rax;}}}pbx=any_to_obj(rbx,1);rax=fun1_i(rdi,rsp,pbx);
#if !defined(__clang__) || defined(__TINYC__)
rax=ally_tail_finish(rax);
#endif
}}return rax;}}}}}}}while(0);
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
static i64 fun3_i(i64 arc,p64 arv,p64 art){art=env_to_get(art,p64);i64 rax=0;p64 pax=0;i08 eax=0;do{i64 rsi=0;i64 rdi=1;i64 f6[7]={0};p64 rbp=f6;p64 rsp=rbp+6;{{{p64 agv=arv;{{}}}_ts2:;{{{{{pax=&f6[6];*pax=rax;i64 rbx=rax;p64 pbx=pax;{rax=any_to_dec(0,0);*pbx=rax;}}}{i64 rsi=0;i64 rdi=2;i64 f7[8]={0};p64 rbp=f7;p64 rsp=rbp+6;{{{{i64 rsi=0;i64 rdi=0;p64 rbp=0;{pax=&f7[7];*pax=rax;i64 rbx=rax;p64 pbx=pax;{rax=any_to_dec(0,0);*pbx=rax;}}while(1){{pax=&f7[7];rax=*pax;i64 rbx=rax;p64 pbx=pax;{rax=any_to_dec(5,0);rax=any_to_ltn(rbx,rax);}}i64 zfg=any_to_bit(rax,i64);if(!zfg)break;{i64 rsi=0;i64 rdi=3;i64 f8[9]={0};p64 rbp=f8;p64 rsp=rbp+6;{{{{pax=&f8[8];*pax=rax;i64 rbx=rax;p64 pbx=pax;{rax=str_to_any(_s7);*pbx=rax;}}}{i64 rsi=0;i64 rdi=4;i64 f9[10]={0};p64 rbp=f9;p64 rsp=rbp+6;{{{{i64 rsi=0;i64 rdi=0;p64 rbp=0;{pax=&f9[9];*pax=rax;i64 rbx=rax;p64 pbx=pax;{rax=any_to_dec(0,0);*pbx=rax;}}while(1){{pax=&f9[9];rax=*pax;i64 rbx=rax;p64 pbx=pax;{rax=any_to_dec(2000000,0);rax=any_to_ltn(rbx,rax);}}i64 zfg=any_to_bit(rax,i64);if(!zfg)break;{{{{{pax=&f8[8];rax=*pax;i64 rbx=rax;p64 pbx=pax;{rax=str_to_any(_s8);rax=any_to_add(rbx,rax);*pbx=rax;}}}}}}{pax=&f9[9];rax=*pax;i64 rbx=rax;p64 pbx=pax;{rbx=*pax=any_to_add(rbx,any_to_dec(1,0));}}}}}}}}{{pax=&f6[6];rax=*pax;i64 rbx=rax;p64 pbx=pax;{{i64 rbx=rax;p64 pbx=pax;{pax=&f8[8];rax=*pax;rax=any_to_len(rbx,rax);}}rax=any_to_add(rbx,rax);*pbx=rax;}}}}}}{pax=&f7[7];rax=*pax;i64 rbx=rax;p64 pbx=pax;{rbx=*pax=any_to_add(rbx,any_to_dec(1,0));}}}}}}}}{pax=&f6[6];rax=*pax;return rax;}}}}}}}while(0);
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
static i64 fun4_i(i64 arc,p64 arv,p64 art){art=env_to_get(art,p64);i64 rax=0;p64 pax=0;i08 eax=0;do{i64 rsi=0;i64 rdi=1;i64 f10[7]={0};p64 rbp=f10;p64 rsp=rbp+6;{{{p64 agv=arv;{{}}}{{{{{pax=&f10[6];*pax=rax;i64 rbx=rax;p64 pbx=pax;{rax=any_to_dec(0,0);*pbx=rax;}}}{i64 rsi=0;i64 rdi=2;i64 f11[8]={0};p64 rbp=f11;p64 rsp=rbp+6;{{{{i64 rsi=0;i64 rdi=0;p64 rbp=0;{pax=&f11[7];*pax=rax;i64 rbx=rax;p64 pbx=pax;{rax=any_to_dec(0,0);*pbx=rax;}}while(1){{pax=&f11[7];rax=*pax;i64 rbx=rax;p64 pbx=pax;{rax=any_to_dec(9,0);rax=any_to_ltn(rbx,rax);}}i64 zfg=any_to_bit(rax,i64);if(!zfg)break;{i64 rsi=0;i64 rdi=3;i64 f12[9]={0};p64 rbp=f12;p64 rsp=rbp+6;{{{{pax=&f12[8];*pax=rax;i64 rbx=rax;p64 pbx=pax;{i64 rsi=0;i64 rdi=0;p64 rsp;p64 rbp=sub_cap_new(rdi,1,&rsp);len_to_set(rbp,rdi);env_to_set(rbp,art);p64 art=rbp;{{}env_to_set(rbp,0);rax=sub_to_any(rbp);}*pbx=rax;}}}{i64 rsi=0;i64 rdi=4;i64 f13[10]={0};p64 rbp=f13;p64 rsp=rbp+6;{{{{i64 rsi=0;i64 rdi=0;p64 rbp=0;{pax=&f13[9];*pax=rax;i64 rbx=rax;p64 pbx=pax;{rax=any_to_dec(0,0);*pbx=rax;}}while(1){{pax=&f13[9];rax=*pax;i64 rbx=rax;p64 pbx=pax;{rax=any_to_dec(80000,0);rax=any_to_ltn(rbx,rax);}}i64 zfg=any_to_bit(rax,i64);if(!zfg)break;{{{{{{pax=&f12[8];rax=*pax;i64 rbx=rax;p64 pbx=pax;{{rax=str_to_any(_s10);i64 rbx=rax;p64 pbx=pax;{pax=&f13[9];rax=*pax;rax=any_to_add(rbx,rax);}}{p64 slt;rax=any_to_idx(rax,rbx,&slt,pbx);pax=slt;}}}i64 rbx=rax;p64 pbx=pax;{pax=&f13[9];rax=*pax;*pbx=rax;}}}}}}{pax=&f13[9];rax=*pax;i64 rbx=rax;p64 pbx=pax;{rbx=*pax=any_to_add(rbx,any_to_dec(1,0));}}}}}}}}{i64 rsi=0;i64 rdi=4;i64 f14[10]={0};p64 rbp=f14;p64 rsp=rbp+6;{{{{i64 rsi=0;i64 rdi=0;p64 rbp=0;{pax=&f14[9];*pax=rax;i64 rbx=rax;p64 pbx=pax;{rax=any_to_dec(0,0);*pbx=rax;}}while(1){{pax=&f14[9];rax=*pax;i64 rbx=rax;p64 pbx=pax;{rax=any_to_dec(80000,0);rax=any_to_ltn(rbx,rax);}}i64 zfg=any_to_bit(rax,i64);if(!zfg)break;{{{{{pax=&f10[6];rax=*pax;i64 rbx=rax;p64 pbx=pax;{{pax=&f12[8];rax=*pax;i64 rbx=rax;p64 pbx=pax;{{rax=str_to_any(_s10);i64 rbx=rax;p64 pbx=pax;{pax=&f14[9];rax=*pax;rax=any_to_add(rbx,rax);}}{p64 slt;rax=any_to_idx(rax,rbx,&slt,0);pax=slt;}}}rax=any_to_add(rbx,rax);*pbx=rax;}}}}}}{pax=&f14[9];rax=*pax;i64 rbx=rax;p64 pbx=pax;{rbx=*pax=any_to_add(rbx,any_to_dec(1,0));}}}}}}}}}}}{pax=&f11[7];rax=*pax;i64 rbx=rax;p64 pbx=pax;{rbx=*pax=any_to_add(rbx,any_to_dec(1,0));}}}}}}}}{pax=&f10[6];rax=*pax;return rax;}}}}}}}while(0);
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
int main(int argc, char** argv){i64 rax=0;p64 pax=0;i08 eax=0;_argc=argc;_argv=argv;art=(p64)_re;ars=(p64)_rs;ars_end=ars+sizeof(_rs)/sizeof(i64);are=(p64)_re;arv=ars+1027;do{{{{{i64 mod_v=mod_sys();p64 pbx=&mod_v;{p64 mod=any_to_obj(*pbx,1);rax=str_to_any(_s0);static i64 rsi;p64 slt;rax=any_to_key(rax,*pbx,&slt,mod,&rsi,rsi,0);pax=slt;pax=&ars[0];*pax=rax;}}}{{pax=&ars[1];*pax=rax;i64 rbx=rax;p64 pbx=pax;{{p64 rbp=new_to_get(0,8);blk_kind_set(rbp,KIND_FUN);fun_to_set(rbp,&fun0);len_to_set(rbp,2);env_to_set(rbp,art);rax=fun_to_any(rbp);}*pbx=rax;}}}{{pax=&ars[2];*pax=rax;i64 rbx=rax;p64 pbx=pax;{{p64 rbp=new_to_get(0,8);blk_kind_set(rbp,KIND_FUN);fun_to_set(rbp,&fun1);len_to_set(rbp,1);env_to_set(rbp,art);rax=fun_to_any(rbp);}*pbx=rax;}}}{{pax=&ars[1];rax=*pax;i64 rbx=rax;p64 pbx=0;{i64 rsi=0;i64 rdi=2;p64 rbp=0;p64 rsp=arv+3;{{{{rax=str_to_any(_s5);}rsp[0]=rax;}{{{static i64 rbp[4];fun_to_set(rbp,&fun2);len_to_set(rbp,0);env_to_set(rbp,art);rax=fun_to_any(rbp);}}rsp[1]=rax;}}}pbx=any_to_obj(rbx,1);rax=fun0_i(rdi,rsp,pbx);
#if !defined(__clang__) || defined(__TINYC__)
rax=ally_tail_finish(rax);
#endif
}}}{{pax=&ars[1];rax=*pax;i64 rbx=rax;p64 pbx=0;{i64 rsi=0;i64 rdi=2;p64 rbp=0;p64 rsp=arv+3;{{{{rax=str_to_any(_s6);}rsp[0]=rax;}{{{p64 rbp=new_to_get(0,8);blk_kind_set(rbp,KIND_FUN);fun_to_set(rbp,&fun3);len_to_set(rbp,0);env_to_set(rbp,art);rax=fun_to_any(rbp);}}rsp[1]=rax;}}}pbx=any_to_obj(rbx,1);rax=fun0_i(rdi,rsp,pbx);
#if !defined(__clang__) || defined(__TINYC__)
rax=ally_tail_finish(rax);
#endif
}}}{{pax=&ars[1];rax=*pax;i64 rbx=rax;p64 pbx=0;{i64 rsi=0;i64 rdi=2;p64 rbp=0;p64 rsp=arv+3;{{{{rax=str_to_any(_s9);}rsp[0]=rax;}{{{p64 rbp=new_to_get(0,8);blk_kind_set(rbp,KIND_FUN);fun_to_set(rbp,&fun4);len_to_set(rbp,0);env_to_set(rbp,art);rax=fun_to_any(rbp);}}rsp[1]=rax;}}}pbx=any_to_obj(rbx,1);rax=fun0_i(rdi,rsp,pbx);
#if !defined(__clang__) || defined(__TINYC__)
rax=ally_tail_finish(rax);
#endif
}}}}}}while(0);ally_loop_drain();return 0;}