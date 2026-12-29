#include "runtime.h"
static i64 _re[1];
static i64 _rs[8388608];
static c32 _c0[]={99,111,110,115,111,108,101,0};static i64 _s0[4]={0,(i64)_c0,(i64)(sizeof(_c0)/sizeof(c32)-1),(i64)&fun_of_str};
static c32 _c1[]={110,0};static i64 _s1[4]={0,(i64)_c1,(i64)(sizeof(_c1)/sizeof(c32)-1),(i64)&fun_of_str};
static c32 _c2[]={110,111,119,0};static i64 _s2[4]={0,(i64)_c2,(i64)(sizeof(_c2)/sizeof(c32)-1),(i64)&fun_of_str};
static c32 _c3[]={112,114,105,110,116,0};static i64 _s3[4]={0,(i64)_c3,(i64)(sizeof(_c3)/sizeof(c32)-1),(i64)&fun_of_str};
static c32 _c4[]={99,97,108,108,0};static i64 _s4[4]={0,(i64)_c4,(i64)(sizeof(_c4)/sizeof(c32)-1),(i64)&fun_of_str};
static c32 _c5[]={109,115,0};static i64 _s5[4]={0,(i64)_c5,(i64)(sizeof(_c5)/sizeof(c32)-1),(i64)&fun_of_str};
static c32 _c6[]={97,119,97,105,116,0};static i64 _s6[4]={0,(i64)_c6,(i64)(sizeof(_c6)/sizeof(c32)-1),(i64)&fun_of_str};
static c32 _c7[]={111,98,106,101,99,116,0};static i64 _s7[4]={0,(i64)_c7,(i64)(sizeof(_c7)/sizeof(c32)-1),(i64)&fun_of_str};
static c32 _c8[]={97,119,97,105,116,95,111,98,106,101,99,116,0};static i64 _s8[4]={0,(i64)_c8,(i64)(sizeof(_c8)/sizeof(c32)-1),(i64)&fun_of_str};
static c32 _c9[]={97,119,97,105,116,95,102,110,0};static i64 _s9[4]={0,(i64)_c9,(i64)(sizeof(_c9)/sizeof(c32)-1),(i64)&fun_of_str};
static i64 fun0(i64,p64,p64);static i64 fun0_i(i64,p64,p64);static i64 fun1(i64,p64,p64);static i64 fun1_i(i64,p64,p64);static i64 fun2(i64,p64,p64);static i64 fun2_i(i64,p64,p64);static i64 fun2_r(i64,p64,p64);static i64 fun2_ri(i64,p64,p64);static i64 _ls0;static i64 fun0_i(i64 arc,p64 arv,p64 art){art=env_to_get(art,p64);i64 rax=0;p64 pax=0;i08 eax=0;do{{{{p64 agv=arv;{{}}}_ts1:;{{{{rax=any_to_dec(1,0);return rax;}}}}}}}while(0);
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
static f64 fun0_f(void){i64 arv[1];p64 pax=0;(void)pax;return (0x1p+0);}static i64 fun1_i(i64 arc,p64 arv,p64 art){art=env_to_get(art,p64);i64 rax=0;p64 pax=0;i08 eax=0;do{{{{p64 agv=arv;{{}}}{{{{{pax=&ars[3];rax=*pax;i64 rbx=rax;p64 pbx=pax;{i64 rsi=0;i64 rdi=1;p64 rsp;p64 rbp=sub_lit_new(rdi,&rsp);env_to_set(rbp,art);p64 art=rbp;{{{{pax=&rsp[0];*pax=rax;rax=str_to_any(_s1);pax[2]=rax;i64 rbx=rax;p64 pbx=pax;{rax=any_to_dec(1,0);*pbx=rax;}}}}env_to_set(rbp,0);rbp[0]=_ls0;rax=sub_to_any(rbp);}*pbx=rax;}}}{pax=&ars[3];rax=*pax;return rax;}}}}}}}while(0);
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
static inline __attribute__((always_inline)) i64 fun2_b(i64 arc,p64 arv,p64 art,i64 _raw){art=env_to_get(art,p64);i64 rax=0;p64 pax=0;i08 eax=0;do{i64 rsi=0;i64 rdi=3;i64 f1[9]={0};p64 rbp=f1;p64 rsp=rbp+6;{{{p64 agv=arv;{{{rax=0<arc?agv[0]:null;if(_raw){pax=&f1[6];*pax=agv[0];}else{pax=&f1[6];*pax=any_to_int(rax);}}{rax=1<arc?agv[1]:null;if(_raw){pax=&f1[7];*pax=agv[1];}else{pax=&f1[7];*pax=any_to_int(rax);}}{rax=2<arc?agv[2]:null;if(_raw){pax=&f1[8];*pax=agv[2];}else{pax=&f1[8];*pax=any_to_int(rax);}}}}}_ts2:;{{{{i64 rsi=0;i64 rdi=3;i64 f2[9]={0};p64 rbp=f2;p64 rsp=rbp+6;{{{{i64 _il=int_mod(({pax=&f1[6];*pax;}),(2LL));i64 _ir=(0LL);rax=var_to_any(_il==_ir);}i64 zfg=any_to_bit(rax,i64);if(zfg){{{{{i64 rbx=rax;p64 pbx=pax;{pax=&f1[8];rax=int_to_any(*pax);}}return rax;}}}}}}}}{{i64 rbx=rax;p64 pbx=pax;{pax=&f1[7];rax=int_to_any(*pax);}}return rax;}}}}}}}while(0);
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
int main(int argc, char** argv){i64 rax=0;p64 pax=0;i08 eax=0;_argc=argc;_argv=argv;art=(p64)_re;ars=(p64)_rs;ars_end=ars+sizeof(_rs)/sizeof(i64);are=(p64)_re;arv=ars+1037;{i64 rdi=1;p64 rsp;p64 rbp=sub_lit_new(rdi,&rsp);rsp[2]=str_to_any(_s1);_ls0=sub_shape_new(rbp);}do{{{{{i64 mod_v=mod_sys();p64 pbx=&mod_v;{p64 mod=any_to_obj(*pbx,1);rax=str_to_any(_s0);static i64 rsi;p64 slt;rax=any_to_key(rax,*pbx,&slt,mod,&rsi,rsi,0);pax=slt;pax=&ars[0];*pax=rax;}}}{{i64 mod_v=mod_performance();p64 pbx=&mod_v;rax=*pbx;pax=&ars[1];*pax=rax;}}{{i64 _iv=(20000000LL);pax=&ars[2];*pax=_iv;}}{{pax=&ars[3];*pax=rax;i64 rbx=rax;p64 pbx=pax;{rax=null;*pbx=rax;}}}{{pax=&ars[4];*pax=rax;i64 rbx=rax;p64 pbx=pax;{rax=any_to_dec(0,0);*pbx=rax;}}}{{pax=&ars[5];*pax=rax;i64 rbx=rax;p64 pbx=pax;{rax=any_to_dec(0,0);*pbx=rax;}}}{{pax=&ars[6];*pax=rax;i64 rbx=rax;p64 pbx=pax;{rax=any_to_dec(0,0);*pbx=rax;}}}{{i64 _iv=(1LL);pax=&ars[7];*pax=_iv;}}{{i64 _iv=(2LL);pax=&ars[8];*pax=_iv;}}{{pax=&ars[9];*pax=rax;i64 rbx=rax;p64 pbx=pax;{{static i64 rbp[4];fun_to_set(rbp,&fun0);len_to_set(rbp,0);env_to_set(rbp,art);rax=fun_to_any(rbp);}*pbx=rax;}}}{{pax=&ars[10];*pax=rax;i64 rbx=rax;p64 pbx=pax;{{static i64 rbp[4];fun_to_set(rbp,&fun1);len_to_set(rbp,0);env_to_set(rbp,art);rax=fun_to_any(rbp);}*pbx=rax;}}}{{pax=&ars[11];*pax=rax;i64 rbx=rax;p64 pbx=pax;{{p64 rbp=new_to_get(0,8);blk_kind_set(rbp,KIND_FUN);fun_to_set(rbp,&fun2);len_to_set(rbp,3);env_to_set(rbp,art);rax=fun_to_any(rbp);}*pbx=rax;}}}{{pax=&ars[5];rax=*pax;i64 rbx=rax;p64 pbx=pax;{rax=any_to_dec(0,0);*pbx=rax;}}}{{pax=&ars[4];rax=*pax;i64 rbx=rax;p64 pbx=pax;{{pax=&ars[1];rax=*pax;i64 _br=rax;static i64 _bf0;i64 rbx;p64 pbx=0;if(_bf0)rbx=_bf0;else{rbx=_br;pbx=any_to_obj(rbx,1);rax=str_to_any(_s2);static i64 rsi;p64 slt;rax=any_to_key(rax,rbx,&slt,pbx,&rsi,rsi,0);pax=slt;_bf0=rax;rbx=rax;}{i64 _sv0=call_recv_get();call_recv_set(_br);i64 rsi=0;i64 rdi=0;p64 rbp=0;p64 rsp=arv+12;{{}}pbx=any_to_obj(rbx,1);rax=fun_to_get(pbx,x64)(rdi,rsp,pbx);call_recv_set(_sv0);}}*pbx=rax;}}}{{{{
#include "runtime-inline.h"
{i64 _lv0_0=arv[12];i64 _lv0_1=ars[2];i64 _lv0_2=ars[5];_lv0_0=(0LL);{
#if defined(__clang__)
#pragma clang loop unroll_count(8)
#endif
while(((_lv0_0)<(_lv0_1))){_lv0_2=any_to_add(_lv0_2,({i64 _il2[1];{{{{rax=any_to_dec(1,0);goto _ie2;}}}}_ie2:;rax;}));_lv0_0=(i64)((u64)(_lv0_0)+(u64)(1LL));}}_ld0:;arv[12]=_lv0_0;ars[2]=_lv0_1;ars[5]=_lv0_2;}
#include "runtime-noinline.h"
}}}}{{pax=&ars[0];rax=*pax;i64 _br=rax;static i64 _bf3;i64 rbx;p64 pbx=0;if(_bf3)rbx=_bf3;else{rbx=_br;pbx=any_to_obj(rbx,1);rax=str_to_any(_s3);static i64 rsi;p64 slt;rax=any_to_key(rax,rbx,&slt,pbx,&rsi,rsi,0);pax=slt;_bf3=rax;rbx=rax;}{i64 _sv3=call_recv_get();call_recv_set(_br);i64 rsi=0;i64 rdi=4;p64 rbp=0;p64 rsp=arv+12;{{{{rax=str_to_any(_s4);}rsp[0]=rax;}{{{{pax=&ars[1];rax=*pax;i64 _br=rax;static i64 _bf5;i64 rbx;p64 pbx=0;if(_bf5)rbx=_bf5;else{rbx=_br;pbx=any_to_obj(rbx,1);rax=str_to_any(_s2);static i64 rsi;p64 slt;rax=any_to_key(rax,rbx,&slt,pbx,&rsi,rsi,0);pax=slt;_bf5=rax;rbx=rax;}{i64 _sv5=call_recv_get();call_recv_set(_br);i64 rsi=0;i64 rdi=0;p64 rbp=0;p64 rsp=arv+16;{{}}pbx=any_to_obj(rbx,1);rax=fun_to_get(pbx,x64)(rdi,rsp,pbx);call_recv_set(_sv5);}}i64 rbx=rax;p64 pbx=pax;{pax=&ars[4];rax=*pax;rax=any_to_sub(rbx,rax);}}}rsp[1]=rax;}{{rax=str_to_any(_s5);}rsp[2]=rax;}{{pax=&ars[5];rax=*pax;}rsp[3]=rax;}}}pbx=any_to_obj(rbx,1);rax=fun_to_get(pbx,x64)(rdi,rsp,pbx);call_recv_set(_sv3);}}}{{pax=&ars[5];rax=*pax;i64 rbx=rax;p64 pbx=pax;{rax=any_to_dec(0,0);*pbx=rax;}}}{{pax=&ars[4];rax=*pax;i64 rbx=rax;p64 pbx=pax;{{pax=&ars[1];rax=*pax;i64 _br=rax;static i64 _bf6;i64 rbx;p64 pbx=0;if(_bf6)rbx=_bf6;else{rbx=_br;pbx=any_to_obj(rbx,1);rax=str_to_any(_s2);static i64 rsi;p64 slt;rax=any_to_key(rax,rbx,&slt,pbx,&rsi,rsi,0);pax=slt;_bf6=rax;rbx=rax;}{i64 _sv6=call_recv_get();call_recv_set(_br);i64 rsi=0;i64 rdi=0;p64 rbp=0;p64 rsp=arv+12;{{}}pbx=any_to_obj(rbx,1);rax=fun_to_get(pbx,x64)(rdi,rsp,pbx);call_recv_set(_sv6);}}*pbx=rax;}}}{{{{
#include "runtime-inline.h"
{i64 rsi=0;i64 rdi=0;p64 rbp=0;{i64 _iv=(0LL);pax=&arv[12];*pax=_iv;}while(1){{i64 _il=({pax=&arv[12];*pax;});i64 _ir=({pax=&ars[2];*pax;});rax=var_to_any(_il<_ir);}i64 zfg=any_to_bit(rax,i64);if(!zfg)break;{{{{{pax=&ars[5];rax=*pax;i64 rbx=rax;p64 pbx=pax;{{i64 rbx=rax;p64 pbx=pax;{{i64 _il7[1]={0};{{{{rax=any_to_dec(1,0);goto _ie7;}}}}_ie7:;}}}rax=any_to_add(rbx,rax);*pbx=rax;}}}}}}{i64 _iv=1LL;pax=&arv[12];_iv=(i64)((u64)(*pax)+(u64)(_iv));*pax=_iv;}}}
#include "runtime-noinline.h"
}}}}{{pax=&ars[0];rax=*pax;i64 _br=rax;static i64 _bf8;i64 rbx;p64 pbx=0;if(_bf8)rbx=_bf8;else{rbx=_br;pbx=any_to_obj(rbx,1);rax=str_to_any(_s3);static i64 rsi;p64 slt;rax=any_to_key(rax,rbx,&slt,pbx,&rsi,rsi,0);pax=slt;_bf8=rax;rbx=rax;}{i64 _sv8=call_recv_get();call_recv_set(_br);i64 rsi=0;i64 rdi=4;p64 rbp=0;p64 rsp=arv+12;{{{{rax=str_to_any(_s6);}rsp[0]=rax;}{{{{pax=&ars[1];rax=*pax;i64 _br=rax;static i64 _bf10;i64 rbx;p64 pbx=0;if(_bf10)rbx=_bf10;else{rbx=_br;pbx=any_to_obj(rbx,1);rax=str_to_any(_s2);static i64 rsi;p64 slt;rax=any_to_key(rax,rbx,&slt,pbx,&rsi,rsi,0);pax=slt;_bf10=rax;rbx=rax;}{i64 _sv10=call_recv_get();call_recv_set(_br);i64 rsi=0;i64 rdi=0;p64 rbp=0;p64 rsp=arv+16;{{}}pbx=any_to_obj(rbx,1);rax=fun_to_get(pbx,x64)(rdi,rsp,pbx);call_recv_set(_sv10);}}i64 rbx=rax;p64 pbx=pax;{pax=&ars[4];rax=*pax;rax=any_to_sub(rbx,rax);}}}rsp[1]=rax;}{{rax=str_to_any(_s5);}rsp[2]=rax;}{{pax=&ars[5];rax=*pax;}rsp[3]=rax;}}}pbx=any_to_obj(rbx,1);rax=fun_to_get(pbx,x64)(rdi,rsp,pbx);call_recv_set(_sv8);}}}{{pax=&ars[5];rax=*pax;i64 rbx=rax;p64 pbx=pax;{rax=any_to_dec(0,0);*pbx=rax;}}}{{pax=&ars[4];rax=*pax;i64 rbx=rax;p64 pbx=pax;{{pax=&ars[1];rax=*pax;i64 _br=rax;static i64 _bf11;i64 rbx;p64 pbx=0;if(_bf11)rbx=_bf11;else{rbx=_br;pbx=any_to_obj(rbx,1);rax=str_to_any(_s2);static i64 rsi;p64 slt;rax=any_to_key(rax,rbx,&slt,pbx,&rsi,rsi,0);pax=slt;_bf11=rax;rbx=rax;}{i64 _sv11=call_recv_get();call_recv_set(_br);i64 rsi=0;i64 rdi=0;p64 rbp=0;p64 rsp=arv+12;{{}}pbx=any_to_obj(rbx,1);rax=fun_to_get(pbx,x64)(rdi,rsp,pbx);call_recv_set(_sv11);}}*pbx=rax;}}}{{{{
#include "runtime-inline.h"
{i64 rsi=0;i64 rdi=0;p64 rbp=0;{i64 _iv=(0LL);pax=&arv[12];*pax=_iv;}while(1){{i64 _il=({pax=&arv[12];*pax;});i64 _ir=({pax=&ars[2];*pax;});rax=var_to_any(_il<_ir);}i64 zfg=any_to_bit(rax,i64);if(!zfg)break;{{{{{pax=&ars[5];rax=*pax;i64 rbx=rax;p64 pbx=pax;{{{pax=&ars[10];rax=*pax;i64 rbx=rax;p64 pbx=0;{i64 rsi=0;i64 rdi=0;p64 rbp=0;p64 rsp=arv+13;{{}}pbx=any_to_obj(rbx,1);rax=fun1_i(rdi,rsp,pbx);
#if !defined(__clang__) || defined(__TINYC__)
rax=ally_tail_finish(rax);
#endif
}}i64 _so=rax;p64 _sm=0;i64 _sk=0;if(any_is_sub(_so)){p64 _sb=any_to_val(_so,p64);_sm=mem_to_get(_sb,p64);if(_sm&&0<len_to_get(_sb,i64))_sk=_sm[(_sm[-2]&GC_SIZE_MASK)/16+0];}if(_sm&&key_raw(_sk)==str_to_any(_s1))rax=key_is_flt(_sk)?flt_to_any(bits_to_f64(_sm[0])):_sm[0];else{i64 rbx=_so;p64 pbx=any_to_obj(rbx,1);rax=str_to_any(_s1);static i64 rsi;p64 slt;rax=any_to_key(rax,rbx,&slt,pbx,&rsi,rsi,0);}}rax=any_to_add(rbx,rax);*pbx=rax;}}}}}}{i64 _iv=1LL;pax=&arv[12];_iv=(i64)((u64)(*pax)+(u64)(_iv));*pax=_iv;}}}
#include "runtime-noinline.h"
}}}}{{pax=&ars[0];rax=*pax;i64 _br=rax;static i64 _bf12;i64 rbx;p64 pbx=0;if(_bf12)rbx=_bf12;else{rbx=_br;pbx=any_to_obj(rbx,1);rax=str_to_any(_s3);static i64 rsi;p64 slt;rax=any_to_key(rax,rbx,&slt,pbx,&rsi,rsi,0);pax=slt;_bf12=rax;rbx=rax;}{i64 _sv12=call_recv_get();call_recv_set(_br);i64 rsi=0;i64 rdi=4;p64 rbp=0;p64 rsp=arv+12;{{{{rax=str_to_any(_s7);}rsp[0]=rax;}{{{{pax=&ars[1];rax=*pax;i64 _br=rax;static i64 _bf14;i64 rbx;p64 pbx=0;if(_bf14)rbx=_bf14;else{rbx=_br;pbx=any_to_obj(rbx,1);rax=str_to_any(_s2);static i64 rsi;p64 slt;rax=any_to_key(rax,rbx,&slt,pbx,&rsi,rsi,0);pax=slt;_bf14=rax;rbx=rax;}{i64 _sv14=call_recv_get();call_recv_set(_br);i64 rsi=0;i64 rdi=0;p64 rbp=0;p64 rsp=arv+16;{{}}pbx=any_to_obj(rbx,1);rax=fun_to_get(pbx,x64)(rdi,rsp,pbx);call_recv_set(_sv14);}}i64 rbx=rax;p64 pbx=pax;{pax=&ars[4];rax=*pax;rax=any_to_sub(rbx,rax);}}}rsp[1]=rax;}{{rax=str_to_any(_s5);}rsp[2]=rax;}{{pax=&ars[5];rax=*pax;}rsp[3]=rax;}}}pbx=any_to_obj(rbx,1);rax=fun_to_get(pbx,x64)(rdi,rsp,pbx);call_recv_set(_sv12);}}}{{pax=&ars[5];rax=*pax;i64 rbx=rax;p64 pbx=pax;{rax=any_to_dec(0,0);*pbx=rax;}}}{{pax=&ars[4];rax=*pax;i64 rbx=rax;p64 pbx=pax;{{pax=&ars[1];rax=*pax;i64 _br=rax;static i64 _bf15;i64 rbx;p64 pbx=0;if(_bf15)rbx=_bf15;else{rbx=_br;pbx=any_to_obj(rbx,1);rax=str_to_any(_s2);static i64 rsi;p64 slt;rax=any_to_key(rax,rbx,&slt,pbx,&rsi,rsi,0);pax=slt;_bf15=rax;rbx=rax;}{i64 _sv15=call_recv_get();call_recv_set(_br);i64 rsi=0;i64 rdi=0;p64 rbp=0;p64 rsp=arv+12;{{}}pbx=any_to_obj(rbx,1);rax=fun_to_get(pbx,x64)(rdi,rsp,pbx);call_recv_set(_sv15);}}*pbx=rax;}}}{{{{
#include "runtime-inline.h"
{i64 rsi=0;i64 rdi=0;p64 rbp=0;{i64 _iv=(0LL);pax=&arv[12];*pax=_iv;}while(1){{i64 _il=({pax=&arv[12];*pax;});i64 _ir=({pax=&ars[2];*pax;});rax=var_to_any(_il<_ir);}i64 zfg=any_to_bit(rax,i64);if(!zfg)break;{{{{{pax=&ars[5];rax=*pax;i64 rbx=rax;p64 pbx=pax;{{{{{{i64 rbx=rax;p64 pbx=pax;{{pax=&ars[10];rax=*pax;i64 rbx=rax;p64 pbx=0;{i64 rsi=0;i64 rdi=0;p64 rbp=0;p64 rsp=arv+13;{{}}pbx=any_to_obj(rbx,1);rax=fun1_i(rdi,rsp,pbx);
#if !defined(__clang__) || defined(__TINYC__)
rax=ally_tail_finish(rax);
#endif
}}}}}}}i64 rbx=rax;p64 pbx=pax;{rax=str_to_any(_s1);pbx=any_to_obj(rbx,1);static i64 rsi;p64 slt;rax=any_to_key(rax,rbx,&slt,pbx,&rsi,rsi,0);pax=slt;}}rax=any_to_add(rbx,rax);*pbx=rax;}}}}}}{i64 _iv=1LL;pax=&arv[12];_iv=(i64)((u64)(*pax)+(u64)(_iv));*pax=_iv;}}}
#include "runtime-noinline.h"
}}}}{{pax=&ars[0];rax=*pax;i64 _br=rax;static i64 _bf16;i64 rbx;p64 pbx=0;if(_bf16)rbx=_bf16;else{rbx=_br;pbx=any_to_obj(rbx,1);rax=str_to_any(_s3);static i64 rsi;p64 slt;rax=any_to_key(rax,rbx,&slt,pbx,&rsi,rsi,0);pax=slt;_bf16=rax;rbx=rax;}{i64 _sv16=call_recv_get();call_recv_set(_br);i64 rsi=0;i64 rdi=4;p64 rbp=0;p64 rsp=arv+12;{{{{rax=str_to_any(_s8);}rsp[0]=rax;}{{{{pax=&ars[1];rax=*pax;i64 _br=rax;static i64 _bf18;i64 rbx;p64 pbx=0;if(_bf18)rbx=_bf18;else{rbx=_br;pbx=any_to_obj(rbx,1);rax=str_to_any(_s2);static i64 rsi;p64 slt;rax=any_to_key(rax,rbx,&slt,pbx,&rsi,rsi,0);pax=slt;_bf18=rax;rbx=rax;}{i64 _sv18=call_recv_get();call_recv_set(_br);i64 rsi=0;i64 rdi=0;p64 rbp=0;p64 rsp=arv+16;{{}}pbx=any_to_obj(rbx,1);rax=fun_to_get(pbx,x64)(rdi,rsp,pbx);call_recv_set(_sv18);}}i64 rbx=rax;p64 pbx=pax;{pax=&ars[4];rax=*pax;rax=any_to_sub(rbx,rax);}}}rsp[1]=rax;}{{rax=str_to_any(_s5);}rsp[2]=rax;}{{pax=&ars[5];rax=*pax;}rsp[3]=rax;}}}pbx=any_to_obj(rbx,1);rax=fun_to_get(pbx,x64)(rdi,rsp,pbx);call_recv_set(_sv16);}}}{{pax=&ars[5];rax=*pax;i64 rbx=rax;p64 pbx=pax;{rax=any_to_dec(0,0);*pbx=rax;}}}{{pax=&ars[4];rax=*pax;i64 rbx=rax;p64 pbx=pax;{{pax=&ars[1];rax=*pax;i64 _br=rax;static i64 _bf19;i64 rbx;p64 pbx=0;if(_bf19)rbx=_bf19;else{rbx=_br;pbx=any_to_obj(rbx,1);rax=str_to_any(_s2);static i64 rsi;p64 slt;rax=any_to_key(rax,rbx,&slt,pbx,&rsi,rsi,0);pax=slt;_bf19=rax;rbx=rax;}{i64 _sv19=call_recv_get();call_recv_set(_br);i64 rsi=0;i64 rdi=0;p64 rbp=0;p64 rsp=arv+12;{{}}pbx=any_to_obj(rbx,1);rax=fun_to_get(pbx,x64)(rdi,rsp,pbx);call_recv_set(_sv19);}}*pbx=rax;}}}{i64 rsi=0;i64 rdi=13;i64 f3[19]={0};p64 rbp=f3;p64 rsp=rbp+6;{{{
#include "runtime-inline.h"
{i64 rsi=0;i64 rdi=0;p64 rbp=0;{i64 _iv=(0LL);pax=&f3[18];*pax=_iv;}while(1){{i64 _il=({pax=&f3[18];*pax;});i64 _ir=(2000LL);rax=var_to_any(_il<_ir);}i64 zfg=any_to_bit(rax,i64);if(!zfg)break;{{{{{pax=&ars[5];rax=*pax;i64 rbx=rax;p64 pbx=pax;{{i64 rbx=rax;p64 pbx=pax;{{pax=&ars[11];rax=*pax;i64 rbx=rax;p64 pbx=0;{i64 rsi=0;i64 rdi=3;p64 rbp=0;p64 rsp=arv+13;{{{{rsp[0]=any_to_int(int_to_any(({pax=&f3[18];*pax;})));}}{{rsp[1]=any_to_int(int_to_any(({pax=&ars[7];*pax;})));}}{{rsp[2]=any_to_int(int_to_any(({pax=&ars[8];*pax;})));}}}}pbx=any_to_obj(rbx,1);rax=fun2_ri(rdi,rsp,pbx);
#if !defined(__clang__) || defined(__TINYC__)
rax=ally_tail_finish(rax);
#endif
}}}}rax=any_to_add(rbx,rax);*pbx=rax;}}}}}}{i64 _iv=1LL;pax=&f3[18];_iv=(i64)((u64)(*pax)+(u64)(_iv));*pax=_iv;}}}
#include "runtime-noinline.h"
}}}}{{pax=&ars[12];*pax=rax;i64 rbx=rax;p64 pbx=pax;{{{pax=&ars[1];rax=*pax;i64 _br=rax;static i64 _bf21;i64 rbx;p64 pbx=0;if(_bf21)rbx=_bf21;else{rbx=_br;pbx=any_to_obj(rbx,1);rax=str_to_any(_s2);static i64 rsi;p64 slt;rax=any_to_key(rax,rbx,&slt,pbx,&rsi,rsi,0);pax=slt;_bf21=rax;rbx=rax;}{i64 _sv21=call_recv_get();call_recv_set(_br);i64 rsi=0;i64 rdi=0;p64 rbp=0;p64 rsp=arv+13;{{}}pbx=any_to_obj(rbx,1);rax=fun_to_get(pbx,x64)(rdi,rsp,pbx);call_recv_set(_sv21);}}i64 rbx=rax;p64 pbx=pax;{pax=&ars[4];rax=*pax;rax=any_to_sub(rbx,rax);}}*pbx=rax;}}}{{pax=&ars[6];rax=*pax;i64 rbx=rax;p64 pbx=pax;{pax=&ars[5];rax=*pax;rax=any_to_add(rbx,rax);*pbx=rax;}}}{{pax=&ars[0];rax=*pax;i64 _br=rax;static i64 _bf22;i64 rbx;p64 pbx=0;if(_bf22)rbx=_bf22;else{rbx=_br;pbx=any_to_obj(rbx,1);rax=str_to_any(_s3);static i64 rsi;p64 slt;rax=any_to_key(rax,rbx,&slt,pbx,&rsi,rsi,0);pax=slt;_bf22=rax;rbx=rax;}{i64 _sv22=call_recv_get();call_recv_set(_br);i64 rsi=0;i64 rdi=4;p64 rbp=0;p64 rsp=arv+13;{{{{rax=str_to_any(_s9);}rsp[0]=rax;}{{pax=&ars[12];rax=*pax;}rsp[1]=rax;}{{rax=str_to_any(_s5);}rsp[2]=rax;}{{pax=&ars[6];rax=*pax;}rsp[3]=rax;}}}pbx=any_to_obj(rbx,1);rax=fun_to_get(pbx,x64)(rdi,rsp,pbx);call_recv_set(_sv22);}}}}}}while(0);ally_loop_drain();return 0;}