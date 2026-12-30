#include "runtime.h"
static i64 _re[1];
static i64 _rs[8388608];
static unsigned char _c0[]={99,111,110,115,111,108,101,0};static i64 _s0[4]={0,(i64)_c0,(i64)(sizeof(_c0)-1),(i64)&fun_of_str};
static unsigned char _c1[]={110,111,119,0};static i64 _s1[4]={0,(i64)_c1,(i64)(sizeof(_c1)-1),(i64)&fun_of_str};
static unsigned char _c2[]={112,114,105,110,116,0};static i64 _s2[4]={0,(i64)_c2,(i64)(sizeof(_c2)-1),(i64)&fun_of_str};
static unsigned char _c3[]={115,116,114,101,116,99,104,32,116,114,101,101,32,111,102,32,100,101,112,116,104,32,0};static i64 _s3[4]={0,(i64)_c3,(i64)(sizeof(_c3)-1),(i64)&fun_of_str};
static unsigned char _c4[]={9,32,99,104,101,99,107,58,32,0};static i64 _s4[4]={0,(i64)_c4,(i64)(sizeof(_c4)-1),(i64)&fun_of_str};
static unsigned char _c5[]={9,32,116,114,101,101,115,32,111,102,32,100,101,112,116,104,32,0};static i64 _s5[4]={0,(i64)_c5,(i64)(sizeof(_c5)-1),(i64)&fun_of_str};
static unsigned char _c6[]={108,111,110,103,32,108,105,118,101,100,32,116,114,101,101,32,111,102,32,100,101,112,116,104,32,0};static i64 _s6[4]={0,(i64)_c6,(i64)(sizeof(_c6)-1),(i64)&fun_of_str};
static unsigned char _c7[]={99,108,98,103,45,101,108,97,112,115,101,100,45,109,115,0};static i64 _s7[4]={0,(i64)_c7,(i64)(sizeof(_c7)-1),(i64)&fun_of_str};
static i64 fun0(i64,p64,p64);static i64 fun0_i(i64,p64,p64);static i64 fun1(i64,p64,p64);static i64 fun1_i(i64,p64,p64);static i64 fun0_i(i64 arc,p64 arv,p64 art){art=env_to_get(art,p64);i64 rax=0;p64 pax=0;i08 eax=0;do{i64 rsi=0;i64 rdi=1;i64 f1[7]={0};p64 rbp=f1;p64 rsp=rbp+6;{{{p64 agv=arv;{{{rax=0<arc?agv[0]:null;pax=&f1[6];*pax=rax;}}}}_ts1:;{{{{{{{{pax=&f1[6];rax=*pax;i64 rbx=rax;p64 pbx=pax;{rax=any_to_dec(0,0);rax=any_to_cmp(rbx,rax);}}i64 zfg=any_to_bit(rax,i64);if(zfg){{{{i64 rsi=0;i64 rdi=2;p64 rsp;p64 rbp=arr_lit_new(rdi,&rsp);len_to_set(rbp,rdi);{{{{rax=null;}rsp[0]=rax;}{{rax=null;}rsp[1]=rax;}}rax=mem_to_any(rbp);}return rax;}}}}}}}}{i64 rsi=0;i64 rdi=2;p64 rsp;p64 rbp=arr_lit_new(rdi,&rsp);len_to_set(rbp,rdi);{{{{{i64 _il1[1]={0};{{pax=&f1[6];rax=*pax;i64 rbx=rax;p64 pbx=pax;{rax=any_to_dec(1,0);rax=any_to_sub(rbx,rax);}}_il1[0]=rax;}p64 _iv1=arv;i64 _ia1[3];arv=_ia1;{{{{{{{{pax=&_il1[0];rax=*pax;i64 rbx=rax;p64 pbx=pax;{rax=any_to_dec(0,0);rax=any_to_cmp(rbx,rax);}}i64 zfg=any_to_bit(rax,i64);if(zfg){{{{i64 rsi=0;i64 rdi=2;p64 rsp;p64 rbp=arr_lit_new(rdi,&rsp);len_to_set(rbp,rdi);{{{{rax=null;}rsp[0]=rax;}{{rax=null;}rsp[1]=rax;}}rax=mem_to_any(rbp);}goto _ie1;}}}}}}}}{i64 rsi=0;i64 rdi=2;p64 rsp;p64 rbp=arr_lit_new(rdi,&rsp);len_to_set(rbp,rdi);{{{{{pax=&ars[4];rax=*pax;i64 rbx=rax;p64 pbx=0;{i64 rsi=0;i64 rdi=1;p64 rbp=0;p64 rsp=arv+1;{{{{{pax=&_il1[0];rax=*pax;i64 rbx=rax;p64 pbx=pax;{rax=any_to_dec(1,0);rax=any_to_sub(rbx,rax);}}}rsp[0]=rax;}}}pbx=any_to_obj(rbx,1);rax=fun0_i(rdi,rsp,pbx);
#if !defined(__clang__) || defined(__TINYC__)
rax=ally_tail_finish(rax);
#endif
}}}rsp[0]=rax;}{{{pax=&ars[4];rax=*pax;i64 rbx=rax;p64 pbx=0;{i64 rsi=0;i64 rdi=1;p64 rbp=0;p64 rsp=arv+1;{{{{{pax=&_il1[0];rax=*pax;i64 rbx=rax;p64 pbx=pax;{rax=any_to_dec(1,0);rax=any_to_sub(rbx,rax);}}}rsp[0]=rax;}}}pbx=any_to_obj(rbx,1);rax=fun0_i(rdi,rsp,pbx);
#if !defined(__clang__) || defined(__TINYC__)
rax=ally_tail_finish(rax);
#endif
}}}rsp[1]=rax;}}rax=mem_to_any(rbp);}goto _ie1;}}}}_ie1:;arv=_iv1;}}rsp[0]=rax;}{{{i64 _il5[1]={0};{{pax=&f1[6];rax=*pax;i64 rbx=rax;p64 pbx=pax;{rax=any_to_dec(1,0);rax=any_to_sub(rbx,rax);}}_il5[0]=rax;}p64 _iv5=arv;i64 _ia5[3];arv=_ia5;{{{{{{{{pax=&_il5[0];rax=*pax;i64 rbx=rax;p64 pbx=pax;{rax=any_to_dec(0,0);rax=any_to_cmp(rbx,rax);}}i64 zfg=any_to_bit(rax,i64);if(zfg){{{{i64 rsi=0;i64 rdi=2;p64 rsp;p64 rbp=arr_lit_new(rdi,&rsp);len_to_set(rbp,rdi);{{{{rax=null;}rsp[0]=rax;}{{rax=null;}rsp[1]=rax;}}rax=mem_to_any(rbp);}goto _ie5;}}}}}}}}{i64 rsi=0;i64 rdi=2;p64 rsp;p64 rbp=arr_lit_new(rdi,&rsp);len_to_set(rbp,rdi);{{{{{pax=&ars[4];rax=*pax;i64 rbx=rax;p64 pbx=0;{i64 rsi=0;i64 rdi=1;p64 rbp=0;p64 rsp=arv+1;{{{{{pax=&_il5[0];rax=*pax;i64 rbx=rax;p64 pbx=pax;{rax=any_to_dec(1,0);rax=any_to_sub(rbx,rax);}}}rsp[0]=rax;}}}pbx=any_to_obj(rbx,1);rax=fun0_i(rdi,rsp,pbx);
#if !defined(__clang__) || defined(__TINYC__)
rax=ally_tail_finish(rax);
#endif
}}}rsp[0]=rax;}{{{pax=&ars[4];rax=*pax;i64 rbx=rax;p64 pbx=0;{i64 rsi=0;i64 rdi=1;p64 rbp=0;p64 rsp=arv+1;{{{{{pax=&_il5[0];rax=*pax;i64 rbx=rax;p64 pbx=pax;{rax=any_to_dec(1,0);rax=any_to_sub(rbx,rax);}}}rsp[0]=rax;}}}pbx=any_to_obj(rbx,1);rax=fun0_i(rdi,rsp,pbx);
#if !defined(__clang__) || defined(__TINYC__)
rax=ally_tail_finish(rax);
#endif
}}}rsp[1]=rax;}}rax=mem_to_any(rbp);}goto _ie5;}}}}_ie5:;arv=_iv5;}}rsp[1]=rax;}}rax=mem_to_any(rbp);}return rax;}}}}}}}while(0);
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
static i64 fun1_i(i64 arc,p64 arv,p64 art){art=env_to_get(art,p64);i64 rax=0;p64 pax=0;i08 eax=0;do{i64 rsi=0;i64 rdi=1;i64 f2[7]={0};p64 rbp=f2;p64 rsp=rbp+6;{{{p64 agv=arv;{{{rax=0<arc?agv[0]:null;pax=&f2[6];*pax=rax;}}}}_ts2:;{{{{{{{{{pax=&f2[6];rax=*pax;i64 rbx=rax;p64 pbx=pax;{i64 _ii=(0LL);p64 slt;rax=any_to_idx_i(_ii,rbx,&slt,0);pax=slt;}}i64 rbx=rax;p64 pbx=pax;{rax=null;rax=any_to_cmp(rbx,rax);}}i64 zfg=any_to_bit(rax,i64);if(zfg){{{{rax=any_to_dec(1,0);return rax;}}}}}}}}{{{rax=any_to_dec(1,0);i64 rbx=rax;p64 pbx=pax;{{i64 _il11[1]={0};{{pax=&f2[6];rax=*pax;i64 rbx=rax;p64 pbx=pax;{i64 _ii=(0LL);p64 slt;rax=any_to_idx_i(_ii,rbx,&slt,0);pax=slt;}}_il11[0]=rax;}if(memo_load(1,_il11[0],0,1,&rax));else{p64 _iv11=arv;i64 _ia11[3];arv=_ia11;{{{{{{{{{pax=&_il11[0];rax=*pax;i64 rbx=rax;p64 pbx=pax;{i64 _ii=(0LL);p64 slt;rax=any_to_idx_i(_ii,rbx,&slt,0);pax=slt;}}i64 rbx=rax;p64 pbx=pax;{rax=null;rax=any_to_cmp(rbx,rax);}}i64 zfg=any_to_bit(rax,i64);if(zfg){{{{rax=any_to_dec(1,0);goto _ie11;}}}}}}}}{{{rax=any_to_dec(1,0);i64 rbx=rax;p64 pbx=pax;{{pax=&ars[5];rax=*pax;i64 rbx=rax;p64 pbx=0;{i64 rsi=0;i64 rdi=1;p64 rbp=0;p64 rsp=arv+1;{{{{{pax=&_il11[0];rax=*pax;i64 rbx=rax;p64 pbx=pax;{i64 _ii=(0LL);p64 slt;rax=any_to_idx_i(_ii,rbx,&slt,0);pax=slt;}}}rsp[0]=rax;}}}pbx=any_to_obj(rbx,1);rax=fun1_i(rdi,rsp,pbx);
#if !defined(__clang__) || defined(__TINYC__)
rax=ally_tail_finish(rax);
#endif
}}rax=any_to_add(rbx,rax);}}i64 rbx=rax;p64 pbx=pax;{{pax=&ars[5];rax=*pax;i64 rbx=rax;p64 pbx=0;{i64 rsi=0;i64 rdi=1;p64 rbp=0;p64 rsp=arv+1;{{{{{pax=&_il11[0];rax=*pax;i64 rbx=rax;p64 pbx=pax;{i64 _ii=(1LL);p64 slt;rax=any_to_idx_i(_ii,rbx,&slt,0);pax=slt;}}}rsp[0]=rax;}}}pbx=any_to_obj(rbx,1);rax=fun1_i(rdi,rsp,pbx);
#if !defined(__clang__) || defined(__TINYC__)
rax=ally_tail_finish(rax);
#endif
}}rax=any_to_add(rbx,rax);}}goto _ie11;}}}}_ie11:;arv=_iv11;}memo_save(1,_il11[0],0,1,rax);}rax=any_to_add(rbx,rax);}}i64 rbx=rax;p64 pbx=pax;{{i64 _il14[1]={0};{{pax=&f2[6];rax=*pax;i64 rbx=rax;p64 pbx=pax;{i64 _ii=(1LL);p64 slt;rax=any_to_idx_i(_ii,rbx,&slt,0);pax=slt;}}_il14[0]=rax;}if(memo_load(1,_il14[0],0,1,&rax));else{p64 _iv14=arv;i64 _ia14[3];arv=_ia14;{{{{{{{{{pax=&_il14[0];rax=*pax;i64 rbx=rax;p64 pbx=pax;{i64 _ii=(0LL);p64 slt;rax=any_to_idx_i(_ii,rbx,&slt,0);pax=slt;}}i64 rbx=rax;p64 pbx=pax;{rax=null;rax=any_to_cmp(rbx,rax);}}i64 zfg=any_to_bit(rax,i64);if(zfg){{{{rax=any_to_dec(1,0);goto _ie14;}}}}}}}}{{{rax=any_to_dec(1,0);i64 rbx=rax;p64 pbx=pax;{{pax=&ars[5];rax=*pax;i64 rbx=rax;p64 pbx=0;{i64 rsi=0;i64 rdi=1;p64 rbp=0;p64 rsp=arv+1;{{{{{pax=&_il14[0];rax=*pax;i64 rbx=rax;p64 pbx=pax;{i64 _ii=(0LL);p64 slt;rax=any_to_idx_i(_ii,rbx,&slt,0);pax=slt;}}}rsp[0]=rax;}}}pbx=any_to_obj(rbx,1);rax=fun1_i(rdi,rsp,pbx);
#if !defined(__clang__) || defined(__TINYC__)
rax=ally_tail_finish(rax);
#endif
}}rax=any_to_add(rbx,rax);}}i64 rbx=rax;p64 pbx=pax;{{pax=&ars[5];rax=*pax;i64 rbx=rax;p64 pbx=0;{i64 rsi=0;i64 rdi=1;p64 rbp=0;p64 rsp=arv+1;{{{{{pax=&_il14[0];rax=*pax;i64 rbx=rax;p64 pbx=pax;{i64 _ii=(1LL);p64 slt;rax=any_to_idx_i(_ii,rbx,&slt,0);pax=slt;}}}rsp[0]=rax;}}}pbx=any_to_obj(rbx,1);rax=fun1_i(rdi,rsp,pbx);
#if !defined(__clang__) || defined(__TINYC__)
rax=ally_tail_finish(rax);
#endif
}}rax=any_to_add(rbx,rax);}}goto _ie14;}}}}_ie14:;arv=_iv14;}memo_save(1,_il14[0],0,1,rax);}rax=any_to_add(rbx,rax);}}return rax;}}}}}}}while(0);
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

#include "runtime-noinline.h"
int main(int argc, char** argv){i64 rax=0;p64 pax=0;i08 eax=0;_argc=argc;_argv=argv;art=(p64)_re;ars=(p64)_rs;ars_end=ars+sizeof(_rs)/sizeof(i64);are=(p64)_re;arv=ars+1033;do{{{{{i64 mod_v=mod_sys();p64 pbx=&mod_v;{p64 mod=any_to_obj(*pbx,1);rax=str_to_any(_s0);static i64 rsi;p64 slt;rax=any_to_key(rax,*pbx,&slt,mod,&rsi,rsi,0);pax=slt;pax=&ars[0];*pax=rax;}}}{{i64 mod_v=mod_performance();p64 pbx=&mod_v;rax=*pbx;pax=&ars[1];*pax=rax;}}{{pax=&ars[2];*pax=rax;i64 rbx=rax;p64 pbx=pax;{{pax=&ars[1];rax=*pax;i64 _br=rax;static i64 _bf0;i64 rbx;p64 pbx=0;if(_bf0)rbx=_bf0;else{rbx=_br;pbx=any_to_obj(rbx,1);rax=str_to_any(_s1);static i64 rsi;p64 slt;rax=any_to_key(rax,rbx,&slt,pbx,&rsi,rsi,0);pax=slt;_bf0=rax;rbx=rax;}{i64 _sv0=call_recv_get();call_recv_set(_br);i64 rsi=0;i64 rdi=0;p64 rbp=0;p64 rsp=arv+3;{{}}pbx=any_to_obj(rbx,1);rax=fun_to_get(pbx,x64)(rdi,rsp,pbx);call_recv_set(_sv0);}}*pbx=rax;}}}{{pax=&ars[3];*pax=rax;i64 rbx=rax;p64 pbx=pax;{rax=any_to_dec(14,0);*pbx=rax;}}}{{pax=&ars[4];*pax=rax;i64 rbx=rax;p64 pbx=pax;{{p64 rbp=new_to_get(0,8);blk_kind_set(rbp,KIND_FUN);fun_to_set(rbp,&fun0);len_to_set(rbp,1);env_to_set(rbp,art);rax=fun_to_any(rbp);}*pbx=rax;}}}{{pax=&ars[5];*pax=rax;i64 rbx=rax;p64 pbx=pax;{{p64 rbp=new_to_get(0,8);blk_kind_set(rbp,KIND_FUN);fun_to_set(rbp,&fun1);len_to_set(rbp,1);env_to_set(rbp,art);rax=fun_to_any(rbp);}*pbx=rax;}}}{{pax=&ars[6];*pax=rax;i64 rbx=rax;p64 pbx=pax;{rax=any_to_dec(14,0);*pbx=rax;}}}{{pax=&ars[7];*pax=rax;i64 rbx=rax;p64 pbx=pax;{rax=any_to_dec(15,0);*pbx=rax;}}}{{pax=&ars[0];rax=*pax;i64 _br=rax;static i64 _bf17;i64 rbx;p64 pbx=0;if(_bf17)rbx=_bf17;else{rbx=_br;pbx=any_to_obj(rbx,1);rax=str_to_any(_s2);static i64 rsi;p64 slt;rax=any_to_key(rax,rbx,&slt,pbx,&rsi,rsi,0);pax=slt;_bf17=rax;rbx=rax;}{i64 _sv17=call_recv_get();call_recv_set(_br);i64 rsi=0;i64 rdi=1;p64 rbp=0;p64 rsp=arv+8;{{{{{{{rax=str_to_any(_s3);i64 rbx=rax;p64 pbx=pax;{rax=any_to_dec(15,0);rax=any_to_add(rbx,rax);}}i64 rbx=rax;p64 pbx=pax;{rax=str_to_any(_s4);rax=any_to_add(rbx,rax);}}i64 rbx=rax;p64 pbx=pax;{{i64 _il21[1]={0};{{i64 _il22[1]={0};{rax=any_to_dec(15,0);_il22[0]=rax;}p64 _iv22=arv;i64 _ia22[3];arv=_ia22;{{{{{{{{pax=&_il22[0];rax=*pax;i64 rbx=rax;p64 pbx=pax;{rax=any_to_dec(0,0);rax=any_to_cmp(rbx,rax);}}i64 zfg=any_to_bit(rax,i64);if(zfg){{{{i64 rsi=0;i64 rdi=2;p64 rsp;p64 rbp=arr_lit_new(rdi,&rsp);len_to_set(rbp,rdi);{{{{rax=null;}rsp[0]=rax;}{{rax=null;}rsp[1]=rax;}}rax=mem_to_any(rbp);}goto _ie22;}}}}}}}}{i64 rsi=0;i64 rdi=2;p64 rsp;p64 rbp=arr_lit_new(rdi,&rsp);len_to_set(rbp,rdi);{{{{{pax=&ars[4];rax=*pax;i64 rbx=rax;p64 pbx=0;{i64 rsi=0;i64 rdi=1;p64 rbp=0;p64 rsp=arv+1;{{{{{pax=&_il22[0];rax=*pax;i64 rbx=rax;p64 pbx=pax;{rax=any_to_dec(1,0);rax=any_to_sub(rbx,rax);}}}rsp[0]=rax;}}}pbx=any_to_obj(rbx,1);rax=fun0_i(rdi,rsp,pbx);
#if !defined(__clang__) || defined(__TINYC__)
rax=ally_tail_finish(rax);
#endif
}}}rsp[0]=rax;}{{{pax=&ars[4];rax=*pax;i64 rbx=rax;p64 pbx=0;{i64 rsi=0;i64 rdi=1;p64 rbp=0;p64 rsp=arv+1;{{{{{pax=&_il22[0];rax=*pax;i64 rbx=rax;p64 pbx=pax;{rax=any_to_dec(1,0);rax=any_to_sub(rbx,rax);}}}rsp[0]=rax;}}}pbx=any_to_obj(rbx,1);rax=fun0_i(rdi,rsp,pbx);
#if !defined(__clang__) || defined(__TINYC__)
rax=ally_tail_finish(rax);
#endif
}}}rsp[1]=rax;}}rax=mem_to_any(rbp);}goto _ie22;}}}}_ie22:;arv=_iv22;}_il21[0]=rax;}if(memo_load(1,_il21[0],0,1,&rax));else{p64 _iv21=arv;i64 _ia21[3];arv=_ia21;{{{{{{{{{pax=&_il21[0];rax=*pax;i64 rbx=rax;p64 pbx=pax;{i64 _ii=(0LL);p64 slt;rax=any_to_idx_i(_ii,rbx,&slt,0);pax=slt;}}i64 rbx=rax;p64 pbx=pax;{rax=null;rax=any_to_cmp(rbx,rax);}}i64 zfg=any_to_bit(rax,i64);if(zfg){{{{rax=any_to_dec(1,0);goto _ie21;}}}}}}}}{{{rax=any_to_dec(1,0);i64 rbx=rax;p64 pbx=pax;{{pax=&ars[5];rax=*pax;i64 rbx=rax;p64 pbx=0;{i64 rsi=0;i64 rdi=1;p64 rbp=0;p64 rsp=arv+1;{{{{{pax=&_il21[0];rax=*pax;i64 rbx=rax;p64 pbx=pax;{i64 _ii=(0LL);p64 slt;rax=any_to_idx_i(_ii,rbx,&slt,0);pax=slt;}}}rsp[0]=rax;}}}pbx=any_to_obj(rbx,1);rax=fun1_i(rdi,rsp,pbx);
#if !defined(__clang__) || defined(__TINYC__)
rax=ally_tail_finish(rax);
#endif
}}rax=any_to_add(rbx,rax);}}i64 rbx=rax;p64 pbx=pax;{{pax=&ars[5];rax=*pax;i64 rbx=rax;p64 pbx=0;{i64 rsi=0;i64 rdi=1;p64 rbp=0;p64 rsp=arv+1;{{{{{pax=&_il21[0];rax=*pax;i64 rbx=rax;p64 pbx=pax;{i64 _ii=(1LL);p64 slt;rax=any_to_idx_i(_ii,rbx,&slt,0);pax=slt;}}}rsp[0]=rax;}}}pbx=any_to_obj(rbx,1);rax=fun1_i(rdi,rsp,pbx);
#if !defined(__clang__) || defined(__TINYC__)
rax=ally_tail_finish(rax);
#endif
}}rax=any_to_add(rbx,rax);}}goto _ie21;}}}}_ie21:;arv=_iv21;}memo_save(1,_il21[0],0,1,rax);}rax=any_to_add(rbx,rax);}}}rsp[0]=rax;}}}pbx=any_to_obj(rbx,1);rax=fun_to_get(pbx,x64)(rdi,rsp,pbx);call_recv_set(_sv17);}}}{{pax=&ars[8];*pax=rax;i64 rbx=rax;p64 pbx=pax;{{i64 _il27[1]={0};{rax=any_to_dec(14,0);_il27[0]=rax;}p64 _iv27=arv;i64 _ia27[3];arv=_ia27;{{{{{{{{pax=&_il27[0];rax=*pax;i64 rbx=rax;p64 pbx=pax;{rax=any_to_dec(0,0);rax=any_to_cmp(rbx,rax);}}i64 zfg=any_to_bit(rax,i64);if(zfg){{{{i64 rsi=0;i64 rdi=2;p64 rsp;p64 rbp=arr_lit_new(rdi,&rsp);len_to_set(rbp,rdi);{{{{rax=null;}rsp[0]=rax;}{{rax=null;}rsp[1]=rax;}}rax=mem_to_any(rbp);}goto _ie27;}}}}}}}}{i64 rsi=0;i64 rdi=2;p64 rsp;p64 rbp=arr_lit_new(rdi,&rsp);len_to_set(rbp,rdi);{{{{{pax=&ars[4];rax=*pax;i64 rbx=rax;p64 pbx=0;{i64 rsi=0;i64 rdi=1;p64 rbp=0;p64 rsp=arv+1;{{{{{pax=&_il27[0];rax=*pax;i64 rbx=rax;p64 pbx=pax;{rax=any_to_dec(1,0);rax=any_to_sub(rbx,rax);}}}rsp[0]=rax;}}}pbx=any_to_obj(rbx,1);rax=fun0_i(rdi,rsp,pbx);
#if !defined(__clang__) || defined(__TINYC__)
rax=ally_tail_finish(rax);
#endif
}}}rsp[0]=rax;}{{{pax=&ars[4];rax=*pax;i64 rbx=rax;p64 pbx=0;{i64 rsi=0;i64 rdi=1;p64 rbp=0;p64 rsp=arv+1;{{{{{pax=&_il27[0];rax=*pax;i64 rbx=rax;p64 pbx=pax;{rax=any_to_dec(1,0);rax=any_to_sub(rbx,rax);}}}rsp[0]=rax;}}}pbx=any_to_obj(rbx,1);rax=fun0_i(rdi,rsp,pbx);
#if !defined(__clang__) || defined(__TINYC__)
rax=ally_tail_finish(rax);
#endif
}}}rsp[1]=rax;}}rax=mem_to_any(rbp);}goto _ie27;}}}}_ie27:;arv=_iv27;}*pbx=rax;}}}{i64 rsi=0;i64 rdi=10;i64 f3[16]={0};p64 rbp=f3;p64 rsp=rbp+6;{{{
#include "runtime-inline.h"
{i64 rsi=0;i64 rdi=0;p64 rbp=0;{pax=&f3[15];*pax=rax;i64 rbx=rax;p64 pbx=pax;{rax=any_to_dec(4,0);*pbx=rax;}}while(1){{pax=&f3[15];rax=*pax;i64 rbx=rax;p64 pbx=pax;{rax=any_to_dec(14,0);rax=any_to_lte(rbx,rax);}}i64 zfg=any_to_bit(rax,i64);if(!zfg)break;{i64 rsi=0;i64 rdi=12;i64 f4[18]={0};p64 rbp=f4;p64 rsp=rbp+6;{{{{pax=&f4[16];*pax=rax;i64 rbx=rax;p64 pbx=pax;{{rax=any_to_dec(1,0);i64 rbx=rax;p64 pbx=pax;{{{{{{rax=any_to_dec(14,0);i64 rbx=rax;p64 pbx=pax;{pax=&f3[15];rax=*pax;rax=any_to_sub(rbx,rax);}}i64 rbx=rax;p64 pbx=pax;{rax=any_to_dec(4,0);rax=any_to_add(rbx,rax);}}}}}rax=any_to_sal(rbx,rax);}}*pbx=rax;}}}{{pax=&f4[17];*pax=rax;i64 rbx=rax;p64 pbx=pax;{rax=any_to_dec(0,0);*pbx=rax;}}}{i64 rsi=0;i64 rdi=13;i64 f5[19]={0};p64 rbp=f5;p64 rsp=rbp+6;{{{{i64 _lv0_0=f5[18];i64 _lv0_1=f4[16];i64 _lv0_2=f4[17];i64 _lv0_3=f3[15];_lv0_0=any_to_dec(0,0);{while((val_order(_lv0_0,_lv0_1)<0)){_lv0_2=any_to_add(_lv0_2,({i64 _il38[1];_il38[0]=({i64 _il39[1];_il39[0]=_lv0_3;p64 _iv39=arv;i64 _ia39[3];arv=_ia39;{{{{{{{{pax=&_il39[0];rax=*pax;i64 rbx=rax;p64 pbx=pax;{rax=any_to_dec(0,0);rax=any_to_cmp(rbx,rax);}}i64 zfg=any_to_bit(rax,i64);if(zfg){{{{i64 rsi=0;i64 rdi=2;p64 rsp;p64 rbp=arr_lit_new(rdi,&rsp);len_to_set(rbp,rdi);{{{{rax=null;}rsp[0]=rax;}{{rax=null;}rsp[1]=rax;}}rax=mem_to_any(rbp);}goto _ie39;}}}}}}}}{i64 rsi=0;i64 rdi=2;p64 rsp;p64 rbp=arr_lit_new(rdi,&rsp);len_to_set(rbp,rdi);{{{{{pax=&ars[4];rax=*pax;i64 rbx=rax;p64 pbx=0;{i64 rsi=0;i64 rdi=1;p64 rbp=0;p64 rsp=arv+1;{{{{{pax=&_il39[0];rax=*pax;i64 rbx=rax;p64 pbx=pax;{rax=any_to_dec(1,0);rax=any_to_sub(rbx,rax);}}}rsp[0]=rax;}}}pbx=any_to_obj(rbx,1);rax=fun0_i(rdi,rsp,pbx);
#if !defined(__clang__) || defined(__TINYC__)
rax=ally_tail_finish(rax);
#endif
}}}rsp[0]=rax;}{{{pax=&ars[4];rax=*pax;i64 rbx=rax;p64 pbx=0;{i64 rsi=0;i64 rdi=1;p64 rbp=0;p64 rsp=arv+1;{{{{{pax=&_il39[0];rax=*pax;i64 rbx=rax;p64 pbx=pax;{rax=any_to_dec(1,0);rax=any_to_sub(rbx,rax);}}}rsp[0]=rax;}}}pbx=any_to_obj(rbx,1);rax=fun0_i(rdi,rsp,pbx);
#if !defined(__clang__) || defined(__TINYC__)
rax=ally_tail_finish(rax);
#endif
}}}rsp[1]=rax;}}rax=mem_to_any(rbp);}goto _ie39;}}}}_ie39:;arv=_iv39;rax;});i64 _mr38;if(memo_load(1,_il38[0],0,1,&_mr38))rax=_mr38;else{p64 _iv38=arv;i64 _ia38[3];arv=_ia38;{{{{{{{{{pax=&_il38[0];rax=*pax;i64 rbx=rax;p64 pbx=pax;{i64 _ii=(0LL);p64 slt;rax=any_to_idx_i(_ii,rbx,&slt,0);pax=slt;}}i64 rbx=rax;p64 pbx=pax;{rax=null;rax=any_to_cmp(rbx,rax);}}i64 zfg=any_to_bit(rax,i64);if(zfg){{{{rax=any_to_dec(1,0);goto _ie38;}}}}}}}}{{{rax=any_to_dec(1,0);i64 rbx=rax;p64 pbx=pax;{{pax=&ars[5];rax=*pax;i64 rbx=rax;p64 pbx=0;{i64 rsi=0;i64 rdi=1;p64 rbp=0;p64 rsp=arv+1;{{{{{pax=&_il38[0];rax=*pax;i64 rbx=rax;p64 pbx=pax;{i64 _ii=(0LL);p64 slt;rax=any_to_idx_i(_ii,rbx,&slt,0);pax=slt;}}}rsp[0]=rax;}}}pbx=any_to_obj(rbx,1);rax=fun1_i(rdi,rsp,pbx);
#if !defined(__clang__) || defined(__TINYC__)
rax=ally_tail_finish(rax);
#endif
}}rax=any_to_add(rbx,rax);}}i64 rbx=rax;p64 pbx=pax;{{pax=&ars[5];rax=*pax;i64 rbx=rax;p64 pbx=0;{i64 rsi=0;i64 rdi=1;p64 rbp=0;p64 rsp=arv+1;{{{{{pax=&_il38[0];rax=*pax;i64 rbx=rax;p64 pbx=pax;{i64 _ii=(1LL);p64 slt;rax=any_to_idx_i(_ii,rbx,&slt,0);pax=slt;}}}rsp[0]=rax;}}}pbx=any_to_obj(rbx,1);rax=fun1_i(rdi,rsp,pbx);
#if !defined(__clang__) || defined(__TINYC__)
rax=ally_tail_finish(rax);
#endif
}}rax=any_to_add(rbx,rax);}}goto _ie38;}}}}_ie38:;arv=_iv38;memo_save(1,_il38[0],0,1,rax);}rax;}));_lv0_0=any_to_add(_lv0_0,any_to_dec(1,0));}}_ld0:;f5[18]=_lv0_0;f4[16]=_lv0_1;f4[17]=_lv0_2;f3[15]=_lv0_3;}}}}}{{pax=&ars[0];rax=*pax;i64 _br=rax;static i64 _bf44;i64 rbx;p64 pbx=0;if(_bf44)rbx=_bf44;else{rbx=_br;pbx=any_to_obj(rbx,1);rax=str_to_any(_s2);static i64 rsi;p64 slt;rax=any_to_key(rax,rbx,&slt,pbx,&rsi,rsi,0);pax=slt;_bf44=rax;rbx=rax;}{i64 _sv44=call_recv_get();call_recv_set(_br);i64 rsi=0;i64 rdi=1;p64 rbp=0;p64 rsp=arv+12;{{{{{{{{pax=&f4[16];rax=*pax;i64 rbx=rax;p64 pbx=pax;{rax=str_to_any(_s5);rax=any_to_add(rbx,rax);}}i64 rbx=rax;p64 pbx=pax;{pax=&f3[15];rax=*pax;rax=any_to_add(rbx,rax);}}i64 rbx=rax;p64 pbx=pax;{rax=str_to_any(_s4);rax=any_to_add(rbx,rax);}}i64 rbx=rax;p64 pbx=pax;{pax=&f4[17];rax=*pax;rax=any_to_add(rbx,rax);}}}rsp[0]=rax;}}}pbx=any_to_obj(rbx,1);rax=fun_to_get(pbx,x64)(rdi,rsp,pbx);call_recv_set(_sv44);}}}}}}{pax=&f3[15];rax=*pax;i64 rbx=rax;p64 pbx=pax;{rax=any_to_dec(2,0);rax=any_to_add(rbx,rax);*pbx=rax;}}}}
#include "runtime-noinline.h"
}}}}{{pax=&ars[0];rax=*pax;i64 _br=rax;static i64 _bf49;i64 rbx;p64 pbx=0;if(_bf49)rbx=_bf49;else{rbx=_br;pbx=any_to_obj(rbx,1);rax=str_to_any(_s2);static i64 rsi;p64 slt;rax=any_to_key(rax,rbx,&slt,pbx,&rsi,rsi,0);pax=slt;_bf49=rax;rbx=rax;}{i64 _sv49=call_recv_get();call_recv_set(_br);i64 rsi=0;i64 rdi=1;p64 rbp=0;p64 rsp=arv+9;{{{{{{{rax=str_to_any(_s6);i64 rbx=rax;p64 pbx=pax;{rax=any_to_dec(14,0);rax=any_to_add(rbx,rax);}}i64 rbx=rax;p64 pbx=pax;{rax=str_to_any(_s4);rax=any_to_add(rbx,rax);}}i64 rbx=rax;p64 pbx=pax;{{i64 _il53[1]={0};{pax=&ars[8];rax=*pax;_il53[0]=rax;}if(memo_load(1,_il53[0],0,1,&rax));else{p64 _iv53=arv;i64 _ia53[3];arv=_ia53;{{{{{{{{{pax=&_il53[0];rax=*pax;i64 rbx=rax;p64 pbx=pax;{i64 _ii=(0LL);p64 slt;rax=any_to_idx_i(_ii,rbx,&slt,0);pax=slt;}}i64 rbx=rax;p64 pbx=pax;{rax=null;rax=any_to_cmp(rbx,rax);}}i64 zfg=any_to_bit(rax,i64);if(zfg){{{{rax=any_to_dec(1,0);goto _ie53;}}}}}}}}{{{rax=any_to_dec(1,0);i64 rbx=rax;p64 pbx=pax;{{pax=&ars[5];rax=*pax;i64 rbx=rax;p64 pbx=0;{i64 rsi=0;i64 rdi=1;p64 rbp=0;p64 rsp=arv+1;{{{{{pax=&_il53[0];rax=*pax;i64 rbx=rax;p64 pbx=pax;{i64 _ii=(0LL);p64 slt;rax=any_to_idx_i(_ii,rbx,&slt,0);pax=slt;}}}rsp[0]=rax;}}}pbx=any_to_obj(rbx,1);rax=fun1_i(rdi,rsp,pbx);
#if !defined(__clang__) || defined(__TINYC__)
rax=ally_tail_finish(rax);
#endif
}}rax=any_to_add(rbx,rax);}}i64 rbx=rax;p64 pbx=pax;{{pax=&ars[5];rax=*pax;i64 rbx=rax;p64 pbx=0;{i64 rsi=0;i64 rdi=1;p64 rbp=0;p64 rsp=arv+1;{{{{{pax=&_il53[0];rax=*pax;i64 rbx=rax;p64 pbx=pax;{i64 _ii=(1LL);p64 slt;rax=any_to_idx_i(_ii,rbx,&slt,0);pax=slt;}}}rsp[0]=rax;}}}pbx=any_to_obj(rbx,1);rax=fun1_i(rdi,rsp,pbx);
#if !defined(__clang__) || defined(__TINYC__)
rax=ally_tail_finish(rax);
#endif
}}rax=any_to_add(rbx,rax);}}goto _ie53;}}}}_ie53:;arv=_iv53;}memo_save(1,_il53[0],0,1,rax);}rax=any_to_add(rbx,rax);}}}rsp[0]=rax;}}}pbx=any_to_obj(rbx,1);rax=fun_to_get(pbx,x64)(rdi,rsp,pbx);call_recv_set(_sv49);}}}{{pax=&ars[0];rax=*pax;i64 _br=rax;static i64 _bf56;i64 rbx;p64 pbx=0;if(_bf56)rbx=_bf56;else{rbx=_br;pbx=any_to_obj(rbx,1);rax=str_to_any(_s2);static i64 rsi;p64 slt;rax=any_to_key(rax,rbx,&slt,pbx,&rsi,rsi,0);pax=slt;_bf56=rax;rbx=rax;}{i64 _sv56=call_recv_get();call_recv_set(_br);i64 rsi=0;i64 rdi=2;p64 rbp=0;p64 rsp=arv+9;{{{{rax=str_to_any(_s7);}rsp[0]=rax;}{{{{pax=&ars[1];rax=*pax;i64 _br=rax;static i64 _bf58;i64 rbx;p64 pbx=0;if(_bf58)rbx=_bf58;else{rbx=_br;pbx=any_to_obj(rbx,1);rax=str_to_any(_s1);static i64 rsi;p64 slt;rax=any_to_key(rax,rbx,&slt,pbx,&rsi,rsi,0);pax=slt;_bf58=rax;rbx=rax;}{i64 _sv58=call_recv_get();call_recv_set(_br);i64 rsi=0;i64 rdi=0;p64 rbp=0;p64 rsp=arv+11;{{}}pbx=any_to_obj(rbx,1);rax=fun_to_get(pbx,x64)(rdi,rsp,pbx);call_recv_set(_sv58);}}i64 rbx=rax;p64 pbx=pax;{pax=&ars[2];rax=*pax;rax=any_to_sub(rbx,rax);}}}rsp[1]=rax;}}}pbx=any_to_obj(rbx,1);rax=fun_to_get(pbx,x64)(rdi,rsp,pbx);call_recv_set(_sv56);}}}}}}while(0);ally_loop_drain();return 0;}