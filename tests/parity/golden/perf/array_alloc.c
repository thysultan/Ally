#include "runtime.h"
static i64 _re[1];
static i64 _rs[8388608];
static c32 _c0[]={99,111,110,115,111,108,101,0};static i64 _s0[4]={0,(i64)_c0,(i64)(sizeof(_c0)/sizeof(c32)-1),(i64)&fun_of_str};
static c32 _c1[]={110,97,109,101,0};static i64 _s1[4]={0,(i64)_c1,(i64)(sizeof(_c1)/sizeof(c32)-1),(i64)&fun_of_str};
static c32 _c2[]={98,111,100,121,0};static i64 _s2[4]={0,(i64)_c2,(i64)(sizeof(_c2)/sizeof(c32)-1),(i64)&fun_of_str};
static c32 _c3[]={115,116,97,114,116,0};static i64 _s3[4]={0,(i64)_c3,(i64)(sizeof(_c3)/sizeof(c32)-1),(i64)&fun_of_str};
static c32 _c4[]={110,111,119,0};static i64 _s4[4]={0,(i64)_c4,(i64)(sizeof(_c4)/sizeof(c32)-1),(i64)&fun_of_str};
static c32 _c5[]={114,101,115,117,108,116,0};static i64 _s5[4]={0,(i64)_c5,(i64)(sizeof(_c5)/sizeof(c32)-1),(i64)&fun_of_str};
static c32 _c6[]={112,114,105,110,116,0};static i64 _s6[4]={0,(i64)_c6,(i64)(sizeof(_c6)/sizeof(c32)-1),(i64)&fun_of_str};
static c32 _c7[]={109,115,0};static i64 _s7[4]={0,(i64)_c7,(i64)(sizeof(_c7)/sizeof(c32)-1),(i64)&fun_of_str};
static c32 _c8[]={115,104,111,114,116,0};static i64 _s8[4]={0,(i64)_c8,(i64)(sizeof(_c8)/sizeof(c32)-1),(i64)&fun_of_str};
static c32 _c9[]={102,105,108,108,56,0};static i64 _s9[4]={0,(i64)_c9,(i64)(sizeof(_c9)/sizeof(c32)-1),(i64)&fun_of_str};
static c32 _c10[]={105,100,108,101,0};static i64 _s10[4]={0,(i64)_c10,(i64)(sizeof(_c10)/sizeof(c32)-1),(i64)&fun_of_str};
static c32 _c11[]={103,114,111,119,0};static i64 _s11[4]={0,(i64)_c11,(i64)(sizeof(_c11)/sizeof(c32)-1),(i64)&fun_of_str};
static i64 fun0(i64,p64,p64);static i64 fun0_i(i64,p64,p64);static i64 fun1(i64,p64,p64);static i64 fun1_i(i64,p64,p64);static i64 fun2(i64,p64,p64);static i64 fun2_i(i64,p64,p64);static i64 fun3(i64,p64,p64);static i64 fun3_i(i64,p64,p64);static i64 fun4(i64,p64,p64);static i64 fun4_i(i64,p64,p64);static i64 fun0_i(i64 arc,p64 arv,p64 art){art=env_to_get(art,p64);i64 rax=0;p64 pax=0;i08 eax=0;do{i64 rsi=0;i64 rdi=4;i64 f1[14]={0};p64 rbp=f1;p64 rsp=rbp+6;{{{p64 agv=arv;{{{rax=0<arc?agv[0]:null;pax=&f1[6];*pax=rax;rax=str_to_any(_s1);pax[4]=rax;}{rax=1<arc?agv[1]:null;pax=&f1[7];*pax=rax;rax=str_to_any(_s2);pax[4]=rax;}}}}{{{{{pax=&f1[8];*pax=rax;rax=str_to_any(_s3);pax[4]=rax;i64 rbx=rax;p64 pbx=pax;{{pax=&ars[1];rax=*pax;i64 _br=rax;static i64 _bf0;i64 rbx;p64 pbx=0;if(_bf0)rbx=_bf0;else{rbx=_br;pbx=any_to_obj(rbx,1);rax=str_to_any(_s4);static i64 rsi;p64 slt;rax=any_to_key(rax,rbx,&slt,pbx,&rsi,rsi,0);pax=slt;_bf0=rax;rbx=rax;}{i64 _sv0=call_recv_get();call_recv_set(_br);i64 rsi=0;i64 rdi=0;p64 rbp=0;p64 rsp=arv+3;{{}}pbx=any_to_obj(rbx,1);rax=fun_to_get(pbx,x64)(rdi,rsp,pbx);call_recv_set(_sv0);}}*pbx=rax;}}}{{pax=&f1[9];*pax=rax;rax=str_to_any(_s5);pax[4]=rax;i64 rbx=rax;p64 pbx=pax;{{pax=&f1[7];rax=*pax;i64 rbx=rax;p64 pbx=pax;{i64 rsi=0;i64 rdi=0;p64 rbp=0;p64 rsp=arv+4;{{}}pbx=any_to_obj(rbx,1);rax=fun_to_get(pbx,x64)(rdi,rsp,pbx);}}*pbx=rax;}}}{{pax=&ars[0];rax=*pax;i64 _br=rax;static i64 _bf1;i64 rbx;p64 pbx=0;if(_bf1)rbx=_bf1;else{rbx=_br;pbx=any_to_obj(rbx,1);rax=str_to_any(_s6);static i64 rsi;p64 slt;rax=any_to_key(rax,rbx,&slt,pbx,&rsi,rsi,0);pax=slt;_bf1=rax;rbx=rax;}{i64 _sv1=call_recv_get();call_recv_set(_br);i64 rsi=0;i64 rdi=4;p64 rbp=0;p64 rsp=arv+4;{{{{pax=&f1[6];rax=*pax;}rsp[0]=rax;}{{{{pax=&ars[1];rax=*pax;i64 _br=rax;static i64 _bf3;i64 rbx;p64 pbx=0;if(_bf3)rbx=_bf3;else{rbx=_br;pbx=any_to_obj(rbx,1);rax=str_to_any(_s4);static i64 rsi;p64 slt;rax=any_to_key(rax,rbx,&slt,pbx,&rsi,rsi,0);pax=slt;_bf3=rax;rbx=rax;}{i64 _sv3=call_recv_get();call_recv_set(_br);i64 rsi=0;i64 rdi=0;p64 rbp=0;p64 rsp=arv+8;{{}}pbx=any_to_obj(rbx,1);rax=fun_to_get(pbx,x64)(rdi,rsp,pbx);call_recv_set(_sv3);}}i64 rbx=rax;p64 pbx=pax;{pax=&f1[8];rax=*pax;rax=any_to_sub(rbx,rax);}}}rsp[1]=rax;}{{rax=str_to_any(_s7);}rsp[2]=rax;}{{pax=&f1[9];rax=*pax;}rsp[3]=rax;}}}pbx=any_to_obj(rbx,1);rax=fun_to_get(pbx,x64)(rdi,rsp,pbx);call_recv_set(_sv1);}}}}}}}rbp[4]=64;mem_to_set(rbp,rbp+6);len_to_set(rbp,4);env_to_set(rbp,art);rbp=frame_to_heap(rbp);rax=sub_to_any(rbp);}fun_to_set(rbp,&fun0);}while(0);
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
static i64 fun1_i(i64 arc,p64 arv,p64 art){art=env_to_get(art,p64);i64 rax=0;p64 pax=0;i08 eax=0;do{i64 rsi=0;i64 rdi=1;i64 f2[7]={0};p64 rbp=f2;p64 rsp=rbp+6;{{{p64 agv=arv;{{}}}_ts1:;{{{{{i64 _iv=(0LL);pax=&f2[6];*pax=_iv;}}{i64 rsi=0;i64 rdi=2;i64 f3[8]={0};p64 rbp=f3;p64 rsp=rbp+6;{{{{i64 rsi=0;i64 rdi=0;p64 rbp=0;{i64 _iv=(0LL);pax=&f3[7];*pax=_iv;}while(1){{i64 _il=({pax=&f3[7];*pax;});i64 _ir=(6000000LL);rax=var_to_any(_il<_ir);}i64 zfg=any_to_bit(rax,i64);if(!zfg)break;{{{{{pax=&arv[2];*pax=rax;i64 rbx=rax;p64 pbx=pax;{i64 rsi=0;i64 rdi=0;p64 rsp;p64 rbp=arr_empty_new(8,&rsp);len_to_set(rbp,rdi);{{}rax=mem_to_any(rbp);}*pbx=rax;}}}{{{pax=&arv[2];rax=*pax;i64 rbx=rax;p64 pbx=pax;{i64 _ii=(0LL);p64 slt;rax=any_to_idx_i(_ii,rbx,&slt,pbx);pax=slt;}}i64 rbx=rax;p64 pbx=pax;{pax=&f3[7];rax=int_to_any(*pax);*pbx=rax;}}}{{{pax=&arv[2];rax=*pax;i64 rbx=rax;p64 pbx=pax;{i64 _ii=(1LL);p64 slt;rax=any_to_idx_i(_ii,rbx,&slt,pbx);pax=slt;}}i64 rbx=rax;p64 pbx=pax;{{i64 _il=({pax=&f3[7];*pax;});i64 _ir=(1LL);rax=int_to_any((i64)((u64)(_il)+(u64)(_ir)));}*pbx=rax;}}}{{{pax=&arv[2];rax=*pax;i64 rbx=rax;p64 pbx=pax;{i64 _ii=(2LL);p64 slt;rax=any_to_idx_i(_ii,rbx,&slt,pbx);pax=slt;}}i64 rbx=rax;p64 pbx=pax;{{i64 _il=({pax=&f3[7];*pax;});i64 _ir=(2LL);rax=int_to_any((i64)((u64)(_il)+(u64)(_ir)));}*pbx=rax;}}}{{i64 _iv=({{{pax=&arv[2];rax=*pax;i64 rbx=rax;p64 pbx=pax;{i64 _ii=(0LL);p64 slt;rax=any_to_idx_i(_ii,rbx,&slt,0);pax=slt;}}i64 rbx=rax;p64 pbx=pax;{{pax=&arv[2];rax=*pax;i64 rbx=rax;p64 pbx=pax;{i64 _ii=(2LL);p64 slt;rax=any_to_idx_i(_ii,rbx,&slt,0);pax=slt;}}rax=any_to_add(rbx,rax);}}any_to_int(rax);});pax=&f2[6];_iv=(i64)((u64)(*pax)+(u64)(_iv));*pax=_iv;}}}}}{i64 _iv=1LL;pax=&f3[7];_iv=(i64)((u64)(*pax)+(u64)(_iv));*pax=_iv;}}}}}}}{pax=&f2[6];rax=int_to_any(*pax);return rax;}}}}}}}while(0);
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
static i64 fun2_i(i64 arc,p64 arv,p64 art){art=env_to_get(art,p64);i64 rax=0;p64 pax=0;i08 eax=0;do{i64 rsi=0;i64 rdi=1;i64 f4[7]={0};p64 rbp=f4;p64 rsp=rbp+6;{{{p64 agv=arv;{{}}}_ts2:;{{{{{i64 _iv=(0LL);pax=&f4[6];*pax=_iv;}}{i64 rsi=0;i64 rdi=2;i64 f5[8]={0};p64 rbp=f5;p64 rsp=rbp+6;{{{{i64 rsi=0;i64 rdi=0;p64 rbp=0;{i64 _iv=(0LL);pax=&f5[7];*pax=_iv;}while(1){{i64 _il=({pax=&f5[7];*pax;});i64 _ir=(5000000LL);rax=var_to_any(_il<_ir);}i64 zfg=any_to_bit(rax,i64);if(!zfg)break;{i64 rsi=0;i64 rdi=3;i64 f6[9]={0};p64 rbp=f6;p64 rsp=rbp+6;{{{{pax=&f6[8];*pax=rax;i64 rbx=rax;p64 pbx=pax;{i64 rsi=0;i64 rdi=0;p64 rsp;p64 rbp=arr_empty_new(8,&rsp);len_to_set(rbp,rdi);{{}rax=mem_to_any(rbp);}*pbx=rax;}}}{i64 rsi=0;i64 rdi=4;i64 f7[10]={0};p64 rbp=f7;p64 rsp=rbp+6;{{{{i64 _lg=1;i64 _lv0_0=f7[9];i64 _lv0_1=f6[8];p64 _la0_1=0;u64 _ln0_1=0;u64 _lc0_1=0;if(!any_is_mem(_lv0_1)||arr_is_f64(any_to_val(_lv0_1,p64)))_lg=0;i64 _lv0_2=f5[7];if(_lg){i64 _lk=1;if(!arr_int_ready(_lv0_1))_lk=0;if(_lk){{p64 _lo=any_to_val(_lv0_1,p64);_la0_1=mem_to_get(_lo,p64);_ln0_1=arr_raw_len(_lo);_lc0_1=arr_slot_cap(_la0_1);}_lv0_0=(0LL);{
#if defined(__clang__)
#pragma clang loop unroll_count(8)
#endif
while(((_lv0_0)<((8LL)))){{i64 _li0=_lv0_0;i64 _lx0=0,_lw;int _lz;_lw=(i64)((u64)(_lv0_2)+(u64)(_lv0_0));_lz=_lw==((i64)((u64)_lw<<8)>>8);if(!_lz)_lx0=int_to_any(_lw);if(__builtin_expect(_lz&&(u64)_li0<_ln0_1,1))_la0_1[_li0]=_lw;else if(_lz&&_li0==(i64)_ln0_1&&(u64)_li0<_lc0_1){_la0_1[_li0]=_lw;_ln0_1++;any_to_val(_lv0_1,p64)[0]=(i64)((_ln0_1<<2)|3);}else if(_lz&&idx_put_raw_i(_lv0_1,_li0,_lw)){{p64 _lo=any_to_val(_lv0_1,p64);_la0_1=mem_to_get(_lo,p64);_ln0_1=arr_raw_len(_lo);_lc0_1=arr_slot_cap(_la0_1);}}else{if(_lz)_lx0=cof_to_dec(_lw);arr_plain(any_to_val(_lv0_1,p64));idx_put_i(_lv0_1,_li0,_lx0);{p64 _lo=any_to_val(_lv0_1,p64);_la0_1=mem_to_get(_lo,p64);_ln0_1=len_to_get(_lo,u64);_lc0_1=arr_slot_cap(_la0_1);}goto _lp0_0;}}_lv0_0=(i64)((u64)(_lv0_0)+(u64)(1LL));}}goto _ld0_0;}arr_plain(any_to_val(_lv0_1,p64));{p64 _lo=any_to_val(_lv0_1,p64);_la0_1=mem_to_get(_lo,p64);_ln0_1=len_to_get(_lo,u64);_lc0_1=arr_slot_cap(_la0_1);}_lv0_0=(0LL);{
#if defined(__clang__)
#pragma clang loop unroll_count(8)
#endif
while(((_lv0_0)<((8LL)))){{i64 _li1=_lv0_0;i64 _lx1=int_to_any((i64)((u64)(_lv0_2)+(u64)(_lv0_0)));if(__builtin_expect((u64)_li1<_ln0_1,1))_la0_1[_li1]=_lx1;else{idx_put_i(_lv0_1,_li1,_lx1);{p64 _lo=any_to_val(_lv0_1,p64);_la0_1=mem_to_get(_lo,p64);_ln0_1=len_to_get(_lo,u64);_lc0_1=arr_slot_cap(_la0_1);}}}_lp0_0:;_lv0_0=(i64)((u64)(_lv0_0)+(u64)(1LL));}}_ld0_0:;f7[9]=_lv0_0;f5[7]=_lv0_2;rax=false;}else{{i64 rsi=0;i64 rdi=0;p64 rbp=0;{i64 _iv=(0LL);pax=&f7[9];*pax=_iv;}while(1){{i64 _il=({pax=&f7[9];*pax;});i64 _ir=(8LL);rax=var_to_any(_il<_ir);}i64 zfg=any_to_bit(rax,i64);if(!zfg)break;{{{{{{pax=&f6[8];rax=*pax;i64 rbx=rax;p64 pbx=pax;{i64 _ii=({pax=&f7[9];*pax;});p64 slt;rax=any_to_idx_i(_ii,rbx,&slt,pbx);pax=slt;}}i64 rbx=rax;p64 pbx=pax;{{i64 _il=({pax=&f5[7];*pax;});i64 _ir=({pax=&f7[9];*pax;});rax=int_to_any((i64)((u64)(_il)+(u64)(_ir)));}*pbx=rax;}}}}}}{i64 _iv=1LL;pax=&f7[9];_iv=(i64)((u64)(*pax)+(u64)(_iv));*pax=_iv;}}}}}}}}}{i64 rsi=0;i64 rdi=4;i64 f8[10]={0};p64 rbp=f8;p64 rsp=rbp+6;{{{{i64 _lg=1;i64 _lv1_0=f8[9];i64 _lv1_1=f4[6];i64 _lv1_2=f6[8];p64 _la1_2=0;u64 _ln1_2=0;u64 _lc1_2=0;if(!any_is_mem(_lv1_2)||arr_is_f64(any_to_val(_lv1_2,p64)))_lg=0;if(_lg){i64 _lk=1;if(!arr_int_ready(_lv1_2))_lk=0;if(_lk){{p64 _lo=any_to_val(_lv1_2,p64);_la1_2=mem_to_get(_lo,p64);_ln1_2=arr_raw_len(_lo);_lc1_2=arr_slot_cap(_la1_2);}_lv1_0=(0LL);{
#if defined(__clang__)
#pragma clang loop unroll_count(8)
#endif
while(((_lv1_0)<((8LL)))){_lv1_1=(i64)((u64)(_lv1_1)+(u64)(({i64 _li2=_lv1_0;__builtin_expect((u64)_li2<_ln1_2,1)?_la1_2[_li2]:any_to_int(idx_get_i(_lv1_2,_li2));})));_lv1_0=(i64)((u64)(_lv1_0)+(u64)(1LL));}}goto _ld1_0;}arr_plain(any_to_val(_lv1_2,p64));{p64 _lo=any_to_val(_lv1_2,p64);_la1_2=mem_to_get(_lo,p64);_ln1_2=len_to_get(_lo,u64);_lc1_2=arr_slot_cap(_la1_2);}_lv1_0=(0LL);{
#if defined(__clang__)
#pragma clang loop unroll_count(8)
#endif
while(((_lv1_0)<((8LL)))){_lv1_1=(i64)((u64)(_lv1_1)+(u64)(any_to_int(({i64 _li3=_lv1_0;(__builtin_expect((u64)_li3<_ln1_2,1)?(_la1_2[_li3]):idx_get_i(_lv1_2,_li3));}))));_lv1_0=(i64)((u64)(_lv1_0)+(u64)(1LL));}}_ld1_0:;f8[9]=_lv1_0;f4[6]=_lv1_1;rax=false;}else{{i64 rsi=0;i64 rdi=0;p64 rbp=0;{i64 _iv=(0LL);pax=&f8[9];*pax=_iv;}while(1){{i64 _il=({pax=&f8[9];*pax;});i64 _ir=(8LL);rax=var_to_any(_il<_ir);}i64 zfg=any_to_bit(rax,i64);if(!zfg)break;{{{{{i64 _iv=({{pax=&f6[8];rax=*pax;i64 rbx=rax;p64 pbx=pax;{i64 _ii=({pax=&f8[9];*pax;});p64 slt;rax=any_to_idx_i(_ii,rbx,&slt,0);pax=slt;}}any_to_int(rax);});pax=&f4[6];_iv=(i64)((u64)(*pax)+(u64)(_iv));*pax=_iv;}}}}}{i64 _iv=1LL;pax=&f8[9];_iv=(i64)((u64)(*pax)+(u64)(_iv));*pax=_iv;}}}}}}}}}}}}{i64 _iv=1LL;pax=&f5[7];_iv=(i64)((u64)(*pax)+(u64)(_iv));*pax=_iv;}}}}}}}{pax=&f4[6];rax=int_to_any(*pax);return rax;}}}}}}}while(0);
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
static i64 fun3_i(i64 arc,p64 arv,p64 art){art=env_to_get(art,p64);i64 rax=0;p64 pax=0;i08 eax=0;do{i64 rsi=0;i64 rdi=1;i64 f9[7]={0};p64 rbp=f9;p64 rsp=rbp+6;{{{p64 agv=arv;{{}}}_ts3:;{{{{{i64 _iv=(0LL);pax=&f9[6];*pax=_iv;}}{i64 rsi=0;i64 rdi=2;i64 f10[8]={0};p64 rbp=f10;p64 rsp=rbp+6;{{{{i64 rsi=0;i64 rdi=0;p64 rbp=0;{i64 _iv=(0LL);pax=&f10[7];*pax=_iv;}while(1){{i64 _il=({pax=&f10[7];*pax;});i64 _ir=(8000000LL);rax=var_to_any(_il<_ir);}i64 zfg=any_to_bit(rax,i64);if(!zfg)break;{{{{{pax=&arv[2];*pax=rax;i64 rbx=rax;p64 pbx=pax;{i64 rsi=0;i64 rdi=0;p64 rbp=new_to_get(0,8);blk_kind_set(rbp,KIND_ARR);p64 rsp=0;len_to_set(rbp,rdi);{{}rax=mem_to_any(rbp);}*pbx=rax;}}}{{i64 _iv=({{i64 rbx=rax;p64 pbx=pax;{pax=&arv[2];rax=*pax;rax=any_to_len(rbx,rax);}}any_to_int(rax);});pax=&f9[6];_iv=(i64)((u64)(*pax)+(u64)(_iv));*pax=_iv;}}}}}{i64 _iv=1LL;pax=&f10[7];_iv=(i64)((u64)(*pax)+(u64)(_iv));*pax=_iv;}}}}}}}{pax=&f9[6];rax=int_to_any(*pax);return rax;}}}}}}}while(0);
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
static i64 fun4_i(i64 arc,p64 arv,p64 art){art=env_to_get(art,p64);i64 rax=0;p64 pax=0;i08 eax=0;do{i64 rsi=0;i64 rdi=1;i64 f11[7]={0};p64 rbp=f11;p64 rsp=rbp+6;{{{p64 agv=arv;{{}}}_ts4:;{{{{{i64 _iv=(0LL);pax=&f11[6];*pax=_iv;}}{i64 rsi=0;i64 rdi=2;i64 f12[8]={0};p64 rbp=f12;p64 rsp=rbp+6;{{{{i64 rsi=0;i64 rdi=0;p64 rbp=0;{i64 _iv=(0LL);pax=&f12[7];*pax=_iv;}while(1){{i64 _il=({pax=&f12[7];*pax;});i64 _ir=(400000LL);rax=var_to_any(_il<_ir);}i64 zfg=any_to_bit(rax,i64);if(!zfg)break;{i64 rsi=0;i64 rdi=3;i64 f13[9]={0};p64 rbp=f13;p64 rsp=rbp+6;{{{{pax=&f13[8];*pax=rax;i64 rbx=rax;p64 pbx=pax;{i64 rsi=0;i64 rdi=0;p64 rsp;p64 rbp=arr_empty_new(8,&rsp);len_to_set(rbp,rdi);{{}rax=mem_to_any(rbp);}*pbx=rax;}}}{i64 rsi=0;i64 rdi=4;i64 f14[10]={0};p64 rbp=f14;p64 rsp=rbp+6;{{{{i64 _lg=1;i64 _lv2_0=f14[9];i64 _lv2_1=f13[8];p64 _la2_1=0;u64 _ln2_1=0;u64 _lc2_1=0;if(!any_is_mem(_lv2_1)||arr_is_f64(any_to_val(_lv2_1,p64)))_lg=0;i64 _lv2_2=f12[7];if(_lg){i64 _lk=1;if(!arr_int_ready(_lv2_1))_lk=0;if(_lk){{p64 _lo=any_to_val(_lv2_1,p64);_la2_1=mem_to_get(_lo,p64);_ln2_1=arr_raw_len(_lo);_lc2_1=arr_slot_cap(_la2_1);}_lv2_0=(0LL);{
#if defined(__clang__)
#pragma clang loop unroll_count(8)
#endif
while(((_lv2_0)<((64LL)))){{i64 _li4=_lv2_0;i64 _lx4=0,_lw;int _lz;_lw=(i64)((u64)(_lv2_2)+(u64)(_lv2_0));_lz=_lw==((i64)((u64)_lw<<8)>>8);if(!_lz)_lx4=int_to_any(_lw);if(__builtin_expect(_lz&&(u64)_li4<_ln2_1,1))_la2_1[_li4]=_lw;else if(_lz&&_li4==(i64)_ln2_1&&(u64)_li4<_lc2_1){_la2_1[_li4]=_lw;_ln2_1++;any_to_val(_lv2_1,p64)[0]=(i64)((_ln2_1<<2)|3);}else if(_lz&&idx_put_raw_i(_lv2_1,_li4,_lw)){{p64 _lo=any_to_val(_lv2_1,p64);_la2_1=mem_to_get(_lo,p64);_ln2_1=arr_raw_len(_lo);_lc2_1=arr_slot_cap(_la2_1);}}else{if(_lz)_lx4=cof_to_dec(_lw);arr_plain(any_to_val(_lv2_1,p64));idx_put_i(_lv2_1,_li4,_lx4);{p64 _lo=any_to_val(_lv2_1,p64);_la2_1=mem_to_get(_lo,p64);_ln2_1=len_to_get(_lo,u64);_lc2_1=arr_slot_cap(_la2_1);}goto _lp2_0;}}_lv2_0=(i64)((u64)(_lv2_0)+(u64)(1LL));}}goto _ld2_0;}arr_plain(any_to_val(_lv2_1,p64));{p64 _lo=any_to_val(_lv2_1,p64);_la2_1=mem_to_get(_lo,p64);_ln2_1=len_to_get(_lo,u64);_lc2_1=arr_slot_cap(_la2_1);}_lv2_0=(0LL);{
#if defined(__clang__)
#pragma clang loop unroll_count(8)
#endif
while(((_lv2_0)<((64LL)))){{i64 _li5=_lv2_0;i64 _lx5=int_to_any((i64)((u64)(_lv2_2)+(u64)(_lv2_0)));if(__builtin_expect((u64)_li5<_ln2_1,1))_la2_1[_li5]=_lx5;else{idx_put_i(_lv2_1,_li5,_lx5);{p64 _lo=any_to_val(_lv2_1,p64);_la2_1=mem_to_get(_lo,p64);_ln2_1=len_to_get(_lo,u64);_lc2_1=arr_slot_cap(_la2_1);}}}_lp2_0:;_lv2_0=(i64)((u64)(_lv2_0)+(u64)(1LL));}}_ld2_0:;f14[9]=_lv2_0;f12[7]=_lv2_2;rax=false;}else{{i64 rsi=0;i64 rdi=0;p64 rbp=0;{i64 _iv=(0LL);pax=&f14[9];*pax=_iv;}while(1){{i64 _il=({pax=&f14[9];*pax;});i64 _ir=(64LL);rax=var_to_any(_il<_ir);}i64 zfg=any_to_bit(rax,i64);if(!zfg)break;{{{{{{pax=&f13[8];rax=*pax;i64 rbx=rax;p64 pbx=pax;{i64 _ii=({pax=&f14[9];*pax;});p64 slt;rax=any_to_idx_i(_ii,rbx,&slt,pbx);pax=slt;}}i64 rbx=rax;p64 pbx=pax;{{i64 _il=({pax=&f12[7];*pax;});i64 _ir=({pax=&f14[9];*pax;});rax=int_to_any((i64)((u64)(_il)+(u64)(_ir)));}*pbx=rax;}}}}}}{i64 _iv=1LL;pax=&f14[9];_iv=(i64)((u64)(*pax)+(u64)(_iv));*pax=_iv;}}}}}}}}}{i64 rsi=0;i64 rdi=4;i64 f15[10]={0};p64 rbp=f15;p64 rsp=rbp+6;{{{{i64 _lg=1;i64 _lv3_0=f15[9];i64 _lv3_1=f11[6];i64 _lv3_2=f13[8];p64 _la3_2=0;u64 _ln3_2=0;u64 _lc3_2=0;if(!any_is_mem(_lv3_2)||arr_is_f64(any_to_val(_lv3_2,p64)))_lg=0;if(_lg){i64 _lk=1;if(!arr_int_ready(_lv3_2))_lk=0;if(_lk){{p64 _lo=any_to_val(_lv3_2,p64);_la3_2=mem_to_get(_lo,p64);_ln3_2=arr_raw_len(_lo);_lc3_2=arr_slot_cap(_la3_2);}_lv3_0=(0LL);{
#if defined(__clang__)
#pragma clang loop unroll_count(8)
#endif
while(((_lv3_0)<((64LL)))){_lv3_1=(i64)((u64)(_lv3_1)+(u64)(({i64 _li6=_lv3_0;__builtin_expect((u64)_li6<_ln3_2,1)?_la3_2[_li6]:any_to_int(idx_get_i(_lv3_2,_li6));})));_lv3_0=(i64)((u64)(_lv3_0)+(u64)(1LL));}}goto _ld3_0;}arr_plain(any_to_val(_lv3_2,p64));{p64 _lo=any_to_val(_lv3_2,p64);_la3_2=mem_to_get(_lo,p64);_ln3_2=len_to_get(_lo,u64);_lc3_2=arr_slot_cap(_la3_2);}_lv3_0=(0LL);{
#if defined(__clang__)
#pragma clang loop unroll_count(8)
#endif
while(((_lv3_0)<((64LL)))){_lv3_1=(i64)((u64)(_lv3_1)+(u64)(any_to_int(({i64 _li7=_lv3_0;(__builtin_expect((u64)_li7<_ln3_2,1)?(_la3_2[_li7]):idx_get_i(_lv3_2,_li7));}))));_lv3_0=(i64)((u64)(_lv3_0)+(u64)(1LL));}}_ld3_0:;f15[9]=_lv3_0;f11[6]=_lv3_1;rax=false;}else{{i64 rsi=0;i64 rdi=0;p64 rbp=0;{i64 _iv=(0LL);pax=&f15[9];*pax=_iv;}while(1){{i64 _il=({pax=&f15[9];*pax;});i64 _ir=(64LL);rax=var_to_any(_il<_ir);}i64 zfg=any_to_bit(rax,i64);if(!zfg)break;{{{{{i64 _iv=({{pax=&f13[8];rax=*pax;i64 rbx=rax;p64 pbx=pax;{i64 _ii=({pax=&f15[9];*pax;});p64 slt;rax=any_to_idx_i(_ii,rbx,&slt,0);pax=slt;}}any_to_int(rax);});pax=&f11[6];_iv=(i64)((u64)(*pax)+(u64)(_iv));*pax=_iv;}}}}}{i64 _iv=1LL;pax=&f15[9];_iv=(i64)((u64)(*pax)+(u64)(_iv));*pax=_iv;}}}}}}}}}}}}{i64 _iv=1LL;pax=&f12[7];_iv=(i64)((u64)(*pax)+(u64)(_iv));*pax=_iv;}}}}}}}{pax=&f11[6];rax=int_to_any(*pax);return rax;}}}}}}}while(0);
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
int main(int argc, char** argv){i64 rax=0;p64 pax=0;i08 eax=0;_argc=argc;_argv=argv;art=(p64)_re;ars=(p64)_rs;ars_end=ars+sizeof(_rs)/sizeof(i64);are=(p64)_re;arv=ars+1027;do{{{{{i64 mod_v=mod_sys();p64 pbx=&mod_v;{p64 mod=any_to_obj(*pbx,1);rax=str_to_any(_s0);static i64 rsi;p64 slt;rax=any_to_key(rax,*pbx,&slt,mod,&rsi,rsi,0);pax=slt;pax=&ars[0];*pax=rax;}}}{{i64 mod_v=mod_performance();p64 pbx=&mod_v;rax=*pbx;pax=&ars[1];*pax=rax;}}{{pax=&ars[2];*pax=rax;i64 rbx=rax;p64 pbx=pax;{{p64 rbp=new_to_get(0,8);blk_kind_set(rbp,KIND_FUN);fun_to_set(rbp,&fun0);len_to_set(rbp,2);env_to_set(rbp,art);rax=fun_to_any(rbp);}*pbx=rax;}}}{{pax=&ars[2];rax=*pax;i64 rbx=rax;p64 pbx=0;{i64 rsi=0;i64 rdi=2;p64 rbp=0;p64 rsp=arv+3;{{{{rax=str_to_any(_s8);}rsp[0]=rax;}{{{p64 rbp=new_to_get(0,8);blk_kind_set(rbp,KIND_FUN);fun_to_set(rbp,&fun1);len_to_set(rbp,0);env_to_set(rbp,art);rax=fun_to_any(rbp);}}rsp[1]=rax;}}}pbx=any_to_obj(rbx,1);rax=fun0_i(rdi,rsp,pbx);
#if !defined(__clang__) || defined(__TINYC__)
rax=ally_tail_finish(rax);
#endif
}}}{{pax=&ars[2];rax=*pax;i64 rbx=rax;p64 pbx=0;{i64 rsi=0;i64 rdi=2;p64 rbp=0;p64 rsp=arv+3;{{{{rax=str_to_any(_s9);}rsp[0]=rax;}{{{p64 rbp=new_to_get(0,8);blk_kind_set(rbp,KIND_FUN);fun_to_set(rbp,&fun2);len_to_set(rbp,0);env_to_set(rbp,art);rax=fun_to_any(rbp);}}rsp[1]=rax;}}}pbx=any_to_obj(rbx,1);rax=fun0_i(rdi,rsp,pbx);
#if !defined(__clang__) || defined(__TINYC__)
rax=ally_tail_finish(rax);
#endif
}}}{{pax=&ars[2];rax=*pax;i64 rbx=rax;p64 pbx=0;{i64 rsi=0;i64 rdi=2;p64 rbp=0;p64 rsp=arv+3;{{{{rax=str_to_any(_s10);}rsp[0]=rax;}{{{p64 rbp=new_to_get(0,8);blk_kind_set(rbp,KIND_FUN);fun_to_set(rbp,&fun3);len_to_set(rbp,0);env_to_set(rbp,art);rax=fun_to_any(rbp);}}rsp[1]=rax;}}}pbx=any_to_obj(rbx,1);rax=fun0_i(rdi,rsp,pbx);
#if !defined(__clang__) || defined(__TINYC__)
rax=ally_tail_finish(rax);
#endif
}}}{{pax=&ars[2];rax=*pax;i64 rbx=rax;p64 pbx=0;{i64 rsi=0;i64 rdi=2;p64 rbp=0;p64 rsp=arv+3;{{{{rax=str_to_any(_s11);}rsp[0]=rax;}{{{p64 rbp=new_to_get(0,8);blk_kind_set(rbp,KIND_FUN);fun_to_set(rbp,&fun4);len_to_set(rbp,0);env_to_set(rbp,art);rax=fun_to_any(rbp);}}rsp[1]=rax;}}}pbx=any_to_obj(rbx,1);rax=fun0_i(rdi,rsp,pbx);
#if !defined(__clang__) || defined(__TINYC__)
rax=ally_tail_finish(rax);
#endif
}}}}}}while(0);ally_loop_drain();return 0;}