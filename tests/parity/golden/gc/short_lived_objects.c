#include "runtime.h"
static i64 _re[1];
static i64 _rs[8388608];
static c32 _c0[]={99,111,110,115,111,108,101,0};static i64 _s0[4]={0,(i64)_c0,(i64)(sizeof(_c0)/sizeof(c32)-1),(i64)&fun_of_str};
static c32 _c1[]={120,0};static i64 _s1[4]={0,(i64)_c1,(i64)(sizeof(_c1)/sizeof(c32)-1),(i64)&fun_of_str};
static c32 _c2[]={121,0};static i64 _s2[4]={0,(i64)_c2,(i64)(sizeof(_c2)/sizeof(c32)-1),(i64)&fun_of_str};
static c32 _c3[]={122,0};static i64 _s3[4]={0,(i64)_c3,(i64)(sizeof(_c3)/sizeof(c32)-1),(i64)&fun_of_str};
static c32 _c4[]={112,114,105,110,116,0};static i64 _s4[4]={0,(i64)_c4,(i64)(sizeof(_c4)/sizeof(c32)-1),(i64)&fun_of_str};
static c32 _c5[]={119,0};static i64 _s5[4]={0,(i64)_c5,(i64)(sizeof(_c5)/sizeof(c32)-1),(i64)&fun_of_str};
static i64 fun0(i64,p64,p64);static i64 fun0_i(i64,p64,p64);static i64 fun1(i64,p64,p64);static i64 fun1_i(i64,p64,p64);static i64 fun0_r(i64,p64,p64);static i64 fun0_ri(i64,p64,p64);static i64 fun1_r(i64,p64,p64);static i64 fun1_ri(i64,p64,p64);static i64 _fq0_0[4];static i64 _fq0_1[4];static i64 _fq0_2[4];static i64 _fh0_0[4]={-1,-1,-1,-1};static i64 _fk0_0;static i64 _ls0;static inline __attribute__((always_inline)) i64 fun0_b(i64 arc,p64 arv,p64 art,i64 _raw){art=env_to_get(art,p64);i64 rax=0;p64 pax=0;i08 eax=0;do{i64 rsi=0;i64 rdi=3;i64 f1[9]={0};p64 rbp=f1;p64 rsp=rbp+6;{{{p64 agv=arv;{{{rax=0<arc?agv[0]:null;if(_raw){pax=&f1[6];*pax=agv[0];}else{pax=&f1[6];*pax=f64_to_bits(any_to_f64(rax));}}{rax=1<arc?agv[1]:null;if(_raw){pax=&f1[7];*pax=agv[1];}else{pax=&f1[7];*pax=f64_to_bits(any_to_f64(rax));}}{rax=2<arc?agv[2]:null;if(_raw){pax=&f1[8];*pax=agv[2];}else{pax=&f1[8];*pax=f64_to_bits(any_to_f64(rax));}}}}}{{{{i64 rsi=0;i64 rdi=3;p64 rsp;p64 rbp=sub_lit_new(rdi,&rsp);env_to_set(rbp,art);p64 art=rbp;{{{{f64 _fv=({pax=&f1[6];bits_to_f64(*pax);});pax=&rsp[0];*pax=rax;rax=str_to_any(_s1);pax[3]=rax;*pax=f64_to_bits(_fv);pax[3]=key_to_flt(rax);}}{{f64 _fv=({pax=&f1[7];bits_to_f64(*pax);});pax=&rsp[1];*pax=rax;rax=str_to_any(_s2);pax[3]=rax;*pax=f64_to_bits(_fv);pax[3]=key_to_flt(rax);}}{{f64 _fv=({pax=&f1[8];bits_to_f64(*pax);});pax=&rsp[2];*pax=rax;rax=str_to_any(_s3);pax[3]=rax;*pax=f64_to_bits(_fv);pax[3]=key_to_flt(rax);}}}env_to_set(rbp,0);rbp[0]=_ls0;rax=sub_to_any(rbp);}return rax;}}}}}}}while(0);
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
static inline __attribute__((always_inline)) i64 fun1_b(i64 arc,p64 arv,p64 art,i64 _raw){art=env_to_get(art,p64);i64 rax=0;p64 pax=0;i08 eax=0;do{i64 rsi=0;i64 rdi=2;i64 f2[8]={0};p64 rbp=f2;p64 rsp=rbp+6;{{{p64 agv=arv;{{{rax=0<arc?agv[0]:null;if(_raw){pax=&f2[6];*pax=agv[0];}else{pax=&f2[6];*pax=any_to_int(rax);}}}}}_ts1:;{{{{{f64 _fv=(0x0p+0);pax=&f2[7];*pax=f64_to_bits(_fv);}}{i64 rsi=0;i64 rdi=3;i64 f3[9]={0};p64 rbp=f3;p64 rsp=rbp+6;{{{{i64 rsi=0;i64 rdi=0;p64 rbp=0;{i64 _iv=(0LL);pax=&f3[8];*pax=_iv;}while(1){{i64 _il=({pax=&f3[8];*pax;});i64 _ir=({pax=&f2[6];*pax;});rax=var_to_any(_il<_ir);}i64 zfg=any_to_bit(rax,i64);if(!zfg)break;{{{{{pax=&arv[3];*pax=rax;i64 rbx=rax;p64 pbx=pax;{{pax=&ars[1];rax=*pax;i64 rbx=rax;p64 pbx=0;{i64 rsi=0;i64 rdi=3;p64 rbp=0;p64 rsp=arv+4;{{{{rsp[0]=f64_to_bits(int_to_f64(((({pax=&f3[8];*pax;}))&((7LL)))));}}{{rsp[1]=f64_to_bits(int_to_f64((((i64)((u64)(({pax=&f3[8];*pax;}))+(u64)((1LL))))&((7LL)))));}}{{rsp[2]=f64_to_bits(int_to_f64((((i64)((u64)(({pax=&f3[8];*pax;}))+(u64)((2LL))))&((7LL)))));}}}}pbx=any_to_obj(rbx,1);rax=fun0_ri(rdi,rsp,pbx);
#if !defined(__clang__) || defined(__TINYC__)
rax=ally_tail_finish(rax);
#endif
}}*pbx=rax;}}}{i64 _fg=1;p64 _fm0_0=0;i64 _fe0_0=0,_fs0_0=0;{pax=&arv[3];rax=*pax;if(any_is_sub(rax)){i64 _s=any_to_val(rax,p64)[0];p64 _h=_fh0_0;_fe0_0=_s==_h[0]?0:_s==_h[1]?1:_s==_h[2]?2:_s==_h[3]?3:-1;if(_fe0_0<0&&_h[3]!=-1&&(_s&1))_fs0_0=_s;if(_fe0_0>=0||_fs0_0)_fm0_0=mem_to_get(any_to_val(rax,p64),p64);else{_fe0_0=0;_fg=0;}}else _fg=0;}i64 _fp0_0=_fq0_0[_fe0_0<0?0:_fe0_0];if(_fe0_0<0&&(_fp0_0=pc_flt(_fs0_0,({rax=str_to_any(_s1);rax;})))<0)_fg=0;i64 _fp0_1=_fq0_1[_fe0_0<0?0:_fe0_0];if(_fe0_0<0&&(_fp0_1=pc_flt(_fs0_0,({rax=str_to_any(_s2);rax;})))<0)_fg=0;i64 _fp0_2=_fq0_2[_fe0_0<0?0:_fe0_0];if(_fe0_0<0&&(_fp0_2=pc_flt(_fs0_0,({rax=str_to_any(_s3);rax;})))<0)_fg=0;if(_fg){f64 _fl0_0=({pax=&f2[7];bits_to_f64(*pax);});{{f64 _fv=((bits_to_f64(_fm0_0[_fp0_0])+bits_to_f64(_fm0_0[_fp0_1]))+bits_to_f64(_fm0_0[_fp0_2]));_fl0_0=_fl0_0+_fv;}}{pax=&f2[7];*pax=f64_to_bits(_fl0_0);}}else{{{f64 _fv=((({pax=&arv[3];rax=*pax;i64 _ko1=rax;rax=str_to_any(_s1);static fsite _kp1={-1};key_get_f64(rax,_ko1,&_kp1);})+({pax=&arv[3];rax=*pax;i64 _ko2=rax;rax=str_to_any(_s2);static fsite _kp2={-1};key_get_f64(rax,_ko2,&_kp2);}))+({pax=&arv[3];rax=*pax;i64 _ko3=rax;rax=str_to_any(_s3);static fsite _kp3={-1};key_get_f64(rax,_ko3,&_kp3);}));pax=&f2[7];*pax=f64_to_bits(bits_to_f64(*pax)+_fv);}}{pax=&arv[3];rax=*pax;i64 _fv=rax,_fk=1;i64 _lq0=0;{rax=str_to_any(_s1);_fk&=fast_learn(_fv,rax,&_lq0);}i64 _lq1=0;{rax=str_to_any(_s2);_fk&=fast_learn(_fv,rax,&_lq1);}i64 _lq2=0;{rax=str_to_any(_s3);_fk&=fast_learn(_fv,rax,&_lq2);}if(_fk){i64 _s=any_to_val(_fv,p64)[0];p64 _h=_fh0_0;i64 _e=0;while(_e<3&&_h[_e]!=-1&&_h[_e]!=_s)_e++;_fq0_0[_e]=_lq0;_fq0_1[_e]=_lq1;_fq0_2[_e]=_lq2;_h[_e]=_s;if(_e==0)_fk0_0=1&&_lq0==0&&_lq1==1&&_lq2==2;}}}}}}}{i64 _iv=1LL;pax=&f3[8];_iv=(i64)((u64)(*pax)+(u64)(_iv));*pax=_iv;}}}}}}}{pax=&f2[7];rax=flt_to_any(bits_to_f64(*pax));return rax;}}}}}}}while(0);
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
int main(int argc, char** argv){i64 rax=0;p64 pax=0;i08 eax=0;_argc=argc;_argv=argv;art=(p64)_re;ars=(p64)_rs;ars_end=ars+sizeof(_rs)/sizeof(i64);are=(p64)_re;arv=ars+1028;{i64 rdi=3;p64 rsp;p64 rbp=sub_lit_new(rdi,&rsp);rsp[3]=key_to_flt(str_to_any(_s1));rsp[4]=key_to_flt(str_to_any(_s2));rsp[5]=key_to_flt(str_to_any(_s3));_ls0=sub_shape_new(rbp);}do{{{{{i64 mod_v=mod_sys();p64 pbx=&mod_v;{p64 mod=any_to_obj(*pbx,1);rax=str_to_any(_s0);static i64 rsi;p64 slt;rax=any_to_key(rax,*pbx,&slt,mod,&rsi,rsi,0);pax=slt;pax=&ars[0];*pax=rax;}}}{{pax=&ars[1];*pax=rax;i64 rbx=rax;p64 pbx=pax;{{p64 rbp=new_to_get(0,8);blk_kind_set(rbp,KIND_FUN);fun_to_set(rbp,&fun0);len_to_set(rbp,3);env_to_set(rbp,art);rax=fun_to_any(rbp);}*pbx=rax;}}}{{pax=&ars[2];*pax=rax;i64 rbx=rax;p64 pbx=pax;{{p64 rbp=new_to_get(0,8);blk_kind_set(rbp,KIND_FUN);fun_to_set(rbp,&fun1);len_to_set(rbp,1);env_to_set(rbp,art);rax=fun_to_any(rbp);}*pbx=rax;}}}{{pax=&ars[0];rax=*pax;i64 _br=rax;static i64 _bf0;i64 rbx;p64 pbx=0;if(_bf0)rbx=_bf0;else{rbx=_br;pbx=any_to_obj(rbx,1);rax=str_to_any(_s4);static i64 rsi;p64 slt;rax=any_to_key(rax,rbx,&slt,pbx,&rsi,rsi,0);pax=slt;_bf0=rax;rbx=rax;}{i64 _sv0=call_recv_get();call_recv_set(_br);i64 rsi=0;i64 rdi=1;p64 rbp=0;p64 rsp=arv+3;{{{{{{i64 rsi=0;i64 rdi=2;p64 rbp=0;p64 rsp=arv+4;{{{{{pax=&ars[2];rax=*pax;i64 rbx=rax;p64 pbx=0;{i64 rsi=0;i64 rdi=1;p64 rbp=0;p64 rsp=arv+6;{{{{rsp[0]=({rax=any_to_dec(5000000,0);any_to_int(rax);});}}}}pbx=any_to_obj(rbx,1);rax=fun1_ri(rdi,rsp,pbx);
#if !defined(__clang__) || defined(__TINYC__)
rax=ally_tail_finish(rax);
#endif
}}}rsp[0]=rax;}{{rax=any_to_dec(0,0);}rsp[1]=rax;}}}rax=typ_num_toFixed(rdi,rsp);}}}rsp[0]=rax;}}}pbx=any_to_obj(rbx,1);rax=fun_to_get(pbx,x64)(rdi,rsp,pbx);call_recv_set(_sv0);}}}{{pax=&ars[3];*pax=rax;i64 rbx=rax;p64 pbx=pax;{i64 rsi=0;i64 rdi=0;p64 rsp;p64 rbp=arr_empty_new(8,&rsp);len_to_set(rbp,rdi);{{}rax=mem_to_any(rbp);}*pbx=rax;}}}{i64 rsi=0;i64 rdi=5;i64 f4[11]={0};p64 rbp=f4;p64 rsp=rbp+6;{{{
#include "runtime-inline.h"
{i64 rsi=0;i64 rdi=0;p64 rbp=0;{i64 _iv=(0LL);pax=&f4[10];*pax=_iv;}while(1){{i64 _il=({pax=&f4[10];*pax;});i64 _ir=(20000LL);rax=var_to_any(_il<_ir);}i64 zfg=any_to_bit(rax,i64);if(!zfg)break;{i64 rsi=0;i64 rdi=6;i64 f5[12]={0};p64 rbp=f5;p64 rsp=rbp+6;{{{{pax=&f5[11];*pax=rax;i64 rbx=rax;p64 pbx=pax;{{rax=str_to_any(_s5);i64 rbx=rax;p64 pbx=pax;{pax=&f4[10];rax=int_to_any(*pax);rax=any_to_add(rbx,rax);}}*pbx=rax;}}}{i64 rsi=0;i64 rdi=6;i64 f6[12]={0};p64 rbp=f6;p64 rsp=rbp+6;{{{{i64 _il=int_mod(({pax=&f4[10];*pax;}),(1000LL));i64 _ir=(0LL);rax=var_to_any(_il==_ir);}i64 zfg=any_to_bit(rax,i64);if(zfg){{{{{{pax=&ars[3];rax=*pax;i64 rbx=rax;p64 pbx=pax;{{i64 rbx=rax;p64 pbx=pax;{pax=&ars[3];rax=*pax;rax=any_to_len(rbx,rax);}}{p64 slt;rax=any_to_idx(rax,rbx,&slt,pbx);pax=slt;}}}i64 rbx=rax;p64 pbx=pax;{pax=&f5[11];rax=*pax;*pbx=rax;}}}}}}}}}}}}}{i64 _iv=1LL;pax=&f4[10];_iv=(i64)((u64)(*pax)+(u64)(_iv));*pax=_iv;}}}
#include "runtime-noinline.h"
}}}}{{pax=&ars[0];rax=*pax;i64 _br=rax;static i64 _bf2;i64 rbx;p64 pbx=0;if(_bf2)rbx=_bf2;else{rbx=_br;pbx=any_to_obj(rbx,1);rax=str_to_any(_s4);static i64 rsi;p64 slt;rax=any_to_key(rax,rbx,&slt,pbx,&rsi,rsi,0);pax=slt;_bf2=rax;rbx=rax;}{i64 _sv2=call_recv_get();call_recv_set(_br);i64 rsi=0;i64 rdi=3;p64 rbp=0;p64 rsp=arv+4;{{{{{i64 rbx=rax;p64 pbx=pax;{pax=&ars[3];rax=*pax;rax=any_to_len(rbx,rax);}}}rsp[0]=rax;}{{{pax=&ars[3];rax=*pax;i64 rbx=rax;p64 pbx=pax;{i64 _ii=(0LL);p64 slt;rax=any_to_idx_i(_ii,rbx,&slt,0);pax=slt;}}}rsp[1]=rax;}{{{pax=&ars[3];rax=*pax;i64 rbx=rax;p64 pbx=pax;{i64 _ii=(19LL);p64 slt;rax=any_to_idx_i(_ii,rbx,&slt,0);pax=slt;}}}rsp[2]=rax;}}}pbx=any_to_obj(rbx,1);rax=fun_to_get(pbx,x64)(rdi,rsp,pbx);call_recv_set(_sv2);}}}}}}while(0);ally_loop_drain();return 0;}