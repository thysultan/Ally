#include "runtime.h"
static i64 _re[1];
static i64 _rs[8388608];
static unsigned char _c0[]={99,111,110,115,111,108,101,0};static i64 _s0[4]={0,(i64)_c0,(i64)(sizeof(_c0)-1),(i64)&fun_of_str};
static unsigned char _c1[]={97,98,99,0};static i64 _s1[4]={0,(i64)_c1,(i64)(sizeof(_c1)-1),(i64)&fun_of_str};
static unsigned char _c2[]={0};static i64 _s2[4]={0,(i64)_c2,(i64)(sizeof(_c2)-1),(i64)&fun_of_str};
static unsigned char _c3[]={112,114,105,110,116,0};static i64 _s3[4]={0,(i64)_c3,(i64)(sizeof(_c3)-1),(i64)&fun_of_str};
static unsigned char _c4[]={120,121,0};static i64 _s4[4]={0,(i64)_c4,(i64)(sizeof(_c4)-1),(i64)&fun_of_str};
static unsigned char _c5[]={97,0};static i64 _s5[4]={0,(i64)_c5,(i64)(sizeof(_c5)-1),(i64)&fun_of_str};
static unsigned char _c6[]={115,111,117,114,99,101,0};static i64 _s6[4]={0,(i64)_c6,(i64)(sizeof(_c6)-1),(i64)&fun_of_str};
static unsigned char _c7[]={102,108,97,103,115,0};static i64 _s7[4]={0,(i64)_c7,(i64)(sizeof(_c7)-1),(i64)&fun_of_str};
static unsigned char _c8[]={109,97,114,107,0};static i64 _s8[4]={0,(i64)_c8,(i64)(sizeof(_c8)-1),(i64)&fun_of_str};
static unsigned char _c9[]={116,101,115,116,0};static i64 _s9[4]={0,(i64)_c9,(i64)(sizeof(_c9)-1),(i64)&fun_of_str};
static unsigned char _rc0[]={97,98,99,0};static unsigned char _rk0[]={0};static i64 _rb0[]={1,97,1,98,1,99,11,0};
static i64 _rm0[]={0,0,1,1,1,0,3,97,0,1,97,0,0,0,0,0,0,0,0,8589934592,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,1,3,0,0,0,1,2,65,77,0,-1,1,0,97,0,1,2,98,0,1,4,99,0,0};
static i64 _r0[10]={(i64)_rc0,(i64)(sizeof(_rc0)-1),(i64)_rk0,(i64)(sizeof(_rk0)-1),(i64)_rb0,7,0,0,0,(i64)_rm0};
static i64 _ri0;
static unsigned char _rc1[]={120,121,0};static unsigned char _rk1[]={0};static i64 _rb1[]={1,120,1,121,11,0};
static i64 _rm1[]={0,0,1,1,1,0,2,120,0,1,120,0,0,0,0,0,0,0,0,72057594037927936,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,1,2,0,0,0,0,1,65,73,0,-1,1,0,120,0,1,2,121,0,0};
static i64 _r1[10]={(i64)_rc1,(i64)(sizeof(_rc1)-1),(i64)_rk1,(i64)(sizeof(_rk1)-1),(i64)_rb1,5,0,0,0,(i64)_rm1};
static i64 _ri1;
static unsigned char _rc2[]={97,0};static unsigned char _rk2[]={0};static i64 _rb2[]={1,97,11,0};
static i64 _rm2[]={0,0,1,1,1,0,1,97,0,1,97,0,0,0,0,0,0,0,0,8589934592,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,1,1,0,0,0,0,0,65,69,0,-1,1,0,97,0,0};
static i64 _r2[10]={(i64)_rc2,(i64)(sizeof(_rc2)-1),(i64)_rk2,(i64)(sizeof(_rk2)-1),(i64)_rb2,3,0,0,0,(i64)_rm2};
static i64 _ri2;
static i64 _sr0_0;
static i64 _sr0_1;
static i64 _sr0_2;
static i64 _sr0_3;
static i64 _sr1_0;
static i64 _sr1_1;
static i64 _sr1_2;
static i64 _sr1_3;
static i64 _sr2_0;
static i64 _sr2_1;
static i64 fun0(i64,p64,p64);static i64 fun0_i(i64,p64,p64);static i64 fun1(i64,p64,p64);static i64 fun1_i(i64,p64,p64);static i64 fun0_i(i64 arc,p64 arv,p64 art){art=env_to_get(art,p64);i64 rax=0;p64 pax=0;i08 eax=0;do{{{{p64 agv=arv;{{{rax=0<arc?agv[0]:null;pax=&arv[0];*pax=rax;}}}}_ts1:;{{{{{_sr0_0=str_to_any(_s1);_sr0_1=str_to_any(_s2);_sr0_2=rex_test_value();_sr0_3=null;rax=null;}}{{{pax=&_sr0_3;rax=*pax;}i64 rbx=*pax;p64 pbx=pax;pax=&arv[0];rax=*pax;*pbx=rax;}}{{rax=_sr0_3;}return rax;}}}}}}}while(0);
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
static i64 fun1_i(i64 arc,p64 arv,p64 art){art=env_to_get(art,p64);i64 rax=0;p64 pax=0;i08 eax=0;do{{{{p64 agv=arv;{{{rax=0<arc?agv[0]:null;pax=&arv[0];*pax=rax;}}}}_ts2:;{{{{{pax=&arv[1];*pax=rax;i64 rbx=rax;p64 pbx=pax;{rax=rex_new(_r2,str_to_any(_s5),str_to_any(_s2),str_to_any(_s6),str_to_any(_s7),4);*pbx=rax;}}}{{{pax=&arv[1];rax=*pax;i64 rbx=rax;p64 pbx=pax;{rax=str_to_any(_s8);pbx=any_to_obj(rbx,1);static i64 rsi;p64 slt;rax=any_to_key(rax,rbx,&slt,pbx,&rsi,rsi,1);pax=slt;}}i64 rbx=rax;p64 pbx=pax;{pax=&arv[0];rax=*pax;*pbx=rax;}}}{{pax=&ars[0];rax=*pax;i64 _br=rax;static i64 _bf3;i64 rbx;p64 pbx=0;if(_bf3)rbx=_bf3;else{rbx=_br;pbx=any_to_obj(rbx,1);rax=str_to_any(_s3);static i64 rsi;p64 slt;rax=any_to_key(rax,rbx,&slt,pbx,&rsi,rsi,0);pax=slt;_bf3=rax;rbx=rax;}{i64 _sv3=call_recv_get();call_recv_set(_br);i64 rsi=0;i64 rdi=2;p64 rbp=0;p64 rsp=arv+2;{{{{{pax=&arv[1];rax=*pax;i64 rbx=rax;p64 pbx=pax;{rax=str_to_any(_s8);pbx=any_to_obj(rbx,1);static i64 rsi;p64 slt;rax=any_to_key(rax,rbx,&slt,pbx,&rsi,rsi,0);pax=slt;}}}rsp[0]=rax;}{{{pax=&arv[1];rax=*pax;i64 _br=rax;static i64 _bf4;static i64 _bp4=-1;i64 rbx;p64 pbx=0;if(call_kept(_br,_bf4,_bp4))rbx=_bf4;else{rbx=_br;pbx=any_to_obj(rbx,1);rax=str_to_any(_s9);static i64 rsi;p64 slt;rax=any_to_key(rax,rbx,&slt,pbx,&rsi,rsi,0);pax=slt;rbx=call_keep(rax,slt,_br,&_bf4,&_bp4);}{i64 _sv4=call_recv_get();call_recv_set(_br);i64 rsi=0;i64 rdi=1;p64 rbp=0;p64 rsp=arv+4;{{{{rax=str_to_any(_s5);}rsp[0]=rax;}}}pbx=any_to_obj(rbx,1);rax=fun_to_get(pbx,x64)(rdi,rsp,pbx);call_recv_set(_sv4);}}}rsp[1]=rax;}}}pbx=any_to_obj(rbx,1);rax=fun_to_get(pbx,x64)(rdi,rsp,pbx);call_recv_set(_sv3);}}}}}}}}}while(0);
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
int main(int argc, char** argv){i64 rax=0;p64 pax=0;i08 eax=0;_argc=argc;_argv=argv;art=(p64)_re;ars=(p64)_rs;ars_end=ars+sizeof(_rs)/sizeof(i64);are=(p64)_re;arv=ars+1029;do{{{{{i64 mod_v=mod_sys();p64 pbx=&mod_v;{p64 mod=any_to_obj(*pbx,1);rax=str_to_any(_s0);static i64 rsi;p64 slt;rax=any_to_key(rax,*pbx,&slt,mod,&rsi,rsi,0);pax=slt;pax=&ars[0];*pax=rax;}}}{{pax=&ars[1];*pax=rax;i64 rbx=rax;p64 pbx=pax;{{static i64 rbp[4];fun_to_set(rbp,&fun0);len_to_set(rbp,1);env_to_set(rbp,art);rax=fun_to_any(rbp);}*pbx=rax;}}}{{pax=&ars[0];rax=*pax;i64 _br=rax;static i64 _bf0;i64 rbx;p64 pbx=0;if(_bf0)rbx=_bf0;else{rbx=_br;pbx=any_to_obj(rbx,1);rax=str_to_any(_s3);static i64 rsi;p64 slt;rax=any_to_key(rax,rbx,&slt,pbx,&rsi,rsi,0);pax=slt;_bf0=rax;rbx=rax;}{i64 _sv0=call_recv_get();call_recv_set(_br);i64 rsi=0;i64 rdi=2;p64 rbp=0;p64 rsp=arv+2;{{{{{pax=&ars[1];rax=*pax;i64 rbx=rax;p64 pbx=0;{i64 rsi=0;i64 rdi=1;p64 rbp=0;p64 rsp=arv+4;{{{{rax=any_to_dec(3,0);}rsp[0]=rax;}}}pbx=any_to_obj(rbx,1);rax=fun0_i(rdi,rsp,pbx);
#if !defined(__clang__) || defined(__TINYC__)
rax=ally_tail_finish(rax);
#endif
}}}rsp[0]=rax;}{{{pax=&ars[1];rax=*pax;i64 rbx=rax;p64 pbx=0;{i64 rsi=0;i64 rdi=1;p64 rbp=0;p64 rsp=arv+4;{{{{rax=any_to_dec(4,0);}rsp[0]=rax;}}}pbx=any_to_obj(rbx,1);rax=fun0_i(rdi,rsp,pbx);
#if !defined(__clang__) || defined(__TINYC__)
rax=ally_tail_finish(rax);
#endif
}}}rsp[1]=rax;}}}pbx=any_to_obj(rbx,1);rax=fun_to_get(pbx,x64)(rdi,rsp,pbx);call_recv_set(_sv0);}}}{{_sr1_0=str_to_any(_s4);_sr1_1=str_to_any(_s2);_sr1_2=rex_test_value();_sr1_3=null;rax=null;}}{{{pax=&_sr1_3;rax=*pax;}i64 rbx=*pax;p64 pbx=pax;rax=any_to_dec(9,0);*pbx=rax;}}{{pax=&ars[0];rax=*pax;i64 _br=rax;static i64 _bf1;i64 rbx;p64 pbx=0;if(_bf1)rbx=_bf1;else{rbx=_br;pbx=any_to_obj(rbx,1);rax=str_to_any(_s3);static i64 rsi;p64 slt;rax=any_to_key(rax,rbx,&slt,pbx,&rsi,rsi,0);pax=slt;_bf1=rax;rbx=rax;}{i64 _sv1=call_recv_get();call_recv_set(_br);i64 rsi=0;i64 rdi=3;p64 rbp=0;p64 rsp=arv+3;{{{{{rax=_sr1_3;}}rsp[0]=rax;}{{{rax=_sr1_0;}}rsp[1]=rax;}{{{rax=_sr1_1;}}rsp[2]=rax;}}}pbx=any_to_obj(rbx,1);rax=fun_to_get(pbx,x64)(rdi,rsp,pbx);call_recv_set(_sv1);}}}{{rax=any_to_dec(1,0);_sr2_0=rax;_sr2_1=null;rax=null;}}{{{pax=&_sr2_1;rax=*pax;}i64 rbx=*pax;p64 pbx=pax;rax=any_to_dec(2,0);*pbx=rax;}}{{pax=&ars[0];rax=*pax;i64 _br=rax;static i64 _bf2;i64 rbx;p64 pbx=0;if(_bf2)rbx=_bf2;else{rbx=_br;pbx=any_to_obj(rbx,1);rax=str_to_any(_s3);static i64 rsi;p64 slt;rax=any_to_key(rax,rbx,&slt,pbx,&rsi,rsi,0);pax=slt;_bf2=rax;rbx=rax;}{i64 _sv2=call_recv_get();call_recv_set(_br);i64 rsi=0;i64 rdi=2;p64 rbp=0;p64 rsp=arv+4;{{{{{rax=_sr2_0;}}rsp[0]=rax;}{{{rax=_sr2_1;}}rsp[1]=rax;}}}pbx=any_to_obj(rbx,1);rax=fun_to_get(pbx,x64)(rdi,rsp,pbx);call_recv_set(_sv2);}}}{{pax=&ars[4];*pax=rax;i64 rbx=rax;p64 pbx=pax;{{static i64 rbp[4];fun_to_set(rbp,&fun1);len_to_set(rbp,1);env_to_set(rbp,art);rax=fun_to_any(rbp);}*pbx=rax;}}}{{pax=&ars[4];rax=*pax;i64 rbx=rax;p64 pbx=0;{i64 rsi=0;i64 rdi=1;p64 rbp=0;p64 rsp=arv+5;{{{{rax=any_to_dec(5,0);}rsp[0]=rax;}}}pbx=any_to_obj(rbx,1);rax=fun1_i(rdi,rsp,pbx);
#if !defined(__clang__) || defined(__TINYC__)
rax=ally_tail_finish(rax);
#endif
}}}}}}while(0);ally_loop_drain();return 0;}