#include "runtime.h"
static i64 _re[1];
static i64 _rs[8388608];
static c32 _c0[]={99,111,110,115,111,108,101,0};static i64 _s0[4]={0,(i64)_c0,(i64)(sizeof(_c0)/sizeof(c32)-1),(i64)&fun_of_str};
static c32 _c1[]={110,0};static i64 _s1[4]={0,(i64)_c1,(i64)(sizeof(_c1)/sizeof(c32)-1),(i64)&fun_of_str};
static c32 _c2[]={112,114,105,110,116,0};static i64 _s2[4]={0,(i64)_c2,(i64)(sizeof(_c2)/sizeof(c32)-1),(i64)&fun_of_str};
static i64 fun0(i64,p64,p64);static i64 fun0_i(i64,p64,p64);static i64 fun1(i64,p64,p64);static i64 fun1_i(i64,p64,p64);static i64 fun2(i64,p64,p64);static i64 fun2_i(i64,p64,p64);static i64 fun3(i64,p64,p64);static i64 fun3_i(i64,p64,p64);static i64 fun0_i(i64 arc,p64 arv,p64 art){art=env_to_get(art,p64);i64 rax=0;p64 pax=0;i08 eax=0;do{i64 rsi=0;i64 rdi=1;i64 f1[10]={0};p64 rbp=f1;p64 rsp=rbp+6;{{{p64 agv=arv;{{{rax=0<arc?agv[0]:null;pax=&f1[6];*pax=rax;rax=str_to_any(_s1);pax[2]=rax;}}}}{{{{i64 rsi=0;i64 rdi=1;i64 f2[7]={0};p64 rbp=f2;p64 rsp=rbp+6;{{{{pax=&f1[6];rax=*pax;i64 rbx=rax;p64 pbx=pax;{rax=any_to_dec(2,0);rax=any_to_ltn(rbx,rax);}}i64 zfg=any_to_bit(rax,i64);if(zfg){{{{pax=&f1[6];rax=*pax;return rax;}}}}}}}}{{{i64 _il1[1]={0};{{pax=&f1[6];rax=*pax;i64 rbx=rax;p64 pbx=pax;{rax=any_to_dec(1,0);rax=any_to_sub(rbx,rax);}}_il1[0]=rax;}if(memo_load(0,_il1[0],0,1,&rax));else{p64 _iv1=arv;i64 _ia1[2];arv=_ia1;{{{{i64 rsi=0;i64 rdi=1;i64 f3[7]={0};p64 rbp=f3;p64 rsp=rbp+6;{{{{pax=&_il1[0];rax=*pax;i64 rbx=rax;p64 pbx=pax;{rax=any_to_dec(2,0);rax=any_to_ltn(rbx,rax);}}i64 zfg=any_to_bit(rax,i64);if(zfg){{{{pax=&_il1[0];rax=*pax;goto _ie1;}}}}}}}}{{{pax=&ars[1];rax=*pax;i64 rbx=rax;p64 pbx=0;{i64 rsi=0;i64 rdi=1;p64 rbp=0;p64 rsp=arv+1;{{{{{pax=&_il1[0];rax=*pax;i64 rbx=rax;p64 pbx=pax;{rax=any_to_dec(1,0);rax=any_to_sub(rbx,rax);}}}rsp[0]=rax;}}}pbx=any_to_obj(rbx,1);rax=fun0_i(rdi,rsp,pbx);
#if !defined(__clang__) || defined(__TINYC__)
rax=ally_tail_finish(rax);
#endif
}}i64 rbx=rax;p64 pbx=pax;{{pax=&ars[1];rax=*pax;i64 rbx=rax;p64 pbx=0;{i64 rsi=0;i64 rdi=1;p64 rbp=0;p64 rsp=arv+1;{{{{{pax=&_il1[0];rax=*pax;i64 rbx=rax;p64 pbx=pax;{rax=any_to_dec(2,0);rax=any_to_sub(rbx,rax);}}}rsp[0]=rax;}}}pbx=any_to_obj(rbx,1);rax=fun0_i(rdi,rsp,pbx);
#if !defined(__clang__) || defined(__TINYC__)
rax=ally_tail_finish(rax);
#endif
}}rax=any_to_add(rbx,rax);}}goto _ie1;}}}}_ie1:;arv=_iv1;}memo_save(0,_il1[0],0,1,rax);}i64 rbx=rax;p64 pbx=pax;{{i64 _il6[1]={0};{{pax=&f1[6];rax=*pax;i64 rbx=rax;p64 pbx=pax;{rax=any_to_dec(2,0);rax=any_to_sub(rbx,rax);}}_il6[0]=rax;}if(memo_load(0,_il6[0],0,1,&rax));else{p64 _iv6=arv;i64 _ia6[2];arv=_ia6;{{{{i64 rsi=0;i64 rdi=1;i64 f4[7]={0};p64 rbp=f4;p64 rsp=rbp+6;{{{{pax=&_il6[0];rax=*pax;i64 rbx=rax;p64 pbx=pax;{rax=any_to_dec(2,0);rax=any_to_ltn(rbx,rax);}}i64 zfg=any_to_bit(rax,i64);if(zfg){{{{pax=&_il6[0];rax=*pax;goto _ie6;}}}}}}}}{{{pax=&ars[1];rax=*pax;i64 rbx=rax;p64 pbx=0;{i64 rsi=0;i64 rdi=1;p64 rbp=0;p64 rsp=arv+1;{{{{{pax=&_il6[0];rax=*pax;i64 rbx=rax;p64 pbx=pax;{rax=any_to_dec(1,0);rax=any_to_sub(rbx,rax);}}}rsp[0]=rax;}}}pbx=any_to_obj(rbx,1);rax=fun0_i(rdi,rsp,pbx);
#if !defined(__clang__) || defined(__TINYC__)
rax=ally_tail_finish(rax);
#endif
}}i64 rbx=rax;p64 pbx=pax;{{pax=&ars[1];rax=*pax;i64 rbx=rax;p64 pbx=0;{i64 rsi=0;i64 rdi=1;p64 rbp=0;p64 rsp=arv+1;{{{{{pax=&_il6[0];rax=*pax;i64 rbx=rax;p64 pbx=pax;{rax=any_to_dec(2,0);rax=any_to_sub(rbx,rax);}}}rsp[0]=rax;}}}pbx=any_to_obj(rbx,1);rax=fun0_i(rdi,rsp,pbx);
#if !defined(__clang__) || defined(__TINYC__)
rax=ally_tail_finish(rax);
#endif
}}rax=any_to_add(rbx,rax);}}goto _ie6;}}}}_ie6:;arv=_iv6;}memo_save(0,_il6[0],0,1,rax);}rax=any_to_add(rbx,rax);}}return rax;}}}}}rbp[4]=32;mem_to_set(rbp,rbp+6);len_to_set(rbp,1);env_to_set(rbp,art);rbp=frame_to_heap(rbp);rax=sub_to_any(rbp);}fun_to_set(rbp,&fun0);}while(0);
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
static i64 fun1_i(i64 arc,p64 arv,p64 art){art=env_to_get(art,p64);i64 rax=0;p64 pax=0;i08 eax=0;do{i64 rsi=0;i64 rdi=1;i64 f6[10]={0};p64 rbp=f6;p64 rsp=rbp+6;{{{p64 agv=arv;{{{rax=0<arc?agv[0]:null;pax=&f6[6];*pax=rax;rax=str_to_any(_s1);pax[2]=rax;}}}}{{{{i64 rsi=0;i64 rdi=1;i64 f7[7]={0};p64 rbp=f7;p64 rsp=rbp+6;{{{{pax=&f6[6];rax=*pax;i64 rbx=rax;p64 pbx=pax;{rax=any_to_dec(0,0);rax=any_to_gtn(rbx,rax);}}i64 zfg=any_to_bit(rax,i64);if(zfg){{{{pax=&f6[6];rax=*pax;return rax;}}}}if(!zfg){if(!zfg){{{{rax=any_to_dec(0,0);return rax;}}}zfg=1;}zfg=1;}}}}}}}}}rbp[4]=32;mem_to_set(rbp,rbp+6);len_to_set(rbp,1);env_to_set(rbp,art);rbp=frame_to_heap(rbp);rax=sub_to_any(rbp);}fun_to_set(rbp,&fun1);}while(0);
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
static i64 fun2_i(i64 arc,p64 arv,p64 art){art=env_to_get(art,p64);i64 rax=0;p64 pax=0;i08 eax=0;do{i64 rsi=0;i64 rdi=1;i64 f10[10]={0};p64 rbp=f10;p64 rsp=rbp+6;{{{p64 agv=arv;{{{rax=0<arc?agv[0]:null;pax=&f10[6];*pax=rax;rax=str_to_any(_s1);pax[2]=rax;}}}}{{{}}}}rbp[4]=32;mem_to_set(rbp,rbp+6);len_to_set(rbp,1);env_to_set(rbp,art);rbp=frame_to_heap(rbp);rax=sub_to_any(rbp);}fun_to_set(rbp,&fun2);}while(0);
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
static i64 fun3_i(i64 arc,p64 arv,p64 art){art=env_to_get(art,p64);i64 rax=0;p64 pax=0;i08 eax=0;do{i64 rsi=0;i64 rdi=1;i64 f11[10]={0};p64 rbp=f11;p64 rsp=rbp+6;{{{p64 agv=arv;{{{rax=0<arc?agv[0]:null;pax=&f11[6];*pax=rax;rax=str_to_any(_s1);pax[2]=rax;}}}}{{{{i64 rsi=0;i64 rdi=1;i64 f12[7]={0};p64 rbp=f12;p64 rsp=rbp+6;{{{while(1){{pax=&f11[6];rax=*pax;i64 rbx=rax;p64 pbx=pax;{rax=any_to_dec(0,0);rax=any_to_gtn(rbx,rax);}}i64 zfg=any_to_bit(rax,i64);if(!zfg)break;{{{{pax=&f11[6];rax=*pax;return rax;}}}}}}}}}}}}}rbp[4]=32;mem_to_set(rbp,rbp+6);len_to_set(rbp,1);env_to_set(rbp,art);rbp=frame_to_heap(rbp);rax=sub_to_any(rbp);}fun_to_set(rbp,&fun3);}while(0);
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

#include "runtime-noinline.h"
int main(int argc, char** argv){i64 rax=0;p64 pax=0;i08 eax=0;_argc=argc;_argv=argv;art=(p64)_re;ars=(p64)_rs;ars_end=ars+sizeof(_rs)/sizeof(i64);are=(p64)_re;arv=ars+1033;do{{{{{i64 mod_v=mod_sys();p64 pbx=&mod_v;{p64 mod=any_to_obj(*pbx,1);rax=str_to_any(_s0);static i64 rsi;p64 slt;rax=any_to_key(rax,*pbx,&slt,mod,&rsi,rsi,0);pax=slt;pax=&ars[0];*pax=rax;}}}{{pax=&ars[1];*pax=rax;i64 rbx=rax;p64 pbx=pax;{{p64 rbp=new_to_get(0,8);blk_kind_set(rbp,KIND_FUN);fun_to_set(rbp,&fun0);len_to_set(rbp,1);env_to_set(rbp,art);rax=fun_to_any(rbp);}*pbx=rax;}}}{{pax=&ars[0];rax=*pax;i64 _br=rax;static i64 _bf11;i64 rbx;p64 pbx=0;if(_bf11)rbx=_bf11;else{rbx=_br;pbx=any_to_obj(rbx,1);rax=str_to_any(_s2);static i64 rsi;p64 slt;rax=any_to_key(rax,rbx,&slt,pbx,&rsi,rsi,0);pax=slt;_bf11=rax;rbx=rax;}{i64 _sv11=call_recv_get();call_recv_set(_br);i64 rsi=0;i64 rdi=1;p64 rbp=0;p64 rsp=arv+2;{{{{{i64 _il12[1]={0};{rax=any_to_dec(10,0);_il12[0]=rax;}if(memo_load(0,_il12[0],0,1,&rax));else{p64 _iv12=arv;i64 _ia12[2];arv=_ia12;{{{{i64 rsi=0;i64 rdi=1;i64 f5[7]={0};p64 rbp=f5;p64 rsp=rbp+6;{{{{pax=&_il12[0];rax=*pax;i64 rbx=rax;p64 pbx=pax;{rax=any_to_dec(2,0);rax=any_to_ltn(rbx,rax);}}i64 zfg=any_to_bit(rax,i64);if(zfg){{{{pax=&_il12[0];rax=*pax;goto _ie12;}}}}}}}}{{{pax=&ars[1];rax=*pax;i64 rbx=rax;p64 pbx=0;{i64 rsi=0;i64 rdi=1;p64 rbp=0;p64 rsp=arv+1;{{{{{pax=&_il12[0];rax=*pax;i64 rbx=rax;p64 pbx=pax;{rax=any_to_dec(1,0);rax=any_to_sub(rbx,rax);}}}rsp[0]=rax;}}}pbx=any_to_obj(rbx,1);rax=fun0_i(rdi,rsp,pbx);
#if !defined(__clang__) || defined(__TINYC__)
rax=ally_tail_finish(rax);
#endif
}}i64 rbx=rax;p64 pbx=pax;{{pax=&ars[1];rax=*pax;i64 rbx=rax;p64 pbx=0;{i64 rsi=0;i64 rdi=1;p64 rbp=0;p64 rsp=arv+1;{{{{{pax=&_il12[0];rax=*pax;i64 rbx=rax;p64 pbx=pax;{rax=any_to_dec(2,0);rax=any_to_sub(rbx,rax);}}}rsp[0]=rax;}}}pbx=any_to_obj(rbx,1);rax=fun0_i(rdi,rsp,pbx);
#if !defined(__clang__) || defined(__TINYC__)
rax=ally_tail_finish(rax);
#endif
}}rax=any_to_add(rbx,rax);}}goto _ie12;}}}}_ie12:;arv=_iv12;}memo_save(0,_il12[0],0,1,rax);}}rsp[0]=rax;}}}pbx=any_to_obj(rbx,1);rax=fun_to_get(pbx,x64)(rdi,rsp,pbx);call_recv_set(_sv11);}}}{{pax=&ars[2];*pax=rax;i64 rbx=rax;p64 pbx=pax;{{p64 rbp=new_to_get(0,8);blk_kind_set(rbp,KIND_FUN);fun_to_set(rbp,&fun1);len_to_set(rbp,1);env_to_set(rbp,art);rax=fun_to_any(rbp);}*pbx=rax;}}}{{pax=&ars[0];rax=*pax;i64 _br=rax;static i64 _bf16;i64 rbx;p64 pbx=0;if(_bf16)rbx=_bf16;else{rbx=_br;pbx=any_to_obj(rbx,1);rax=str_to_any(_s2);static i64 rsi;p64 slt;rax=any_to_key(rax,rbx,&slt,pbx,&rsi,rsi,0);pax=slt;_bf16=rax;rbx=rax;}{i64 _sv16=call_recv_get();call_recv_set(_br);i64 rsi=0;i64 rdi=2;p64 rbp=0;p64 rsp=arv+3;{{{{{i64 _il17[1]={0};{rax=any_to_dec(4,0);_il17[0]=rax;}{{{{i64 rsi=0;i64 rdi=1;i64 f8[7]={0};p64 rbp=f8;p64 rsp=rbp+6;{{{{pax=&_il17[0];rax=*pax;i64 rbx=rax;p64 pbx=pax;{rax=any_to_dec(0,0);rax=any_to_gtn(rbx,rax);}}i64 zfg=any_to_bit(rax,i64);if(zfg){{{{pax=&_il17[0];rax=*pax;goto _ie17;}}}}if(!zfg){if(!zfg){{{{rax=any_to_dec(0,0);goto _ie17;}}}zfg=1;}zfg=1;}}}}}}}}_ie17:;}}rsp[0]=rax;}{{{i64 _il18[1]={0};{{rax=0;i64 rbx=rax;p64 pbx=pax;{rax=any_to_dec(1,0);rax=any_to_sub(rbx,rax);}}_il18[0]=rax;}{{{{i64 rsi=0;i64 rdi=1;i64 f9[7]={0};p64 rbp=f9;p64 rsp=rbp+6;{{{{pax=&_il18[0];rax=*pax;i64 rbx=rax;p64 pbx=pax;{rax=any_to_dec(0,0);rax=any_to_gtn(rbx,rax);}}i64 zfg=any_to_bit(rax,i64);if(zfg){{{{pax=&_il18[0];rax=*pax;goto _ie18;}}}}if(!zfg){if(!zfg){{{{rax=any_to_dec(0,0);goto _ie18;}}}zfg=1;}zfg=1;}}}}}}}}_ie18:;}}rsp[1]=rax;}}}pbx=any_to_obj(rbx,1);rax=fun_to_get(pbx,x64)(rdi,rsp,pbx);call_recv_set(_sv16);}}}{{pax=&ars[3];*pax=rax;i64 rbx=rax;p64 pbx=pax;{{p64 rbp=new_to_get(0,8);blk_kind_set(rbp,KIND_FUN);fun_to_set(rbp,&fun2);len_to_set(rbp,1);env_to_set(rbp,art);rax=fun_to_any(rbp);}*pbx=rax;}}}{{pax=&ars[4];*pax=rax;i64 rbx=rax;p64 pbx=pax;{{pax=&ars[3];rax=*pax;i64 rbx=rax;p64 pbx=0;{i64 rsi=0;i64 rdi=1;p64 rbp=0;p64 rsp=arv+5;{{{{rax=any_to_dec(1,0);}rsp[0]=rax;}}}pbx=any_to_obj(rbx,1);rax=fun2_i(rdi,rsp,pbx);
#if !defined(__clang__) || defined(__TINYC__)
rax=ally_tail_finish(rax);
#endif
}}*pbx=rax;}}}{{pax=&ars[5];*pax=rax;i64 rbx=rax;p64 pbx=pax;{{pax=&ars[3];rax=*pax;i64 rbx=rax;p64 pbx=0;{i64 rsi=0;i64 rdi=1;p64 rbp=0;p64 rsp=arv+6;{{{{rax=any_to_dec(1,0);}rsp[0]=rax;}}}pbx=any_to_obj(rbx,1);rax=fun2_i(rdi,rsp,pbx);
#if !defined(__clang__) || defined(__TINYC__)
rax=ally_tail_finish(rax);
#endif
}}*pbx=rax;}}}{{{pax=&ars[4];rax=*pax;i64 rbx=rax;p64 pbx=pax;{rax=str_to_any(_s1);pbx=any_to_obj(rbx,1);static i64 rsi;p64 slt;rax=any_to_key(rax,rbx,&slt,pbx,&rsi,rsi,1);pax=slt;}}i64 rbx=rax;p64 pbx=pax;{rax=any_to_dec(2,0);*pbx=rax;}}}{{pax=&ars[0];rax=*pax;i64 _br=rax;static i64 _bf20;i64 rbx;p64 pbx=0;if(_bf20)rbx=_bf20;else{rbx=_br;pbx=any_to_obj(rbx,1);rax=str_to_any(_s2);static i64 rsi;p64 slt;rax=any_to_key(rax,rbx,&slt,pbx,&rsi,rsi,0);pax=slt;_bf20=rax;rbx=rax;}{i64 _sv20=call_recv_get();call_recv_set(_br);i64 rsi=0;i64 rdi=2;p64 rbp=0;p64 rsp=arv+6;{{{{{pax=&ars[4];rax=*pax;i64 rbx=rax;p64 pbx=pax;{rax=str_to_any(_s1);pbx=any_to_obj(rbx,1);static i64 rsi;p64 slt;rax=any_to_key(rax,rbx,&slt,pbx,&rsi,rsi,0);pax=slt;}}}rsp[0]=rax;}{{{pax=&ars[5];rax=*pax;i64 rbx=rax;p64 pbx=pax;{rax=str_to_any(_s1);pbx=any_to_obj(rbx,1);static i64 rsi;p64 slt;rax=any_to_key(rax,rbx,&slt,pbx,&rsi,rsi,0);pax=slt;}}}rsp[1]=rax;}}}pbx=any_to_obj(rbx,1);rax=fun_to_get(pbx,x64)(rdi,rsp,pbx);call_recv_set(_sv20);}}}{{pax=&ars[0];rax=*pax;i64 _br=rax;static i64 _bf21;i64 rbx;p64 pbx=0;if(_bf21)rbx=_bf21;else{rbx=_br;pbx=any_to_obj(rbx,1);rax=str_to_any(_s2);static i64 rsi;p64 slt;rax=any_to_key(rax,rbx,&slt,pbx,&rsi,rsi,0);pax=slt;_bf21=rax;rbx=rax;}{i64 _sv21=call_recv_get();call_recv_set(_br);i64 rsi=0;i64 rdi=1;p64 rbp=0;p64 rsp=arv+6;{{{{{pax=&ars[4];rax=*pax;i64 rbx=rax;p64 pbx=pax;{pax=&ars[5];rax=*pax;rax=any_to_cmp(rbx,rax);}}}rsp[0]=rax;}}}pbx=any_to_obj(rbx,1);rax=fun_to_get(pbx,x64)(rdi,rsp,pbx);call_recv_set(_sv21);}}}{{pax=&ars[6];*pax=rax;i64 rbx=rax;p64 pbx=pax;{{p64 rbp=new_to_get(0,8);blk_kind_set(rbp,KIND_FUN);fun_to_set(rbp,&fun3);len_to_set(rbp,1);env_to_set(rbp,art);rax=fun_to_any(rbp);}*pbx=rax;}}}{{pax=&ars[7];*pax=rax;i64 rbx=rax;p64 pbx=pax;{{pax=&ars[6];rax=*pax;i64 rbx=rax;p64 pbx=0;{i64 rsi=0;i64 rdi=1;p64 rbp=0;p64 rsp=arv+8;{{{{rax=any_to_dec(0,0);}rsp[0]=rax;}}}pbx=any_to_obj(rbx,1);rax=fun3_i(rdi,rsp,pbx);
#if !defined(__clang__) || defined(__TINYC__)
rax=ally_tail_finish(rax);
#endif
}}*pbx=rax;}}}{{pax=&ars[8];*pax=rax;i64 rbx=rax;p64 pbx=pax;{{pax=&ars[6];rax=*pax;i64 rbx=rax;p64 pbx=0;{i64 rsi=0;i64 rdi=1;p64 rbp=0;p64 rsp=arv+9;{{{{rax=any_to_dec(0,0);}rsp[0]=rax;}}}pbx=any_to_obj(rbx,1);rax=fun3_i(rdi,rsp,pbx);
#if !defined(__clang__) || defined(__TINYC__)
rax=ally_tail_finish(rax);
#endif
}}*pbx=rax;}}}{{pax=&ars[0];rax=*pax;i64 _br=rax;static i64 _bf22;i64 rbx;p64 pbx=0;if(_bf22)rbx=_bf22;else{rbx=_br;pbx=any_to_obj(rbx,1);rax=str_to_any(_s2);static i64 rsi;p64 slt;rax=any_to_key(rax,rbx,&slt,pbx,&rsi,rsi,0);pax=slt;_bf22=rax;rbx=rax;}{i64 _sv22=call_recv_get();call_recv_set(_br);i64 rsi=0;i64 rdi=1;p64 rbp=0;p64 rsp=arv+9;{{{{{pax=&ars[7];rax=*pax;i64 rbx=rax;p64 pbx=pax;{pax=&ars[8];rax=*pax;rax=any_to_cmp(rbx,rax);}}}rsp[0]=rax;}}}pbx=any_to_obj(rbx,1);rax=fun_to_get(pbx,x64)(rdi,rsp,pbx);call_recv_set(_sv22);}}}{{pax=&ars[0];rax=*pax;i64 _br=rax;static i64 _bf23;i64 rbx;p64 pbx=0;if(_bf23)rbx=_bf23;else{rbx=_br;pbx=any_to_obj(rbx,1);rax=str_to_any(_s2);static i64 rsi;p64 slt;rax=any_to_key(rax,rbx,&slt,pbx,&rsi,rsi,0);pax=slt;_bf23=rax;rbx=rax;}{i64 _sv23=call_recv_get();call_recv_set(_br);i64 rsi=0;i64 rdi=2;p64 rbp=0;p64 rsp=arv+9;{{{{{pax=&ars[7];rax=*pax;i64 rbx=rax;p64 pbx=pax;{rax=str_to_any(_s1);pbx=any_to_obj(rbx,1);static i64 rsi;p64 slt;rax=any_to_key(rax,rbx,&slt,pbx,&rsi,rsi,0);pax=slt;}}}rsp[0]=rax;}{{{pax=&ars[8];rax=*pax;i64 rbx=rax;p64 pbx=pax;{rax=str_to_any(_s1);pbx=any_to_obj(rbx,1);static i64 rsi;p64 slt;rax=any_to_key(rax,rbx,&slt,pbx,&rsi,rsi,0);pax=slt;}}}rsp[1]=rax;}}}pbx=any_to_obj(rbx,1);rax=fun_to_get(pbx,x64)(rdi,rsp,pbx);call_recv_set(_sv23);}}}{{pax=&ars[0];rax=*pax;i64 _br=rax;static i64 _bf24;i64 rbx;p64 pbx=0;if(_bf24)rbx=_bf24;else{rbx=_br;pbx=any_to_obj(rbx,1);rax=str_to_any(_s2);static i64 rsi;p64 slt;rax=any_to_key(rax,rbx,&slt,pbx,&rsi,rsi,0);pax=slt;_bf24=rax;rbx=rax;}{i64 _sv24=call_recv_get();call_recv_set(_br);i64 rsi=0;i64 rdi=1;p64 rbp=0;p64 rsp=arv+9;{{{{{pax=&ars[6];rax=*pax;i64 rbx=rax;p64 pbx=0;{i64 rsi=0;i64 rdi=1;p64 rbp=0;p64 rsp=arv+10;{{{{rax=any_to_dec(3,0);}rsp[0]=rax;}}}pbx=any_to_obj(rbx,1);rax=fun3_i(rdi,rsp,pbx);
#if !defined(__clang__) || defined(__TINYC__)
rax=ally_tail_finish(rax);
#endif
}}}rsp[0]=rax;}}}pbx=any_to_obj(rbx,1);rax=fun_to_get(pbx,x64)(rdi,rsp,pbx);call_recv_set(_sv24);}}}}}}while(0);ally_loop_drain();return 0;}