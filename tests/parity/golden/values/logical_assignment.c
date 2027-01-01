#include "runtime.h"
static i64 _re[1];
static i64 _rs[8388608];
static unsigned char _c0[]={99,111,110,115,111,108,101,0};static i64 _s0[4]={0,(i64)_c0,(i64)(sizeof(_c0)-1),(i64)&fun_of_str};
static unsigned char _c1[]={112,114,105,110,116,0};static i64 _s1[4]={0,(i64)_c1,(i64)(sizeof(_c1)-1),(i64)&fun_of_str};
static unsigned char _c2[]={115,105,100,101,0};static i64 _s2[4]={0,(i64)_c2,(i64)(sizeof(_c2)-1),(i64)&fun_of_str};
static unsigned char _c3[]={0};static i64 _s3[4]={0,(i64)_c3,(i64)(sizeof(_c3)-1),(i64)&fun_of_str};
static unsigned char _c4[]={120,0};static i64 _s4[4]={0,(i64)_c4,(i64)(sizeof(_c4)-1),(i64)&fun_of_str};
static i64 _sr0_0;
static i64 _sr0_1;
static i64 fun0(i64,p64,p64);static i64 fun0_i(i64,p64,p64);static i64 fun0_i(i64 arc,p64 arv,p64 art){art=env_to_get(art,p64);i64 rax=0;p64 pax=0;i08 eax=0;do{{{{p64 agv=arv;{{}}}_ts1:;{{{{{pax=&ars[0];rax=*pax;i64 _br=rax;static i64 _bf0;i64 rbx;p64 pbx=0;if(_bf0)rbx=_bf0;else{rbx=_br;pbx=any_to_obj(rbx,1);rax=str_to_any(_s1);static i64 rsi;p64 slt;rax=any_to_key(rax,rbx,&slt,pbx,&rsi,rsi,0);pax=slt;_bf0=rax;rbx=rax;}{i64 _sv0=call_recv_get();call_recv_set(_br);i64 rsi=0;i64 rdi=1;p64 rbp=0;p64 rsp=arv+0;{{{{rax=str_to_any(_s2);}rsp[0]=rax;}}}pbx=any_to_obj(rbx,1);rax=fun_to_get(pbx,x64)(rdi,rsp,pbx);call_recv_set(_sv0);}}}{rax=any_to_dec(9,0);return rax;}}}}}}}while(0);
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

#include "runtime-noinline.h"
int main(int argc, char** argv){i64 rax=0;p64 pax=0;i08 eax=0;_argc=argc;_argv=argv;art=(p64)_re;ars=(p64)_rs;ars_end=ars+sizeof(_rs)/sizeof(i64);are=(p64)_re;arv=ars+1036;do{{{{{i64 mod_v=mod_sys();p64 pbx=&mod_v;{p64 mod=any_to_obj(*pbx,1);rax=str_to_any(_s0);static i64 rsi;p64 slt;rax=any_to_key(rax,*pbx,&slt,mod,&rsi,rsi,0);pax=slt;pax=&ars[0];*pax=rax;}}}{{pax=&ars[1];*pax=rax;i64 rbx=rax;p64 pbx=pax;{{static i64 rbp[4];fun_to_set(rbp,&fun0);len_to_set(rbp,0);env_to_set(rbp,art);rax=fun_to_any(rbp);}*pbx=rax;}}}{{pax=&ars[2];*pax=rax;i64 rbx=rax;p64 pbx=pax;{rax=any_to_dec(0,0);*pbx=rax;}}}{{pax=&ars[2];rax=*pax;i64 rbx=rax;p64 pbx=pax;if(!any_to_bit(rbx,i64)){rax=any_to_dec(5,0);*pbx=rax;}else rax=rbx;}}{{pax=&ars[3];*pax=rax;i64 rbx=rax;p64 pbx=pax;{rax=null;*pbx=rax;}}}{{pax=&ars[3];rax=*pax;i64 rbx=rax;p64 pbx=pax;if(rbx==null){rax=any_to_dec(7,0);*pbx=rax;}else rax=rbx;}}{{pax=&ars[4];*pax=rax;i64 rbx=rax;p64 pbx=pax;{rax=str_to_any(_s3);*pbx=rax;}}}{{pax=&ars[4];rax=*pax;i64 rbx=rax;p64 pbx=pax;if(!any_to_bit(rbx,i64)){rax=str_to_any(_s4);*pbx=rax;}else rax=rbx;}}{{pax=&ars[5];*pax=rax;i64 rbx=rax;p64 pbx=pax;{rax=str_to_any(_s3);*pbx=rax;}}}{{pax=&ars[5];rax=*pax;i64 rbx=rax;p64 pbx=pax;if(any_to_bit(rbx,i64)){rax=str_to_any(_s4);*pbx=rax;}else rax=rbx;}}{{pax=&ars[6];*pax=rax;i64 rbx=rax;p64 pbx=pax;{rax=any_to_dec(1,0);*pbx=rax;}}}{{pax=&ars[6];rax=*pax;i64 rbx=rax;p64 pbx=pax;if(!any_to_bit(rbx,i64)){{pax=&ars[1];rax=*pax;i64 rbx=rax;p64 pbx=0;{i64 rsi=0;i64 rdi=0;p64 rbp=0;p64 rsp=arv+7;{{}}pbx=any_to_obj(rbx,1);rax=fun0_i(rdi,rsp,pbx);
#if !defined(__clang__) || defined(__TINYC__)
rax=ally_tail_finish(rax);
#endif
}}*pbx=rax;}else rax=rbx;}}{{pax=&ars[7];*pax=rax;i64 rbx=rax;p64 pbx=pax;{rax=any_to_dec(0,0);*pbx=rax;}}}{{pax=&ars[7];rax=*pax;i64 rbx=rax;p64 pbx=pax;if(any_to_bit(rbx,i64)){{pax=&ars[1];rax=*pax;i64 rbx=rax;p64 pbx=0;{i64 rsi=0;i64 rdi=0;p64 rbp=0;p64 rsp=arv+8;{{}}pbx=any_to_obj(rbx,1);rax=fun0_i(rdi,rsp,pbx);
#if !defined(__clang__) || defined(__TINYC__)
rax=ally_tail_finish(rax);
#endif
}}*pbx=rax;}else rax=rbx;}}{{pax=&ars[8];*pax=rax;i64 rbx=rax;p64 pbx=pax;{rax=null;*pbx=rax;}}}{{pax=&ars[8];rax=*pax;i64 rbx=rax;p64 pbx=pax;if(rbx==null){{pax=&ars[1];rax=*pax;i64 rbx=rax;p64 pbx=0;{i64 rsi=0;i64 rdi=0;p64 rbp=0;p64 rsp=arv+9;{{}}pbx=any_to_obj(rbx,1);rax=fun0_i(rdi,rsp,pbx);
#if !defined(__clang__) || defined(__TINYC__)
rax=ally_tail_finish(rax);
#endif
}}*pbx=rax;}else rax=rbx;}}{{rax=any_to_dec(0,0);_sr0_0=rax;rax=null;_sr0_1=rax;rax=null;}}{{{pax=&_sr0_0;rax=*pax;}i64 rbx=rax;p64 pbx=pax;if(!any_to_bit(rbx,i64)){rax=any_to_dec(4,0);*pbx=rax;}else rax=rbx;}}{{{pax=&_sr0_1;rax=*pax;}i64 rbx=rax;p64 pbx=pax;if(rbx==null){rax=any_to_dec(8,0);*pbx=rax;}else rax=rbx;}}{{pax=&ars[10];*pax=rax;i64 rbx=rax;p64 pbx=pax;{i64 rsi=0;i64 rdi=2;p64 rsp;p64 rbp=arr_lit_new(rdi,&rsp);len_to_set(rbp,rdi);{{{{rax=any_to_dec(0,0);}rsp[0]=rax;}{{rax=null;}rsp[1]=rax;}}rax=mem_to_any(rbp);}*pbx=rax;}}}{{{pax=&ars[10];rax=*pax;i64 rbx=rax;p64 pbx=pax;{i64 _ii=(0LL);p64 slt;rax=any_to_idx_i(_ii,rbx,&slt,pbx);pax=slt;}}i64 rbx=rax;p64 pbx=pax;if(!any_to_bit(rbx,i64)){rax=any_to_dec(2,0);*pbx=rax;}else rax=rbx;}}{{{pax=&ars[10];rax=*pax;i64 rbx=rax;p64 pbx=pax;{i64 _ii=(1LL);p64 slt;rax=any_to_idx_i(_ii,rbx,&slt,pbx);pax=slt;}}i64 rbx=rax;p64 pbx=pax;if(rbx==null){rax=any_to_dec(3,0);*pbx=rax;}else rax=rbx;}}{{pax=&ars[11];*pax=rax;i64 rbx=rax;p64 pbx=pax;{rax=any_to_dec(1,0);*pbx=rax;}}}{{pax=&ars[11];rax=*pax;i64 rbx=rax;p64 pbx=pax;if(any_to_bit(rbx,i64)){{pax=&ars[1];rax=*pax;i64 rbx=rax;p64 pbx=0;{i64 rsi=0;i64 rdi=0;p64 rbp=0;p64 rsp=arv+12;{{}}pbx=any_to_obj(rbx,1);rax=fun0_i(rdi,rsp,pbx);
#if !defined(__clang__) || defined(__TINYC__)
rax=ally_tail_finish(rax);
#endif
}}*pbx=rax;}else rax=rbx;}}{{pax=&ars[0];rax=*pax;i64 _br=rax;static i64 _bf1;i64 rbx;p64 pbx=0;if(_bf1)rbx=_bf1;else{rbx=_br;pbx=any_to_obj(rbx,1);rax=str_to_any(_s1);static i64 rsi;p64 slt;rax=any_to_key(rax,rbx,&slt,pbx,&rsi,rsi,0);pax=slt;_bf1=rax;rbx=rax;}{i64 _sv1=call_recv_get();call_recv_set(_br);i64 rsi=0;i64 rdi=8;p64 rbp=0;p64 rsp=arv+12;{{{{pax=&ars[2];rax=*pax;}rsp[0]=rax;}{{pax=&ars[3];rax=*pax;}rsp[1]=rax;}{{pax=&ars[4];rax=*pax;}rsp[2]=rax;}{{pax=&ars[5];rax=*pax;}rsp[3]=rax;}{{pax=&ars[6];rax=*pax;}rsp[4]=rax;}{{pax=&ars[7];rax=*pax;}rsp[5]=rax;}{{pax=&ars[8];rax=*pax;}rsp[6]=rax;}{{pax=&ars[11];rax=*pax;}rsp[7]=rax;}}}pbx=any_to_obj(rbx,1);rax=fun_to_get(pbx,x64)(rdi,rsp,pbx);call_recv_set(_sv1);}}}{{pax=&ars[0];rax=*pax;i64 _br=rax;static i64 _bf2;i64 rbx;p64 pbx=0;if(_bf2)rbx=_bf2;else{rbx=_br;pbx=any_to_obj(rbx,1);rax=str_to_any(_s1);static i64 rsi;p64 slt;rax=any_to_key(rax,rbx,&slt,pbx,&rsi,rsi,0);pax=slt;_bf2=rax;rbx=rax;}{i64 _sv2=call_recv_get();call_recv_set(_br);i64 rsi=0;i64 rdi=4;p64 rbp=0;p64 rsp=arv+12;{{{{{rax=_sr0_0;}}rsp[0]=rax;}{{{rax=_sr0_1;}}rsp[1]=rax;}{{{pax=&ars[10];rax=*pax;i64 rbx=rax;p64 pbx=pax;{i64 _ii=(0LL);p64 slt;rax=any_to_idx_i(_ii,rbx,&slt,0);pax=slt;}}}rsp[2]=rax;}{{{pax=&ars[10];rax=*pax;i64 rbx=rax;p64 pbx=pax;{i64 _ii=(1LL);p64 slt;rax=any_to_idx_i(_ii,rbx,&slt,0);pax=slt;}}}rsp[3]=rax;}}}pbx=any_to_obj(rbx,1);rax=fun_to_get(pbx,x64)(rdi,rsp,pbx);call_recv_set(_sv2);}}}}}}while(0);ally_loop_drain();return 0;}