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
static i64 fun0(i64,p64,p64);static i64 fun0_i(i64,p64,p64);static i64 fun1(i64,p64,p64);static i64 fun1_i(i64,p64,p64);static i64 fun0_r(i64,p64,p64);static i64 fun0_ri(i64,p64,p64);static inline __attribute__((always_inline)) i64 fun0_b(i64 arc,p64 arv,p64 art,i64 _raw){art=env_to_get(art,p64);i64 rax=0;p64 pax=0;i08 eax=0;do{i64 rsi=0;i64 rdi=1;i64 f1[7]={0};p64 rbp=f1;p64 rsp=rbp+6;{{{p64 agv=arv;{{{rax=0<arc?agv[0]:null;if(_raw){pax=&f1[6];*pax=agv[0];}else{pax=&f1[6];*pax=f64_to_bits(any_to_f64(rax));}}}}}_ts1:;{{{{{{{{f64 _fl=({pax=&f1[6];bits_to_f64(*pax);});f64 _fr=(0x0p+0);rax=var_to_any(_fl==_fr);}i64 zfg=any_to_bit(rax,i64);if(zfg){{{{i64 rsi=0;i64 rdi=2;p64 rsp;p64 rbp=arr_lit_new(rdi,&rsp);len_to_set(rbp,rdi);{{{{rax=null;}rsp[0]=rax;}{{rax=null;}rsp[1]=rax;}}rax=mem_to_any(rbp);}return rax;}}}}}}}}{i64 rsi=0;i64 rdi=2;p64 rsp;p64 rbp=arr_lit_new(rdi,&rsp);len_to_set(rbp,rdi);{{{{{i64 _il1[1]={0};{{f64 _fl=({pax=&f1[6];bits_to_f64(*pax);});f64 _fr=(0x1p+0);rax=flt_to_any(_fl-_fr);}rax=f64_to_bits(any_to_f64(rax));_il1[0]=rax;}p64 _iv1=arv;i64 _ia1[3];arv=_ia1;{{{{{{{{f64 _fl=({pax=&_il1[0];bits_to_f64(*pax);});f64 _fr=(0x0p+0);rax=var_to_any(_fl==_fr);}i64 zfg=any_to_bit(rax,i64);if(zfg){{{{i64 rsi=0;i64 rdi=2;p64 rsp;p64 rbp=arr_lit_new(rdi,&rsp);len_to_set(rbp,rdi);{{{{rax=null;}rsp[0]=rax;}{{rax=null;}rsp[1]=rax;}}rax=mem_to_any(rbp);}goto _ie1;}}}}}}}}{i64 rsi=0;i64 rdi=2;p64 rsp;p64 rbp=arr_lit_new(rdi,&rsp);len_to_set(rbp,rdi);{{{{{pax=&ars[4];rax=*pax;i64 rbx=rax;p64 pbx=0;{i64 rsi=0;i64 rdi=1;p64 rbp=0;p64 rsp=arv+1;{{{{rsp[0]=f64_to_bits((({pax=&_il1[0];bits_to_f64(*pax);})-(0x1p+0)));}}}}pbx=any_to_obj(rbx,1);rax=fun0_ri(rdi,rsp,pbx);
#if !defined(__clang__) || defined(__TINYC__)
rax=ally_tail_finish(rax);
#endif
}}}rsp[0]=rax;}{{{pax=&ars[4];rax=*pax;i64 rbx=rax;p64 pbx=0;{i64 rsi=0;i64 rdi=1;p64 rbp=0;p64 rsp=arv+1;{{{{rsp[0]=f64_to_bits((({pax=&_il1[0];bits_to_f64(*pax);})-(0x1p+0)));}}}}pbx=any_to_obj(rbx,1);rax=fun0_ri(rdi,rsp,pbx);
#if !defined(__clang__) || defined(__TINYC__)
rax=ally_tail_finish(rax);
#endif
}}}rsp[1]=rax;}}rax=mem_to_any(rbp);}goto _ie1;}}}}_ie1:;arv=_iv1;}}rsp[0]=rax;}{{{i64 _il2[1]={0};{{f64 _fl=({pax=&f1[6];bits_to_f64(*pax);});f64 _fr=(0x1p+0);rax=flt_to_any(_fl-_fr);}rax=f64_to_bits(any_to_f64(rax));_il2[0]=rax;}p64 _iv2=arv;i64 _ia2[3];arv=_ia2;{{{{{{{{f64 _fl=({pax=&_il2[0];bits_to_f64(*pax);});f64 _fr=(0x0p+0);rax=var_to_any(_fl==_fr);}i64 zfg=any_to_bit(rax,i64);if(zfg){{{{i64 rsi=0;i64 rdi=2;p64 rsp;p64 rbp=arr_lit_new(rdi,&rsp);len_to_set(rbp,rdi);{{{{rax=null;}rsp[0]=rax;}{{rax=null;}rsp[1]=rax;}}rax=mem_to_any(rbp);}goto _ie2;}}}}}}}}{i64 rsi=0;i64 rdi=2;p64 rsp;p64 rbp=arr_lit_new(rdi,&rsp);len_to_set(rbp,rdi);{{{{{pax=&ars[4];rax=*pax;i64 rbx=rax;p64 pbx=0;{i64 rsi=0;i64 rdi=1;p64 rbp=0;p64 rsp=arv+1;{{{{rsp[0]=f64_to_bits((({pax=&_il2[0];bits_to_f64(*pax);})-(0x1p+0)));}}}}pbx=any_to_obj(rbx,1);rax=fun0_ri(rdi,rsp,pbx);
#if !defined(__clang__) || defined(__TINYC__)
rax=ally_tail_finish(rax);
#endif
}}}rsp[0]=rax;}{{{pax=&ars[4];rax=*pax;i64 rbx=rax;p64 pbx=0;{i64 rsi=0;i64 rdi=1;p64 rbp=0;p64 rsp=arv+1;{{{{rsp[0]=f64_to_bits((({pax=&_il2[0];bits_to_f64(*pax);})-(0x1p+0)));}}}}pbx=any_to_obj(rbx,1);rax=fun0_ri(rdi,rsp,pbx);
#if !defined(__clang__) || defined(__TINYC__)
rax=ally_tail_finish(rax);
#endif
}}}rsp[1]=rax;}}rax=mem_to_any(rbp);}goto _ie2;}}}}_ie2:;arv=_iv2;}}rsp[1]=rax;}}rax=mem_to_any(rbp);}return rax;}}}}}}}while(0);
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
static i64 fun1_i(i64 arc,p64 arv,p64 art){art=env_to_get(art,p64);i64 rax=0;p64 pax=0;i08 eax=0;do{i64 rsi=0;i64 rdi=1;i64 f2[7]={0};p64 rbp=f2;p64 rsp=rbp+6;{{{p64 agv=arv;{{{rax=0<arc?agv[0]:null;pax=&f2[6];*pax=rax;}}}}_ts2:;{{{{{{{{{pax=&f2[6];rax=*pax;i64 rbx=rax;p64 pbx=pax;{i64 _ii=(0LL);p64 slt;rax=any_to_idx_i(_ii,rbx,&slt,0);pax=slt;}}i64 rbx=rax;p64 pbx=pax;{rax=null;rax=any_to_cmp(rbx,rax);}}i64 zfg=any_to_bit(rax,i64);if(zfg){{{{{i64 rbx=rax;p64 pbx=pax;{{{{rax=any_to_dec(1,0);}}}rax=any_to_cast(rax,4);}}return rax;}}}}}}}}{{f64 _fl=((0x1p+0)+({{i64 _il3[1]={0};{{pax=&f2[6];rax=*pax;i64 rbx=rax;p64 pbx=pax;{i64 _ii=(0LL);p64 slt;rax=any_to_idx_i(_ii,rbx,&slt,0);pax=slt;}}_il3[0]=rax;}if(memo_load(1,_il3[0],0,1,&rax));else{p64 _iv3=arv;i64 _ia3[3];arv=_ia3;{{{{{{{{{pax=&_il3[0];rax=*pax;i64 rbx=rax;p64 pbx=pax;{i64 _ii=(0LL);p64 slt;rax=any_to_idx_i(_ii,rbx,&slt,0);pax=slt;}}i64 rbx=rax;p64 pbx=pax;{rax=null;rax=any_to_cmp(rbx,rax);}}i64 zfg=any_to_bit(rax,i64);if(zfg){{{{{i64 rbx=rax;p64 pbx=pax;{{{{rax=any_to_dec(1,0);}}}rax=any_to_cast(rax,4);}}goto _ie3;}}}}}}}}{{f64 _fl=((0x1p+0)+({{pax=&ars[5];rax=*pax;i64 rbx=rax;p64 pbx=0;{i64 rsi=0;i64 rdi=1;p64 rbp=0;p64 rsp=arv+1;{{{{{pax=&_il3[0];rax=*pax;i64 rbx=rax;p64 pbx=pax;{i64 _ii=(0LL);p64 slt;rax=any_to_idx_i(_ii,rbx,&slt,0);pax=slt;}}}rsp[0]=rax;}}}pbx=any_to_obj(rbx,1);rax=fun1_i(rdi,rsp,pbx);
#if !defined(__clang__) || defined(__TINYC__)
rax=ally_tail_finish(rax);
#endif
}}any_to_f64(rax);}));f64 _fr=({{pax=&ars[5];rax=*pax;i64 rbx=rax;p64 pbx=0;{i64 rsi=0;i64 rdi=1;p64 rbp=0;p64 rsp=arv+1;{{{{{pax=&_il3[0];rax=*pax;i64 rbx=rax;p64 pbx=pax;{i64 _ii=(1LL);p64 slt;rax=any_to_idx_i(_ii,rbx,&slt,0);pax=slt;}}}rsp[0]=rax;}}}pbx=any_to_obj(rbx,1);rax=fun1_i(rdi,rsp,pbx);
#if !defined(__clang__) || defined(__TINYC__)
rax=ally_tail_finish(rax);
#endif
}}any_to_f64(rax);});rax=flt_to_any(_fl+_fr);}goto _ie3;}}}}_ie3:;arv=_iv3;}memo_save(1,_il3[0],0,1,rax);}any_to_f64(rax);}));f64 _fr=({{i64 _il4[1]={0};{{pax=&f2[6];rax=*pax;i64 rbx=rax;p64 pbx=pax;{i64 _ii=(1LL);p64 slt;rax=any_to_idx_i(_ii,rbx,&slt,0);pax=slt;}}_il4[0]=rax;}if(memo_load(1,_il4[0],0,1,&rax));else{p64 _iv4=arv;i64 _ia4[3];arv=_ia4;{{{{{{{{{pax=&_il4[0];rax=*pax;i64 rbx=rax;p64 pbx=pax;{i64 _ii=(0LL);p64 slt;rax=any_to_idx_i(_ii,rbx,&slt,0);pax=slt;}}i64 rbx=rax;p64 pbx=pax;{rax=null;rax=any_to_cmp(rbx,rax);}}i64 zfg=any_to_bit(rax,i64);if(zfg){{{{{i64 rbx=rax;p64 pbx=pax;{{{{rax=any_to_dec(1,0);}}}rax=any_to_cast(rax,4);}}goto _ie4;}}}}}}}}{{f64 _fl=((0x1p+0)+({{pax=&ars[5];rax=*pax;i64 rbx=rax;p64 pbx=0;{i64 rsi=0;i64 rdi=1;p64 rbp=0;p64 rsp=arv+1;{{{{{pax=&_il4[0];rax=*pax;i64 rbx=rax;p64 pbx=pax;{i64 _ii=(0LL);p64 slt;rax=any_to_idx_i(_ii,rbx,&slt,0);pax=slt;}}}rsp[0]=rax;}}}pbx=any_to_obj(rbx,1);rax=fun1_i(rdi,rsp,pbx);
#if !defined(__clang__) || defined(__TINYC__)
rax=ally_tail_finish(rax);
#endif
}}any_to_f64(rax);}));f64 _fr=({{pax=&ars[5];rax=*pax;i64 rbx=rax;p64 pbx=0;{i64 rsi=0;i64 rdi=1;p64 rbp=0;p64 rsp=arv+1;{{{{{pax=&_il4[0];rax=*pax;i64 rbx=rax;p64 pbx=pax;{i64 _ii=(1LL);p64 slt;rax=any_to_idx_i(_ii,rbx,&slt,0);pax=slt;}}}rsp[0]=rax;}}}pbx=any_to_obj(rbx,1);rax=fun1_i(rdi,rsp,pbx);
#if !defined(__clang__) || defined(__TINYC__)
rax=ally_tail_finish(rax);
#endif
}}any_to_f64(rax);});rax=flt_to_any(_fl+_fr);}goto _ie4;}}}}_ie4:;arv=_iv4;}memo_save(1,_il4[0],0,1,rax);}any_to_f64(rax);});rax=flt_to_any(_fl+_fr);}return rax;}}}}}}}while(0);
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
int main(int argc, char** argv){i64 rax=0;p64 pax=0;i08 eax=0;_argc=argc;_argv=argv;art=(p64)_re;ars=(p64)_rs;ars_end=ars+sizeof(_rs)/sizeof(i64);are=(p64)_re;arv=ars+1033;do{{{{{i64 mod_v=mod_sys();p64 pbx=&mod_v;{p64 mod=any_to_obj(*pbx,1);rax=str_to_any(_s0);static i64 rsi;p64 slt;rax=any_to_key(rax,*pbx,&slt,mod,&rsi,rsi,0);pax=slt;pax=&ars[0];*pax=rax;}}}{{i64 mod_v=mod_performance();p64 pbx=&mod_v;rax=*pbx;pax=&ars[1];*pax=rax;}}{{pax=&ars[2];*pax=rax;i64 rbx=rax;p64 pbx=pax;{{pax=&ars[1];rax=*pax;i64 _br=rax;static i64 _bf0;i64 rbx;p64 pbx=0;if(_bf0)rbx=_bf0;else{rbx=_br;pbx=any_to_obj(rbx,1);rax=str_to_any(_s1);static i64 rsi;p64 slt;rax=any_to_key(rax,rbx,&slt,pbx,&rsi,rsi,0);pax=slt;_bf0=rax;rbx=rax;}{i64 _sv0=call_recv_get();call_recv_set(_br);i64 rsi=0;i64 rdi=0;p64 rbp=0;p64 rsp=arv+3;{{}}pbx=any_to_obj(rbx,1);rax=fun_to_get(pbx,x64)(rdi,rsp,pbx);call_recv_set(_sv0);}}*pbx=rax;}}}{{f64 _fv=(0x1.cp+3);pax=&ars[3];*pax=f64_to_bits(_fv);}}{{pax=&ars[4];*pax=rax;i64 rbx=rax;p64 pbx=pax;{{p64 rbp=new_to_get(0,8);blk_kind_set(rbp,KIND_FUN);fun_to_set(rbp,&fun0);len_to_set(rbp,1);env_to_set(rbp,art);rax=fun_to_any(rbp);}*pbx=rax;}}}{{pax=&ars[5];*pax=rax;i64 rbx=rax;p64 pbx=pax;{{p64 rbp=new_to_get(0,8);blk_kind_set(rbp,KIND_FUN);fun_to_set(rbp,&fun1);len_to_set(rbp,1);env_to_set(rbp,art);rax=fun_to_any(rbp);}*pbx=rax;}}}{{f64 _fv=({pax=&ars[3];bits_to_f64(*pax);});pax=&ars[6];*pax=f64_to_bits(_fv);}}{{f64 _fv=(({pax=&ars[6];bits_to_f64(*pax);})+(0x1p+0));pax=&ars[7];*pax=f64_to_bits(_fv);}}{{pax=&ars[0];rax=*pax;i64 _br=rax;static i64 _bf5;i64 rbx;p64 pbx=0;if(_bf5)rbx=_bf5;else{rbx=_br;pbx=any_to_obj(rbx,1);rax=str_to_any(_s2);static i64 rsi;p64 slt;rax=any_to_key(rax,rbx,&slt,pbx,&rsi,rsi,0);pax=slt;_bf5=rax;rbx=rax;}{i64 _sv5=call_recv_get();call_recv_set(_br);i64 rsi=0;i64 rdi=1;p64 rbp=0;p64 rsp=arv+8;{{{{{{{rax=str_to_any(_s3);i64 rbx=rax;p64 pbx=pax;{pax=&ars[7];rax=flt_to_any(bits_to_f64(*pax));rax=any_to_add(rbx,rax);}}i64 rbx=rax;p64 pbx=pax;{rax=str_to_any(_s4);rax=any_to_add(rbx,rax);}}i64 rbx=rax;p64 pbx=pax;{{i64 _il6[1]={0};{{i64 _il7[1]={0};{pax=&ars[7];rax=flt_to_any(bits_to_f64(*pax));rax=f64_to_bits(any_to_f64(rax));_il7[0]=rax;}p64 _iv7=arv;i64 _ia7[3];arv=_ia7;{{{{{{{{f64 _fl=({pax=&_il7[0];bits_to_f64(*pax);});f64 _fr=(0x0p+0);rax=var_to_any(_fl==_fr);}i64 zfg=any_to_bit(rax,i64);if(zfg){{{{i64 rsi=0;i64 rdi=2;p64 rsp;p64 rbp=arr_lit_new(rdi,&rsp);len_to_set(rbp,rdi);{{{{rax=null;}rsp[0]=rax;}{{rax=null;}rsp[1]=rax;}}rax=mem_to_any(rbp);}goto _ie7;}}}}}}}}{i64 rsi=0;i64 rdi=2;p64 rsp;p64 rbp=arr_lit_new(rdi,&rsp);len_to_set(rbp,rdi);{{{{{pax=&ars[4];rax=*pax;i64 rbx=rax;p64 pbx=0;{i64 rsi=0;i64 rdi=1;p64 rbp=0;p64 rsp=arv+1;{{{{rsp[0]=f64_to_bits((({pax=&_il7[0];bits_to_f64(*pax);})-(0x1p+0)));}}}}pbx=any_to_obj(rbx,1);rax=fun0_ri(rdi,rsp,pbx);
#if !defined(__clang__) || defined(__TINYC__)
rax=ally_tail_finish(rax);
#endif
}}}rsp[0]=rax;}{{{pax=&ars[4];rax=*pax;i64 rbx=rax;p64 pbx=0;{i64 rsi=0;i64 rdi=1;p64 rbp=0;p64 rsp=arv+1;{{{{rsp[0]=f64_to_bits((({pax=&_il7[0];bits_to_f64(*pax);})-(0x1p+0)));}}}}pbx=any_to_obj(rbx,1);rax=fun0_ri(rdi,rsp,pbx);
#if !defined(__clang__) || defined(__TINYC__)
rax=ally_tail_finish(rax);
#endif
}}}rsp[1]=rax;}}rax=mem_to_any(rbp);}goto _ie7;}}}}_ie7:;arv=_iv7;}_il6[0]=rax;}if(memo_load(1,_il6[0],0,1,&rax));else{p64 _iv6=arv;i64 _ia6[3];arv=_ia6;{{{{{{{{{pax=&_il6[0];rax=*pax;i64 rbx=rax;p64 pbx=pax;{i64 _ii=(0LL);p64 slt;rax=any_to_idx_i(_ii,rbx,&slt,0);pax=slt;}}i64 rbx=rax;p64 pbx=pax;{rax=null;rax=any_to_cmp(rbx,rax);}}i64 zfg=any_to_bit(rax,i64);if(zfg){{{{{i64 rbx=rax;p64 pbx=pax;{{{{rax=any_to_dec(1,0);}}}rax=any_to_cast(rax,4);}}goto _ie6;}}}}}}}}{{f64 _fl=((0x1p+0)+({{pax=&ars[5];rax=*pax;i64 rbx=rax;p64 pbx=0;{i64 rsi=0;i64 rdi=1;p64 rbp=0;p64 rsp=arv+1;{{{{{pax=&_il6[0];rax=*pax;i64 rbx=rax;p64 pbx=pax;{i64 _ii=(0LL);p64 slt;rax=any_to_idx_i(_ii,rbx,&slt,0);pax=slt;}}}rsp[0]=rax;}}}pbx=any_to_obj(rbx,1);rax=fun1_i(rdi,rsp,pbx);
#if !defined(__clang__) || defined(__TINYC__)
rax=ally_tail_finish(rax);
#endif
}}any_to_f64(rax);}));f64 _fr=({{pax=&ars[5];rax=*pax;i64 rbx=rax;p64 pbx=0;{i64 rsi=0;i64 rdi=1;p64 rbp=0;p64 rsp=arv+1;{{{{{pax=&_il6[0];rax=*pax;i64 rbx=rax;p64 pbx=pax;{i64 _ii=(1LL);p64 slt;rax=any_to_idx_i(_ii,rbx,&slt,0);pax=slt;}}}rsp[0]=rax;}}}pbx=any_to_obj(rbx,1);rax=fun1_i(rdi,rsp,pbx);
#if !defined(__clang__) || defined(__TINYC__)
rax=ally_tail_finish(rax);
#endif
}}any_to_f64(rax);});rax=flt_to_any(_fl+_fr);}goto _ie6;}}}}_ie6:;arv=_iv6;}memo_save(1,_il6[0],0,1,rax);}rax=any_to_add(rbx,rax);}}}rsp[0]=rax;}}}pbx=any_to_obj(rbx,1);rax=fun_to_get(pbx,x64)(rdi,rsp,pbx);call_recv_set(_sv5);}}}{{pax=&ars[8];*pax=rax;i64 rbx=rax;p64 pbx=pax;{{i64 _il8[1]={0};{pax=&ars[6];rax=flt_to_any(bits_to_f64(*pax));rax=f64_to_bits(any_to_f64(rax));_il8[0]=rax;}p64 _iv8=arv;i64 _ia8[3];arv=_ia8;{{{{{{{{f64 _fl=({pax=&_il8[0];bits_to_f64(*pax);});f64 _fr=(0x0p+0);rax=var_to_any(_fl==_fr);}i64 zfg=any_to_bit(rax,i64);if(zfg){{{{i64 rsi=0;i64 rdi=2;p64 rsp;p64 rbp=arr_lit_new(rdi,&rsp);len_to_set(rbp,rdi);{{{{rax=null;}rsp[0]=rax;}{{rax=null;}rsp[1]=rax;}}rax=mem_to_any(rbp);}goto _ie8;}}}}}}}}{i64 rsi=0;i64 rdi=2;p64 rsp;p64 rbp=arr_lit_new(rdi,&rsp);len_to_set(rbp,rdi);{{{{{pax=&ars[4];rax=*pax;i64 rbx=rax;p64 pbx=0;{i64 rsi=0;i64 rdi=1;p64 rbp=0;p64 rsp=arv+1;{{{{rsp[0]=f64_to_bits((({pax=&_il8[0];bits_to_f64(*pax);})-(0x1p+0)));}}}}pbx=any_to_obj(rbx,1);rax=fun0_ri(rdi,rsp,pbx);
#if !defined(__clang__) || defined(__TINYC__)
rax=ally_tail_finish(rax);
#endif
}}}rsp[0]=rax;}{{{pax=&ars[4];rax=*pax;i64 rbx=rax;p64 pbx=0;{i64 rsi=0;i64 rdi=1;p64 rbp=0;p64 rsp=arv+1;{{{{rsp[0]=f64_to_bits((({pax=&_il8[0];bits_to_f64(*pax);})-(0x1p+0)));}}}}pbx=any_to_obj(rbx,1);rax=fun0_ri(rdi,rsp,pbx);
#if !defined(__clang__) || defined(__TINYC__)
rax=ally_tail_finish(rax);
#endif
}}}rsp[1]=rax;}}rax=mem_to_any(rbp);}goto _ie8;}}}}_ie8:;arv=_iv8;}*pbx=rax;}}}{i64 rsi=0;i64 rdi=10;i64 f3[16]={0};p64 rbp=f3;p64 rsp=rbp+6;{{{
#include "runtime-inline.h"
{i64 rsi=0;i64 rdi=0;p64 rbp=0;{f64 _fv=(0x1p+2);pax=&f3[15];*pax=f64_to_bits(_fv);}while(1){{f64 _fl=({pax=&f3[15];bits_to_f64(*pax);});f64 _fr=({pax=&ars[6];bits_to_f64(*pax);});rax=var_to_any(_fl<=_fr);}i64 zfg=any_to_bit(rax,i64);if(!zfg)break;{i64 rsi=0;i64 rdi=12;i64 f4[18]={0};p64 rbp=f4;p64 rsp=rbp+6;{{{{f64 _fv=({{rax=any_to_dec(1,0);i64 rbx=rax;p64 pbx=pax;{{{{{f64 _fl=(({pax=&ars[6];bits_to_f64(*pax);})-({pax=&f3[15];bits_to_f64(*pax);}));f64 _fr=(0x1p+2);rax=flt_to_any(_fl+_fr);}}}}rax=any_to_sal(rbx,rax);}}any_to_f64(rax);});pax=&f4[16];*pax=f64_to_bits(_fv);}}{{f64 _fv=(0x0p+0);pax=&f4[17];*pax=f64_to_bits(_fv);}}{i64 rsi=0;i64 rdi=13;i64 f5[19]={0};p64 rbp=f5;p64 rsp=rbp+6;{{{{i64 rsi=0;i64 rdi=0;p64 rbp=0;{f64 _fv=(0x0p+0);pax=&f5[18];*pax=f64_to_bits(_fv);}while(1){{f64 _fl=({pax=&f5[18];bits_to_f64(*pax);});f64 _fr=({pax=&f4[16];bits_to_f64(*pax);});rax=var_to_any(_fl<_fr);}i64 zfg=any_to_bit(rax,i64);if(!zfg)break;{{{{{f64 _fv=({{i64 _il9[1]={0};{{i64 _il10[1]={0};{pax=&f3[15];rax=flt_to_any(bits_to_f64(*pax));rax=f64_to_bits(any_to_f64(rax));_il10[0]=rax;}p64 _iv10=arv;i64 _ia10[3];arv=_ia10;{{{{{{{{f64 _fl=({pax=&_il10[0];bits_to_f64(*pax);});f64 _fr=(0x0p+0);rax=var_to_any(_fl==_fr);}i64 zfg=any_to_bit(rax,i64);if(zfg){{{{i64 rsi=0;i64 rdi=2;p64 rsp;p64 rbp=arr_lit_new(rdi,&rsp);len_to_set(rbp,rdi);{{{{rax=null;}rsp[0]=rax;}{{rax=null;}rsp[1]=rax;}}rax=mem_to_any(rbp);}goto _ie10;}}}}}}}}{i64 rsi=0;i64 rdi=2;p64 rsp;p64 rbp=arr_lit_new(rdi,&rsp);len_to_set(rbp,rdi);{{{{{pax=&ars[4];rax=*pax;i64 rbx=rax;p64 pbx=0;{i64 rsi=0;i64 rdi=1;p64 rbp=0;p64 rsp=arv+1;{{{{rsp[0]=f64_to_bits((({pax=&_il10[0];bits_to_f64(*pax);})-(0x1p+0)));}}}}pbx=any_to_obj(rbx,1);rax=fun0_ri(rdi,rsp,pbx);
#if !defined(__clang__) || defined(__TINYC__)
rax=ally_tail_finish(rax);
#endif
}}}rsp[0]=rax;}{{{pax=&ars[4];rax=*pax;i64 rbx=rax;p64 pbx=0;{i64 rsi=0;i64 rdi=1;p64 rbp=0;p64 rsp=arv+1;{{{{rsp[0]=f64_to_bits((({pax=&_il10[0];bits_to_f64(*pax);})-(0x1p+0)));}}}}pbx=any_to_obj(rbx,1);rax=fun0_ri(rdi,rsp,pbx);
#if !defined(__clang__) || defined(__TINYC__)
rax=ally_tail_finish(rax);
#endif
}}}rsp[1]=rax;}}rax=mem_to_any(rbp);}goto _ie10;}}}}_ie10:;arv=_iv10;}_il9[0]=rax;}if(memo_load(1,_il9[0],0,1,&rax));else{p64 _iv9=arv;i64 _ia9[3];arv=_ia9;{{{{{{{{{pax=&_il9[0];rax=*pax;i64 rbx=rax;p64 pbx=pax;{i64 _ii=(0LL);p64 slt;rax=any_to_idx_i(_ii,rbx,&slt,0);pax=slt;}}i64 rbx=rax;p64 pbx=pax;{rax=null;rax=any_to_cmp(rbx,rax);}}i64 zfg=any_to_bit(rax,i64);if(zfg){{{{{i64 rbx=rax;p64 pbx=pax;{{{{rax=any_to_dec(1,0);}}}rax=any_to_cast(rax,4);}}goto _ie9;}}}}}}}}{{f64 _fl=((0x1p+0)+({{pax=&ars[5];rax=*pax;i64 rbx=rax;p64 pbx=0;{i64 rsi=0;i64 rdi=1;p64 rbp=0;p64 rsp=arv+1;{{{{{pax=&_il9[0];rax=*pax;i64 rbx=rax;p64 pbx=pax;{i64 _ii=(0LL);p64 slt;rax=any_to_idx_i(_ii,rbx,&slt,0);pax=slt;}}}rsp[0]=rax;}}}pbx=any_to_obj(rbx,1);rax=fun1_i(rdi,rsp,pbx);
#if !defined(__clang__) || defined(__TINYC__)
rax=ally_tail_finish(rax);
#endif
}}any_to_f64(rax);}));f64 _fr=({{pax=&ars[5];rax=*pax;i64 rbx=rax;p64 pbx=0;{i64 rsi=0;i64 rdi=1;p64 rbp=0;p64 rsp=arv+1;{{{{{pax=&_il9[0];rax=*pax;i64 rbx=rax;p64 pbx=pax;{i64 _ii=(1LL);p64 slt;rax=any_to_idx_i(_ii,rbx,&slt,0);pax=slt;}}}rsp[0]=rax;}}}pbx=any_to_obj(rbx,1);rax=fun1_i(rdi,rsp,pbx);
#if !defined(__clang__) || defined(__TINYC__)
rax=ally_tail_finish(rax);
#endif
}}any_to_f64(rax);});rax=flt_to_any(_fl+_fr);}goto _ie9;}}}}_ie9:;arv=_iv9;}memo_save(1,_il9[0],0,1,rax);}any_to_f64(rax);});pax=&f4[17];*pax=f64_to_bits(bits_to_f64(*pax)+_fv);}}}}}{pax=&f5[18];*pax=f64_to_bits(bits_to_f64(*pax)+1.0);}}}}}}}{{pax=&ars[0];rax=*pax;i64 _br=rax;static i64 _bf11;i64 rbx;p64 pbx=0;if(_bf11)rbx=_bf11;else{rbx=_br;pbx=any_to_obj(rbx,1);rax=str_to_any(_s2);static i64 rsi;p64 slt;rax=any_to_key(rax,rbx,&slt,pbx,&rsi,rsi,0);pax=slt;_bf11=rax;rbx=rax;}{i64 _sv11=call_recv_get();call_recv_set(_br);i64 rsi=0;i64 rdi=1;p64 rbp=0;p64 rsp=arv+12;{{{{{{{{pax=&f4[16];rax=flt_to_any(bits_to_f64(*pax));i64 rbx=rax;p64 pbx=pax;{rax=str_to_any(_s5);rax=any_to_add(rbx,rax);}}i64 rbx=rax;p64 pbx=pax;{pax=&f3[15];rax=flt_to_any(bits_to_f64(*pax));rax=any_to_add(rbx,rax);}}i64 rbx=rax;p64 pbx=pax;{rax=str_to_any(_s4);rax=any_to_add(rbx,rax);}}i64 rbx=rax;p64 pbx=pax;{pax=&f4[17];rax=flt_to_any(bits_to_f64(*pax));rax=any_to_add(rbx,rax);}}}rsp[0]=rax;}}}pbx=any_to_obj(rbx,1);rax=fun_to_get(pbx,x64)(rdi,rsp,pbx);call_recv_set(_sv11);}}}}}}{f64 _fv=(0x1p+1);pax=&f3[15];*pax=f64_to_bits(bits_to_f64(*pax)+_fv);}}}
#include "runtime-noinline.h"
}}}}{{pax=&ars[0];rax=*pax;i64 _br=rax;static i64 _bf12;i64 rbx;p64 pbx=0;if(_bf12)rbx=_bf12;else{rbx=_br;pbx=any_to_obj(rbx,1);rax=str_to_any(_s2);static i64 rsi;p64 slt;rax=any_to_key(rax,rbx,&slt,pbx,&rsi,rsi,0);pax=slt;_bf12=rax;rbx=rax;}{i64 _sv12=call_recv_get();call_recv_set(_br);i64 rsi=0;i64 rdi=1;p64 rbp=0;p64 rsp=arv+9;{{{{{{{rax=str_to_any(_s6);i64 rbx=rax;p64 pbx=pax;{pax=&ars[6];rax=flt_to_any(bits_to_f64(*pax));rax=any_to_add(rbx,rax);}}i64 rbx=rax;p64 pbx=pax;{rax=str_to_any(_s4);rax=any_to_add(rbx,rax);}}i64 rbx=rax;p64 pbx=pax;{{i64 _il13[1]={0};{pax=&ars[8];rax=*pax;_il13[0]=rax;}if(memo_load(1,_il13[0],0,1,&rax));else{p64 _iv13=arv;i64 _ia13[3];arv=_ia13;{{{{{{{{{pax=&_il13[0];rax=*pax;i64 rbx=rax;p64 pbx=pax;{i64 _ii=(0LL);p64 slt;rax=any_to_idx_i(_ii,rbx,&slt,0);pax=slt;}}i64 rbx=rax;p64 pbx=pax;{rax=null;rax=any_to_cmp(rbx,rax);}}i64 zfg=any_to_bit(rax,i64);if(zfg){{{{{i64 rbx=rax;p64 pbx=pax;{{{{rax=any_to_dec(1,0);}}}rax=any_to_cast(rax,4);}}goto _ie13;}}}}}}}}{{f64 _fl=((0x1p+0)+({{pax=&ars[5];rax=*pax;i64 rbx=rax;p64 pbx=0;{i64 rsi=0;i64 rdi=1;p64 rbp=0;p64 rsp=arv+1;{{{{{pax=&_il13[0];rax=*pax;i64 rbx=rax;p64 pbx=pax;{i64 _ii=(0LL);p64 slt;rax=any_to_idx_i(_ii,rbx,&slt,0);pax=slt;}}}rsp[0]=rax;}}}pbx=any_to_obj(rbx,1);rax=fun1_i(rdi,rsp,pbx);
#if !defined(__clang__) || defined(__TINYC__)
rax=ally_tail_finish(rax);
#endif
}}any_to_f64(rax);}));f64 _fr=({{pax=&ars[5];rax=*pax;i64 rbx=rax;p64 pbx=0;{i64 rsi=0;i64 rdi=1;p64 rbp=0;p64 rsp=arv+1;{{{{{pax=&_il13[0];rax=*pax;i64 rbx=rax;p64 pbx=pax;{i64 _ii=(1LL);p64 slt;rax=any_to_idx_i(_ii,rbx,&slt,0);pax=slt;}}}rsp[0]=rax;}}}pbx=any_to_obj(rbx,1);rax=fun1_i(rdi,rsp,pbx);
#if !defined(__clang__) || defined(__TINYC__)
rax=ally_tail_finish(rax);
#endif
}}any_to_f64(rax);});rax=flt_to_any(_fl+_fr);}goto _ie13;}}}}_ie13:;arv=_iv13;}memo_save(1,_il13[0],0,1,rax);}rax=any_to_add(rbx,rax);}}}rsp[0]=rax;}}}pbx=any_to_obj(rbx,1);rax=fun_to_get(pbx,x64)(rdi,rsp,pbx);call_recv_set(_sv12);}}}{{pax=&ars[0];rax=*pax;i64 _br=rax;static i64 _bf14;i64 rbx;p64 pbx=0;if(_bf14)rbx=_bf14;else{rbx=_br;pbx=any_to_obj(rbx,1);rax=str_to_any(_s2);static i64 rsi;p64 slt;rax=any_to_key(rax,rbx,&slt,pbx,&rsi,rsi,0);pax=slt;_bf14=rax;rbx=rax;}{i64 _sv14=call_recv_get();call_recv_set(_br);i64 rsi=0;i64 rdi=2;p64 rbp=0;p64 rsp=arv+9;{{{{rax=str_to_any(_s7);}rsp[0]=rax;}{{{{pax=&ars[1];rax=*pax;i64 _br=rax;static i64 _bf15;i64 rbx;p64 pbx=0;if(_bf15)rbx=_bf15;else{rbx=_br;pbx=any_to_obj(rbx,1);rax=str_to_any(_s1);static i64 rsi;p64 slt;rax=any_to_key(rax,rbx,&slt,pbx,&rsi,rsi,0);pax=slt;_bf15=rax;rbx=rax;}{i64 _sv15=call_recv_get();call_recv_set(_br);i64 rsi=0;i64 rdi=0;p64 rbp=0;p64 rsp=arv+11;{{}}pbx=any_to_obj(rbx,1);rax=fun_to_get(pbx,x64)(rdi,rsp,pbx);call_recv_set(_sv15);}}i64 rbx=rax;p64 pbx=pax;{pax=&ars[2];rax=*pax;rax=any_to_sub(rbx,rax);}}}rsp[1]=rax;}}}pbx=any_to_obj(rbx,1);rax=fun_to_get(pbx,x64)(rdi,rsp,pbx);call_recv_set(_sv14);}}}}}}while(0);ally_loop_drain();return 0;}