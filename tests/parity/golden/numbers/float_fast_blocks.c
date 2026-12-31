#include "runtime.h"
static i64 _re[1];
static i64 _rs[8388608];
static unsigned char _c0[]={99,111,110,115,111,108,101,0};static i64 _s0[4]={0,(i64)_c0,(i64)(sizeof(_c0)-1),(i64)&fun_of_str};
static unsigned char _c1[]={112,0};static i64 _s1[4]={0,(i64)_c1,(i64)(sizeof(_c1)-1),(i64)&fun_of_str};
static unsigned char _c2[]={113,0};static i64 _s2[4]={0,(i64)_c2,(i64)(sizeof(_c2)-1),(i64)&fun_of_str};
static unsigned char _c3[]={101,105,103,104,116,0};static i64 _s3[4]={0,(i64)_c3,(i64)(sizeof(_c3)-1),(i64)&fun_of_str};
static unsigned char _c4[]={112,114,105,110,116,0};static i64 _s4[4]={0,(i64)_c4,(i64)(sizeof(_c4)-1),(i64)&fun_of_str};
static unsigned char _c5[]={118,0};static i64 _s5[4]={0,(i64)_c5,(i64)(sizeof(_c5)-1),(i64)&fun_of_str};
static i64 fun0(i64,p64,p64);static i64 fun0_i(i64,p64,p64);static i64 fun1(i64,p64,p64);static i64 fun1_i(i64,p64,p64);static i64 fun2(i64,p64,p64);static i64 fun2_i(i64,p64,p64);static i64 fun0_r(i64,p64,p64);static i64 fun0_ri(i64,p64,p64);static i64 _fq0_0[4];static i64 _fq0_1[4];static i64 _fh0_0[4]={-1,-1,-1,-1};static i64 _fk0_0;static i64 _fh0_1[4]={-1,-1,-1,-1};static i64 _fk0_1;static i64 _ls0;static i64 _ls1;static i64 _ls2;static i64 _ls3;static i64 _ls5;static inline __attribute__((always_inline)) i64 fun0_b(i64 arc,p64 arv,p64 art,i64 _raw){art=env_to_get(art,p64);i64 rax=0;p64 pax=0;i08 eax=0;do{{{{p64 agv=arv;{{{rax=0<arc?agv[0]:null;if(_raw){pax=&arv[0];*pax=agv[0];}else{pax=&arv[0];*pax=f64_to_bits(any_to_f64(rax));}}}}}_ts1:;{{f64 _fl=({pax=&arv[0];bits_to_f64(*pax);});f64 _fr=(0x1p+1);rax=flt_to_any(_fl/_fr);}}}}}while(0);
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
static i64 fun1_i(i64 arc,p64 arv,p64 art){art=env_to_get(art,p64);i64 rax=0;p64 pax=0;i08 eax=0;do{{{{p64 agv=arv;{{}}}_ts2:;{{{{i64 rsi=0;i64 rdi=1;i64 f1[7]={0};p64 rbp=f1;p64 rsp=rbp+6;{{{{i64 rsi=0;i64 rdi=0;p64 rbp=0;{pax=&f1[6];*pax=rax;i64 rbx=rax;p64 pbx=pax;{rax=any_to_dec(0,0);*pbx=rax;}}while(1){{pax=&f1[6];rax=*pax;i64 rbx=rax;p64 pbx=pax;{rax=any_to_dec(4,0);rax=any_to_ltn(rbx,rax);}}i64 zfg=any_to_bit(rax,i64);if(!zfg)break;{{{{{pax=&arv[1];*pax=rax;i64 rbx=rax;p64 pbx=pax;{{pax=&ars[4];rax=*pax;i64 rbx=rax;p64 pbx=pax;{pax=&f1[6];rax=*pax;{p64 slt;rax=any_to_idx(rax,rbx,&slt,0);pax=slt;}}}*pbx=rax;}}}{{pax=&arv[1];rax=*pax;i64 _ko=rax;rax=str_to_any(_s1);i64 _kk=rax;static fsite _kp4={-1};f64 _fo=key_get_f64(_kk,_ko,&_kp4);f64 _fv=_fo+(({pax=&ars[3];bits_to_f64(*pax);}));key_set_f64(_kk,_ko,&_kp4,_fv);}}{{{pax=&arv[1];rax=*pax;i64 rbx=rax;p64 pbx=pax;{rax=str_to_any(_s2);pbx=any_to_obj(rbx,1);static i64 rsi;p64 slt;rax=any_to_key(rax,rbx,&slt,pbx,&rsi,rsi,1);pax=slt;}}i64 rbx=rax;p64 pbx=pax;{{{{{pax=&arv[1];rax=*pax;i64 rbx=rax;p64 pbx=pax;{rax=str_to_any(_s1);pbx=any_to_obj(rbx,1);static i64 rsi;p64 slt;rax=any_to_key(rax,rbx,&slt,pbx,&rsi,rsi,0);pax=slt;}}i64 rbx=rax;p64 pbx=pax;{rax=any_to_dec(2,0);rax=any_to_mul(rbx,rax);}}i64 rbx=rax;p64 pbx=pax;{{pax=&ars[2];rax=*pax;i64 rbx=rax;p64 pbx=pax;{if(any_is_fun(rbx)&&fun_to_get(any_to_val(rbx,p64),x64)==&fun0){i64 rsi=0;i64 rdi=1;p64 rbp=0;p64 rsp=arv+2;{{{{rsp[0]=({{pax=&arv[1];rax=*pax;i64 rbx=rax;p64 pbx=pax;{rax=str_to_any(_s1);pbx=any_to_obj(rbx,1);static i64 rsi;p64 slt;rax=any_to_key(rax,rbx,&slt,pbx,&rsi,rsi,0);pax=slt;}}f64_to_bits(any_to_f64(rax));});}}}}pbx=any_to_obj(rbx,1);rax=fun0_ri(rdi,rsp,pbx);
#if !defined(__clang__) || defined(__TINYC__)
rax=ally_tail_finish(rax);
#endif
}else{i64 rsi=0;i64 rdi=1;p64 rbp=0;p64 rsp=arv+2;{{{{{pax=&arv[1];rax=*pax;i64 rbx=rax;p64 pbx=pax;{rax=str_to_any(_s1);pbx=any_to_obj(rbx,1);static i64 rsi;p64 slt;rax=any_to_key(rax,rbx,&slt,pbx,&rsi,rsi,0);pax=slt;}}}rsp[0]=rax;}}}pbx=any_to_obj(rbx,1);rax=fun_to_get(pbx,x64)(rdi,rsp,pbx);}}}rax=any_to_add(rbx,rax);}}i64 rbx=rax;p64 pbx=pax;{{rax=any_to_dec(4,0);rax=ally_math_sqrt(rax);}rax=any_to_add(rbx,rax);}}*pbx=rax;}}}}}}{pax=&f1[6];rax=*pax;i64 rbx=rax;p64 pbx=pax;{rbx=*pax=any_to_add(rbx,any_to_dec(1,0));}}}}}}}}}}}}}}while(0);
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
static i64 fun2_i(i64 arc,p64 arv,p64 art){art=env_to_get(art,p64);i64 rax=0;p64 pax=0;i08 eax=0;do{{{{p64 agv=arv;{{}}}_ts3:;{{{{rax=any_to_dec(1000,0);return rax;}}}}}}}while(0);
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
static f64 fun2_f(void){i64 arv[1];p64 pax=0;(void)pax;return (0x1.f4p+9);}
#include "runtime-noinline.h"
int main(int argc, char** argv){i64 rax=0;p64 pax=0;i08 eax=0;_argc=argc;_argv=argv;art=(p64)_re;ars=(p64)_rs;ars_end=ars+sizeof(_rs)/sizeof(i64);are=(p64)_re;arv=ars+1033;{i64 rdi=2;p64 rsp;p64 rbp=sub_lit_new(rdi,&rsp);rsp[2]=str_to_any(_s1);rsp[3]=str_to_any(_s2);_ls0=sub_shape_new(rbp);}{i64 rdi=2;p64 rsp;p64 rbp=sub_lit_new(rdi,&rsp);rsp[2]=str_to_any(_s1);rsp[3]=str_to_any(_s2);_ls1=sub_shape_new(rbp);}{i64 rdi=2;p64 rsp;p64 rbp=sub_lit_new(rdi,&rsp);rsp[2]=str_to_any(_s2);rsp[3]=str_to_any(_s1);_ls2=sub_shape_new(rbp);}{i64 rdi=2;p64 rsp;p64 rbp=sub_lit_new(rdi,&rsp);rsp[2]=str_to_any(_s1);rsp[3]=str_to_any(_s2);_ls3=sub_shape_new(rbp);}{i64 rdi=1;p64 rsp;p64 rbp=sub_lit_new(rdi,&rsp);rsp[2]=str_to_any(_s5);_ls5=sub_shape_new(rbp);}do{{{{{i64 mod_v=mod_sys();p64 pbx=&mod_v;{p64 mod=any_to_obj(*pbx,1);rax=str_to_any(_s0);static i64 rsi;p64 slt;rax=any_to_key(rax,*pbx,&slt,mod,&rsi,rsi,0);pax=slt;pax=&ars[0];*pax=rax;}}}{{i64 mod_v=mod_math();p64 pbx=&mod_v;rax=*pbx;pax=&ars[1];*pax=rax;}}{{pax=&ars[2];*pax=rax;i64 rbx=rax;p64 pbx=pax;{{static i64 rbp[4];fun_to_set(rbp,&fun0);len_to_set(rbp,1);env_to_set(rbp,art);rax=fun_to_any(rbp);}*pbx=rax;}}}{{f64 _fv=(0x1p-1);pax=&ars[3];*pax=f64_to_bits(_fv);}}{{pax=&ars[4];*pax=rax;i64 rbx=rax;p64 pbx=pax;{i64 rsi=0;i64 rdi=4;p64 rsp;p64 rbp=arr_lit_new(rdi,&rsp);len_to_set(rbp,rdi);{{{{i64 rsi=0;i64 rdi=2;p64 rsp;p64 rbp=sub_lit_new(rdi,&rsp);env_to_set(rbp,art);p64 art=rbp;{{{{pax=&rsp[0];*pax=rax;rax=str_to_any(_s1);pax[2]=rax;i64 rbx=rax;p64 pbx=pax;{rax=any_to_dec(1,0);*pbx=rax;}}}{{pax=&rsp[1];*pax=rax;rax=str_to_any(_s2);pax[2]=rax;i64 rbx=rax;p64 pbx=pax;{rax=any_to_dec(2,0);*pbx=rax;}}}}env_to_set(rbp,0);rbp[0]=_ls0;rax=sub_to_any(rbp);}}rsp[0]=rax;}{{i64 rsi=0;i64 rdi=2;p64 rsp;p64 rbp=sub_lit_new(rdi,&rsp);env_to_set(rbp,art);p64 art=rbp;{{{{pax=&rsp[0];*pax=rax;rax=str_to_any(_s1);pax[2]=rax;i64 rbx=rax;p64 pbx=pax;{rax=any_to_dec(3,0);*pbx=rax;}}}{{pax=&rsp[1];*pax=rax;rax=str_to_any(_s2);pax[2]=rax;i64 rbx=rax;p64 pbx=pax;{rax=any_to_dec(4,0);*pbx=rax;}}}}env_to_set(rbp,0);rbp[0]=_ls1;rax=sub_to_any(rbp);}}rsp[1]=rax;}{{i64 rsi=0;i64 rdi=2;p64 rsp;p64 rbp=sub_lit_new(rdi,&rsp);env_to_set(rbp,art);p64 art=rbp;{{{{pax=&rsp[0];*pax=rax;rax=str_to_any(_s2);pax[2]=rax;i64 rbx=rax;p64 pbx=pax;{rax=any_to_dec(5,0);*pbx=rax;}}}{{pax=&rsp[1];*pax=rax;rax=str_to_any(_s1);pax[2]=rax;i64 rbx=rax;p64 pbx=pax;{rax=any_to_dec(6,0);*pbx=rax;}}}}env_to_set(rbp,0);rbp[0]=_ls2;rax=sub_to_any(rbp);}}rsp[2]=rax;}{{i64 rsi=0;i64 rdi=2;p64 rsp;p64 rbp=sub_lit_new(rdi,&rsp);env_to_set(rbp,art);p64 art=rbp;{{{{pax=&rsp[0];*pax=rax;rax=str_to_any(_s1);pax[2]=rax;i64 rbx=rax;p64 pbx=pax;{rax=any_to_dec(7,0);*pbx=rax;}}}{{pax=&rsp[1];*pax=rax;rax=str_to_any(_s2);pax[2]=rax;i64 rbx=rax;p64 pbx=pax;{rax=str_to_any(_s3);*pbx=rax;}}}}env_to_set(rbp,0);rbp[0]=_ls3;rax=sub_to_any(rbp);}}rsp[3]=rax;}}rax=mem_to_any(rbp);}*pbx=rax;}}}{{pax=&ars[5];*pax=rax;i64 rbx=rax;p64 pbx=pax;{{static i64 rbp[4];fun_to_set(rbp,&fun1);len_to_set(rbp,0);env_to_set(rbp,art);rax=fun_to_any(rbp);}*pbx=rax;}}}{{pax=&ars[5];rax=*pax;i64 rbx=rax;p64 pbx=0;{i64 rsi=0;i64 rdi=0;p64 rbp=0;p64 rsp=arv+6;{{}}pbx=any_to_obj(rbx,1);rax=fun1_i(rdi,rsp,pbx);
#if !defined(__clang__) || defined(__TINYC__)
rax=ally_tail_finish(rax);
#endif
}}}{{pax=&ars[5];rax=*pax;i64 rbx=rax;p64 pbx=0;{i64 rsi=0;i64 rdi=0;p64 rbp=0;p64 rsp=arv+6;{{}}pbx=any_to_obj(rbx,1);rax=fun1_i(rdi,rsp,pbx);
#if !defined(__clang__) || defined(__TINYC__)
rax=ally_tail_finish(rax);
#endif
}}}{{pax=&ars[0];rax=*pax;i64 _br=rax;static i64 _bf0;i64 rbx;p64 pbx=0;if(_bf0)rbx=_bf0;else{rbx=_br;pbx=any_to_obj(rbx,1);rax=str_to_any(_s4);static i64 rsi;p64 slt;rax=any_to_key(rax,rbx,&slt,pbx,&rsi,rsi,0);pax=slt;_bf0=rax;rbx=rax;}{i64 _sv0=call_recv_get();call_recv_set(_br);i64 rsi=0;i64 rdi=1;p64 rbp=0;p64 rsp=arv+6;{{{{pax=&ars[4];rax=*pax;}rsp[0]=rax;}}}pbx=any_to_obj(rbx,1);rax=fun_to_get(pbx,x64)(rdi,rsp,pbx);call_recv_set(_sv0);}}}{{pax=&ars[6];*pax=rax;i64 rbx=rax;p64 pbx=pax;{i64 rsi=0;i64 rdi=1;p64 rsp;p64 rbp=sub_lit_new(rdi,&rsp);env_to_set(rbp,art);p64 art=rbp;{{{{pax=&rsp[0];*pax=rax;rax=str_to_any(_s5);pax[2]=rax;i64 rbx=rax;p64 pbx=pax;{rax=any_to_dec(1,0);*pbx=rax;}}}}env_to_set(rbp,0);rbp[0]=_ls5;rax=sub_to_any(rbp);}*pbx=rax;}}}{{pax=&ars[7];*pax=rax;i64 rbx=rax;p64 pbx=pax;{i64 rsi=0;i64 rdi=1;p64 rsp;p64 rbp=arr_lit_new(rdi,&rsp);len_to_set(rbp,rdi);{{{{i64 rsi=0;i64 rdi=2;p64 rsp;p64 rbp=arr_lit_new(rdi,&rsp);len_to_set(rbp,rdi);{{{{pax=&ars[6];rax=*pax;}rsp[0]=rax;}{{pax=&ars[6];rax=*pax;}rsp[1]=rax;}}rax=mem_to_any(rbp);}}rsp[0]=rax;}}rax=mem_to_any(rbp);}*pbx=rax;}}}{{{{
#include "runtime-inline.h"
{i64 rsi=0;i64 rdi=0;p64 rbp=0;{pax=&arv[8];*pax=rax;i64 rbx=rax;p64 pbx=pax;{rax=any_to_dec(0,0);*pbx=rax;}}while(1){{pax=&arv[8];rax=*pax;i64 rbx=rax;p64 pbx=pax;{rax=any_to_dec(3,0);rax=any_to_ltn(rbx,rax);}}i64 zfg=any_to_bit(rax,i64);if(!zfg)break;{{{{{pax=&arv[9];*pax=rax;i64 rbx=rax;p64 pbx=pax;{{{pax=&ars[7];rax=*pax;i64 rbx=rax;p64 pbx=pax;{i64 _ii=(0LL);p64 slt;rax=any_to_idx_i(_ii,rbx,&slt,0);pax=slt;}}i64 rbx=rax;p64 pbx=pax;{i64 _ii=(0LL);p64 slt;rax=any_to_idx_i(_ii,rbx,&slt,0);pax=slt;}}*pbx=rax;}}}{{pax=&arv[10];*pax=rax;i64 rbx=rax;p64 pbx=pax;{{{pax=&ars[7];rax=*pax;i64 rbx=rax;p64 pbx=pax;{i64 _ii=(0LL);p64 slt;rax=any_to_idx_i(_ii,rbx,&slt,0);pax=slt;}}i64 rbx=rax;p64 pbx=pax;{i64 _ii=(1LL);p64 slt;rax=any_to_idx_i(_ii,rbx,&slt,0);pax=slt;}}*pbx=rax;}}}{i64 _fg=1;p64 _fm0_0=0;i64 _fe0_0=0,_fs0_0=0;{pax=&arv[9];rax=*pax;if(any_is_sub(rax)){i64 _s=any_to_val(rax,p64)[0];p64 _h=_fh0_0;_fe0_0=_s==_h[0]?0:_s==_h[1]?1:_s==_h[2]?2:_s==_h[3]?3:-1;if(_fe0_0<0&&_h[3]!=-1&&(_s&1))_fs0_0=_s;if(_fe0_0>=0||_fs0_0)_fm0_0=mem_to_get(any_to_val(rax,p64),p64);else{_fe0_0=0;_fg=0;}}else _fg=0;}p64 _fm0_1=0;i64 _fe0_1=0,_fs0_1=0;{pax=&arv[10];rax=*pax;if(any_is_sub(rax)){i64 _s=any_to_val(rax,p64)[0];p64 _h=_fh0_1;_fe0_1=_s==_h[0]?0:_s==_h[1]?1:_s==_h[2]?2:_s==_h[3]?3:-1;if(_fe0_1<0&&_h[3]!=-1&&(_s&1))_fs0_1=_s;if(_fe0_1>=0||_fs0_1)_fm0_1=mem_to_get(any_to_val(rax,p64),p64);else{_fe0_1=0;_fg=0;}}else _fg=0;}i64 _fp0_0=_fq0_0[_fe0_0<0?0:_fe0_0];if(_fe0_0<0&&(_fp0_0=pc_flt(_fs0_0,({rax=str_to_any(_s5);rax;})))<0)_fg=0;i64 _fp0_1=_fq0_1[_fe0_1<0?0:_fe0_1];if(_fe0_1<0&&(_fp0_1=pc_flt(_fs0_1,({rax=str_to_any(_s5);rax;})))<0)_fg=0;if(_fg){f64 _fl0_0=({pax=&ars[3];bits_to_f64(*pax);});{{f64 _fv=bits_to_f64(_fm0_0[_fp0_0])+(_fl0_0);_fm0_0[_fp0_0]=f64_to_bits(_fv);}}{{f64 _fv=bits_to_f64(_fm0_1[_fp0_1])*((0x1p+1));_fm0_1[_fp0_1]=f64_to_bits(_fv);}}}else{{{pax=&arv[9];rax=*pax;i64 _ko=rax;rax=str_to_any(_s5);i64 _kk=rax;static fsite _kp6={-1};f64 _fo=key_get_f64(_kk,_ko,&_kp6);f64 _fv=_fo+(({pax=&ars[3];bits_to_f64(*pax);}));key_set_f64(_kk,_ko,&_kp6,_fv);}}{{{pax=&arv[10];rax=*pax;i64 rbx=rax;p64 pbx=pax;{rax=str_to_any(_s5);pbx=any_to_obj(rbx,1);static i64 rsi;p64 slt;rax=any_to_key(rax,rbx,&slt,pbx,&rsi,rsi,1);pax=slt;}}i64 rbx=rax;p64 pbx=pax;{rax=any_to_dec(2,0);rax=any_to_mul(rbx,rax);*pbx=rax;}}}{pax=&arv[9];rax=*pax;i64 _fv=rax,_fk=1;i64 _lq0=0;{rax=str_to_any(_s5);_fk&=fast_learn(_fv,rax,&_lq0);}if(_fk){i64 _s=any_to_val(_fv,p64)[0];p64 _h=_fh0_0;i64 _e=0;while(_e<3&&_h[_e]!=-1&&_h[_e]!=_s)_e++;_fq0_0[_e]=_lq0;_h[_e]=_s;if(_e==0)_fk0_0=1&&_lq0==0;}}{pax=&arv[10];rax=*pax;i64 _fv=rax,_fk=1;i64 _lq1=0;{rax=str_to_any(_s5);_fk&=fast_learn(_fv,rax,&_lq1);}if(_fk){i64 _s=any_to_val(_fv,p64)[0];p64 _h=_fh0_1;i64 _e=0;while(_e<3&&_h[_e]!=-1&&_h[_e]!=_s)_e++;_fq0_1[_e]=_lq1;_h[_e]=_s;if(_e==0)_fk0_1=1&&_lq1==0;}}}}}}}{pax=&arv[8];rax=*pax;i64 rbx=rax;p64 pbx=pax;{rbx=*pax=any_to_add(rbx,any_to_dec(1,0));}}}}
#include "runtime-noinline.h"
}}}}{{pax=&ars[0];rax=*pax;i64 _br=rax;static i64 _bf1;i64 rbx;p64 pbx=0;if(_bf1)rbx=_bf1;else{rbx=_br;pbx=any_to_obj(rbx,1);rax=str_to_any(_s4);static i64 rsi;p64 slt;rax=any_to_key(rax,rbx,&slt,pbx,&rsi,rsi,0);pax=slt;_bf1=rax;rbx=rax;}{i64 _sv1=call_recv_get();call_recv_set(_br);i64 rsi=0;i64 rdi=1;p64 rbp=0;p64 rsp=arv+8;{{{{pax=&ars[6];rax=*pax;}rsp[0]=rax;}}}pbx=any_to_obj(rbx,1);rax=fun_to_get(pbx,x64)(rdi,rsp,pbx);call_recv_set(_sv1);}}}{{pax=&ars[5];rax=*pax;i64 rbx=rax;p64 pbx=0;{i64 rsi=0;i64 rdi=0;p64 rbp=0;p64 rsp=arv+8;{{}}pbx=any_to_obj(rbx,1);rax=fun1_i(rdi,rsp,pbx);
#if !defined(__clang__) || defined(__TINYC__)
rax=ally_tail_finish(rax);
#endif
}}}{{pax=&ars[2];rax=*pax;i64 rbx=rax;p64 pbx=pax;{{pax=&ars[8];*pax=rax;i64 rbx=rax;p64 pbx=pax;{{static i64 rbp[4];fun_to_set(rbp,&fun2);len_to_set(rbp,0);env_to_set(rbp,art);rax=fun_to_any(rbp);}*pbx=rax;}}*pbx=rax;}}}{{pax=&ars[5];rax=*pax;i64 rbx=rax;p64 pbx=0;{i64 rsi=0;i64 rdi=0;p64 rbp=0;p64 rsp=arv+9;{{}}pbx=any_to_obj(rbx,1);rax=fun1_i(rdi,rsp,pbx);
#if !defined(__clang__) || defined(__TINYC__)
rax=ally_tail_finish(rax);
#endif
}}}{{pax=&ars[0];rax=*pax;i64 _br=rax;static i64 _bf2;i64 rbx;p64 pbx=0;if(_bf2)rbx=_bf2;else{rbx=_br;pbx=any_to_obj(rbx,1);rax=str_to_any(_s4);static i64 rsi;p64 slt;rax=any_to_key(rax,rbx,&slt,pbx,&rsi,rsi,0);pax=slt;_bf2=rax;rbx=rax;}{i64 _sv2=call_recv_get();call_recv_set(_br);i64 rsi=0;i64 rdi=2;p64 rbp=0;p64 rsp=arv+9;{{{{pax=&ars[4];rax=*pax;}rsp[0]=rax;}{{{rax=any_to_dec(4,0);rax=ally_math_sqrt(rax);}}rsp[1]=rax;}}}pbx=any_to_obj(rbx,1);rax=fun_to_get(pbx,x64)(rdi,rsp,pbx);call_recv_set(_sv2);}}}}}}while(0);ally_loop_drain();return 0;}