#include "runtime.h"
static i64 _re[1];
static i64 _rs[8388608];
static unsigned char _c0[]={99,111,110,115,111,108,101,0};static i64 _s0[4]={0,(i64)_c0,(i64)(sizeof(_c0)-1),(i64)&fun_of_str};
static unsigned char _c1[]={97,108,112,104,97,44,98,101,116,97,44,103,97,109,109,97,44,100,101,108,116,97,44,101,112,115,105,108,111,110,0};static i64 _s1[4]={0,(i64)_c1,(i64)(sizeof(_c1)-1),(i64)&fun_of_str};
static unsigned char _c2[]={116,104,101,32,113,117,105,99,107,32,98,114,111,119,110,32,102,111,120,32,106,117,109,112,115,32,111,118,101,114,32,116,104,101,32,108,97,122,121,32,100,111,103,0};static i64 _s2[4]={0,(i64)_c2,(i64)(sizeof(_c2)-1),(i64)&fun_of_str};
static unsigned char _c3[]={110,97,109,101,0};static i64 _s3[4]={0,(i64)_c3,(i64)(sizeof(_c3)-1),(i64)&fun_of_str};
static unsigned char _c4[]={98,111,100,121,0};static i64 _s4[4]={0,(i64)_c4,(i64)(sizeof(_c4)-1),(i64)&fun_of_str};
static unsigned char _c5[]={114,101,115,117,108,116,0};static i64 _s5[4]={0,(i64)_c5,(i64)(sizeof(_c5)-1),(i64)&fun_of_str};
static unsigned char _c6[]={98,101,115,116,0};static i64 _s6[4]={0,(i64)_c6,(i64)(sizeof(_c6)-1),(i64)&fun_of_str};
static unsigned char _c7[]={110,111,119,0};static i64 _s7[4]={0,(i64)_c7,(i64)(sizeof(_c7)-1),(i64)&fun_of_str};
static unsigned char _c8[]={112,114,105,110,116,0};static i64 _s8[4]={0,(i64)_c8,(i64)(sizeof(_c8)-1),(i64)&fun_of_str};
static unsigned char _c9[]={109,115,0};static i64 _s9[4]={0,(i64)_c9,(i64)(sizeof(_c9)-1),(i64)&fun_of_str};
static unsigned char _c10[]={114,101,120,95,115,111,117,114,99,101,0};static i64 _s10[4]={0,(i64)_c10,(i64)(sizeof(_c10)-1),(i64)&fun_of_str};
static unsigned char _c11[]={40,91,97,45,122,93,43,41,44,40,91,97,45,122,93,43,41,0};static i64 _s11[4]={0,(i64)_c11,(i64)(sizeof(_c11)-1),(i64)&fun_of_str};
static unsigned char _c12[]={0};static i64 _s12[4]={0,(i64)_c12,(i64)(sizeof(_c12)-1),(i64)&fun_of_str};
static unsigned char _c13[]={114,101,120,95,116,101,115,116,0};static i64 _s13[4]={0,(i64)_c13,(i64)(sizeof(_c13)-1),(i64)&fun_of_str};
static unsigned char _c14[]={102,111,120,0};static i64 _s14[4]={0,(i64)_c14,(i64)(sizeof(_c14)-1),(i64)&fun_of_str};
static unsigned char _c15[]={115,111,117,114,99,101,0};static i64 _s15[4]={0,(i64)_c15,(i64)(sizeof(_c15)-1),(i64)&fun_of_str};
static unsigned char _c16[]={102,108,97,103,115,0};static i64 _s16[4]={0,(i64)_c16,(i64)(sizeof(_c16)-1),(i64)&fun_of_str};
static unsigned char _c17[]={116,101,115,116,0};static i64 _s17[4]={0,(i64)_c17,(i64)(sizeof(_c17)-1),(i64)&fun_of_str};
static unsigned char _c18[]={114,101,120,95,115,112,108,105,116,0};static i64 _s18[4]={0,(i64)_c18,(i64)(sizeof(_c18)-1),(i64)&fun_of_str};
static unsigned char _c19[]={44,0};static i64 _s19[4]={0,(i64)_c19,(i64)(sizeof(_c19)-1),(i64)&fun_of_str};
static unsigned char _c20[]={114,101,120,95,115,101,97,114,99,104,0};static i64 _s20[4]={0,(i64)_c20,(i64)(sizeof(_c20)-1),(i64)&fun_of_str};
static unsigned char _c21[]={111,98,106,95,99,111,110,115,116,0};static i64 _s21[4]={0,(i64)_c21,(i64)(sizeof(_c21)-1),(i64)&fun_of_str};
static unsigned char _c22[]={111,98,106,95,114,117,110,116,105,109,101,0};static i64 _s22[4]={0,(i64)_c22,(i64)(sizeof(_c22)-1),(i64)&fun_of_str};
static unsigned char _c23[]={114,101,120,95,119,114,105,116,101,0};static i64 _s23[4]={0,(i64)_c23,(i64)(sizeof(_c23)-1),(i64)&fun_of_str};
static unsigned char _c24[]={97,98,99,0};static i64 _s24[4]={0,(i64)_c24,(i64)(sizeof(_c24)-1),(i64)&fun_of_str};
static unsigned char _c25[]={111,98,106,95,119,114,105,116,101,0};static i64 _s25[4]={0,(i64)_c25,(i64)(sizeof(_c25)-1),(i64)&fun_of_str};
static unsigned char _c26[]={114,101,116,0};static i64 _s26[4]={0,(i64)_c26,(i64)(sizeof(_c26)-1),(i64)&fun_of_str};
static unsigned char _c27[]={114,101,120,95,114,101,116,117,114,110,0};static i64 _s27[4]={0,(i64)_c27,(i64)(sizeof(_c27)-1),(i64)&fun_of_str};
static unsigned char _c28[]={120,0};static i64 _s28[4]={0,(i64)_c28,(i64)(sizeof(_c28)-1),(i64)&fun_of_str};
static unsigned char _c29[]={121,0};static i64 _s29[4]={0,(i64)_c29,(i64)(sizeof(_c29)-1),(i64)&fun_of_str};
static unsigned char _c30[]={111,98,106,95,114,101,116,117,114,110,0};static i64 _s30[4]={0,(i64)_c30,(i64)(sizeof(_c30)-1),(i64)&fun_of_str};
static unsigned char _rc0[]={40,91,97,45,122,93,43,41,44,40,91,97,45,122,93,43,41,0};static unsigned char _rk0[]={0};static i64 _rb0[]={8,2,3,8,0,1,97,122,0,576460743713488896,17,0,20,15,27,3,8,0,1,97,122,0,576460743713488896,18,0,12,27,8,3,1,44,8,4,3,8,0,1,97,122,0,576460743713488896,17,1,20,46,58,3,8,0,1,97,122,0,576460743713488896,18,1,43,58,8,5,11,0};
static i64 _rm0[]={0,0,0,0,3,0,1,97,122,9,97,98,99,100,101,102,103,104,0,576460743713488896,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,1,9,1,15,44,0,0,65,101,0,-1,7,0,2,0,2,2,97,122,5,15,97,122,7,27,3,0,1,29,44,0,7,31,4,0,2,33,97,122,5,46,97,122,7,58,5,0,0};
static i64 _r0[10]={(i64)_rc0,(i64)(sizeof(_rc0)-1),(i64)_rk0,(i64)(sizeof(_rk0)-1),(i64)_rb0,61,2,0,2,(i64)_rm0};
static i64 _ri0;
static unsigned char _rc1[]={102,111,120,0};static unsigned char _rk1[]={0};static i64 _rb1[]={1,102,1,111,1,120,11,0};
static i64 _rm1[]={0,0,1,1,1,0,3,102,0,1,102,0,0,0,0,0,0,0,0,274877906944,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,1,3,0,0,0,2,0,65,77,0,-1,1,0,102,0,1,2,111,0,1,4,120,0,0};
static i64 _r1[10]={(i64)_rc1,(i64)(sizeof(_rc1)-1),(i64)_rk1,(i64)(sizeof(_rk1)-1),(i64)_rb1,7,0,0,0,(i64)_rm1};
static i64 _ri1;
static unsigned char _rc2[]={44,0};static unsigned char _rk2[]={0};static i64 _rb2[]={1,44,11,0};
static i64 _rm2[]={0,0,1,1,1,0,1,44,0,1,44,0,0,0,0,0,0,0,17592186044416,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,1,1,0,0,0,0,0,65,69,0,-1,1,0,44,0,0};
static i64 _r2[10]={(i64)_rc2,(i64)(sizeof(_rc2)-1),(i64)_rk2,(i64)(sizeof(_rk2)-1),(i64)_rb2,3,0,0,0,(i64)_rm2};
static i64 _ri2;
static unsigned char _rc3[]={97,98,99,0};static unsigned char _rk3[]={0};static i64 _rb3[]={1,97,1,98,1,99,11,0};
static i64 _rm3[]={0,0,1,1,1,0,3,97,0,1,97,0,0,0,0,0,0,0,0,8589934592,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,1,3,0,0,0,1,2,65,77,0,-1,1,0,97,0,1,2,98,0,1,4,99,0,0};
static i64 _r3[10]={(i64)_rc3,(i64)(sizeof(_rc3)-1),(i64)_rk3,(i64)(sizeof(_rk3)-1),(i64)_rb3,7,0,0,0,(i64)_rm3};
static i64 _ri3;
static unsigned char _rc4[]={114,101,116,0};static unsigned char _rk4[]={0};static i64 _rb4[]={1,114,1,101,1,116,11,0};
static i64 _rm4[]={0,0,1,1,1,0,3,114,0,1,114,0,0,0,0,0,0,0,0,1125899906842624,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,1,3,0,0,0,0,2,65,77,0,-1,1,0,114,0,1,2,101,0,1,4,116,0,0};
static i64 _r4[10]={(i64)_rc4,(i64)(sizeof(_rc4)-1),(i64)_rk4,(i64)(sizeof(_rk4)-1),(i64)_rb4,7,0,0,0,(i64)_rm4};
static i64 _ri4;
static i64 _st1[16] __attribute__((section("__DATA,__allyst"), aligned(16)));
static i64 _st2[16] __attribute__((section("__DATA,__allyst"), aligned(16)));
static i64 _st3[16] __attribute__((section("__DATA,__allyst"), aligned(16)));
static i64 _sr0_0;
static i64 _sr0_1;
static i64 _sr0_2;
static i64 _sr1_0;
static i64 _sr1_1;
static i64 _sr1_2;
static i64 _sr2_0;
static i64 _sr2_1;
static i64 _sr3_0;
static i64 _sr3_1;
static i64 _sr3_2;
static i64 _sr3_3;
static i64 _sr4_0;
static i64 _sr4_1;
static i64 fun0(i64,p64,p64);static i64 fun0_i(i64,p64,p64);static i64 fun1(i64,p64,p64);static i64 fun1_i(i64,p64,p64);static i64 fun2(i64,p64,p64);static i64 fun2_i(i64,p64,p64);static i64 fun3(i64,p64,p64);static i64 fun3_i(i64,p64,p64);static i64 fun4(i64,p64,p64);static i64 fun4_i(i64,p64,p64);static i64 fun5(i64,p64,p64);static i64 fun5_i(i64,p64,p64);static i64 fun6(i64,p64,p64);static i64 fun6_i(i64,p64,p64);static i64 fun7(i64,p64,p64);static i64 fun7_i(i64,p64,p64);static i64 fun8(i64,p64,p64);static i64 fun8_i(i64,p64,p64);static i64 fun9(i64,p64,p64);static i64 fun9_i(i64,p64,p64);static i64 fun10(i64,p64,p64);static i64 fun10_i(i64,p64,p64);static i64 fun11(i64,p64,p64);static i64 fun11_i(i64,p64,p64);static i64 fun12(i64,p64,p64);static i64 fun12_i(i64,p64,p64);static i64 fun11_r(i64,p64,p64);static i64 fun11_ri(i64,p64,p64);static i64 _ls0;static i64 fun0_i(i64 arc,p64 arv,p64 art){art=env_to_get(art,p64);i64 rax=0;p64 pax=0;i08 eax=0;do{i64 rsi=0;i64 rdi=4;i64 f1[14]={0};p64 rbp=f1;p64 rsp=rbp+6;{{{p64 agv=arv;{{{rax=0<arc?agv[0]:null;pax=&f1[6];*pax=rax;rax=str_to_any(_s3);pax[4]=rax;}{rax=1<arc?agv[1]:null;pax=&f1[7];*pax=rax;rax=str_to_any(_s4);pax[4]=rax;}}}}{{{{{pax=&f1[8];*pax=rax;rax=str_to_any(_s5);pax[4]=rax;i64 rbx=rax;p64 pbx=pax;{rax=null;*pbx=rax;}}}{i64 rsi=0;i64 rdi=4;i64 f2[10]={0};p64 rbp=f2;p64 rsp=rbp+6;{{{{i64 rsi=0;i64 rdi=0;p64 rbp=0;{i64 _iv=(0LL);pax=&f2[9];*pax=_iv;}while(1){{i64 _il=({pax=&f2[9];*pax;});i64 _ir=(3LL);rax=var_to_any(_il<_ir);}i64 zfg=any_to_bit(rax,i64);if(!zfg)break;{{{{{pax=&f1[8];rax=*pax;i64 rbx=rax;p64 pbx=pax;{{pax=&f1[7];rax=*pax;i64 rbx=rax;p64 pbx=pax;{i64 rsi=0;i64 rdi=0;p64 rbp=0;p64 rsp=arv+4;{{}}pbx=any_to_obj(rbx,1);rax=fun_to_get(pbx,x64)(rdi,rsp,pbx);}}*pbx=rax;}}}}}}{i64 _iv=1LL;pax=&f2[9];_iv=(i64)((u64)(*pax)+(u64)(_iv));*pax=_iv;}}}}}}}{{pax=&f1[9];*pax=rax;rax=str_to_any(_s6);pax[4]=rax;i64 rbx=rax;p64 pbx=pax;{rax=any_to_dec(0,0);*pbx=rax;}}}{i64 rsi=0;i64 rdi=5;i64 f3[11]={0};p64 rbp=f3;p64 rsp=rbp+6;{{{{i64 rsi=0;i64 rdi=0;p64 rbp=0;{i64 _iv=(0LL);pax=&f3[10];*pax=_iv;}while(1){{i64 _il=({pax=&f3[10];*pax;});i64 _ir=(3LL);rax=var_to_any(_il<_ir);}i64 zfg=any_to_bit(rax,i64);if(!zfg)break;{i64 rsi=0;i64 rdi=7;i64 f4[13]={0};p64 rbp=f4;p64 rsp=rbp+6;{{{{pax=&f4[11];*pax=rax;i64 rbx=rax;p64 pbx=pax;{{pax=&ars[1];rax=*pax;i64 _br=rax;static i64 _bf0;i64 rbx;p64 pbx=0;if(_bf0)rbx=_bf0;else{rbx=_br;pbx=any_to_obj(rbx,1);rax=str_to_any(_s7);static i64 rsi;p64 slt;rax=any_to_key(rax,rbx,&slt,pbx,&rsi,rsi,0);pax=slt;_bf0=rax;rbx=rax;}{i64 _sv0=call_recv_get();call_recv_set(_br);i64 rsi=0;i64 rdi=0;p64 rbp=0;p64 rsp=arv+6;{{}}pbx=any_to_obj(rbx,1);rax=fun_to_get(pbx,x64)(rdi,rsp,pbx);call_recv_set(_sv0);}}*pbx=rax;}}}{{pax=&f1[8];rax=*pax;i64 rbx=rax;p64 pbx=pax;{{pax=&f1[7];rax=*pax;i64 rbx=rax;p64 pbx=pax;{i64 rsi=0;i64 rdi=0;p64 rbp=0;p64 rsp=arv+6;{{}}pbx=any_to_obj(rbx,1);rax=fun_to_get(pbx,x64)(rdi,rsp,pbx);}}*pbx=rax;}}}{{pax=&f4[12];*pax=rax;i64 rbx=rax;p64 pbx=pax;{{{pax=&ars[1];rax=*pax;i64 _br=rax;static i64 _bf2;i64 rbx;p64 pbx=0;if(_bf2)rbx=_bf2;else{rbx=_br;pbx=any_to_obj(rbx,1);rax=str_to_any(_s7);static i64 rsi;p64 slt;rax=any_to_key(rax,rbx,&slt,pbx,&rsi,rsi,0);pax=slt;_bf2=rax;rbx=rax;}{i64 _sv2=call_recv_get();call_recv_set(_br);i64 rsi=0;i64 rdi=0;p64 rbp=0;p64 rsp=arv+7;{{}}pbx=any_to_obj(rbx,1);rax=fun_to_get(pbx,x64)(rdi,rsp,pbx);call_recv_set(_sv2);}}i64 rbx=rax;p64 pbx=pax;{pax=&f4[11];rax=*pax;rax=any_to_sub(rbx,rax);}}*pbx=rax;}}}{i64 rsi=0;i64 rdi=7;i64 f5[13]={0};p64 rbp=f5;p64 rsp=rbp+6;{{{{{i64 _il=({pax=&f3[10];*pax;});i64 _ir=(0LL);rax=var_to_any(_il==_ir);}i64 rbx=rax;p64 pbx=pax;{if(!any_to_bit(rax,i64)){pax=&f4[12];rax=*pax;i64 rbx=rax;p64 pbx=pax;{pax=&f1[9];rax=*pax;rax=any_to_ltn(rbx,rax);}}}}i64 zfg=any_to_bit(rax,i64);if(zfg){{{{{pax=&f1[9];rax=*pax;i64 rbx=rax;p64 pbx=pax;{pax=&f4[12];rax=*pax;*pbx=rax;}}}}}}}}}}}}}{i64 _iv=1LL;pax=&f3[10];_iv=(i64)((u64)(*pax)+(u64)(_iv));*pax=_iv;}}}}}}}{{pax=&ars[0];rax=*pax;i64 _br=rax;static i64 _bf3;i64 rbx;p64 pbx=0;if(_bf3)rbx=_bf3;else{rbx=_br;pbx=any_to_obj(rbx,1);rax=str_to_any(_s8);static i64 rsi;p64 slt;rax=any_to_key(rax,rbx,&slt,pbx,&rsi,rsi,0);pax=slt;_bf3=rax;rbx=rax;}{i64 _sv3=call_recv_get();call_recv_set(_br);i64 rsi=0;i64 rdi=4;p64 rbp=0;p64 rsp=arv+4;{{{{pax=&f1[6];rax=*pax;}rsp[0]=rax;}{{pax=&f1[9];rax=*pax;}rsp[1]=rax;}{{rax=str_to_any(_s9);}rsp[2]=rax;}{{pax=&f1[8];rax=*pax;}rsp[3]=rax;}}}pbx=any_to_obj(rbx,1);rax=fun_to_get(pbx,x64)(rdi,rsp,pbx);call_recv_set(_sv3);}}}}}}}rbp[4]=64;mem_to_set(rbp,rbp+6);len_to_set(rbp,4);env_to_set(rbp,art);rbp=frame_to_heap(rbp);rax=sub_to_any(rbp);}fun_to_set(rbp,&fun0);}while(0);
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
static i64 fun1_i(i64 arc,p64 arv,p64 art){art=env_to_get(art,p64);i64 rax=0;p64 pax=0;i08 eax=0;do{i64 rsi=0;i64 rdi=1;i64 f6[7]={0};p64 rbp=f6;p64 rsp=rbp+6;{{{p64 agv=arv;{{}}}_ts1:;{{{{{i64 _iv=(0LL);pax=&f6[6];*pax=_iv;}}{i64 rsi=0;i64 rdi=2;i64 f7[8]={0};p64 rbp=f7;p64 rsp=rbp+6;{{{{i64 _lv0_0=f7[7];i64 _lv0_1=f6[6];_lv0_0=(0LL);{while(((_lv0_0)<((2000000LL)))){_sr0_0=str_to_any(_s11);_sr0_1=str_to_any(_s12);_sr0_2=rex_test_value();_lv0_1=(i64)((u64)(_lv0_1)+(u64)(any_to_int(any_to_len(0,_sr0_0))));_lv0_0=(i64)((u64)(_lv0_0)+(u64)(1LL));}}_ld0:;f7[7]=_lv0_0;f6[6]=_lv0_1;}}}}}{pax=&f6[6];rax=int_to_any(*pax);return rax;}}}}}}}while(0);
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
static i64 fun2_i(i64 arc,p64 arv,p64 art){art=env_to_get(art,p64);i64 rax=0;p64 pax=0;i08 eax=0;do{i64 rsi=0;i64 rdi=1;i64 f8[7]={0};p64 rbp=f8;p64 rsp=rbp+6;{{{p64 agv=arv;{{}}}_ts2:;{{{{{i64 _iv=(0LL);pax=&f8[6];*pax=_iv;}}{i64 rsi=0;i64 rdi=2;i64 f9[8]={0};p64 rbp=f9;p64 rsp=rbp+6;{{{{i64 rsi=0;i64 rdi=0;p64 rbp=0;{i64 _iv=(0LL);pax=&f9[7];*pax=_iv;}while(1){{i64 _il=({pax=&f9[7];*pax;});i64 _ir=(2000000LL);rax=var_to_any(_il<_ir);}i64 zfg=any_to_bit(rax,i64);if(!zfg)break;{i64 rsi=0;i64 rdi=2;i64 f10[8]={0};p64 rbp=f10;p64 rsp=rbp+6;{{{i64 rsi=0;i64 rdi=2;i64 f11[8]={0};p64 rbp=f11;p64 rsp=rbp+6;{{{{rax=sub_to_any(_st1+2);i64 _br=rax;static i64 _bf4;static i64 _bp4=-1;i64 rbx;p64 pbx=0;if(call_kept(_br,_bf4,_bp4))rbx=_bf4;else{rbx=_br;pbx=any_to_obj(rbx,1);rax=str_to_any(_s17);static i64 rsi;p64 slt;rax=any_to_key(rax,rbx,&slt,pbx,&rsi,rsi,0);pax=slt;rbx=call_keep(rax,slt,_br,&_bf4,&_bp4);}{i64 _sv4=call_recv_get();call_recv_set(_br);i64 rsi=0;i64 rdi=1;p64 rbp=0;p64 rsp=arv+2;{{{{pax=&ars[3];rax=*pax;}rsp[0]=rax;}}}pbx=any_to_obj(rbx,1);rax=fun_to_get(pbx,x64)(rdi,rsp,pbx);call_recv_set(_sv4);}}i64 zfg=any_to_bit(rax,i64);if(zfg){{{{{i64 _iv=(1LL);pax=&f8[6];_iv=(i64)((u64)(*pax)+(u64)(_iv));*pax=_iv;rax=int_to_any(_iv);}}}}}}}}}}}}{i64 _iv=1LL;pax=&f9[7];_iv=(i64)((u64)(*pax)+(u64)(_iv));*pax=_iv;}}}}}}}{pax=&f8[6];rax=int_to_any(*pax);return rax;}}}}}}}while(0);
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
static i64 fun3_i(i64 arc,p64 arv,p64 art){art=env_to_get(art,p64);i64 rax=0;p64 pax=0;i08 eax=0;do{i64 rsi=0;i64 rdi=1;i64 f12[7]={0};p64 rbp=f12;p64 rsp=rbp+6;{{{p64 agv=arv;{{}}}_ts3:;{{{{{i64 _iv=(0LL);pax=&f12[6];*pax=_iv;}}{i64 rsi=0;i64 rdi=2;i64 f13[8]={0};p64 rbp=f13;p64 rsp=rbp+6;{{{{i64 rsi=0;i64 rdi=0;p64 rbp=0;{i64 _iv=(0LL);pax=&f13[7];*pax=_iv;}while(1){{i64 _il=({pax=&f13[7];*pax;});i64 _ir=(400000LL);rax=var_to_any(_il<_ir);}i64 zfg=any_to_bit(rax,i64);if(!zfg)break;{{{{{i64 _iv=({{i64 rbx=rax;p64 pbx=pax;{{{i64 rsi=0;i64 rdi=2;p64 rbp=0;p64 rsp=arv+2;{{{{pax=&ars[2];rax=*pax;}rsp[0]=rax;}{{rax=sub_to_any(_st2+2);}rsp[1]=rax;}}}rax=typ_str_split(rdi,rsp);}}rax=any_to_len(rbx,rax);}}any_to_int(rax);});pax=&f12[6];_iv=(i64)((u64)(*pax)+(u64)(_iv));*pax=_iv;}}}}}{i64 _iv=1LL;pax=&f13[7];_iv=(i64)((u64)(*pax)+(u64)(_iv));*pax=_iv;}}}}}}}{pax=&f12[6];rax=int_to_any(*pax);return rax;}}}}}}}while(0);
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
static i64 fun4_i(i64 arc,p64 arv,p64 art){art=env_to_get(art,p64);i64 rax=0;p64 pax=0;i08 eax=0;do{i64 rsi=0;i64 rdi=1;i64 f14[7]={0};p64 rbp=f14;p64 rsp=rbp+6;{{{p64 agv=arv;{{}}}_ts4:;{{{{{i64 _iv=(0LL);pax=&f14[6];*pax=_iv;}}{i64 rsi=0;i64 rdi=2;i64 f15[8]={0};p64 rbp=f15;p64 rsp=rbp+6;{{{{i64 rsi=0;i64 rdi=0;p64 rbp=0;{i64 _iv=(0LL);pax=&f15[7];*pax=_iv;}while(1){{i64 _il=({pax=&f15[7];*pax;});i64 _ir=(400000LL);rax=var_to_any(_il<_ir);}i64 zfg=any_to_bit(rax,i64);if(!zfg)break;{{{{{i64 _iv=({{{i64 rsi=0;i64 rdi=2;p64 rbp=0;p64 rsp=arv+2;{{{{pax=&ars[3];rax=*pax;}rsp[0]=rax;}{{rax=sub_to_any(_st3+2);}rsp[1]=rax;}}}rax=typ_str_search(rdi,rsp);}}any_to_int(rax);});pax=&f14[6];_iv=(i64)((u64)(*pax)+(u64)(_iv));*pax=_iv;}}}}}{i64 _iv=1LL;pax=&f15[7];_iv=(i64)((u64)(*pax)+(u64)(_iv));*pax=_iv;}}}}}}}{pax=&f14[6];rax=int_to_any(*pax);return rax;}}}}}}}while(0);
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
static i64 fun5_i(i64 arc,p64 arv,p64 art){art=env_to_get(art,p64);i64 rax=0;p64 pax=0;i08 eax=0;do{i64 rsi=0;i64 rdi=1;i64 f16[7]={0};p64 rbp=f16;p64 rsp=rbp+6;{{{p64 agv=arv;{{}}}{{{{{i64 _iv=(0LL);pax=&f16[6];*pax=_iv;}}{i64 rsi=0;i64 rdi=2;i64 f17[8]={0};p64 rbp=f17;p64 rsp=rbp+6;{{{{i64 _lv1_0=f17[7];i64 _lv1_1=f16[6];_lv1_0=(0LL);{while(((_lv1_0)<((2000000LL)))){_sr1_0=any_to_dec(1,0);_sr1_1=any_to_dec(2,0);_sr1_2=any_to_dec(3,0);_lv1_1=(i64)((u64)(_lv1_1)+(u64)(any_to_int(any_to_add(any_to_add(_sr1_0,_sr1_1),_sr1_2))));_lv1_0=(i64)((u64)(_lv1_0)+(u64)(1LL));}}_ld1:;f17[7]=_lv1_0;f16[6]=_lv1_1;}}}}}{pax=&f16[6];rax=int_to_any(*pax);return rax;}}}}}}}while(0);
#if defined(__clang__) && !defined(__TINYC__)
return rax;
#else
return ally_tail_finish(rax);
#endif
}static i64 fun5_i(i64,p64,p64);
static i64 fun5(i64 arc,p64 arv,p64 art){if(ally_tail_body()){
#if defined(__clang__) && !defined(__TINYC__)
ally_musttail return fun5_i(arc,arv,art);
#else
return fun5_i(arc,arv,art);
#endif
}return ally_enter(fun5_i,arc,arv,art);}
static i64 fun6_i(i64 arc,p64 arv,p64 art){art=env_to_get(art,p64);i64 rax=0;p64 pax=0;i08 eax=0;do{i64 rsi=0;i64 rdi=1;i64 f18[7]={0};p64 rbp=f18;p64 rsp=rbp+6;{{{p64 agv=arv;{{}}}{{{{{i64 _iv=(0LL);pax=&f18[6];*pax=_iv;}}{i64 rsi=0;i64 rdi=2;i64 f19[8]={0};p64 rbp=f19;p64 rsp=rbp+6;{{{{i64 _lv2_0=f19[7];i64 _lv2_1=f18[6];_lv2_0=(0LL);{while(((_lv2_0)<((2000000LL)))){_sr2_0=int_to_any(_lv2_0);_sr2_1=int_to_any((i64)((u64)(_lv2_0)+(u64)((1LL))));_lv2_1=(i64)((u64)(_lv2_1)+(u64)(any_to_int(any_to_add(_sr2_0,_sr2_1))));_lv2_0=(i64)((u64)(_lv2_0)+(u64)(1LL));}}_ld2:;f19[7]=_lv2_0;f18[6]=_lv2_1;}}}}}{pax=&f18[6];rax=int_to_any(*pax);return rax;}}}}}}}while(0);
#if defined(__clang__) && !defined(__TINYC__)
return rax;
#else
return ally_tail_finish(rax);
#endif
}static i64 fun6_i(i64,p64,p64);
static i64 fun6(i64 arc,p64 arv,p64 art){if(ally_tail_body()){
#if defined(__clang__) && !defined(__TINYC__)
ally_musttail return fun6_i(arc,arv,art);
#else
return fun6_i(arc,arv,art);
#endif
}return ally_enter(fun6_i,arc,arv,art);}
static i64 fun7_i(i64 arc,p64 arv,p64 art){art=env_to_get(art,p64);i64 rax=0;p64 pax=0;i08 eax=0;do{i64 rsi=0;i64 rdi=1;i64 f21[7]={0};p64 rbp=f21;p64 rsp=rbp+6;{{{p64 agv=arv;{{}}}_ts5:;{{{{{i64 _iv=(0LL);pax=&f21[6];*pax=_iv;}}{i64 rsi=0;i64 rdi=2;i64 f22[8]={0};p64 rbp=f22;p64 rsp=rbp+6;{{{{i64 _lv3_0=f22[7];i64 _lv3_1=f21[6];_lv3_0=(0LL);{while(((_lv3_0)<((400000LL)))){_sr3_0=str_to_any(_s24);_sr3_1=str_to_any(_s12);_sr3_2=rex_test_value();_sr3_3=null;_sr3_3=int_to_any(_lv3_0);_lv3_1=(i64)((u64)(_lv3_1)+(u64)(any_to_int(_sr3_3)));_lv3_0=(i64)((u64)(_lv3_0)+(u64)(1LL));}}_ld3:;f22[7]=_lv3_0;f21[6]=_lv3_1;}}}}}{pax=&f21[6];rax=int_to_any(*pax);return rax;}}}}}}}while(0);
#if defined(__clang__) && !defined(__TINYC__)
return rax;
#else
return ally_tail_finish(rax);
#endif
}static i64 fun7_i(i64,p64,p64);
static i64 fun7(i64 arc,p64 arv,p64 art){if(ally_tail_body()){
#if defined(__clang__) && !defined(__TINYC__)
ally_musttail return fun7_i(arc,arv,art);
#else
return fun7_i(arc,arv,art);
#endif
}return ally_enter(fun7_i,arc,arv,art);}
static i64 fun8_i(i64 arc,p64 arv,p64 art){art=env_to_get(art,p64);i64 rax=0;p64 pax=0;i08 eax=0;do{i64 rsi=0;i64 rdi=1;i64 f23[7]={0};p64 rbp=f23;p64 rsp=rbp+6;{{{p64 agv=arv;{{}}}{{{{{i64 _iv=(0LL);pax=&f23[6];*pax=_iv;}}{i64 rsi=0;i64 rdi=2;i64 f24[8]={0};p64 rbp=f24;p64 rsp=rbp+6;{{{{i64 _lv4_0=f24[7];i64 _lv4_1=f23[6];_lv4_0=(0LL);{while(((_lv4_0)<((2000000LL)))){_sr4_0=any_to_dec(1,0);_sr4_1=any_to_dec(2,0);_sr4_0=int_to_any(_lv4_0);_lv4_1=(i64)((u64)(_lv4_1)+(u64)(any_to_int(any_to_add(_sr4_0,_sr4_1))));_lv4_0=(i64)((u64)(_lv4_0)+(u64)(1LL));}}_ld4:;f24[7]=_lv4_0;f23[6]=_lv4_1;}}}}}{pax=&f23[6];rax=int_to_any(*pax);return rax;}}}}}}}while(0);
#if defined(__clang__) && !defined(__TINYC__)
return rax;
#else
return ally_tail_finish(rax);
#endif
}static i64 fun8_i(i64,p64,p64);
static i64 fun8(i64 arc,p64 arv,p64 art){if(ally_tail_body()){
#if defined(__clang__) && !defined(__TINYC__)
ally_musttail return fun8_i(arc,arv,art);
#else
return fun8_i(arc,arv,art);
#endif
}return ally_enter(fun8_i,arc,arv,art);}
static i64 fun9_i(i64 arc,p64 arv,p64 art){art=env_to_get(art,p64);i64 rax=0;p64 pax=0;i08 eax=0;do{{{{p64 agv=arv;{{}}}_ts6:;{{{{rax=rex_lit(_r4,str_to_any(_s26),str_to_any(_s12),str_to_any(_s15),str_to_any(_s16));return rax;}}}}}}}while(0);
#if defined(__clang__) && !defined(__TINYC__)
return rax;
#else
return ally_tail_finish(rax);
#endif
}static i64 fun9_i(i64,p64,p64);
static i64 fun9(i64 arc,p64 arv,p64 art){if(ally_tail_body()){
#if defined(__clang__) && !defined(__TINYC__)
ally_musttail return fun9_i(arc,arv,art);
#else
return fun9_i(arc,arv,art);
#endif
}return ally_enter(fun9_i,arc,arv,art);}
static i64 fun10_i(i64 arc,p64 arv,p64 art){art=env_to_get(art,p64);i64 rax=0;p64 pax=0;i08 eax=0;do{i64 rsi=0;i64 rdi=1;i64 f25[7]={0};p64 rbp=f25;p64 rsp=rbp+6;{{{p64 agv=arv;{{}}}_ts7:;{{{{{i64 _iv=(0LL);pax=&f25[6];*pax=_iv;}}{i64 rsi=0;i64 rdi=2;i64 f26[8]={0};p64 rbp=f26;p64 rsp=rbp+6;{{{{i64 _lv5_0=f26[7];i64 _lv5_1=f25[6];_lv5_0=(0LL);{while(((_lv5_0)<((400000LL)))){_lv5_1=(i64)((u64)(_lv5_1)+(u64)(any_to_int(any_to_len(0,({i64 _fo0=({i64 _il10[1];{{{{rax=rex_lit(_r4,str_to_any(_s26),str_to_any(_s12),str_to_any(_s15),str_to_any(_s16));goto _ie10;}}}}_ie10:;rax;});static i64 _lk0[2]={-1,0};fast_field_get(_fo0,str_to_any(_s15),_lk0);})))));_lv5_0=(i64)((u64)(_lv5_0)+(u64)(1LL));}}_ld5:;f26[7]=_lv5_0;f25[6]=_lv5_1;}}}}}{pax=&f25[6];rax=int_to_any(*pax);return rax;}}}}}}}while(0);
#if defined(__clang__) && !defined(__TINYC__)
return rax;
#else
return ally_tail_finish(rax);
#endif
}static i64 fun10_i(i64,p64,p64);
static i64 fun10(i64 arc,p64 arv,p64 art){if(ally_tail_body()){
#if defined(__clang__) && !defined(__TINYC__)
ally_musttail return fun10_i(arc,arv,art);
#else
return fun10_i(arc,arv,art);
#endif
}return ally_enter(fun10_i,arc,arv,art);}
static inline __attribute__((always_inline)) i64 fun11_b(i64 arc,p64 arv,p64 art,i64 _raw){art=env_to_get(art,p64);i64 rax=0;p64 pax=0;i08 eax=0;do{i64 rsi=0;i64 rdi=1;i64 f27[7]={0};p64 rbp=f27;p64 rsp=rbp+6;{{{p64 agv=arv;{{{rax=0<arc?agv[0]:null;if(_raw){pax=&f27[6];*pax=agv[0];}else{pax=&f27[6];*pax=any_to_int(rax);}}}}}{{{{i64 rsi=0;i64 rdi=2;p64 rsp;p64 rbp=sub_lit_new(rdi,&rsp);env_to_set(rbp,art);p64 art=rbp;{{{{pax=&rsp[0];*pax=rax;rax=str_to_any(_s28);pax[2]=rax;i64 rbx=rax;p64 pbx=pax;{pax=&f27[6];rax=int_to_any(*pax);*pbx=rax;}}}{{pax=&rsp[1];*pax=rax;rax=str_to_any(_s29);pax[2]=rax;i64 rbx=rax;p64 pbx=pax;{{i64 _il=({pax=&f27[6];*pax;});i64 _ir=(1LL);rax=int_to_any((i64)((u64)(_il)+(u64)(_ir)));}*pbx=rax;}}}}env_to_set(rbp,0);rbp[0]=_ls0;rax=sub_to_any(rbp);}return rax;}}}}}}}while(0);
#if defined(__clang__) && !defined(__TINYC__)
return rax;
#else
return ally_tail_finish(rax);
#endif
}static i64 fun11_i(i64,p64,p64);
static i64 fun11_i(i64 arc,p64 arv,p64 art){return fun11_b(arc,arv,art,0);}
static i64 fun11_ri(i64 arc,p64 arv,p64 art){return fun11_b(arc,arv,art,1);}
static i64 fun11(i64 arc,p64 arv,p64 art){if(ally_tail_body()){
#if defined(__clang__) && !defined(__TINYC__)
ally_musttail return fun11_i(arc,arv,art);
#else
return fun11_i(arc,arv,art);
#endif
}return ally_enter(fun11_i,arc,arv,art);}
static i64 fun11_r(i64 arc,p64 arv,p64 art){if(ally_tail_body()){
#if defined(__clang__) && !defined(__TINYC__)
ally_musttail return fun11_ri(arc,arv,art);
#else
return fun11_ri(arc,arv,art);
#endif
}return ally_enter(fun11_ri,arc,arv,art);}
static i64 fun12_i(i64 arc,p64 arv,p64 art){art=env_to_get(art,p64);i64 rax=0;p64 pax=0;i08 eax=0;do{i64 rsi=0;i64 rdi=1;i64 f28[7]={0};p64 rbp=f28;p64 rsp=rbp+6;{{{p64 agv=arv;{{}}}_ts8:;{{{{{i64 _iv=(0LL);pax=&f28[6];*pax=_iv;}}{i64 rsi=0;i64 rdi=2;i64 f29[8]={0};p64 rbp=f29;p64 rsp=rbp+6;{{{{i64 rsi=0;i64 rdi=0;p64 rbp=0;{i64 _iv=(0LL);pax=&f29[7];*pax=_iv;}while(1){{i64 _il=({pax=&f29[7];*pax;});i64 _ir=(400000LL);rax=var_to_any(_il<_ir);}i64 zfg=any_to_bit(rax,i64);if(!zfg)break;{{{{{pax=&arv[2];*pax=rax;i64 rbx=rax;p64 pbx=pax;{{pax=&ars[6];rax=*pax;i64 rbx=rax;p64 pbx=0;{i64 rsi=0;i64 rdi=1;p64 rbp=0;p64 rsp=arv+3;{{{{rsp[0]=any_to_int(int_to_any(({pax=&f29[7];*pax;})));}}}}pbx=any_to_obj(rbx,1);rax=fun11_ri(rdi,rsp,pbx);
#if !defined(__clang__) || defined(__TINYC__)
rax=ally_tail_finish(rax);
#endif
}}*pbx=rax;}}}{{i64 _iv=({{{pax=&arv[2];rax=*pax;i64 _so=rax;p64 _sm=0;i64 _sk=0;if(any_is_sub(_so)){p64 _sb=any_to_val(_so,p64);_sm=mem_to_get(_sb,p64);if(_sm&&0<len_to_get(_sb,i64))_sk=_sm[(_sm[-2]&GC_SIZE_MASK)/16+0];}if(_sm&&key_raw(_sk)==str_to_any(_s28))rax=key_is_flt(_sk)?flt_to_any(bits_to_f64(_sm[0])):_sm[0];else{i64 rbx=_so;p64 pbx=any_to_obj(rbx,1);rax=str_to_any(_s28);static i64 rsi;p64 slt;rax=any_to_key(rax,rbx,&slt,pbx,&rsi,rsi,0);}}i64 rbx=rax;p64 pbx=pax;{{pax=&arv[2];rax=*pax;i64 _so=rax;p64 _sm=0;i64 _sk=0;if(any_is_sub(_so)){p64 _sb=any_to_val(_so,p64);_sm=mem_to_get(_sb,p64);if(_sm&&1<len_to_get(_sb,i64))_sk=_sm[(_sm[-2]&GC_SIZE_MASK)/16+1];}if(_sm&&key_raw(_sk)==str_to_any(_s29))rax=key_is_flt(_sk)?flt_to_any(bits_to_f64(_sm[1])):_sm[1];else{i64 rbx=_so;p64 pbx=any_to_obj(rbx,1);rax=str_to_any(_s29);static i64 rsi;p64 slt;rax=any_to_key(rax,rbx,&slt,pbx,&rsi,rsi,0);}}rax=any_to_add(rbx,rax);}}any_to_int(rax);});pax=&f28[6];_iv=(i64)((u64)(*pax)+(u64)(_iv));*pax=_iv;}}}}}{i64 _iv=1LL;pax=&f29[7];_iv=(i64)((u64)(*pax)+(u64)(_iv));*pax=_iv;}}}}}}}{pax=&f28[6];rax=int_to_any(*pax);return rax;}}}}}}}while(0);
#if defined(__clang__) && !defined(__TINYC__)
return rax;
#else
return ally_tail_finish(rax);
#endif
}static i64 fun12_i(i64,p64,p64);
static i64 fun12(i64 arc,p64 arv,p64 art){if(ally_tail_body()){
#if defined(__clang__) && !defined(__TINYC__)
ally_musttail return fun12_i(arc,arv,art);
#else
return fun12_i(arc,arv,art);
#endif
}return ally_enter(fun12_i,arc,arv,art);}

#include "runtime-noinline.h"
int main(int argc, char** argv){i64 rax=0;p64 pax=0;i08 eax=0;_argc=argc;_argv=argv;art=(p64)_re;ars=(p64)_rs;ars_end=ars+sizeof(_rs)/sizeof(i64);are=(p64)_re;arv=ars+1031;{i64 rdi=2;p64 rsp;p64 rbp=sub_lit_new(rdi,&rsp);rsp[2]=str_to_any(_s28);rsp[3]=str_to_any(_s29);_ls0=sub_shape_new(rbp);}rex_static_fill(_st1,_r1,str_to_any(_s14),str_to_any(_s12),str_to_any(_s15),str_to_any(_s16));rex_static_fill(_st2,_r2,str_to_any(_s19),str_to_any(_s12),str_to_any(_s15),str_to_any(_s16));rex_static_fill(_st3,_r1,str_to_any(_s14),str_to_any(_s12),str_to_any(_s15),str_to_any(_s16));do{{{{{i64 mod_v=mod_sys();p64 pbx=&mod_v;{p64 mod=any_to_obj(*pbx,1);rax=str_to_any(_s0);static i64 rsi;p64 slt;rax=any_to_key(rax,*pbx,&slt,mod,&rsi,rsi,0);pax=slt;pax=&ars[0];*pax=rax;}}}{{i64 mod_v=mod_performance();p64 pbx=&mod_v;rax=*pbx;pax=&ars[1];*pax=rax;}}{{pax=&ars[2];*pax=rax;i64 rbx=rax;p64 pbx=pax;{rax=str_to_any(_s1);*pbx=rax;}}}{{pax=&ars[3];*pax=rax;i64 rbx=rax;p64 pbx=pax;{rax=str_to_any(_s2);*pbx=rax;}}}{{pax=&ars[4];*pax=rax;i64 rbx=rax;p64 pbx=pax;{{p64 rbp=new_to_get(0,8);blk_kind_set(rbp,KIND_FUN);fun_to_set(rbp,&fun0);len_to_set(rbp,2);env_to_set(rbp,art);rax=fun_to_any(rbp);}*pbx=rax;}}}{{pax=&ars[4];rax=*pax;i64 rbx=rax;p64 pbx=0;{i64 rsi=0;i64 rdi=2;p64 rbp=0;p64 rsp=arv+5;{{{{rax=str_to_any(_s10);}rsp[0]=rax;}{{{p64 rbp=new_to_get(0,8);blk_kind_set(rbp,KIND_FUN);fun_to_set(rbp,&fun1);len_to_set(rbp,0);env_to_set(rbp,art);rax=fun_to_any(rbp);}}rsp[1]=rax;}}}pbx=any_to_obj(rbx,1);rax=fun0_i(rdi,rsp,pbx);
#if !defined(__clang__) || defined(__TINYC__)
rax=ally_tail_finish(rax);
#endif
}}}{{pax=&ars[4];rax=*pax;i64 rbx=rax;p64 pbx=0;{i64 rsi=0;i64 rdi=2;p64 rbp=0;p64 rsp=arv+5;{{{{rax=str_to_any(_s13);}rsp[0]=rax;}{{{p64 rbp=new_to_get(0,8);blk_kind_set(rbp,KIND_FUN);fun_to_set(rbp,&fun2);len_to_set(rbp,0);env_to_set(rbp,art);rax=fun_to_any(rbp);}}rsp[1]=rax;}}}pbx=any_to_obj(rbx,1);rax=fun0_i(rdi,rsp,pbx);
#if !defined(__clang__) || defined(__TINYC__)
rax=ally_tail_finish(rax);
#endif
}}}{{pax=&ars[4];rax=*pax;i64 rbx=rax;p64 pbx=0;{i64 rsi=0;i64 rdi=2;p64 rbp=0;p64 rsp=arv+5;{{{{rax=str_to_any(_s18);}rsp[0]=rax;}{{{p64 rbp=new_to_get(0,8);blk_kind_set(rbp,KIND_FUN);fun_to_set(rbp,&fun3);len_to_set(rbp,0);env_to_set(rbp,art);rax=fun_to_any(rbp);}}rsp[1]=rax;}}}pbx=any_to_obj(rbx,1);rax=fun0_i(rdi,rsp,pbx);
#if !defined(__clang__) || defined(__TINYC__)
rax=ally_tail_finish(rax);
#endif
}}}{{pax=&ars[4];rax=*pax;i64 rbx=rax;p64 pbx=0;{i64 rsi=0;i64 rdi=2;p64 rbp=0;p64 rsp=arv+5;{{{{rax=str_to_any(_s20);}rsp[0]=rax;}{{{p64 rbp=new_to_get(0,8);blk_kind_set(rbp,KIND_FUN);fun_to_set(rbp,&fun4);len_to_set(rbp,0);env_to_set(rbp,art);rax=fun_to_any(rbp);}}rsp[1]=rax;}}}pbx=any_to_obj(rbx,1);rax=fun0_i(rdi,rsp,pbx);
#if !defined(__clang__) || defined(__TINYC__)
rax=ally_tail_finish(rax);
#endif
}}}{{pax=&ars[4];rax=*pax;i64 rbx=rax;p64 pbx=0;{i64 rsi=0;i64 rdi=2;p64 rbp=0;p64 rsp=arv+5;{{{{rax=str_to_any(_s21);}rsp[0]=rax;}{{{p64 rbp=new_to_get(0,8);blk_kind_set(rbp,KIND_FUN);fun_to_set(rbp,&fun5);len_to_set(rbp,0);env_to_set(rbp,art);rax=fun_to_any(rbp);}}rsp[1]=rax;}}}pbx=any_to_obj(rbx,1);rax=fun0_i(rdi,rsp,pbx);
#if !defined(__clang__) || defined(__TINYC__)
rax=ally_tail_finish(rax);
#endif
}}}{{pax=&ars[4];rax=*pax;i64 rbx=rax;p64 pbx=0;{i64 rsi=0;i64 rdi=2;p64 rbp=0;p64 rsp=arv+5;{{{{rax=str_to_any(_s22);}rsp[0]=rax;}{{{p64 rbp=new_to_get(0,8);blk_kind_set(rbp,KIND_FUN);fun_to_set(rbp,&fun6);len_to_set(rbp,0);env_to_set(rbp,art);rax=fun_to_any(rbp);}}rsp[1]=rax;}}}pbx=any_to_obj(rbx,1);rax=fun0_i(rdi,rsp,pbx);
#if !defined(__clang__) || defined(__TINYC__)
rax=ally_tail_finish(rax);
#endif
}}}{{pax=&ars[4];rax=*pax;i64 rbx=rax;p64 pbx=0;{i64 rsi=0;i64 rdi=2;p64 rbp=0;p64 rsp=arv+5;{{{{rax=str_to_any(_s23);}rsp[0]=rax;}{{{p64 rbp=new_to_get(0,8);blk_kind_set(rbp,KIND_FUN);fun_to_set(rbp,&fun7);len_to_set(rbp,0);env_to_set(rbp,art);rax=fun_to_any(rbp);}}rsp[1]=rax;}}}pbx=any_to_obj(rbx,1);rax=fun0_i(rdi,rsp,pbx);
#if !defined(__clang__) || defined(__TINYC__)
rax=ally_tail_finish(rax);
#endif
}}}{{pax=&ars[4];rax=*pax;i64 rbx=rax;p64 pbx=0;{i64 rsi=0;i64 rdi=2;p64 rbp=0;p64 rsp=arv+5;{{{{rax=str_to_any(_s25);}rsp[0]=rax;}{{{p64 rbp=new_to_get(0,8);blk_kind_set(rbp,KIND_FUN);fun_to_set(rbp,&fun8);len_to_set(rbp,0);env_to_set(rbp,art);rax=fun_to_any(rbp);}}rsp[1]=rax;}}}pbx=any_to_obj(rbx,1);rax=fun0_i(rdi,rsp,pbx);
#if !defined(__clang__) || defined(__TINYC__)
rax=ally_tail_finish(rax);
#endif
}}}{{pax=&ars[5];*pax=rax;i64 rbx=rax;p64 pbx=pax;{{static i64 rbp[4];fun_to_set(rbp,&fun9);len_to_set(rbp,0);env_to_set(rbp,art);rax=fun_to_any(rbp);}*pbx=rax;}}}{{pax=&ars[4];rax=*pax;i64 rbx=rax;p64 pbx=0;{i64 rsi=0;i64 rdi=2;p64 rbp=0;p64 rsp=arv+6;{{{{rax=str_to_any(_s27);}rsp[0]=rax;}{{{p64 rbp=new_to_get(0,8);blk_kind_set(rbp,KIND_FUN);fun_to_set(rbp,&fun10);len_to_set(rbp,0);env_to_set(rbp,art);rax=fun_to_any(rbp);}}rsp[1]=rax;}}}pbx=any_to_obj(rbx,1);rax=fun0_i(rdi,rsp,pbx);
#if !defined(__clang__) || defined(__TINYC__)
rax=ally_tail_finish(rax);
#endif
}}}{{pax=&ars[6];*pax=rax;i64 rbx=rax;p64 pbx=pax;{{p64 rbp=new_to_get(0,8);blk_kind_set(rbp,KIND_FUN);fun_to_set(rbp,&fun11);len_to_set(rbp,1);env_to_set(rbp,art);rax=fun_to_any(rbp);}*pbx=rax;}}}{{pax=&ars[4];rax=*pax;i64 rbx=rax;p64 pbx=0;{i64 rsi=0;i64 rdi=2;p64 rbp=0;p64 rsp=arv+7;{{{{rax=str_to_any(_s30);}rsp[0]=rax;}{{{p64 rbp=new_to_get(0,8);blk_kind_set(rbp,KIND_FUN);fun_to_set(rbp,&fun12);len_to_set(rbp,0);env_to_set(rbp,art);rax=fun_to_any(rbp);}}rsp[1]=rax;}}}pbx=any_to_obj(rbx,1);rax=fun0_i(rdi,rsp,pbx);
#if !defined(__clang__) || defined(__TINYC__)
rax=ally_tail_finish(rax);
#endif
}}}}}}while(0);ally_loop_drain();return 0;}