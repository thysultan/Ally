#include "runtime.h"
static i64 _re[1];
static i64 _rs[8388608];
static unsigned char _c0[]={99,111,110,115,111,108,101,0};static i64 _s0[4]={0,(i64)_c0,(i64)(sizeof(_c0)-1),(i64)&fun_of_str};
static unsigned char _c1[]={112,114,105,110,116,0};static i64 _s1[4]={0,(i64)_c1,(i64)(sizeof(_c1)-1),(i64)&fun_of_str};
static unsigned char _c2[]={102,0};static i64 _s2[4]={0,(i64)_c2,(i64)(sizeof(_c2)-1),(i64)&fun_of_str};
static unsigned char _c3[]={98,0};static i64 _s3[4]={0,(i64)_c3,(i64)(sizeof(_c3)-1),(i64)&fun_of_str};
static unsigned char _c4[]={97,102,116,101,114,0};static i64 _s4[4]={0,(i64)_c4,(i64)(sizeof(_c4)-1),(i64)&fun_of_str};
static unsigned char _c5[]={103,0};static i64 _s5[4]={0,(i64)_c5,(i64)(sizeof(_c5)-1),(i64)&fun_of_str};
static unsigned char _c6[]={101,110,100,0};static i64 _s6[4]={0,(i64)_c6,(i64)(sizeof(_c6)-1),(i64)&fun_of_str};
static unsigned char _c7[]={115,119,0};static i64 _s7[4]={0,(i64)_c7,(i64)(sizeof(_c7)-1),(i64)&fun_of_str};
static unsigned char _c8[]={110,111,0};static i64 _s8[4]={0,(i64)_c8,(i64)(sizeof(_c8)-1),(i64)&fun_of_str};
static unsigned char _c9[]={100,111,110,101,0};static i64 _s9[4]={0,(i64)_c9,(i64)(sizeof(_c9)-1),(i64)&fun_of_str};
static unsigned char _c10[]={105,110,110,101,114,0};static i64 _s10[4]={0,(i64)_c10,(i64)(sizeof(_c10)-1),(i64)&fun_of_str};
static unsigned char _c11[]={111,117,116,101,114,0};static i64 _s11[4]={0,(i64)_c11,(i64)(sizeof(_c11)-1),(i64)&fun_of_str};
static unsigned char _c12[]={108,101,102,116,0};static i64 _s12[4]={0,(i64)_c12,(i64)(sizeof(_c12)-1),(i64)&fun_of_str};
static i64 fun0(i64,p64,p64);static i64 fun0_i(i64,p64,p64);static i64 fun0_i(i64 arc,p64 arv,p64 art){art=env_to_get(art,p64);i64 ljc=0;i64 ljt=0;do{{{{p64 agv=arv;{{}}}{{{{{{{while(1){rax=true;i64 zfg=any_to_bit(rax,i64);if(!zfg)break;{{{{{{{{i64 tfg;volatile i64 tst=0;j64 tj1;j64 *tjp=ally_jmp;ally_jmp=&tj1;
#undef return
#define return rcx=rax;ally_longjmp(tj1,-1);
i64 tcr1=call_recv_get();switch(ally_setjmp(tj1)){case -1:tfg=-1;break;case 0:tfg=0;break;case 1:tfg=1;case 2:tfg=2;break;case 3:tfg=3;break;case 4:tfg=4;break;}if(tfg)call_recv_set(tcr1);if(!tst){tst=1;if(!tfg){{{{{{{{i64 tfg;volatile i64 tst=0;j64 tj2;j64 *tjp=ally_jmp;ally_jmp=&tj2;
#undef return
#define return rcx=rax;ally_longjmp(tj2,-1);
i64 tcr2=call_recv_get();switch(ally_setjmp(tj2)){case -1:tfg=-1;break;case 0:tfg=0;break;case 1:tfg=1;case 2:tfg=2;break;case 3:tfg=3;break;case 4:tfg=4;break;}if(tfg)call_recv_set(tcr2);if(!tst){tst=1;if(!tfg){{{{ljc=3;ljt=0;ally_longjmp(tj2,3);}}}}}
#undef return
#define return rcx=rax;ally_longjmp(tj1,-1);
ally_jmp=tjp;{{{{pax=&ars[0];rax=*pax;i64 _br=rax;static i64 _bf8;i64 rbx;p64 pbx=0;if(_bf8)rbx=_bf8;else{rbx=_br;pbx=any_to_obj(rbx,1);rax=str_to_any(_s1);static i64 rsi;p64 slt;rax=any_to_key(rax,rbx,&slt,pbx,&rsi,rsi,0);pax=slt;_bf8=rax;rbx=rax;}{i64 _sv8=call_recv_get();call_recv_set(_br);i64 rsi=0;i64 rdi=1;p64 rbp=0;p64 rsp=arv+0;{{{{rax=str_to_any(_s10);}rsp[0]=rax;}}}pbx=any_to_obj(rbx,1);rax=fun_to_get(pbx,x64)(rdi,rsp,pbx);call_recv_set(_sv8);}}}}}if(tfg==2){if(ljt<1)ally_longjmp(*ally_jmp,2);else switch(ljc){}}if(tfg==3){if(ljt<1)ally_longjmp(*ally_jmp,3);else break;}if(tfg==4){if(ljt<1)ally_longjmp(*ally_jmp,4);else continue;}if(tfg>0)ally_throw(ally_err);if(tfg<0){rax=rcx;return rax;}}}}}}}}}}
#undef return
ally_jmp=tjp;{{{{pax=&ars[0];rax=*pax;i64 _br=rax;static i64 _bf9;i64 rbx;p64 pbx=0;if(_bf9)rbx=_bf9;else{rbx=_br;pbx=any_to_obj(rbx,1);rax=str_to_any(_s1);static i64 rsi;p64 slt;rax=any_to_key(rax,rbx,&slt,pbx,&rsi,rsi,0);pax=slt;_bf9=rax;rbx=rax;}{i64 _sv9=call_recv_get();call_recv_set(_br);i64 rsi=0;i64 rdi=1;p64 rbp=0;p64 rsp=arv+0;{{{{rax=str_to_any(_s11);}rsp[0]=rax;}}}pbx=any_to_obj(rbx,1);rax=fun_to_get(pbx,x64)(rdi,rsp,pbx);call_recv_set(_sv9);}}}}}if(tfg==2){if(ljt<0)ally_longjmp(*ally_jmp,2);else switch(ljc){}}if(tfg==3){if(ljt<0)ally_longjmp(*ally_jmp,3);else break;}if(tfg==4){if(ljt<0)ally_longjmp(*ally_jmp,4);else continue;}if(tfg>0)ally_throw(ally_err);if(tfg<0){rax=rcx;return rax;}}}}}}}}}}}}}}{{pax=&ars[0];rax=*pax;i64 _br=rax;static i64 _bf10;i64 rbx;p64 pbx=0;if(_bf10)rbx=_bf10;else{rbx=_br;pbx=any_to_obj(rbx,1);rax=str_to_any(_s1);static i64 rsi;p64 slt;rax=any_to_key(rax,rbx,&slt,pbx,&rsi,rsi,0);pax=slt;_bf10=rax;rbx=rax;}{i64 _sv10=call_recv_get();call_recv_set(_br);i64 rsi=0;i64 rdi=1;p64 rbp=0;p64 rsp=arv+0;{{{{rax=str_to_any(_s12);}rsp[0]=rax;}}}pbx=any_to_obj(rbx,1);rax=fun_to_get(pbx,x64)(rdi,rsp,pbx);call_recv_set(_sv10);}}}}}}}}}while(0);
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
int main(int argc, char** argv){i64 ljc=0;i64 ljt=0;_argc=argc;_argv=argv;art=(p64)_re;ars=(p64)_rs;ars_end=ars+sizeof(_rs)/sizeof(i64);are=(p64)_re;arv=ars+1028;do{{{{{i64 mod_v=mod_sys();p64 pbx=&mod_v;{p64 mod=any_to_obj(*pbx,1);rax=str_to_any(_s0);static i64 rsi;p64 slt;rax=any_to_key(rax,*pbx,&slt,mod,&rsi,rsi,0);pax=slt;pax=&ars[0];*pax=rax;}}}{{pax=&ars[1];*pax=rax;i64 rbx=rax;p64 pbx=pax;{rax=any_to_dec(0,0);*pbx=rax;}}}{{{{
#include "runtime-inline.h"
while(1){{pax=&ars[1];rax=*pax;i64 rbx=rax;p64 pbx=pax;{rax=any_to_dec(3,0);rax=any_to_ltn(rbx,rax);}}i64 zfg=any_to_bit(rax,i64);if(!zfg)break;{{{{{pax=&ars[1];rax=*pax;i64 rbx=rax;p64 pbx=pax;{rax=any_to_dec(1,0);rax=any_to_add(rbx,rax);*pbx=rax;}}}{{{{{i64 tfg;volatile i64 tst=0;j64 tj1;j64 *tjp=ally_jmp;ally_jmp=&tj1;
#undef return
#define return rcx=rax;ally_longjmp(tj1,-1);
i64 tcr1=call_recv_get();switch(ally_setjmp(tj1)){case -1:tfg=-1;break;case 0:tfg=0;break;case 1:tfg=1;case 2:tfg=2;break;case 3:tfg=3;break;case 4:tfg=4;break;}if(tfg)call_recv_set(tcr1);if(!tst){tst=1;if(!tfg){{{{{{{{pax=&ars[1];rax=*pax;i64 rbx=rax;p64 pbx=pax;{rax=any_to_dec(1,0);rax=any_to_cmp(rbx,rax);}}i64 zfg=any_to_bit(rax,i64);if(zfg){{{{ljc=4;ljt=0;ally_longjmp(tj1,4);}}}}}}}}{{{{{pax=&ars[1];rax=*pax;i64 rbx=rax;p64 pbx=pax;{rax=any_to_dec(2,0);rax=any_to_cmp(rbx,rax);}}i64 zfg=any_to_bit(rax,i64);if(zfg){{{{ljc=3;ljt=0;ally_longjmp(tj1,3);}}}}}}}}}}}}
#undef return
ally_jmp=tjp;{{{{pax=&ars[0];rax=*pax;i64 _br=rax;static i64 _bf0;i64 rbx;p64 pbx=0;if(_bf0)rbx=_bf0;else{rbx=_br;pbx=any_to_obj(rbx,1);rax=str_to_any(_s1);static i64 rsi;p64 slt;rax=any_to_key(rax,rbx,&slt,pbx,&rsi,rsi,0);pax=slt;_bf0=rax;rbx=rax;}{i64 _sv0=call_recv_get();call_recv_set(_br);i64 rsi=0;i64 rdi=1;p64 rbp=0;p64 rsp=arv+0;{{{{{rax=str_to_any(_s2);i64 rbx=rax;p64 pbx=pax;{pax=&ars[1];rax=*pax;rax=any_to_add(rbx,rax);}}}rsp[0]=rax;}}}pbx=any_to_obj(rbx,1);rax=fun_to_get(pbx,x64)(rdi,rsp,pbx);call_recv_set(_sv0);}}}}}if(tfg==2){if(ljt<0)ally_longjmp(*ally_jmp,2);else switch(ljc){}}if(tfg==3){if(ljt<0)ally_longjmp(*ally_jmp,3);else break;}if(tfg==4){if(ljt<0)ally_longjmp(*ally_jmp,4);else continue;}if(tfg>0)ally_throw(ally_err);if(tfg<0){rax=rcx;return rax;}}}}}}{{pax=&ars[0];rax=*pax;i64 _br=rax;static i64 _bf1;i64 rbx;p64 pbx=0;if(_bf1)rbx=_bf1;else{rbx=_br;pbx=any_to_obj(rbx,1);rax=str_to_any(_s1);static i64 rsi;p64 slt;rax=any_to_key(rax,rbx,&slt,pbx,&rsi,rsi,0);pax=slt;_bf1=rax;rbx=rax;}{i64 _sv1=call_recv_get();call_recv_set(_br);i64 rsi=0;i64 rdi=1;p64 rbp=0;p64 rsp=arv+2;{{{{{rax=str_to_any(_s3);i64 rbx=rax;p64 pbx=pax;{pax=&ars[1];rax=*pax;rax=any_to_add(rbx,rax);}}}rsp[0]=rax;}}}pbx=any_to_obj(rbx,1);rax=fun_to_get(pbx,x64)(rdi,rsp,pbx);call_recv_set(_sv1);}}}}}}}
#include "runtime-noinline.h"
}}}}{{pax=&ars[0];rax=*pax;i64 _br=rax;static i64 _bf2;i64 rbx;p64 pbx=0;if(_bf2)rbx=_bf2;else{rbx=_br;pbx=any_to_obj(rbx,1);rax=str_to_any(_s1);static i64 rsi;p64 slt;rax=any_to_key(rax,rbx,&slt,pbx,&rsi,rsi,0);pax=slt;_bf2=rax;rbx=rax;}{i64 _sv2=call_recv_get();call_recv_set(_br);i64 rsi=0;i64 rdi=1;p64 rbp=0;p64 rsp=arv+2;{{{{{rax=str_to_any(_s4);i64 rbx=rax;p64 pbx=pax;{pax=&ars[1];rax=*pax;rax=any_to_add(rbx,rax);}}}rsp[0]=rax;}}}pbx=any_to_obj(rbx,1);rax=fun_to_get(pbx,x64)(rdi,rsp,pbx);call_recv_set(_sv2);}}}{{pax=&ars[2];*pax=rax;i64 rbx=rax;p64 pbx=pax;{rax=any_to_dec(0,0);*pbx=rax;}}}{{{{
#include "runtime-inline.h"
{i64 rsi=0;i64 rdi=0;p64 rbp=0;{pax=&ars[2];rax=*pax;i64 rbx=rax;p64 pbx=pax;{rax=any_to_dec(0,0);*pbx=rax;}}i64 lfg=0;while(1){if(lfg){{pax=&ars[2];rax=*pax;i64 rbx=rax;p64 pbx=pax;{rbx=*pax=any_to_add(rbx,any_to_dec(1,0));}}}lfg=1;{pax=&ars[2];rax=*pax;i64 rbx=rax;p64 pbx=pax;{rax=any_to_dec(4,0);rax=any_to_ltn(rbx,rax);}}i64 zfg=any_to_bit(rax,i64);if(!zfg)break;{{{{{{{{i64 tfg;volatile i64 tst=0;j64 tj1;j64 *tjp=ally_jmp;ally_jmp=&tj1;
#undef return
#define return rcx=rax;ally_longjmp(tj1,-1);
i64 tcr1=call_recv_get();switch(ally_setjmp(tj1)){case -1:tfg=-1;break;case 0:tfg=0;break;case 1:tfg=1;case 2:tfg=2;break;case 3:tfg=3;break;case 4:tfg=4;break;}if(tfg)call_recv_set(tcr1);if(!tst){tst=1;if(!tfg){{{{{{{{pax=&ars[2];rax=*pax;i64 rbx=rax;p64 pbx=pax;{rax=any_to_dec(1,0);rax=any_to_cmp(rbx,rax);}}i64 zfg=any_to_bit(rax,i64);if(zfg){{{{ljc=4;ljt=0;ally_longjmp(tj1,4);}}}}}}}}{{{{{pax=&ars[2];rax=*pax;i64 rbx=rax;p64 pbx=pax;{rax=any_to_dec(2,0);rax=any_to_cmp(rbx,rax);}}i64 zfg=any_to_bit(rax,i64);if(zfg){{{{ljc=3;ljt=0;ally_longjmp(tj1,3);}}}}}}}}}}}}
#undef return
ally_jmp=tjp;{{{{pax=&ars[0];rax=*pax;i64 _br=rax;static i64 _bf3;i64 rbx;p64 pbx=0;if(_bf3)rbx=_bf3;else{rbx=_br;pbx=any_to_obj(rbx,1);rax=str_to_any(_s1);static i64 rsi;p64 slt;rax=any_to_key(rax,rbx,&slt,pbx,&rsi,rsi,0);pax=slt;_bf3=rax;rbx=rax;}{i64 _sv3=call_recv_get();call_recv_set(_br);i64 rsi=0;i64 rdi=1;p64 rbp=0;p64 rsp=arv+0;{{{{{rax=str_to_any(_s5);i64 rbx=rax;p64 pbx=pax;{pax=&ars[2];rax=*pax;rax=any_to_add(rbx,rax);}}}rsp[0]=rax;}}}pbx=any_to_obj(rbx,1);rax=fun_to_get(pbx,x64)(rdi,rsp,pbx);call_recv_set(_sv3);}}}}}if(tfg==2){if(ljt<0)ally_longjmp(*ally_jmp,2);else switch(ljc){}}if(tfg==3){if(ljt<0)ally_longjmp(*ally_jmp,3);else break;}if(tfg==4){if(ljt<0)ally_longjmp(*ally_jmp,4);else continue;}if(tfg>0)ally_throw(ally_err);if(tfg<0){rax=rcx;return rax;}}}}}}}}}}}
#include "runtime-noinline.h"
}}}}{{pax=&ars[0];rax=*pax;i64 _br=rax;static i64 _bf4;i64 rbx;p64 pbx=0;if(_bf4)rbx=_bf4;else{rbx=_br;pbx=any_to_obj(rbx,1);rax=str_to_any(_s1);static i64 rsi;p64 slt;rax=any_to_key(rax,rbx,&slt,pbx,&rsi,rsi,0);pax=slt;_bf4=rax;rbx=rax;}{i64 _sv4=call_recv_get();call_recv_set(_br);i64 rsi=0;i64 rdi=1;p64 rbp=0;p64 rsp=arv+3;{{{{{rax=str_to_any(_s6);i64 rbx=rax;p64 pbx=pax;{pax=&ars[2];rax=*pax;rax=any_to_add(rbx,rax);}}}rsp[0]=rax;}}}pbx=any_to_obj(rbx,1);rax=fun_to_get(pbx,x64)(rdi,rsp,pbx);call_recv_set(_sv4);}}}{{{{switch(0){default:rax=any_to_dec(1,0);i64 zfg=0;i64 cfg=0;i64 sfg=rax;{{{if(!cfg){{rax=any_to_dec(1,0);i64 rbx=rax;p64 pbx=pax;{{{{{i64 tfg;volatile i64 tst=0;j64 tj1;j64 *tjp=ally_jmp;ally_jmp=&tj1;
#undef return
#define return rcx=rax;ally_longjmp(tj1,-1);
i64 tcr1=call_recv_get();switch(ally_setjmp(tj1)){case -1:tfg=-1;break;case 0:tfg=0;break;case 1:tfg=1;case 2:tfg=2;break;case 3:tfg=3;break;case 4:tfg=4;break;}if(tfg)call_recv_set(tcr1);if(!tst){tst=1;if(!tfg){{{{ljc=3;ljt=0;ally_longjmp(tj1,3);}}}}}
#undef return
ally_jmp=tjp;{{{{pax=&ars[0];rax=*pax;i64 _br=rax;static i64 _bf5;i64 rbx;p64 pbx=0;if(_bf5)rbx=_bf5;else{rbx=_br;pbx=any_to_obj(rbx,1);rax=str_to_any(_s1);static i64 rsi;p64 slt;rax=any_to_key(rax,rbx,&slt,pbx,&rsi,rsi,0);pax=slt;_bf5=rax;rbx=rax;}{i64 _sv5=call_recv_get();call_recv_set(_br);i64 rsi=0;i64 rdi=1;p64 rbp=0;p64 rsp=arv+0;{{{{rax=str_to_any(_s7);}rsp[0]=rax;}}}pbx=any_to_obj(rbx,1);rax=fun_to_get(pbx,x64)(rdi,rsp,pbx);call_recv_set(_sv5);}}}}}if(tfg==2){if(ljt<0)ally_longjmp(*ally_jmp,2);else switch(ljc){}}if(tfg==3){if(ljt<0)ally_longjmp(*ally_jmp,3);else break;}if(tfg==4){if(ljt<0)ally_longjmp(*ally_jmp,4);else continue;}if(tfg>0)ally_throw(ally_err);if(tfg<0){rax=rcx;return rax;}}}}}*pbx=rax;}}i64 rbx=sfg;rax=any_to_cmp(rbx,rax);if(rax==true)zfg=cfg=1;}if(cfg){{pax=&ars[0];rax=*pax;i64 _br=rax;static i64 _bf6;i64 rbx;p64 pbx=0;if(_bf6)rbx=_bf6;else{rbx=_br;pbx=any_to_obj(rbx,1);rax=str_to_any(_s1);static i64 rsi;p64 slt;rax=any_to_key(rax,rbx,&slt,pbx,&rsi,rsi,0);pax=slt;_bf6=rax;rbx=rax;}{i64 _sv6=call_recv_get();call_recv_set(_br);i64 rsi=0;i64 rdi=1;p64 rbp=0;p64 rsp=arv+3;{{{{rax=str_to_any(_s8);}rsp[0]=rax;}}}pbx=any_to_obj(rbx,1);rax=fun_to_get(pbx,x64)(rdi,rsp,pbx);call_recv_set(_sv6);}}break;}}}}if(!zfg)rax=null;}}}}}{{pax=&ars[0];rax=*pax;i64 _br=rax;static i64 _bf7;i64 rbx;p64 pbx=0;if(_bf7)rbx=_bf7;else{rbx=_br;pbx=any_to_obj(rbx,1);rax=str_to_any(_s1);static i64 rsi;p64 slt;rax=any_to_key(rax,rbx,&slt,pbx,&rsi,rsi,0);pax=slt;_bf7=rax;rbx=rax;}{i64 _sv7=call_recv_get();call_recv_set(_br);i64 rsi=0;i64 rdi=1;p64 rbp=0;p64 rsp=arv+3;{{{{rax=str_to_any(_s9);}rsp[0]=rax;}}}pbx=any_to_obj(rbx,1);rax=fun_to_get(pbx,x64)(rdi,rsp,pbx);call_recv_set(_sv7);}}}{{pax=&ars[3];*pax=rax;i64 rbx=rax;p64 pbx=pax;{{static i64 rbp[4];fun_to_set(rbp,&fun0);len_to_set(rbp,0);env_to_set(rbp,art);rax=fun_to_any(rbp);}*pbx=rax;}}}{{pax=&ars[3];rax=*pax;i64 rbx=rax;p64 pbx=0;{i64 rsi=0;i64 rdi=0;p64 rbp=0;p64 rsp=arv+4;{{}}pbx=any_to_obj(rbx,1);rax=fun0_i(rdi,rsp,pbx);
#if !defined(__clang__) || defined(__TINYC__)
rax=ally_tail_finish(rax);
#endif
}}}}}}while(0);ally_loop_drain();return 0;}