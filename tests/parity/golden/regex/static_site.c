#include "runtime.h"
static i64 _re[1];
static i64 _rs[8388608];
static unsigned char _c0[]={99,111,110,115,111,108,101,0};static i64 _s0[4]={0,(i64)_c0,(i64)(sizeof(_c0)-1),(i64)&fun_of_str};
static unsigned char _c1[]={112,114,105,110,116,0};static i64 _s1[4]={0,(i64)_c1,(i64)(sizeof(_c1)-1),(i64)&fun_of_str};
static unsigned char _c2[]={97,98,99,0};static i64 _s2[4]={0,(i64)_c2,(i64)(sizeof(_c2)-1),(i64)&fun_of_str};
static unsigned char _c3[]={98,0};static i64 _s3[4]={0,(i64)_c3,(i64)(sizeof(_c3)-1),(i64)&fun_of_str};
static unsigned char _c4[]={0};static i64 _s4[4]={0,(i64)_c4,(i64)(sizeof(_c4)-1),(i64)&fun_of_str};
static unsigned char _c5[]={115,111,117,114,99,101,0};static i64 _s5[4]={0,(i64)_c5,(i64)(sizeof(_c5)-1),(i64)&fun_of_str};
static unsigned char _c6[]={102,108,97,103,115,0};static i64 _s6[4]={0,(i64)_c6,(i64)(sizeof(_c6)-1),(i64)&fun_of_str};
static unsigned char _c7[]={101,108,108,0};static i64 _s7[4]={0,(i64)_c7,(i64)(sizeof(_c7)-1),(i64)&fun_of_str};
static unsigned char _c8[]={116,101,115,116,0};static i64 _s8[4]={0,(i64)_c8,(i64)(sizeof(_c8)-1),(i64)&fun_of_str};
static unsigned char _c9[]={104,101,108,108,111,0};static i64 _s9[4]={0,(i64)_c9,(i64)(sizeof(_c9)-1),(i64)&fun_of_str};
static unsigned char _c10[]={97,0};static i64 _s10[4]={0,(i64)_c10,(i64)(sizeof(_c10)-1),(i64)&fun_of_str};
static unsigned char _c11[]={105,0};static i64 _s11[4]={0,(i64)_c11,(i64)(sizeof(_c11)-1),(i64)&fun_of_str};
static unsigned char _c12[]={122,0};static i64 _s12[4]={0,(i64)_c12,(i64)(sizeof(_c12)-1),(i64)&fun_of_str};
static unsigned char _rc0[]={98,0};static unsigned char _rk0[]={0};static i64 _rb0[]={1,98,11,0};
static i64 _rm0[]={0,0,1,1,1,0,1,98,0,1,98,0,0,0,0,0,0,0,0,17179869184,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,1,1,0,0,0,0,0,65,69,0,-1,1,0,98,0,0};
static i64 _r0[10]={(i64)_rc0,(i64)(sizeof(_rc0)-1),(i64)_rk0,(i64)(sizeof(_rk0)-1),(i64)_rb0,3,0,0,0,(i64)_rm0};
static i64 _ri0;
static unsigned char _rc1[]={101,108,108,0};static unsigned char _rk1[]={0};static i64 _rb1[]={1,101,1,108,1,108,11,0};
static i64 _rm1[]={0,0,1,1,1,0,3,101,0,1,101,0,0,0,0,0,0,0,0,137438953472,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,1,3,0,0,0,1,2,65,77,0,-1,1,0,101,0,1,2,108,0,1,4,108,0,0};
static i64 _r1[10]={(i64)_rc1,(i64)(sizeof(_rc1)-1),(i64)_rk1,(i64)(sizeof(_rk1)-1),(i64)_rb1,7,0,0,0,(i64)_rm1};
static i64 _ri1;
static unsigned char _rc2[]={97,0};static unsigned char _rk2[]={0};static i64 _rb2[]={1,97,11,0};
static i64 _rm2[]={0,0,1,1,1,0,1,97,0,1,97,0,0,0,0,0,0,0,0,8589934592,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,1,1,0,0,0,0,0,65,69,0,-1,1,0,97,0,0};
static i64 _r2[10]={(i64)_rc2,(i64)(sizeof(_rc2)-1),(i64)_rk2,(i64)(sizeof(_rk2)-1),(i64)_rb2,3,0,0,0,(i64)_rm2};
static i64 _ri2;
static unsigned char _rc3[]={97,0};static unsigned char _rk3[]={105,0};static i64 _rb3[]={1,65,11,0};
static i64 _rm3[]={0,0,1,1,2,0,1,65,0,1,65,0,0,0,0,0,0,0,0,2,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,1,1,0,0,0,0,0,65,69,0,-1,1,0,65,0,0};
static i64 _r3[10]={(i64)_rc3,(i64)(sizeof(_rc3)-1),(i64)_rk3,(i64)(sizeof(_rk3)-1),(i64)_rb3,3,0,2,0,(i64)_rm3};
static i64 _ri3;
static i64 _st0[16] __attribute__((section("__DATA,__allyst"), aligned(16)));
static i64 _st1[16] __attribute__((section("__DATA,__allyst"), aligned(16)));
static i64 _st2[16] __attribute__((section("__DATA,__allyst"), aligned(16)));
static i64 _st3[16] __attribute__((section("__DATA,__allyst"), aligned(16)));
static i64 _st4[16] __attribute__((section("__DATA,__allyst"), aligned(16)));
static i64 _st5[16] __attribute__((section("__DATA,__allyst"), aligned(16)));
static i64 _st6[16] __attribute__((section("__DATA,__allyst"), aligned(16)));
static i64 _sr0_0;
static i64 _sr0_1;
static i64 _sr0_2;
static i64 fun0(i64,p64,p64);static i64 fun0_i(i64,p64,p64);static i64 fun1(i64,p64,p64);static i64 fun1_i(i64,p64,p64);static i64 fun0_i(i64 arc,p64 arv,p64 art){art=env_to_get(art,p64);i64 rax=0;p64 pax=0;i08 eax=0;do{{{{p64 agv=arv;{{}}}_ts1:;{{{{rax=rex_lit(_r3,str_to_any(_s10),str_to_any(_s11),str_to_any(_s5),str_to_any(_s6));return rax;}}}}}}}while(0);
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
static i64 fun1_i(i64 arc,p64 arv,p64 art){art=env_to_get(art,p64);i64 rax=0;p64 pax=0;i08 eax=0;do{i64 rsi=0;i64 rdi=2;i64 f1[8]={0};p64 rbp=f1;p64 rsp=rbp+6;{{{p64 agv=arv;{{{rax=0<arc?agv[0]:null;pax=&f1[6];*pax=rax;}}}}_ts2:;{{{{{_sr0_0=str_to_any(_s10);_sr0_1=str_to_any(_s4);_sr0_2=rex_test_value();rax=null;}}{i64 rsi=0;i64 rdi=2;i64 f2[8]={0};p64 rbp=f2;p64 rsp=rbp+6;{{{pax=&f1[6];rax=*pax;i64 zfg=any_to_bit(rax,i64);if(zfg){{{{{{pax=&_sr0_0;rax=*pax;}i64 rbx=*pax;p64 pbx=pax;rax=str_to_any(_s12);*pbx=rax;}}}}}}}}}{{rax=_sr0_0;}return rax;}}}}}}}while(0);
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
int main(int argc, char** argv){i64 rax=0;p64 pax=0;i08 eax=0;_argc=argc;_argv=argv;art=(p64)_re;ars=(p64)_rs;ars_end=ars+sizeof(_rs)/sizeof(i64);are=(p64)_re;arv=ars+1030;rex_static_fill(_st0,_r0,str_to_any(_s3),str_to_any(_s4),str_to_any(_s5),str_to_any(_s6));rex_static_fill(_st1,_r1,str_to_any(_s7),str_to_any(_s4),str_to_any(_s5),str_to_any(_s6));rex_static_fill(_st2,_r1,str_to_any(_s7),str_to_any(_s4),str_to_any(_s5),str_to_any(_s6));rex_static_fill(_st3,_r1,str_to_any(_s7),str_to_any(_s4),str_to_any(_s5),str_to_any(_s6));rex_static_fill(_st4,_r1,str_to_any(_s7),str_to_any(_s4),str_to_any(_s5),str_to_any(_s6));rex_static_fill(_st5,_r1,str_to_any(_s7),str_to_any(_s4),str_to_any(_s5),str_to_any(_s6));rex_static_fill(_st6,_r2,str_to_any(_s10),str_to_any(_s4),str_to_any(_s5),str_to_any(_s6));do{{{{{i64 mod_v=mod_sys();p64 pbx=&mod_v;{p64 mod=any_to_obj(*pbx,1);rax=str_to_any(_s0);static i64 rsi;p64 slt;rax=any_to_key(rax,*pbx,&slt,mod,&rsi,rsi,0);pax=slt;pax=&ars[0];*pax=rax;}}}{{pax=&ars[0];rax=*pax;i64 _br=rax;static i64 _bf0;i64 rbx;p64 pbx=0;if(_bf0)rbx=_bf0;else{rbx=_br;pbx=any_to_obj(rbx,1);rax=str_to_any(_s1);static i64 rsi;p64 slt;rax=any_to_key(rax,rbx,&slt,pbx,&rsi,rsi,0);pax=slt;_bf0=rax;rbx=rax;}{i64 _sv0=call_recv_get();call_recv_set(_br);i64 rsi=0;i64 rdi=1;p64 rbp=0;p64 rsp=arv+1;{{{{{{i64 rsi=0;i64 rdi=2;p64 rbp=0;p64 rsp=arv+2;{{{{rax=str_to_any(_s2);}rsp[0]=rax;}{{rax=sub_to_any(_st0+2);}rsp[1]=rax;}}}rax=typ_str_split(rdi,rsp);}}}rsp[0]=rax;}}}pbx=any_to_obj(rbx,1);rax=fun_to_get(pbx,x64)(rdi,rsp,pbx);call_recv_set(_sv0);}}}{{pax=&ars[0];rax=*pax;i64 _br=rax;static i64 _bf1;i64 rbx;p64 pbx=0;if(_bf1)rbx=_bf1;else{rbx=_br;pbx=any_to_obj(rbx,1);rax=str_to_any(_s1);static i64 rsi;p64 slt;rax=any_to_key(rax,rbx,&slt,pbx,&rsi,rsi,0);pax=slt;_bf1=rax;rbx=rax;}{i64 _sv1=call_recv_get();call_recv_set(_br);i64 rsi=0;i64 rdi=1;p64 rbp=0;p64 rsp=arv+1;{{{{{rax=sub_to_any(_st1+2);i64 _br=rax;static i64 _bf2;static i64 _bp2=-1;i64 rbx;p64 pbx=0;if(call_kept(_br,_bf2,_bp2))rbx=_bf2;else{rbx=_br;pbx=any_to_obj(rbx,1);rax=str_to_any(_s8);static i64 rsi;p64 slt;rax=any_to_key(rax,rbx,&slt,pbx,&rsi,rsi,0);pax=slt;rbx=call_keep(rax,slt,_br,&_bf2,&_bp2);}{i64 _sv2=call_recv_get();call_recv_set(_br);i64 rsi=0;i64 rdi=1;p64 rbp=0;p64 rsp=arv+2;{{{{rax=str_to_any(_s9);}rsp[0]=rax;}}}pbx=any_to_obj(rbx,1);rax=fun_to_get(pbx,x64)(rdi,rsp,pbx);call_recv_set(_sv2);}}}rsp[0]=rax;}}}pbx=any_to_obj(rbx,1);rax=fun_to_get(pbx,x64)(rdi,rsp,pbx);call_recv_set(_sv1);}}}{{pax=&ars[0];rax=*pax;i64 _br=rax;static i64 _bf3;i64 rbx;p64 pbx=0;if(_bf3)rbx=_bf3;else{rbx=_br;pbx=any_to_obj(rbx,1);rax=str_to_any(_s1);static i64 rsi;p64 slt;rax=any_to_key(rax,rbx,&slt,pbx,&rsi,rsi,0);pax=slt;_bf3=rax;rbx=rax;}{i64 _sv3=call_recv_get();call_recv_set(_br);i64 rsi=0;i64 rdi=1;p64 rbp=0;p64 rsp=arv+1;{{{{{rax=sub_to_any(_st2+2);i64 rbx=rax;p64 pbx=pax;{rax=sub_to_any(_st3+2);rax=any_to_cmp(rbx,rax);}}}rsp[0]=rax;}}}pbx=any_to_obj(rbx,1);rax=fun_to_get(pbx,x64)(rdi,rsp,pbx);call_recv_set(_sv3);}}}{{pax=&ars[0];rax=*pax;i64 _br=rax;static i64 _bf4;i64 rbx;p64 pbx=0;if(_bf4)rbx=_bf4;else{rbx=_br;pbx=any_to_obj(rbx,1);rax=str_to_any(_s1);static i64 rsi;p64 slt;rax=any_to_key(rax,rbx,&slt,pbx,&rsi,rsi,0);pax=slt;_bf4=rax;rbx=rax;}{i64 _sv4=call_recv_get();call_recv_set(_br);i64 rsi=0;i64 rdi=1;p64 rbp=0;p64 rsp=arv+1;{{{{{rax=sub_to_any(_st4+2);i64 rbx=rax;p64 pbx=pax;{rax=sub_to_any(_st5+2);rax=any_to_cmq(rbx,rax);}}}rsp[0]=rax;}}}pbx=any_to_obj(rbx,1);rax=fun_to_get(pbx,x64)(rdi,rsp,pbx);call_recv_set(_sv4);}}}{{pax=&ars[1];*pax=rax;i64 rbx=rax;p64 pbx=pax;{rax=any_to_dec(0,0);*pbx=rax;}}}{{{{
#include "runtime-inline.h"
{i64 rsi=0;i64 rdi=0;p64 rbp=0;{i64 _iv=(0LL);pax=&arv[2];*pax=_iv;}while(1){{i64 _il=({pax=&arv[2];*pax;});i64 _ir=(4LL);rax=var_to_any(_il<_ir);}i64 zfg=any_to_bit(rax,i64);if(!zfg)break;{{{{{{{{rax=sub_to_any(_st6+2);i64 _br=rax;static i64 _bf5;static i64 _bp5=-1;i64 rbx;p64 pbx=0;if(call_kept(_br,_bf5,_bp5))rbx=_bf5;else{rbx=_br;pbx=any_to_obj(rbx,1);rax=str_to_any(_s8);static i64 rsi;p64 slt;rax=any_to_key(rax,rbx,&slt,pbx,&rsi,rsi,0);pax=slt;rbx=call_keep(rax,slt,_br,&_bf5,&_bp5);}{i64 _sv5=call_recv_get();call_recv_set(_br);i64 rsi=0;i64 rdi=1;p64 rbp=0;p64 rsp=arv+3;{{{{rax=str_to_any(_s10);}rsp[0]=rax;}}}pbx=any_to_obj(rbx,1);rax=fun_to_get(pbx,x64)(rdi,rsp,pbx);call_recv_set(_sv5);}}i64 zfg=any_to_bit(rax,i64);if(zfg){{{{{pax=&ars[1];rax=*pax;i64 rbx=rax;p64 pbx=pax;{rax=any_to_dec(1,0);rax=any_to_add(rbx,rax);*pbx=rax;}}}}}}}}}}}}}{i64 _iv=1LL;pax=&arv[2];_iv=(i64)((u64)(*pax)+(u64)(_iv));*pax=_iv;}}}
#include "runtime-noinline.h"
}}}}{{pax=&ars[0];rax=*pax;i64 _br=rax;static i64 _bf6;i64 rbx;p64 pbx=0;if(_bf6)rbx=_bf6;else{rbx=_br;pbx=any_to_obj(rbx,1);rax=str_to_any(_s1);static i64 rsi;p64 slt;rax=any_to_key(rax,rbx,&slt,pbx,&rsi,rsi,0);pax=slt;_bf6=rax;rbx=rax;}{i64 _sv6=call_recv_get();call_recv_set(_br);i64 rsi=0;i64 rdi=1;p64 rbp=0;p64 rsp=arv+2;{{{{pax=&ars[1];rax=*pax;}rsp[0]=rax;}}}pbx=any_to_obj(rbx,1);rax=fun_to_get(pbx,x64)(rdi,rsp,pbx);call_recv_set(_sv6);}}}{{pax=&ars[2];*pax=rax;i64 rbx=rax;p64 pbx=pax;{{static i64 rbp[4];fun_to_set(rbp,&fun0);len_to_set(rbp,0);env_to_set(rbp,art);rax=fun_to_any(rbp);}*pbx=rax;}}}{{pax=&ars[3];*pax=rax;i64 rbx=rax;p64 pbx=pax;{{i64 _il7[1]={0};{{{{rax=rex_lit(_r3,str_to_any(_s10),str_to_any(_s11),str_to_any(_s5),str_to_any(_s6));goto _ie7;}}}}_ie7:;}*pbx=rax;}}}{{pax=&ars[4];*pax=rax;i64 rbx=rax;p64 pbx=pax;{{i64 _il8[1]={0};{{{{rax=rex_lit(_r3,str_to_any(_s10),str_to_any(_s11),str_to_any(_s5),str_to_any(_s6));goto _ie8;}}}}_ie8:;}*pbx=rax;}}}{{pax=&ars[0];rax=*pax;i64 _br=rax;static i64 _bf9;i64 rbx;p64 pbx=0;if(_bf9)rbx=_bf9;else{rbx=_br;pbx=any_to_obj(rbx,1);rax=str_to_any(_s1);static i64 rsi;p64 slt;rax=any_to_key(rax,rbx,&slt,pbx,&rsi,rsi,0);pax=slt;_bf9=rax;rbx=rax;}{i64 _sv9=call_recv_get();call_recv_set(_br);i64 rsi=0;i64 rdi=1;p64 rbp=0;p64 rsp=arv+5;{{{{{pax=&ars[3];rax=*pax;i64 rbx=rax;p64 pbx=pax;{pax=&ars[4];rax=*pax;rax=any_to_cmp(rbx,rax);}}}rsp[0]=rax;}}}pbx=any_to_obj(rbx,1);rax=fun_to_get(pbx,x64)(rdi,rsp,pbx);call_recv_set(_sv9);}}}{{pax=&ars[5];*pax=rax;i64 rbx=rax;p64 pbx=pax;{{p64 rbp=new_to_get(0,8);blk_kind_set(rbp,KIND_FUN);fun_to_set(rbp,&fun1);len_to_set(rbp,1);env_to_set(rbp,art);rax=fun_to_any(rbp);}*pbx=rax;}}}{{pax=&ars[0];rax=*pax;i64 _br=rax;static i64 _bf10;i64 rbx;p64 pbx=0;if(_bf10)rbx=_bf10;else{rbx=_br;pbx=any_to_obj(rbx,1);rax=str_to_any(_s1);static i64 rsi;p64 slt;rax=any_to_key(rax,rbx,&slt,pbx,&rsi,rsi,0);pax=slt;_bf10=rax;rbx=rax;}{i64 _sv10=call_recv_get();call_recv_set(_br);i64 rsi=0;i64 rdi=2;p64 rbp=0;p64 rsp=arv+6;{{{{{pax=&ars[5];rax=*pax;i64 rbx=rax;p64 pbx=0;{i64 rsi=0;i64 rdi=1;p64 rbp=0;p64 rsp=arv+8;{{{{rax=any_to_dec(1,0);}rsp[0]=rax;}}}pbx=any_to_obj(rbx,1);rax=fun1_i(rdi,rsp,pbx);
#if !defined(__clang__) || defined(__TINYC__)
rax=ally_tail_finish(rax);
#endif
}}}rsp[0]=rax;}{{{pax=&ars[5];rax=*pax;i64 rbx=rax;p64 pbx=0;{i64 rsi=0;i64 rdi=1;p64 rbp=0;p64 rsp=arv+8;{{{{rax=any_to_dec(0,0);}rsp[0]=rax;}}}pbx=any_to_obj(rbx,1);rax=fun1_i(rdi,rsp,pbx);
#if !defined(__clang__) || defined(__TINYC__)
rax=ally_tail_finish(rax);
#endif
}}}rsp[1]=rax;}}}pbx=any_to_obj(rbx,1);rax=fun_to_get(pbx,x64)(rdi,rsp,pbx);call_recv_set(_sv10);}}}}}}while(0);ally_loop_drain();return 0;}