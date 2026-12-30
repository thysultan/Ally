#include "runtime.h"
static i64 _re[1];
static i64 _rs[8388608];
static unsigned char _c0[]={99,111,110,115,111,108,101,0};static i64 _s0[4]={0,(i64)_c0,(i64)(sizeof(_c0)-1),(i64)&fun_of_str};
static unsigned char _c1[]={112,114,105,110,116,0};static i64 _s1[4]={0,(i64)_c1,(i64)(sizeof(_c1)-1),(i64)&fun_of_str};
static i64 fun0(i64,p64,p64);static i64 fun0_i(i64,p64,p64);static i64 fun1(i64,p64,p64);static i64 fun1_i(i64,p64,p64);static i64 fun0_r(i64,p64,p64);static i64 fun0_ri(i64,p64,p64);static i64 fun1_r(i64,p64,p64);static i64 fun1_ri(i64,p64,p64);static inline __attribute__((always_inline)) i64 fun0_b(i64 arc,p64 arv,p64 art,i64 _raw){art=env_to_get(art,p64);i64 rax=0;p64 pax=0;i08 eax=0;do{i64 rsi=0;i64 rdi=1;i64 f1[7]={0};p64 rbp=f1;p64 rsp=rbp+6;{{{p64 agv=arv;{{{rax=0<arc?agv[0]:null;if(_raw){pax=&f1[6];*pax=agv[0];}else{pax=&f1[6];*pax=f64_to_bits(any_to_f64(rax));}}}}}_ts1:;{{{{{{{{f64 _fl=({pax=&f1[6];bits_to_f64(*pax);});f64 _fr=(0x0p+0);rax=var_to_any(_fl==_fr);}i64 zfg=any_to_bit(rax,i64);if(zfg){{{{i64 rsi=0;i64 rdi=2;p64 rsp;p64 rbp=arr_lit_new(rdi,&rsp);len_to_set(rbp,rdi);{{{{rax=null;}rsp[0]=rax;}{{rax=null;}rsp[1]=rax;}}rax=mem_to_any(rbp);}return rax;}}}}}}}}{i64 rsi=0;i64 rdi=2;p64 rsp;p64 rbp=arr_lit_new(rdi,&rsp);len_to_set(rbp,rdi);{{{{{i64 _il0[1]={0};{{f64 _fl=({pax=&f1[6];bits_to_f64(*pax);});f64 _fr=(0x1p+0);rax=flt_to_any(_fl-_fr);}rax=f64_to_bits(any_to_f64(rax));_il0[0]=rax;}p64 _iv0=arv;i64 _ia0[3];arv=_ia0;{{{{{{{{f64 _fl=({pax=&_il0[0];bits_to_f64(*pax);});f64 _fr=(0x0p+0);rax=var_to_any(_fl==_fr);}i64 zfg=any_to_bit(rax,i64);if(zfg){{{{i64 rsi=0;i64 rdi=2;p64 rsp;p64 rbp=arr_lit_new(rdi,&rsp);len_to_set(rbp,rdi);{{{{rax=null;}rsp[0]=rax;}{{rax=null;}rsp[1]=rax;}}rax=mem_to_any(rbp);}goto _ie0;}}}}}}}}{i64 rsi=0;i64 rdi=2;p64 rsp;p64 rbp=arr_lit_new(rdi,&rsp);len_to_set(rbp,rdi);{{{{{pax=&ars[1];rax=*pax;i64 rbx=rax;p64 pbx=0;{i64 rsi=0;i64 rdi=1;p64 rbp=0;p64 rsp=arv+1;{{{{rsp[0]=f64_to_bits((({pax=&_il0[0];bits_to_f64(*pax);})-(0x1p+0)));}}}}pbx=any_to_obj(rbx,1);rax=fun0_ri(rdi,rsp,pbx);
#if !defined(__clang__) || defined(__TINYC__)
rax=ally_tail_finish(rax);
#endif
}}}rsp[0]=rax;}{{{pax=&ars[1];rax=*pax;i64 rbx=rax;p64 pbx=0;{i64 rsi=0;i64 rdi=1;p64 rbp=0;p64 rsp=arv+1;{{{{rsp[0]=f64_to_bits((({pax=&_il0[0];bits_to_f64(*pax);})-(0x1p+0)));}}}}pbx=any_to_obj(rbx,1);rax=fun0_ri(rdi,rsp,pbx);
#if !defined(__clang__) || defined(__TINYC__)
rax=ally_tail_finish(rax);
#endif
}}}rsp[1]=rax;}}rax=mem_to_any(rbp);}goto _ie0;}}}}_ie0:;arv=_iv0;}}rsp[0]=rax;}{{{i64 _il1[1]={0};{{f64 _fl=({pax=&f1[6];bits_to_f64(*pax);});f64 _fr=(0x1p+0);rax=flt_to_any(_fl-_fr);}rax=f64_to_bits(any_to_f64(rax));_il1[0]=rax;}p64 _iv1=arv;i64 _ia1[3];arv=_ia1;{{{{{{{{f64 _fl=({pax=&_il1[0];bits_to_f64(*pax);});f64 _fr=(0x0p+0);rax=var_to_any(_fl==_fr);}i64 zfg=any_to_bit(rax,i64);if(zfg){{{{i64 rsi=0;i64 rdi=2;p64 rsp;p64 rbp=arr_lit_new(rdi,&rsp);len_to_set(rbp,rdi);{{{{rax=null;}rsp[0]=rax;}{{rax=null;}rsp[1]=rax;}}rax=mem_to_any(rbp);}goto _ie1;}}}}}}}}{i64 rsi=0;i64 rdi=2;p64 rsp;p64 rbp=arr_lit_new(rdi,&rsp);len_to_set(rbp,rdi);{{{{{pax=&ars[1];rax=*pax;i64 rbx=rax;p64 pbx=0;{i64 rsi=0;i64 rdi=1;p64 rbp=0;p64 rsp=arv+1;{{{{rsp[0]=f64_to_bits((({pax=&_il1[0];bits_to_f64(*pax);})-(0x1p+0)));}}}}pbx=any_to_obj(rbx,1);rax=fun0_ri(rdi,rsp,pbx);
#if !defined(__clang__) || defined(__TINYC__)
rax=ally_tail_finish(rax);
#endif
}}}rsp[0]=rax;}{{{pax=&ars[1];rax=*pax;i64 rbx=rax;p64 pbx=0;{i64 rsi=0;i64 rdi=1;p64 rbp=0;p64 rsp=arv+1;{{{{rsp[0]=f64_to_bits((({pax=&_il1[0];bits_to_f64(*pax);})-(0x1p+0)));}}}}pbx=any_to_obj(rbx,1);rax=fun0_ri(rdi,rsp,pbx);
#if !defined(__clang__) || defined(__TINYC__)
rax=ally_tail_finish(rax);
#endif
}}}rsp[1]=rax;}}rax=mem_to_any(rbp);}goto _ie1;}}}}_ie1:;arv=_iv1;}}rsp[1]=rax;}}rax=mem_to_any(rbp);}return rax;}}}}}}}while(0);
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
static inline __attribute__((always_inline)) i64 fun1_b(i64 arc,p64 arv,p64 art,i64 _raw){art=env_to_get(art,p64);i64 rax=0;p64 pax=0;i08 eax=0;do{i64 rsi=0;i64 rdi=2;i64 f2[8]={0};p64 rbp=f2;p64 rsp=rbp+6;{{{p64 agv=arv;{{{rax=0<arc?agv[0]:null;pax=&f2[6];*pax=rax;}{rax=1<arc?agv[1]:null;if(_raw){pax=&f2[7];*pax=agv[1];}else{pax=&f2[7];*pax=any_to_int(rax);}}}}}_ts2:;{{{{i64 rsi=0;i64 rdi=2;i64 f3[8]={0};p64 rbp=f3;p64 rsp=rbp+6;{{{{i64 _il=({pax=&f2[7];*pax;});i64 _ir=(0LL);rax=var_to_any(_il==_ir);}i64 zfg=any_to_bit(rax,i64);if(zfg){{{{{{{pax=&f2[6];rax=*pax;i64 rbx=rax;p64 pbx=pax;{i64 _ii=(0LL);p64 slt;rax=any_to_idx_i(_ii,rbx,&slt,0);pax=slt;}}i64 rbx=rax;p64 pbx=pax;{rax=null;rax=any_to_ump(rbx,rax);}}i64 rbx=rax;p64 pbx=pax;{if(!any_to_bit(rax,i64)){{pax=&f2[6];rax=*pax;i64 rbx=rax;p64 pbx=pax;{i64 _ii=(1LL);p64 slt;rax=any_to_idx_i(_ii,rbx,&slt,0);pax=slt;}}i64 rbx=rax;p64 pbx=pax;{rax=null;rax=any_to_ump(rbx,rax);}}}}return rax;}}}}}}}}{{{{{{{pax=&f2[6];rax=*pax;i64 rbx=rax;p64 pbx=pax;{i64 _ii=(0LL);p64 slt;rax=any_to_idx_i(_ii,rbx,&slt,0);pax=slt;}}i64 rbx=rax;p64 pbx=pax;{rax=null;rax=any_to_cmp(rbx,rax);}}i64 rbx=rax;p64 pbx=pax;{if(!any_to_bit(rax,i64)){{pax=&f2[6];rax=*pax;i64 rbx=rax;p64 pbx=pax;{i64 _ii=(1LL);p64 slt;rax=any_to_idx_i(_ii,rbx,&slt,0);pax=slt;}}i64 rbx=rax;p64 pbx=pax;{rax=null;rax=any_to_cmp(rbx,rax);}}}}i64 zfg=any_to_bit(rax,i64);if(zfg){{{{rax=true;return rax;}}}}}}}}{{{i64 _il2[2]={0};{{pax=&f2[6];rax=*pax;i64 rbx=rax;p64 pbx=pax;{i64 _ii=(0LL);p64 slt;rax=any_to_idx_i(_ii,rbx,&slt,0);pax=slt;}}_il2[0]=rax;}{{i64 _il=({pax=&f2[7];*pax;});i64 _ir=(1LL);rax=int_to_any((i64)((u64)(_il)-(u64)(_ir)));}rax=any_to_int(rax);_il2[1]=rax;}p64 _iv2=arv;i64 _ia2[4];arv=_ia2;{{{{i64 rsi=0;i64 rdi=2;i64 f4[8]={0};p64 rbp=f4;p64 rsp=rbp+6;{{{{i64 _il=({pax=&_il2[1];*pax;});i64 _ir=(0LL);rax=var_to_any(_il==_ir);}i64 zfg=any_to_bit(rax,i64);if(zfg){{{{{{{pax=&_il2[0];rax=*pax;i64 rbx=rax;p64 pbx=pax;{i64 _ii=(0LL);p64 slt;rax=any_to_idx_i(_ii,rbx,&slt,0);pax=slt;}}i64 rbx=rax;p64 pbx=pax;{rax=null;rax=any_to_ump(rbx,rax);}}i64 rbx=rax;p64 pbx=pax;{if(!any_to_bit(rax,i64)){{pax=&_il2[0];rax=*pax;i64 rbx=rax;p64 pbx=pax;{i64 _ii=(1LL);p64 slt;rax=any_to_idx_i(_ii,rbx,&slt,0);pax=slt;}}i64 rbx=rax;p64 pbx=pax;{rax=null;rax=any_to_ump(rbx,rax);}}}}goto _ie2;}}}}}}}}{{{{{{{pax=&_il2[0];rax=*pax;i64 rbx=rax;p64 pbx=pax;{i64 _ii=(0LL);p64 slt;rax=any_to_idx_i(_ii,rbx,&slt,0);pax=slt;}}i64 rbx=rax;p64 pbx=pax;{rax=null;rax=any_to_cmp(rbx,rax);}}i64 rbx=rax;p64 pbx=pax;{if(!any_to_bit(rax,i64)){{pax=&_il2[0];rax=*pax;i64 rbx=rax;p64 pbx=pax;{i64 _ii=(1LL);p64 slt;rax=any_to_idx_i(_ii,rbx,&slt,0);pax=slt;}}i64 rbx=rax;p64 pbx=pax;{rax=null;rax=any_to_cmp(rbx,rax);}}}}i64 zfg=any_to_bit(rax,i64);if(zfg){{{{rax=true;goto _ie2;}}}}}}}}{{{pax=&ars[2];rax=*pax;i64 rbx=rax;p64 pbx=0;{i64 rsi=0;i64 rdi=2;p64 rbp=0;p64 rsp=arv+2;{{{{{pax=&_il2[0];rax=*pax;i64 rbx=rax;p64 pbx=pax;{i64 _ii=(0LL);p64 slt;rax=any_to_idx_i(_ii,rbx,&slt,0);pax=slt;}}}rsp[0]=rax;}{{rsp[1]=any_to_int(int_to_any((i64)((u64)(({pax=&_il2[1];*pax;}))-(u64)((1LL)))));}}}}pbx=any_to_obj(rbx,1);rax=fun1_ri(rdi,rsp,pbx);
#if !defined(__clang__) || defined(__TINYC__)
rax=ally_tail_finish(rax);
#endif
}}i64 rbx=rax;p64 pbx=pax;{if(!any_to_bit(rax,i64)){pax=&ars[2];rax=*pax;i64 rbx=rax;p64 pbx=0;{i64 rsi=0;i64 rdi=2;p64 rbp=0;p64 rsp=arv+2;{{{{{pax=&_il2[0];rax=*pax;i64 rbx=rax;p64 pbx=pax;{i64 _ii=(1LL);p64 slt;rax=any_to_idx_i(_ii,rbx,&slt,0);pax=slt;}}}rsp[0]=rax;}{{rsp[1]=any_to_int(int_to_any((i64)((u64)(({pax=&_il2[1];*pax;}))-(u64)((1LL)))));}}}}pbx=any_to_obj(rbx,1);rax=fun1_ri(rdi,rsp,pbx);
#if !defined(__clang__) || defined(__TINYC__)
rax=ally_tail_finish(rax);
#endif
}}}}goto _ie2;}}}}_ie2:;arv=_iv2;}i64 rbx=rax;p64 pbx=pax;{if(!any_to_bit(rax,i64)){i64 _il3[2]={0};{{pax=&f2[6];rax=*pax;i64 rbx=rax;p64 pbx=pax;{i64 _ii=(1LL);p64 slt;rax=any_to_idx_i(_ii,rbx,&slt,0);pax=slt;}}_il3[0]=rax;}{{i64 _il=({pax=&f2[7];*pax;});i64 _ir=(1LL);rax=int_to_any((i64)((u64)(_il)-(u64)(_ir)));}rax=any_to_int(rax);_il3[1]=rax;}p64 _iv3=arv;i64 _ia3[4];arv=_ia3;{{{{i64 rsi=0;i64 rdi=2;i64 f5[8]={0};p64 rbp=f5;p64 rsp=rbp+6;{{{{i64 _il=({pax=&_il3[1];*pax;});i64 _ir=(0LL);rax=var_to_any(_il==_ir);}i64 zfg=any_to_bit(rax,i64);if(zfg){{{{{{{pax=&_il3[0];rax=*pax;i64 rbx=rax;p64 pbx=pax;{i64 _ii=(0LL);p64 slt;rax=any_to_idx_i(_ii,rbx,&slt,0);pax=slt;}}i64 rbx=rax;p64 pbx=pax;{rax=null;rax=any_to_ump(rbx,rax);}}i64 rbx=rax;p64 pbx=pax;{if(!any_to_bit(rax,i64)){{pax=&_il3[0];rax=*pax;i64 rbx=rax;p64 pbx=pax;{i64 _ii=(1LL);p64 slt;rax=any_to_idx_i(_ii,rbx,&slt,0);pax=slt;}}i64 rbx=rax;p64 pbx=pax;{rax=null;rax=any_to_ump(rbx,rax);}}}}goto _ie3;}}}}}}}}{{{{{{{pax=&_il3[0];rax=*pax;i64 rbx=rax;p64 pbx=pax;{i64 _ii=(0LL);p64 slt;rax=any_to_idx_i(_ii,rbx,&slt,0);pax=slt;}}i64 rbx=rax;p64 pbx=pax;{rax=null;rax=any_to_cmp(rbx,rax);}}i64 rbx=rax;p64 pbx=pax;{if(!any_to_bit(rax,i64)){{pax=&_il3[0];rax=*pax;i64 rbx=rax;p64 pbx=pax;{i64 _ii=(1LL);p64 slt;rax=any_to_idx_i(_ii,rbx,&slt,0);pax=slt;}}i64 rbx=rax;p64 pbx=pax;{rax=null;rax=any_to_cmp(rbx,rax);}}}}i64 zfg=any_to_bit(rax,i64);if(zfg){{{{rax=true;goto _ie3;}}}}}}}}{{{pax=&ars[2];rax=*pax;i64 rbx=rax;p64 pbx=0;{i64 rsi=0;i64 rdi=2;p64 rbp=0;p64 rsp=arv+2;{{{{{pax=&_il3[0];rax=*pax;i64 rbx=rax;p64 pbx=pax;{i64 _ii=(0LL);p64 slt;rax=any_to_idx_i(_ii,rbx,&slt,0);pax=slt;}}}rsp[0]=rax;}{{rsp[1]=any_to_int(int_to_any((i64)((u64)(({pax=&_il3[1];*pax;}))-(u64)((1LL)))));}}}}pbx=any_to_obj(rbx,1);rax=fun1_ri(rdi,rsp,pbx);
#if !defined(__clang__) || defined(__TINYC__)
rax=ally_tail_finish(rax);
#endif
}}i64 rbx=rax;p64 pbx=pax;{if(!any_to_bit(rax,i64)){pax=&ars[2];rax=*pax;i64 rbx=rax;p64 pbx=0;{i64 rsi=0;i64 rdi=2;p64 rbp=0;p64 rsp=arv+2;{{{{{pax=&_il3[0];rax=*pax;i64 rbx=rax;p64 pbx=pax;{i64 _ii=(1LL);p64 slt;rax=any_to_idx_i(_ii,rbx,&slt,0);pax=slt;}}}rsp[0]=rax;}{{rsp[1]=any_to_int(int_to_any((i64)((u64)(({pax=&_il3[1];*pax;}))-(u64)((1LL)))));}}}}pbx=any_to_obj(rbx,1);rax=fun1_ri(rdi,rsp,pbx);
#if !defined(__clang__) || defined(__TINYC__)
rax=ally_tail_finish(rax);
#endif
}}}}goto _ie3;}}}}_ie3:;arv=_iv3;}}}return rax;}}}}}}}while(0);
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

#include "runtime-noinline.h"
int main(int argc, char** argv){i64 rax=0;p64 pax=0;i08 eax=0;_argc=argc;_argv=argv;art=(p64)_re;ars=(p64)_rs;ars_end=ars+sizeof(_rs)/sizeof(i64);are=(p64)_re;arv=ars+1027;do{{{{{i64 mod_v=mod_sys();p64 pbx=&mod_v;{p64 mod=any_to_obj(*pbx,1);rax=str_to_any(_s0);static i64 rsi;p64 slt;rax=any_to_key(rax,*pbx,&slt,mod,&rsi,rsi,0);pax=slt;pax=&ars[0];*pax=rax;}}}{{pax=&ars[1];*pax=rax;i64 rbx=rax;p64 pbx=pax;{{p64 rbp=new_to_get(0,8);blk_kind_set(rbp,KIND_FUN);fun_to_set(rbp,&fun0);len_to_set(rbp,1);env_to_set(rbp,art);rax=fun_to_any(rbp);}*pbx=rax;}}}{{pax=&ars[2];*pax=rax;i64 rbx=rax;p64 pbx=pax;{{p64 rbp=new_to_get(0,8);blk_kind_set(rbp,KIND_FUN);fun_to_set(rbp,&fun1);len_to_set(rbp,2);env_to_set(rbp,art);rax=fun_to_any(rbp);}*pbx=rax;}}}{{pax=&ars[0];rax=*pax;i64 _br=rax;static i64 _bf4;i64 rbx;p64 pbx=0;if(_bf4)rbx=_bf4;else{rbx=_br;pbx=any_to_obj(rbx,1);rax=str_to_any(_s1);static i64 rsi;p64 slt;rax=any_to_key(rax,rbx,&slt,pbx,&rsi,rsi,0);pax=slt;_bf4=rax;rbx=rax;}{i64 _sv4=call_recv_get();call_recv_set(_br);i64 rsi=0;i64 rdi=1;p64 rbp=0;p64 rsp=arv+3;{{{{{{i64 _il5[2]={0};{{i64 _il6[1]={0};{rax=any_to_dec(21,0);rax=f64_to_bits(any_to_f64(rax));_il6[0]=rax;}p64 _iv6=arv;i64 _ia6[3];arv=_ia6;{{{{{{{{f64 _fl=({pax=&_il6[0];bits_to_f64(*pax);});f64 _fr=(0x0p+0);rax=var_to_any(_fl==_fr);}i64 zfg=any_to_bit(rax,i64);if(zfg){{{{i64 rsi=0;i64 rdi=2;p64 rsp;p64 rbp=arr_lit_new(rdi,&rsp);len_to_set(rbp,rdi);{{{{rax=null;}rsp[0]=rax;}{{rax=null;}rsp[1]=rax;}}rax=mem_to_any(rbp);}goto _ie6;}}}}}}}}{i64 rsi=0;i64 rdi=2;p64 rsp;p64 rbp=arr_lit_new(rdi,&rsp);len_to_set(rbp,rdi);{{{{{pax=&ars[1];rax=*pax;i64 rbx=rax;p64 pbx=0;{i64 rsi=0;i64 rdi=1;p64 rbp=0;p64 rsp=arv+1;{{{{rsp[0]=f64_to_bits((({pax=&_il6[0];bits_to_f64(*pax);})-(0x1p+0)));}}}}pbx=any_to_obj(rbx,1);rax=fun0_ri(rdi,rsp,pbx);
#if !defined(__clang__) || defined(__TINYC__)
rax=ally_tail_finish(rax);
#endif
}}}rsp[0]=rax;}{{{pax=&ars[1];rax=*pax;i64 rbx=rax;p64 pbx=0;{i64 rsi=0;i64 rdi=1;p64 rbp=0;p64 rsp=arv+1;{{{{rsp[0]=f64_to_bits((({pax=&_il6[0];bits_to_f64(*pax);})-(0x1p+0)));}}}}pbx=any_to_obj(rbx,1);rax=fun0_ri(rdi,rsp,pbx);
#if !defined(__clang__) || defined(__TINYC__)
rax=ally_tail_finish(rax);
#endif
}}}rsp[1]=rax;}}rax=mem_to_any(rbp);}goto _ie6;}}}}_ie6:;arv=_iv6;}_il5[0]=rax;}{rax=any_to_dec(21,0);rax=any_to_int(rax);_il5[1]=rax;}p64 _iv5=arv;i64 _ia5[4];arv=_ia5;{{{{i64 rsi=0;i64 rdi=2;i64 f6[8]={0};p64 rbp=f6;p64 rsp=rbp+6;{{{{i64 _il=({pax=&_il5[1];*pax;});i64 _ir=(0LL);rax=var_to_any(_il==_ir);}i64 zfg=any_to_bit(rax,i64);if(zfg){{{{{{{pax=&_il5[0];rax=*pax;i64 rbx=rax;p64 pbx=pax;{i64 _ii=(0LL);p64 slt;rax=any_to_idx_i(_ii,rbx,&slt,0);pax=slt;}}i64 rbx=rax;p64 pbx=pax;{rax=null;rax=any_to_ump(rbx,rax);}}i64 rbx=rax;p64 pbx=pax;{if(!any_to_bit(rax,i64)){{pax=&_il5[0];rax=*pax;i64 rbx=rax;p64 pbx=pax;{i64 _ii=(1LL);p64 slt;rax=any_to_idx_i(_ii,rbx,&slt,0);pax=slt;}}i64 rbx=rax;p64 pbx=pax;{rax=null;rax=any_to_ump(rbx,rax);}}}}goto _ie5;}}}}}}}}{{{{{{{pax=&_il5[0];rax=*pax;i64 rbx=rax;p64 pbx=pax;{i64 _ii=(0LL);p64 slt;rax=any_to_idx_i(_ii,rbx,&slt,0);pax=slt;}}i64 rbx=rax;p64 pbx=pax;{rax=null;rax=any_to_cmp(rbx,rax);}}i64 rbx=rax;p64 pbx=pax;{if(!any_to_bit(rax,i64)){{pax=&_il5[0];rax=*pax;i64 rbx=rax;p64 pbx=pax;{i64 _ii=(1LL);p64 slt;rax=any_to_idx_i(_ii,rbx,&slt,0);pax=slt;}}i64 rbx=rax;p64 pbx=pax;{rax=null;rax=any_to_cmp(rbx,rax);}}}}i64 zfg=any_to_bit(rax,i64);if(zfg){{{{rax=true;goto _ie5;}}}}}}}}{{{pax=&ars[2];rax=*pax;i64 rbx=rax;p64 pbx=0;{i64 rsi=0;i64 rdi=2;p64 rbp=0;p64 rsp=arv+2;{{{{{pax=&_il5[0];rax=*pax;i64 rbx=rax;p64 pbx=pax;{i64 _ii=(0LL);p64 slt;rax=any_to_idx_i(_ii,rbx,&slt,0);pax=slt;}}}rsp[0]=rax;}{{rsp[1]=any_to_int(int_to_any((i64)((u64)(({pax=&_il5[1];*pax;}))-(u64)((1LL)))));}}}}pbx=any_to_obj(rbx,1);rax=fun1_ri(rdi,rsp,pbx);
#if !defined(__clang__) || defined(__TINYC__)
rax=ally_tail_finish(rax);
#endif
}}i64 rbx=rax;p64 pbx=pax;{if(!any_to_bit(rax,i64)){pax=&ars[2];rax=*pax;i64 rbx=rax;p64 pbx=0;{i64 rsi=0;i64 rdi=2;p64 rbp=0;p64 rsp=arv+2;{{{{{pax=&_il5[0];rax=*pax;i64 rbx=rax;p64 pbx=pax;{i64 _ii=(1LL);p64 slt;rax=any_to_idx_i(_ii,rbx,&slt,0);pax=slt;}}}rsp[0]=rax;}{{rsp[1]=any_to_int(int_to_any((i64)((u64)(({pax=&_il5[1];*pax;}))-(u64)((1LL)))));}}}}pbx=any_to_obj(rbx,1);rax=fun1_ri(rdi,rsp,pbx);
#if !defined(__clang__) || defined(__TINYC__)
rax=ally_tail_finish(rax);
#endif
}}}}goto _ie5;}}}}_ie5:;arv=_iv5;}i64 rbx=rax;p64 pbx=pax;{i64 zfg=any_to_bit(rax,i64);if(zfg){rax=any_to_dec(0,0);}if(!zfg){rax=any_to_dec(1,0);zfg=1;}}}}rsp[0]=rax;}}}pbx=any_to_obj(rbx,1);rax=fun_to_get(pbx,x64)(rdi,rsp,pbx);call_recv_set(_sv4);}}}}}}while(0);ally_loop_drain();return 0;}