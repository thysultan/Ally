#include "runtime.h"
static i64 _re[1];
static i64 _rs[8388608];
static unsigned char _c0[]={99,111,110,115,111,108,101,0};static i64 _s0[4]={0,(i64)_c0,(i64)(sizeof(_c0)-1),(i64)&fun_of_str};
static unsigned char _c1[]={110,111,119,0};static i64 _s1[4]={0,(i64)_c1,(i64)(sizeof(_c1)-1),(i64)&fun_of_str};
static unsigned char _c2[]={120,0};static i64 _s2[4]={0,(i64)_c2,(i64)(sizeof(_c2)-1),(i64)&fun_of_str};
static unsigned char _c3[]={121,0};static i64 _s3[4]={0,(i64)_c3,(i64)(sizeof(_c3)-1),(i64)&fun_of_str};
static unsigned char _c4[]={97,0};static i64 _s4[4]={0,(i64)_c4,(i64)(sizeof(_c4)-1),(i64)&fun_of_str};
static unsigned char _c5[]={98,0};static i64 _s5[4]={0,(i64)_c5,(i64)(sizeof(_c5)-1),(i64)&fun_of_str};
static unsigned char _c6[]={112,114,105,110,116,0};static i64 _s6[4]={0,(i64)_c6,(i64)(sizeof(_c6)-1),(i64)&fun_of_str};
static unsigned char _c7[]={112,114,111,112,115,45,101,108,97,112,115,101,100,45,109,115,0};static i64 _s7[4]={0,(i64)_c7,(i64)(sizeof(_c7)-1),(i64)&fun_of_str};
static i64 _st0[16] __attribute__((section("__DATA,__allyst"), aligned(16)));
static i64 _st1[16] __attribute__((section("__DATA,__allyst"), aligned(16)));
static i64 fun0(i64,p64,p64);static i64 fun0_i(i64,p64,p64);static i64 fun1(i64,p64,p64);static i64 fun1_i(i64,p64,p64);static i64 fun2(i64,p64,p64);static i64 fun2_i(i64,p64,p64);static i64 fun3(i64,p64,p64);static i64 fun3_i(i64,p64,p64);static i64 fun4(i64,p64,p64);static i64 fun4_i(i64,p64,p64);static i64 fun0_r(i64,p64,p64);static i64 fun0_ri(i64,p64,p64);static i64 fun1_r(i64,p64,p64);static i64 fun1_ri(i64,p64,p64);static i64 fun2_r(i64,p64,p64);static i64 fun2_ri(i64,p64,p64);static i64 fun3_r(i64,p64,p64);static i64 fun3_ri(i64,p64,p64);static i64 _fq0_0[4];static i64 _fq0_1[4];static i64 _fh0_0[4]={-1,-1,-1,-1};static i64 _fk0_0;static i64 _ls0;static i64 _ls1;static i64 _ls2;static i64 _ls3;static i64 _ls4;static i64 _ls5;static inline __attribute__((always_inline)) i64 fun0_b(i64 arc,p64 arv,p64 art,i64 _raw){art=env_to_get(art,p64);i64 rax=0;p64 pax=0;i08 eax=0;do{i64 rsi=0;i64 rdi=2;i64 f1[8]={0};p64 rbp=f1;p64 rsp=rbp+6;{{{p64 agv=arv;{{{rax=0<arc?agv[0]:null;if(_raw){pax=&f1[6];*pax=agv[0];}else{pax=&f1[6];*pax=f64_to_bits(any_to_f64(rax));}}{rax=1<arc?agv[1]:null;if(_raw){pax=&f1[7];*pax=agv[1];}else{pax=&f1[7];*pax=f64_to_bits(any_to_f64(rax));}}}}}{{{{i64 rsi=0;i64 rdi=2;p64 rsp;p64 rbp=sub_lit_new(rdi,&rsp);env_to_set(rbp,art);p64 art=rbp;{{{{f64 _fv=({pax=&f1[6];bits_to_f64(*pax);});pax=&rsp[0];*pax=rax;rax=str_to_any(_s2);pax[2]=rax;*pax=f64_to_bits(_fv);pax[2]=key_to_flt(rax);}}{{f64 _fv=({pax=&f1[7];bits_to_f64(*pax);});pax=&rsp[1];*pax=rax;rax=str_to_any(_s3);pax[2]=rax;*pax=f64_to_bits(_fv);pax[2]=key_to_flt(rax);}}}env_to_set(rbp,0);rbp[0]=_ls0;rax=sub_to_any(rbp);}return rax;}}}}}}}while(0);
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
static inline __attribute__((always_inline)) i64 fun1_b(i64 arc,p64 arv,p64 art,i64 _raw){art=env_to_get(art,p64);i64 rax=0;p64 pax=0;i08 eax=0;do{i64 rsi=0;i64 rdi=2;i64 f2[8]={0};p64 rbp=f2;p64 rsp=rbp+6;{{{p64 agv=arv;{{{rax=0<arc?agv[0]:null;if(_raw){pax=&f2[6];*pax=agv[0];}else{pax=&f2[6];*pax=f64_to_bits(any_to_f64(rax));}}{rax=1<arc?agv[1]:null;if(_raw){pax=&f2[7];*pax=agv[1];}else{pax=&f2[7];*pax=f64_to_bits(any_to_f64(rax));}}}}}{{{{i64 rsi=0;i64 rdi=2;p64 rsp;p64 rbp=sub_lit_new(rdi,&rsp);env_to_set(rbp,art);p64 art=rbp;{{{{f64 _fv=({pax=&f2[6];bits_to_f64(*pax);});pax=&rsp[0];*pax=rax;rax=str_to_any(_s3);pax[2]=rax;*pax=f64_to_bits(_fv);pax[2]=key_to_flt(rax);}}{{f64 _fv=({pax=&f2[7];bits_to_f64(*pax);});pax=&rsp[1];*pax=rax;rax=str_to_any(_s2);pax[2]=rax;*pax=f64_to_bits(_fv);pax[2]=key_to_flt(rax);}}}env_to_set(rbp,0);rbp[0]=_ls1;rax=sub_to_any(rbp);}return rax;}}}}}}}while(0);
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
static inline __attribute__((always_inline)) i64 fun2_b(i64 arc,p64 arv,p64 art,i64 _raw){art=env_to_get(art,p64);i64 rax=0;p64 pax=0;i08 eax=0;do{i64 rsi=0;i64 rdi=3;i64 f3[9]={0};p64 rbp=f3;p64 rsp=rbp+6;{{{p64 agv=arv;{{{rax=0<arc?agv[0]:null;if(_raw){pax=&f3[6];*pax=agv[0];}else{pax=&f3[6];*pax=f64_to_bits(any_to_f64(rax));}}{rax=1<arc?agv[1]:null;if(_raw){pax=&f3[7];*pax=agv[1];}else{pax=&f3[7];*pax=f64_to_bits(any_to_f64(rax));}}{rax=2<arc?agv[2]:null;if(_raw){pax=&f3[8];*pax=agv[2];}else{pax=&f3[8];*pax=f64_to_bits(any_to_f64(rax));}}}}}{{{{i64 rsi=0;i64 rdi=3;p64 rbp=_st0+2;p64 rsp=rbp+6;len_to_set(rbp,rdi);env_to_set(rbp,art);p64 art=rbp;{{{{f64 _fv=({pax=&f3[6];bits_to_f64(*pax);});pax=&rsp[0];*pax=rax;rax=str_to_any(_s4);pax[3]=rax;*pax=f64_to_bits(_fv);pax[3]=key_to_flt(rax);}}{{f64 _fv=({pax=&f3[7];bits_to_f64(*pax);});pax=&rsp[1];*pax=rax;rax=str_to_any(_s2);pax[3]=rax;*pax=f64_to_bits(_fv);pax[3]=key_to_flt(rax);}}{{f64 _fv=({pax=&f3[8];bits_to_f64(*pax);});pax=&rsp[2];*pax=rax;rax=str_to_any(_s3);pax[3]=rax;*pax=f64_to_bits(_fv);pax[3]=key_to_flt(rax);}}}env_to_set(rbp,0);rbp[0]=_ls2;rax=sub_to_any(rbp);}return rax;}}}}}}}while(0);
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
static inline __attribute__((always_inline)) i64 fun3_b(i64 arc,p64 arv,p64 art,i64 _raw){art=env_to_get(art,p64);i64 rax=0;p64 pax=0;i08 eax=0;do{i64 rsi=0;i64 rdi=3;i64 f4[9]={0};p64 rbp=f4;p64 rsp=rbp+6;{{{p64 agv=arv;{{{rax=0<arc?agv[0]:null;if(_raw){pax=&f4[6];*pax=agv[0];}else{pax=&f4[6];*pax=f64_to_bits(any_to_f64(rax));}}{rax=1<arc?agv[1]:null;if(_raw){pax=&f4[7];*pax=agv[1];}else{pax=&f4[7];*pax=f64_to_bits(any_to_f64(rax));}}{rax=2<arc?agv[2]:null;if(_raw){pax=&f4[8];*pax=agv[2];}else{pax=&f4[8];*pax=f64_to_bits(any_to_f64(rax));}}}}}{{{{i64 rsi=0;i64 rdi=3;p64 rbp=_st1+2;p64 rsp=rbp+6;len_to_set(rbp,rdi);env_to_set(rbp,art);p64 art=rbp;{{{{f64 _fv=({pax=&f4[6];bits_to_f64(*pax);});pax=&rsp[0];*pax=rax;rax=str_to_any(_s2);pax[3]=rax;*pax=f64_to_bits(_fv);pax[3]=key_to_flt(rax);}}{{f64 _fv=({pax=&f4[7];bits_to_f64(*pax);});pax=&rsp[1];*pax=rax;rax=str_to_any(_s5);pax[3]=rax;*pax=f64_to_bits(_fv);pax[3]=key_to_flt(rax);}}{{f64 _fv=({pax=&f4[8];bits_to_f64(*pax);});pax=&rsp[2];*pax=rax;rax=str_to_any(_s3);pax[3]=rax;*pax=f64_to_bits(_fv);pax[3]=key_to_flt(rax);}}}env_to_set(rbp,0);rbp[0]=_ls3;rax=sub_to_any(rbp);}return rax;}}}}}}}while(0);
#if defined(__clang__) && !defined(__TINYC__)
return rax;
#else
return ally_tail_finish(rax);
#endif
}static i64 fun3_i(i64,p64,p64);
static i64 fun3_i(i64 arc,p64 arv,p64 art){return fun3_b(arc,arv,art,0);}
static i64 fun3_ri(i64 arc,p64 arv,p64 art){return fun3_b(arc,arv,art,1);}
static i64 fun3(i64 arc,p64 arv,p64 art){if(ally_tail_body()){
#if defined(__clang__) && !defined(__TINYC__)
ally_musttail return fun3_i(arc,arv,art);
#else
return fun3_i(arc,arv,art);
#endif
}return ally_enter(fun3_i,arc,arv,art);}
static i64 fun3_r(i64 arc,p64 arv,p64 art){if(ally_tail_body()){
#if defined(__clang__) && !defined(__TINYC__)
ally_musttail return fun3_ri(arc,arv,art);
#else
return fun3_ri(arc,arv,art);
#endif
}return ally_enter(fun3_ri,arc,arv,art);}
static i64 fun4_i(i64 arc,p64 arv,p64 art){art=env_to_get(art,p64);i64 rax=0;p64 pax=0;i08 eax=0;do{{{{p64 agv=arv;{{}}}_ts1:;{{{{{f64 _fv=(0x0p+0);pax=&arv[0];*pax=f64_to_bits(_fv);}}{i64 rsi=0;i64 rdi=2;i64 f5[8]={0};p64 rbp=f5;p64 rsp=rbp+6;{{{{i64 _lg=1;if(lf_float_values(arv[2])||lf_float_values(ars[8]))_lg=0;i64 _lv0_0=f5[7];i64 _lv0_1=ars[3];i64 _lv0_2=arv[2];i64 _lv0_3=ars[8];p64 _la0_3=0;u64 _ln0_3=0;u64 _lc0_3=0;if(!any_is_mem(_lv0_3)||arr_is_f64(any_to_val(_lv0_3,p64)))_lg=0;if(_lg){i64 _lk=1;if(!arr_int_ready(_lv0_3))_lk=0;if(_lk){{p64 _lo=any_to_val(_lv0_3,p64);_la0_3=mem_to_get(_lo,p64);_ln0_3=arr_raw_len(_lo);_lc0_3=arr_slot_cap(_la0_3);}_lv0_0=(0LL);static i64 _dgk0_1_0[2];static unsigned char _dgk0_1_0ok;if(!_dgk0_1_0ok){_dgk0_1_0[0]=str_to_any(_s2);_dgk0_1_0[1]=str_to_any(_s3);_dgk0_1_0ok=1;}{while(((_lv0_0)<(_lv0_1))){_lv0_2=({i64 _li0=((_lv0_0)&((1LL)));(__builtin_expect((u64)_li0<_ln0_3,1)?cof_to_dec(_la0_3[_li0]):idx_get_i(_lv0_3,_li0));});{i64 *_dgk=_dgk0_1_0;static const i64 _dgd[]={any_to_dec(1,0),any_to_dec(2,0)};static dg_entry _dgc0_1_0[DG_WAYS];dg_entry *_dgc=_dgc0_1_0;if(!dg_update(_lv0_2,2,_dgk,_dgd,0,_dgc)){{i64 _fo1=_lv0_2,_fv1=any_to_add(({i64 _fo2=_lv0_2;static i64 _lk2[2]={-1,0};fast_field_get(_fo2,str_to_any(_s2),_lk2);}),any_to_dec(1,0));static i64 _lk1[2]={-1,0};fast_field_set(_fo1,str_to_any(_s2),_fv1,_lk1);}{i64 _fo3=_lv0_2,_fv3=any_to_add(({i64 _fo4=_lv0_2;static i64 _lk4[2]={-1,0};fast_field_get(_fo4,str_to_any(_s3),_lk4);}),any_to_dec(2,0));static i64 _lk3[2]={-1,0};fast_field_set(_fo3,str_to_any(_s3),_fv3,_lk3);}}}_lv0_0=(i64)((u64)(_lv0_0)+(u64)(1LL));}}goto _ld0_0;}arr_plain(any_to_val(_lv0_3,p64));{p64 _lo=any_to_val(_lv0_3,p64);_la0_3=mem_to_get(_lo,p64);_ln0_3=len_to_get(_lo,u64);_lc0_3=arr_slot_cap(_la0_3);}_lv0_0=(0LL);static i64 _dgk0_0_0[2];static unsigned char _dgk0_0_0ok;if(!_dgk0_0_0ok){_dgk0_0_0[0]=str_to_any(_s2);_dgk0_0_0[1]=str_to_any(_s3);_dgk0_0_0ok=1;}{while(((_lv0_0)<(_lv0_1))){_lv0_2=({i64 _li5=((_lv0_0)&((1LL)));(__builtin_expect((u64)_li5<_ln0_3,1)?(_la0_3[_li5]):idx_get_i(_lv0_3,_li5));});{i64 *_dgk=_dgk0_0_0;static const i64 _dgd[]={any_to_dec(1,0),any_to_dec(2,0)};static dg_entry _dgc0_0_0[DG_WAYS];dg_entry *_dgc=_dgc0_0_0;if(!dg_update(_lv0_2,2,_dgk,_dgd,0,_dgc)){{i64 _fo6=_lv0_2,_fv6=any_to_add(({i64 _fo7=_lv0_2;static i64 _lk7[2]={-1,0};fast_field_get(_fo7,str_to_any(_s2),_lk7);}),any_to_dec(1,0));static i64 _lk6[2]={-1,0};fast_field_set(_fo6,str_to_any(_s2),_fv6,_lk6);}{i64 _fo8=_lv0_2,_fv8=any_to_add(({i64 _fo9=_lv0_2;static i64 _lk9[2]={-1,0};fast_field_get(_fo9,str_to_any(_s3),_lk9);}),any_to_dec(2,0));static i64 _lk8[2]={-1,0};fast_field_set(_fo8,str_to_any(_s3),_fv8,_lk8);}}}_lv0_0=(i64)((u64)(_lv0_0)+(u64)(1LL));}}_ld0_0:;f5[7]=_lv0_0;ars[3]=_lv0_1;arv[2]=_lv0_2;rax=false;}else{{i64 rsi=0;i64 rdi=0;p64 rbp=0;{i64 _iv=(0LL);pax=&f5[7];*pax=_iv;}{i64 _vpr0=0,_vpn0=0;i64 _vr0=0;_vt0:;{i64 _fc0_0=_fh0_0[0];i64 _fp0_0=_fq0_0[0];i64 _fp0_1=_fq0_1[0];if(!_fk0_0)_fc0_0=-2;{i64 _fg=1;if(!_fg)goto _vg0;}i64 _lc0_0=f5[7];i64 _lc0_1=ars[3];i64 _lc0_2=arv[2];i64 _lc0_3=ars[8];while(1){{i64 _il=({pax=&_lc0_0;*pax;});i64 _ir=({pax=&_lc0_1;*pax;});rax=var_to_any(_il<_ir);}i64 zfg=any_to_bit(rax,i64);if(!zfg)break;{{{{{pax=&_lc0_2;*pax=rax;i64 rbx=rax;p64 pbx=pax;{{pax=&_lc0_3;rax=*pax;i64 rbx=rax;p64 pbx=pax;{i64 _ii=((({pax=&_lc0_0;*pax;}))&((1LL)));p64 _vo=any_to_val(rbx,p64);if(__builtin_expect(!any_is_mem(rbx)||(u64)_ii>=len_to_get(_vo,u64),0)){f5[7]=_lc0_0;arv[2]=_lc0_2;goto _vg0;}pax=&mem_to_get(_vo,p64)[_ii];rax=*pax;}}*pbx=rax;}}}{i64 _fg=1;p64 _fm0_0=0;{pax=&_lc0_2;rax=*pax;if(any_is_sub(rax)){p64 _po=any_to_val(rax,p64);if(_po[0]==_fc0_0)_fm0_0=mem_to_get(_po,p64);else _fg=0;}else _fg=0;}if(!_fg){f5[7]=_lc0_0;arv[2]=_lc0_2;goto _vg0;}{{{f64 _fv=(bits_to_f64(_fm0_0[_fp0_0])+(0x1p+0));_fm0_0[_fp0_0]=f64_to_bits(_fv);}}{{f64 _fv=(bits_to_f64(_fm0_0[_fp0_1])+(0x1p+1));_fm0_0[_fp0_1]=f64_to_bits(_fv);}}}}}}}{i64 _iv=1LL;pax=&_lc0_0;_iv=(i64)((u64)(*pax)+(u64)(_iv));*pax=_iv;}}f5[7]=_lc0_0;arv[2]=_lc0_2;}goto _vd0;_vg0:;if(_vpn0<8&&(0||_fh0_0[1]!=-1||(_fh0_0[0]!=-1&&!_fk0_0)))goto _vp0;if(_vpn0<8)_vpr0=2;_vr0=(0||_fh0_0[0]==-1);if(_vr0)_vpr0=2;goto _vps0;_vp0:;{p64 _pa0_0=0;u64 _pn0_0=0;{pax=&ars[8];rax=*pax;if(!any_is_mem(rax))goto _vpf0;p64 _po=any_to_val(rax,p64);_pa0_0=mem_to_get(_po,p64);_pn0_0=len_to_get(_po,u64);}i64 _pok0=1;poly_vec _ph0_0=poly_shapes(_fh0_0);poly_vec _pp0_0=poly_pack(_fq0_0,_fq0_1,_fh0_0,&_pok0);if(!_pok0)goto _vpf0;{i64 _fg=1;if(!_fg)goto _vpf0;}i64 _lc0_0=f5[7];i64 _lc0_1=ars[3];i64 _lc0_2=arv[2];i64 _lc0_3=ars[8];while(1){{i64 _il=({pax=&_lc0_0;*pax;});i64 _ir=({pax=&_lc0_1;*pax;});rax=var_to_any(_il<_ir);}i64 zfg=any_to_bit(rax,i64);if(!zfg)break;{{{{{pax=&_lc0_2;*pax=rax;i64 rbx=rax;p64 pbx=pax;{{pax=&_lc0_3;rax=*pax;i64 rbx=rax;p64 pbx=pax;{i64 _ii=((({pax=&_lc0_0;*pax;}))&((1LL)));if(__builtin_expect((u64)_ii>=_pn0_0,0)){f5[7]=_lc0_0;arv[2]=_lc0_2;goto _vpf0;}pax=&_pa0_0[_ii];rax=*pax;}}*pbx=rax;}}}{i64 _fg=1;p64 _fm0_0=0;poly_vec _pm0_0;{pax=&_lc0_2;rax=*pax;if(any_is_sub(rax)){p64 _po=any_to_val(rax,p64);_pm0_0=poly_match(_po[0],_ph0_0);if(poly_any(_pm0_0))_fm0_0=mem_to_get(_po,p64);else _fg=0;}else{_fg=0;_pm0_0=poly_none();}}if(!_fg){f5[7]=_lc0_0;arv[2]=_lc0_2;goto _vpf0;}u64 _pz0_0=poly_pick(_pm0_0,_pp0_0);i64 _fp0_0=(i64)(_pz0_0&0xffffffffULL);i64 _fp0_1=(i64)(_pz0_0>>32);{{{f64 _fv=(bits_to_f64(_fm0_0[_fp0_0])+(0x1p+0));_fm0_0[_fp0_0]=f64_to_bits(_fv);}}{{f64 _fv=(bits_to_f64(_fm0_0[_fp0_1])+(0x1p+1));_fm0_0[_fp0_1]=f64_to_bits(_fv);}}}}}}}{i64 _iv=1LL;pax=&_lc0_0;_iv=(i64)((u64)(*pax)+(u64)(_iv));*pax=_iv;}}f5[7]=_lc0_0;arv[2]=_lc0_2;}goto _vd0;_vpf0:;_vpn0++;_vpr0=_vpn0<8?2:0;_vr0=0;_vps0:;while(1){if(_vpr0&&!--_vpr0){if(_vpn0<8&&(0||_fh0_0[1]!=-1||(_fh0_0[0]!=-1&&!_fk0_0)))goto _vp0;if(_vr0&&!(0||_fh0_0[0]==-1))goto _vt0;}{i64 _il=({pax=&f5[7];*pax;});i64 _ir=({pax=&ars[3];*pax;});rax=var_to_any(_il<_ir);}i64 zfg=any_to_bit(rax,i64);if(!zfg)break;{{{{{pax=&arv[2];*pax=rax;i64 rbx=rax;p64 pbx=pax;{{pax=&ars[8];rax=*pax;i64 rbx=rax;p64 pbx=pax;{i64 _ii=((({pax=&f5[7];*pax;}))&((1LL)));p64 slt;rax=any_to_idx_i(_ii,rbx,&slt,0);pax=slt;}}*pbx=rax;}}}{i64 _fg=1;p64 _fm0_0=0;i64 _fe0_0=0,_fs0_0=0;{pax=&arv[2];rax=*pax;if(any_is_sub(rax)){i64 _s=any_to_val(rax,p64)[0];p64 _h=_fh0_0;_fe0_0=_s==_h[0]?0:_s==_h[1]?1:_s==_h[2]?2:_s==_h[3]?3:-1;if(_fe0_0<0&&_h[3]!=-1&&(_s&1))_fs0_0=_s;if(_fe0_0>=0||_fs0_0)_fm0_0=mem_to_get(any_to_val(rax,p64),p64);else{_fe0_0=0;_fg=0;}}else _fg=0;}i64 _fp0_0=_fq0_0[_fe0_0<0?0:_fe0_0];if(_fe0_0<0&&(_fp0_0=pc_flt(_fs0_0,({rax=str_to_any(_s2);rax;})))<0)_fg=0;i64 _fp0_1=_fq0_1[_fe0_0<0?0:_fe0_0];if(_fe0_0<0&&(_fp0_1=pc_flt(_fs0_0,({rax=str_to_any(_s3);rax;})))<0)_fg=0;if(_fg){{{f64 _fv=(bits_to_f64(_fm0_0[_fp0_0])+(0x1p+0));_fm0_0[_fp0_0]=f64_to_bits(_fv);}}{{f64 _fv=(bits_to_f64(_fm0_0[_fp0_1])+(0x1p+1));_fm0_0[_fp0_1]=f64_to_bits(_fv);}}}else{{{{pax=&arv[2];rax=*pax;i64 rbx=rax;p64 pbx=pax;{rax=str_to_any(_s2);pbx=any_to_obj(rbx,1);static i64 rsi;p64 slt;rax=any_to_key(rax,rbx,&slt,pbx,&rsi,rsi,1);pax=slt;}}i64 rbx=rax;p64 pbx=pax;{{{pax=&arv[2];rax=*pax;i64 rbx=rax;p64 pbx=pax;{rax=str_to_any(_s2);pbx=any_to_obj(rbx,1);static i64 rsi;p64 slt;rax=any_to_key(rax,rbx,&slt,pbx,&rsi,rsi,0);pax=slt;}}i64 rbx=rax;p64 pbx=pax;{rax=any_to_dec(1,0);rax=any_to_add(rbx,rax);}}*pbx=rax;}}}{{{pax=&arv[2];rax=*pax;i64 rbx=rax;p64 pbx=pax;{rax=str_to_any(_s3);pbx=any_to_obj(rbx,1);static i64 rsi;p64 slt;rax=any_to_key(rax,rbx,&slt,pbx,&rsi,rsi,1);pax=slt;}}i64 rbx=rax;p64 pbx=pax;{{{pax=&arv[2];rax=*pax;i64 rbx=rax;p64 pbx=pax;{rax=str_to_any(_s3);pbx=any_to_obj(rbx,1);static i64 rsi;p64 slt;rax=any_to_key(rax,rbx,&slt,pbx,&rsi,rsi,0);pax=slt;}}i64 rbx=rax;p64 pbx=pax;{rax=any_to_dec(2,0);rax=any_to_add(rbx,rax);}}*pbx=rax;}}}{pax=&arv[2];rax=*pax;i64 _fv=rax,_fk=1;i64 _lq0=0;{rax=str_to_any(_s2);_fk&=fast_learn(_fv,rax,&_lq0);}i64 _lq1=0;{rax=str_to_any(_s3);_fk&=fast_learn(_fv,rax,&_lq1);}if(_fk){i64 _s=any_to_val(_fv,p64)[0];p64 _h=_fh0_0;i64 _e=0;while(_e<3&&_h[_e]!=-1&&_h[_e]!=_s)_e++;_fq0_0[_e]=_lq0;_fq0_1[_e]=_lq1;_h[_e]=_s;if(_e==0)_fk0_0=1;}}}}}}}{i64 _iv=1LL;pax=&f5[7];_iv=(i64)((u64)(*pax)+(u64)(_iv));*pax=_iv;}}_vd0:;}}}}}}}}{{{{pax=&ars[8];rax=*pax;i64 rbx=rax;p64 pbx=pax;{i64 _ii=(0LL);p64 slt;rax=any_to_idx_i(_ii,rbx,&slt,0);pax=slt;}}i64 rbx=rax;p64 pbx=pax;{rax=str_to_any(_s2);pbx=any_to_obj(rbx,1);static i64 rsi;p64 slt;rax=any_to_key(rax,rbx,&slt,pbx,&rsi,rsi,0);pax=slt;}}i64 rbx=rax;p64 pbx=pax;{{{pax=&ars[8];rax=*pax;i64 rbx=rax;p64 pbx=pax;{i64 _ii=(1LL);p64 slt;rax=any_to_idx_i(_ii,rbx,&slt,0);pax=slt;}}i64 rbx=rax;p64 pbx=pax;{rax=str_to_any(_s3);pbx=any_to_obj(rbx,1);static i64 rsi;p64 slt;rax=any_to_key(rax,rbx,&slt,pbx,&rsi,rsi,0);pax=slt;}}rax=any_to_add(rbx,rax);}}return rax;}}}}}}}while(0);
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
int main(int argc, char** argv){i64 rax=0;p64 pax=0;i08 eax=0;_argc=argc;_argv=argv;art=(p64)_re;ars=(p64)_rs;ars_end=ars+sizeof(_rs)/sizeof(i64);are=(p64)_re;arv=ars+1034;{i64 rdi=2;p64 rsp;p64 rbp=sub_lit_new(rdi,&rsp);rsp[2]=key_to_flt(str_to_any(_s2));rsp[3]=key_to_flt(str_to_any(_s3));_ls0=sub_shape_new(rbp);}{i64 rdi=2;p64 rsp;p64 rbp=sub_lit_new(rdi,&rsp);rsp[2]=key_to_flt(str_to_any(_s3));rsp[3]=key_to_flt(str_to_any(_s2));_ls1=sub_shape_new(rbp);}{i64 rdi=3;p64 rsp;p64 rbp=sub_lit_new(rdi,&rsp);rsp[3]=key_to_flt(str_to_any(_s4));rsp[4]=key_to_flt(str_to_any(_s2));rsp[5]=key_to_flt(str_to_any(_s3));_ls2=sub_shape_new(rbp);}{i64 rdi=3;p64 rsp;p64 rbp=sub_lit_new(rdi,&rsp);rsp[3]=key_to_flt(str_to_any(_s2));rsp[4]=key_to_flt(str_to_any(_s5));rsp[5]=key_to_flt(str_to_any(_s3));_ls3=sub_shape_new(rbp);}{i64 rdi=2;p64 rsp;p64 rbp=sub_lit_new(rdi,&rsp);rsp[2]=key_to_flt(str_to_any(_s2));rsp[3]=key_to_flt(str_to_any(_s3));_ls4=sub_shape_new(rbp);}{i64 rdi=2;p64 rsp;p64 rbp=sub_lit_new(rdi,&rsp);rsp[2]=key_to_flt(str_to_any(_s3));rsp[3]=key_to_flt(str_to_any(_s2));_ls5=sub_shape_new(rbp);}sub_static_obj(_st0,3);sub_static_obj(_st1,3);do{{{{{i64 mod_v=mod_sys();p64 pbx=&mod_v;{p64 mod=any_to_obj(*pbx,1);rax=str_to_any(_s0);static i64 rsi;p64 slt;rax=any_to_key(rax,*pbx,&slt,mod,&rsi,rsi,0);pax=slt;pax=&ars[0];*pax=rax;}}}{{i64 mod_v=mod_performance();p64 pbx=&mod_v;rax=*pbx;pax=&ars[1];*pax=rax;}}{{pax=&ars[2];*pax=rax;i64 rbx=rax;p64 pbx=pax;{{pax=&ars[1];rax=*pax;i64 _br=rax;static i64 _bf0;i64 rbx;p64 pbx=0;if(_bf0)rbx=_bf0;else{rbx=_br;pbx=any_to_obj(rbx,1);rax=str_to_any(_s1);static i64 rsi;p64 slt;rax=any_to_key(rax,rbx,&slt,pbx,&rsi,rsi,0);pax=slt;_bf0=rax;rbx=rax;}{i64 _sv0=call_recv_get();call_recv_set(_br);i64 rsi=0;i64 rdi=0;p64 rbp=0;p64 rsp=arv+3;{{}}pbx=any_to_obj(rbx,1);rax=fun_to_get(pbx,x64)(rdi,rsp,pbx);call_recv_set(_sv0);}}*pbx=rax;}}}{{i64 _iv=(20000000LL);pax=&ars[3];*pax=_iv;}}{{pax=&ars[4];*pax=rax;i64 rbx=rax;p64 pbx=pax;{{p64 rbp=new_to_get(0,8);blk_kind_set(rbp,KIND_FUN);fun_to_set(rbp,&fun0);len_to_set(rbp,2);env_to_set(rbp,art);rax=fun_to_any(rbp);}*pbx=rax;}}}{{pax=&ars[5];*pax=rax;i64 rbx=rax;p64 pbx=pax;{{p64 rbp=new_to_get(0,8);blk_kind_set(rbp,KIND_FUN);fun_to_set(rbp,&fun1);len_to_set(rbp,2);env_to_set(rbp,art);rax=fun_to_any(rbp);}*pbx=rax;}}}{{pax=&ars[6];*pax=rax;i64 rbx=rax;p64 pbx=pax;{{p64 rbp=new_to_get(0,8);blk_kind_set(rbp,KIND_FUN);fun_to_set(rbp,&fun2);len_to_set(rbp,3);env_to_set(rbp,art);rax=fun_to_any(rbp);}*pbx=rax;}}}{{pax=&ars[7];*pax=rax;i64 rbx=rax;p64 pbx=pax;{{p64 rbp=new_to_get(0,8);blk_kind_set(rbp,KIND_FUN);fun_to_set(rbp,&fun3);len_to_set(rbp,3);env_to_set(rbp,art);rax=fun_to_any(rbp);}*pbx=rax;}}}{{pax=&ars[8];*pax=rax;i64 rbx=rax;p64 pbx=pax;{i64 rsi=0;i64 rdi=2;p64 rsp;p64 rbp=arr_lit_new(rdi,&rsp);len_to_set(rbp,rdi);{{{{{i64 _il1[2]={0};{rax=any_to_dec(1,0);rax=f64_to_bits(any_to_f64(rax));_il1[0]=rax;}{rax=any_to_dec(2,0);rax=f64_to_bits(any_to_f64(rax));_il1[1]=rax;}{{{{i64 rsi=0;i64 rdi=2;p64 rsp;p64 rbp=sub_lit_new(rdi,&rsp);env_to_set(rbp,art);p64 art=rbp;{{{{f64 _fv=({pax=&_il1[0];bits_to_f64(*pax);});pax=&rsp[0];*pax=rax;rax=str_to_any(_s2);pax[2]=rax;*pax=f64_to_bits(_fv);pax[2]=key_to_flt(rax);}}{{f64 _fv=({pax=&_il1[1];bits_to_f64(*pax);});pax=&rsp[1];*pax=rax;rax=str_to_any(_s3);pax[2]=rax;*pax=f64_to_bits(_fv);pax[2]=key_to_flt(rax);}}}env_to_set(rbp,0);rbp[0]=_ls4;rax=sub_to_any(rbp);}goto _ie1;}}}}_ie1:;}}rsp[0]=rax;}{{{i64 _il2[2]={0};{rax=any_to_dec(3,0);rax=f64_to_bits(any_to_f64(rax));_il2[0]=rax;}{rax=any_to_dec(4,0);rax=f64_to_bits(any_to_f64(rax));_il2[1]=rax;}{{{{i64 rsi=0;i64 rdi=2;p64 rsp;p64 rbp=sub_lit_new(rdi,&rsp);env_to_set(rbp,art);p64 art=rbp;{{{{f64 _fv=({pax=&_il2[0];bits_to_f64(*pax);});pax=&rsp[0];*pax=rax;rax=str_to_any(_s3);pax[2]=rax;*pax=f64_to_bits(_fv);pax[2]=key_to_flt(rax);}}{{f64 _fv=({pax=&_il2[1];bits_to_f64(*pax);});pax=&rsp[1];*pax=rax;rax=str_to_any(_s2);pax[2]=rax;*pax=f64_to_bits(_fv);pax[2]=key_to_flt(rax);}}}env_to_set(rbp,0);rbp[0]=_ls5;rax=sub_to_any(rbp);}goto _ie2;}}}}_ie2:;}}rsp[1]=rax;}}rax=mem_to_any(rbp);}*pbx=rax;}}}{{pax=&ars[9];*pax=rax;i64 rbx=rax;p64 pbx=pax;{{static i64 rbp[4];fun_to_set(rbp,&fun4);len_to_set(rbp,0);env_to_set(rbp,art);rax=fun_to_any(rbp);}*pbx=rax;}}}{{pax=&ars[0];rax=*pax;i64 _br=rax;static i64 _bf3;i64 rbx;p64 pbx=0;if(_bf3)rbx=_bf3;else{rbx=_br;pbx=any_to_obj(rbx,1);rax=str_to_any(_s6);static i64 rsi;p64 slt;rax=any_to_key(rax,rbx,&slt,pbx,&rsi,rsi,0);pax=slt;_bf3=rax;rbx=rax;}{i64 _sv3=call_recv_get();call_recv_set(_br);i64 rsi=0;i64 rdi=1;p64 rbp=0;p64 rsp=arv+10;{{{{{{i64 rsi=0;i64 rdi=2;p64 rbp=0;p64 rsp=arv+11;{{{{{pax=&ars[9];rax=*pax;i64 rbx=rax;p64 pbx=0;{i64 rsi=0;i64 rdi=0;p64 rbp=0;p64 rsp=arv+13;{{}}pbx=any_to_obj(rbx,1);rax=fun4_i(rdi,rsp,pbx);
#if !defined(__clang__) || defined(__TINYC__)
rax=ally_tail_finish(rax);
#endif
}}}rsp[0]=rax;}{{rax=any_to_dec(0,0);}rsp[1]=rax;}}}rax=typ_num_toFixed(rdi,rsp);}}}rsp[0]=rax;}}}pbx=any_to_obj(rbx,1);rax=fun_to_get(pbx,x64)(rdi,rsp,pbx);call_recv_set(_sv3);}}}{{pax=&ars[0];rax=*pax;i64 _br=rax;static i64 _bf4;i64 rbx;p64 pbx=0;if(_bf4)rbx=_bf4;else{rbx=_br;pbx=any_to_obj(rbx,1);rax=str_to_any(_s6);static i64 rsi;p64 slt;rax=any_to_key(rax,rbx,&slt,pbx,&rsi,rsi,0);pax=slt;_bf4=rax;rbx=rax;}{i64 _sv4=call_recv_get();call_recv_set(_br);i64 rsi=0;i64 rdi=2;p64 rbp=0;p64 rsp=arv+10;{{{{rax=str_to_any(_s7);}rsp[0]=rax;}{{{{pax=&ars[1];rax=*pax;i64 _br=rax;static i64 _bf5;i64 rbx;p64 pbx=0;if(_bf5)rbx=_bf5;else{rbx=_br;pbx=any_to_obj(rbx,1);rax=str_to_any(_s1);static i64 rsi;p64 slt;rax=any_to_key(rax,rbx,&slt,pbx,&rsi,rsi,0);pax=slt;_bf5=rax;rbx=rax;}{i64 _sv5=call_recv_get();call_recv_set(_br);i64 rsi=0;i64 rdi=0;p64 rbp=0;p64 rsp=arv+12;{{}}pbx=any_to_obj(rbx,1);rax=fun_to_get(pbx,x64)(rdi,rsp,pbx);call_recv_set(_sv5);}}i64 rbx=rax;p64 pbx=pax;{pax=&ars[2];rax=*pax;rax=any_to_sub(rbx,rax);}}}rsp[1]=rax;}}}pbx=any_to_obj(rbx,1);rax=fun_to_get(pbx,x64)(rdi,rsp,pbx);call_recv_set(_sv4);}}}}}}while(0);ally_loop_drain();return 0;}