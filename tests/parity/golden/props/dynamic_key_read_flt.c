#include "runtime.h"
static i64 _re[1];
static i64 _rs[8388608];
static c32 _c0[]={99,111,110,115,111,108,101,0};static i64 _s0[4]={0,(i64)_c0,(i64)(sizeof(_c0)/sizeof(c32)-1),(i64)&fun_of_str};
static c32 _c1[]={97,0};static i64 _s1[4]={0,(i64)_c1,(i64)(sizeof(_c1)/sizeof(c32)-1),(i64)&fun_of_str};
static c32 _c2[]={98,0};static i64 _s2[4]={0,(i64)_c2,(i64)(sizeof(_c2)/sizeof(c32)-1),(i64)&fun_of_str};
static c32 _c3[]={99,0};static i64 _s3[4]={0,(i64)_c3,(i64)(sizeof(_c3)/sizeof(c32)-1),(i64)&fun_of_str};
static c32 _c4[]={100,0};static i64 _s4[4]={0,(i64)_c4,(i64)(sizeof(_c4)/sizeof(c32)-1),(i64)&fun_of_str};
static c32 _c5[]={112,114,105,110,116,0};static i64 _s5[4]={0,(i64)_c5,(i64)(sizeof(_c5)/sizeof(c32)-1),(i64)&fun_of_str};
static i64 fun0(i64,p64,p64);static i64 fun0_i(i64,p64,p64);static i64 fun1(i64,p64,p64);static i64 fun1_i(i64,p64,p64);static i64 fun0_r(i64,p64,p64);static i64 fun0_ri(i64,p64,p64);static i64 _ls0;static inline __attribute__((always_inline)) i64 fun0_b(i64 arc,p64 arv,p64 art,i64 _raw){art=env_to_get(art,p64);i64 rax=0;p64 pax=0;i08 eax=0;do{i64 rsi=0;i64 rdi=4;i64 f1[10]={0};p64 rbp=f1;p64 rsp=rbp+6;{{{p64 agv=arv;{{{rax=0<arc?agv[0]:null;if(_raw){pax=&f1[6];*pax=agv[0];}else{pax=&f1[6];*pax=f64_to_bits(any_to_f64(rax));}}{rax=1<arc?agv[1]:null;if(_raw){pax=&f1[7];*pax=agv[1];}else{pax=&f1[7];*pax=f64_to_bits(any_to_f64(rax));}}{rax=2<arc?agv[2]:null;if(_raw){pax=&f1[8];*pax=agv[2];}else{pax=&f1[8];*pax=f64_to_bits(any_to_f64(rax));}}{rax=3<arc?agv[3]:null;if(_raw){pax=&f1[9];*pax=agv[3];}else{pax=&f1[9];*pax=f64_to_bits(any_to_f64(rax));}}}}}{{{{i64 rsi=0;i64 rdi=4;p64 rsp;p64 rbp=sub_lit_new(rdi,&rsp);env_to_set(rbp,art);p64 art=rbp;{{{{f64 _fv=({pax=&f1[6];bits_to_f64(*pax);});pax=&rsp[0];*pax=rax;rax=str_to_any(_s1);pax[4]=rax;*pax=f64_to_bits(_fv);pax[4]=key_to_flt(rax);}}{{f64 _fv=({pax=&f1[7];bits_to_f64(*pax);});pax=&rsp[1];*pax=rax;rax=str_to_any(_s2);pax[4]=rax;*pax=f64_to_bits(_fv);pax[4]=key_to_flt(rax);}}{{f64 _fv=({pax=&f1[8];bits_to_f64(*pax);});pax=&rsp[2];*pax=rax;rax=str_to_any(_s3);pax[4]=rax;*pax=f64_to_bits(_fv);pax[4]=key_to_flt(rax);}}{{f64 _fv=({pax=&f1[9];bits_to_f64(*pax);});pax=&rsp[3];*pax=rax;rax=str_to_any(_s4);pax[4]=rax;*pax=f64_to_bits(_fv);pax[4]=key_to_flt(rax);}}}env_to_set(rbp,0);rbp[0]=_ls0;rax=sub_to_any(rbp);}return rax;}}}}}}}while(0);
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
static i64 fun1_i(i64 arc,p64 arv,p64 art){art=env_to_get(art,p64);i64 rax=0;p64 pax=0;i08 eax=0;do{i64 rsi=0;i64 rdi=1;i64 f2[7]={0};p64 rbp=f2;p64 rsp=rbp+6;{{{p64 agv=arv;{{}}}_ts1:;{{{{{f64 _fv=(0x0p+0);pax=&f2[6];*pax=f64_to_bits(_fv);}}{i64 rsi=0;i64 rdi=2;i64 f3[8]={0};p64 rbp=f3;p64 rsp=rbp+6;{{{{i64 rsi=0;i64 rdi=0;p64 rbp=0;{i64 _iv=(0LL);pax=&f3[7];*pax=_iv;}{i64 _vr0=0;_vt0:;{while(1){{i64 _il=({pax=&f3[7];*pax;});i64 _ir=({pax=&ars[1];*pax;});rax=var_to_any(_il<_ir);}i64 zfg=any_to_bit(rax,i64);if(!zfg)break;{{{{{pax=&arv[2];*pax=rax;i64 rbx=rax;p64 pbx=pax;{{pax=&ars[2];rax=*pax;i64 rbx=rax;p64 pbx=pax;{i64 _ii=((({pax=&f3[7];*pax;}))&((3LL)));p64 _vo=any_to_val(rbx,p64);if(__builtin_expect(!any_is_mem(rbx)||(u64)_ii>=len_to_get(_vo,u64),0))goto _vg0;pax=&mem_to_get(_vo,p64)[_ii];rax=*pax;}}*pbx=rax;}}}{{f64 _fv=({pax=&ars[4];rax=*pax;i64 _ao1=rax;pax=&arv[2];rax=*pax;idx_get_f64(rax,_ao1);});pax=&f2[6];*pax=f64_to_bits(bits_to_f64(*pax)+_fv);}}}}}{i64 _iv=1LL;pax=&f3[7];_iv=(i64)((u64)(*pax)+(u64)(_iv));*pax=_iv;}}}goto _vd0;_vg0:;_vr0=(0)?2:0;while(1){if(_vr0&&!--_vr0&&!(0))goto _vt0;{i64 _il=({pax=&f3[7];*pax;});i64 _ir=({pax=&ars[1];*pax;});rax=var_to_any(_il<_ir);}i64 zfg=any_to_bit(rax,i64);if(!zfg)break;{{{{{pax=&arv[2];*pax=rax;i64 rbx=rax;p64 pbx=pax;{{pax=&ars[2];rax=*pax;i64 rbx=rax;p64 pbx=pax;{i64 _ii=((({pax=&f3[7];*pax;}))&((3LL)));p64 slt;rax=any_to_idx_i(_ii,rbx,&slt,0);pax=slt;}}*pbx=rax;}}}{{f64 _fv=({pax=&ars[4];rax=*pax;i64 _ao2=rax;pax=&arv[2];rax=*pax;idx_get_f64(rax,_ao2);});pax=&f2[6];*pax=f64_to_bits(bits_to_f64(*pax)+_fv);}}}}}{i64 _iv=1LL;pax=&f3[7];_iv=(i64)((u64)(*pax)+(u64)(_iv));*pax=_iv;}}_vd0:;}}}}}}{pax=&f2[6];rax=flt_to_any(bits_to_f64(*pax));return rax;}}}}}}}while(0);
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
int main(int argc, char** argv){i64 rax=0;p64 pax=0;i08 eax=0;_argc=argc;_argv=argv;art=(p64)_re;ars=(p64)_rs;ars_end=ars+sizeof(_rs)/sizeof(i64);are=(p64)_re;arv=ars+1030;{i64 rdi=4;p64 rsp;p64 rbp=sub_lit_new(rdi,&rsp);rsp[4]=key_to_flt(str_to_any(_s1));rsp[5]=key_to_flt(str_to_any(_s2));rsp[6]=key_to_flt(str_to_any(_s3));rsp[7]=key_to_flt(str_to_any(_s4));_ls0=sub_shape_new(rbp);}do{{{{{i64 mod_v=mod_sys();p64 pbx=&mod_v;{p64 mod=any_to_obj(*pbx,1);rax=str_to_any(_s0);static i64 rsi;p64 slt;rax=any_to_key(rax,*pbx,&slt,mod,&rsi,rsi,0);pax=slt;pax=&ars[0];*pax=rax;}}}{{i64 _iv=(10000000LL);pax=&ars[1];*pax=_iv;}}{{pax=&ars[2];*pax=rax;i64 rbx=rax;p64 pbx=pax;{i64 rsi=0;i64 rdi=4;p64 rsp;p64 rbp=arr_lit_new(rdi,&rsp);len_to_set(rbp,rdi);{{{{rax=str_to_any(_s1);}rsp[0]=rax;}{{rax=str_to_any(_s2);}rsp[1]=rax;}{{rax=str_to_any(_s3);}rsp[2]=rax;}{{rax=str_to_any(_s4);}rsp[3]=rax;}}rax=mem_to_any(rbp);}*pbx=rax;}}}{{pax=&ars[3];*pax=rax;i64 rbx=rax;p64 pbx=pax;{{p64 rbp=new_to_get(0,8);blk_kind_set(rbp,KIND_FUN);fun_to_set(rbp,&fun0);len_to_set(rbp,4);env_to_set(rbp,art);rax=fun_to_any(rbp);}*pbx=rax;}}}{{pax=&ars[4];*pax=rax;i64 rbx=rax;p64 pbx=pax;{{pax=&ars[3];rax=*pax;i64 rbx=rax;p64 pbx=0;{i64 rsi=0;i64 rdi=4;p64 rbp=0;p64 rsp=arv+5;{{{{rsp[0]=f64_to_bits(0x1p+0);}}{{rsp[1]=f64_to_bits(0x1p+1);}}{{rsp[2]=f64_to_bits(0x1.8p+1);}}{{rsp[3]=f64_to_bits(0x1p+2);}}}}pbx=any_to_obj(rbx,1);rax=fun0_ri(rdi,rsp,pbx);
#if !defined(__clang__) || defined(__TINYC__)
rax=ally_tail_finish(rax);
#endif
}}*pbx=rax;}}}{{pax=&ars[5];*pax=rax;i64 rbx=rax;p64 pbx=pax;{{p64 rbp=new_to_get(0,8);blk_kind_set(rbp,KIND_FUN);fun_to_set(rbp,&fun1);len_to_set(rbp,0);env_to_set(rbp,art);rax=fun_to_any(rbp);}*pbx=rax;}}}{{pax=&ars[0];rax=*pax;i64 _br=rax;static i64 _bf0;i64 rbx;p64 pbx=0;if(_bf0)rbx=_bf0;else{rbx=_br;pbx=any_to_obj(rbx,1);rax=str_to_any(_s5);static i64 rsi;p64 slt;rax=any_to_key(rax,rbx,&slt,pbx,&rsi,rsi,0);pax=slt;_bf0=rax;rbx=rax;}{i64 _sv0=call_recv_get();call_recv_set(_br);i64 rsi=0;i64 rdi=1;p64 rbp=0;p64 rsp=arv+6;{{{{{{i64 rsi=0;i64 rdi=2;p64 rbp=0;p64 rsp=arv+7;{{{{{i64 _il1[3]={0};p64 _iv1=arv;i64 _ia1[5];arv=_ia1;{{{{{f64 _fv=(0x0p+0);pax=&_il1[0];*pax=f64_to_bits(_fv);}}{i64 rsi=0;i64 rdi=2;i64 f4[8]={0};p64 rbp=f4;p64 rsp=rbp+6;{{{
#include "runtime-inline.h"
{i64 rsi=0;i64 rdi=0;p64 rbp=0;{i64 _iv=(0LL);pax=&_il1[1];*pax=_iv;}{i64 _vr1=0;_vt1:;{while(1){{i64 _il=({pax=&_il1[1];*pax;});i64 _ir=({pax=&ars[1];*pax;});rax=var_to_any(_il<_ir);}i64 zfg=any_to_bit(rax,i64);if(!zfg)break;{{{{{pax=&_il1[2];*pax=rax;i64 rbx=rax;p64 pbx=pax;{{pax=&ars[2];rax=*pax;i64 rbx=rax;p64 pbx=pax;{i64 _ii=((({pax=&_il1[1];*pax;}))&((3LL)));p64 _vo=any_to_val(rbx,p64);if(__builtin_expect(!any_is_mem(rbx)||(u64)_ii>=len_to_get(_vo,u64),0))goto _vg1;pax=&mem_to_get(_vo,p64)[_ii];rax=*pax;}}*pbx=rax;}}}{{f64 _fv=({pax=&ars[4];rax=*pax;i64 _ao3=rax;pax=&_il1[2];rax=*pax;idx_get_f64(rax,_ao3);});pax=&_il1[0];*pax=f64_to_bits(bits_to_f64(*pax)+_fv);}}}}}{i64 _iv=1LL;pax=&_il1[1];_iv=(i64)((u64)(*pax)+(u64)(_iv));*pax=_iv;}}}goto _vd1;_vg1:;_vr1=(0)?2:0;while(1){if(_vr1&&!--_vr1&&!(0))goto _vt1;{i64 _il=({pax=&_il1[1];*pax;});i64 _ir=({pax=&ars[1];*pax;});rax=var_to_any(_il<_ir);}i64 zfg=any_to_bit(rax,i64);if(!zfg)break;{{{{{pax=&_il1[2];*pax=rax;i64 rbx=rax;p64 pbx=pax;{{pax=&ars[2];rax=*pax;i64 rbx=rax;p64 pbx=pax;{i64 _ii=((({pax=&_il1[1];*pax;}))&((3LL)));p64 slt;rax=any_to_idx_i(_ii,rbx,&slt,0);pax=slt;}}*pbx=rax;}}}{{f64 _fv=({pax=&ars[4];rax=*pax;i64 _ao4=rax;pax=&_il1[2];rax=*pax;idx_get_f64(rax,_ao4);});pax=&_il1[0];*pax=f64_to_bits(bits_to_f64(*pax)+_fv);}}}}}{i64 _iv=1LL;pax=&_il1[1];_iv=(i64)((u64)(*pax)+(u64)(_iv));*pax=_iv;}}_vd1:;}}
#include "runtime-noinline.h"
}}}}{pax=&_il1[0];rax=flt_to_any(bits_to_f64(*pax));goto _ie1;}}}}_ie1:;arv=_iv1;}}rsp[0]=rax;}{{rax=any_to_dec(0,0);}rsp[1]=rax;}}}rax=typ_num_toFixed(rdi,rsp);}}}rsp[0]=rax;}}}pbx=any_to_obj(rbx,1);rax=fun_to_get(pbx,x64)(rdi,rsp,pbx);call_recv_set(_sv0);}}}}}}while(0);ally_loop_drain();return 0;}