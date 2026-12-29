#include "runtime.h"
static i64 _re[1];
static i64 _rs[8388608];
static c32 _c0[]={99,111,110,115,111,108,101,0};static i64 _s0[4]={0,(i64)_c0,(i64)(sizeof(_c0)/sizeof(c32)-1),(i64)&fun_of_str};
static c32 _c1[]={112,114,105,110,116,0};static i64 _s1[4]={0,(i64)_c1,(i64)(sizeof(_c1)/sizeof(c32)-1),(i64)&fun_of_str};
static i64 fun0(i64,p64,p64);static i64 fun0_i(i64,p64,p64);static i64 fun1(i64,p64,p64);static i64 fun1_i(i64,p64,p64);static i64 fun2(i64,p64,p64);static i64 fun2_i(i64,p64,p64);static i64 fun0_i(i64 arc,p64 arv,p64 art){art=env_to_get(art,p64);i64 rax=0;p64 pax=0;i08 eax=0;do{{{{p64 agv=arv;{{}}}_ts1:;{{{{{pax=&ars[1];rax=*pax;i64 rbx=rax;p64 pbx=pax;{rbx=*pax=any_to_add(rbx,any_to_dec(1,0));}}}{{pax=&arv[0];*pax=rax;i64 rbx=rax;p64 pbx=pax;{rax=any_to_dec(100,0);*pbx=rax;}}}{{{{{i64 _lv0_0=arv[1];_lv0_0=any_to_dec(0,0);i64 _lwok=1;if((_lv0_0&255)!=0)_lwok=0;if(_lwok){i64 _lc0_0=_lv0_0>>8;{_lc0_0=({i64 _wf=(0LL);if(_wf>36028797018963967LL||_wf<-36028797018963968LL){_lv0_0=_lc0_0<<8;goto _lw0;}_wf;});
#if defined(__clang__)
#pragma clang loop unroll_count(8)
#endif
while((((_lc0_0)<((5LL))))){_lc0_0=({i64 _wa=_lc0_0,_wb=1LL,_wr;if(__builtin_add_overflow(_wa,_wb,&_wr)||_wr>36028797018963967LL||_wr<-36028797018963968LL){_lv0_0=_lc0_0<<8;goto _lw0;}_wr;});}}_lv0_0=_lc0_0<<8;goto _ld0;}_lw0:;if(1&&(i08)_lv0_0!=-128&&(_lv0_0&255)==0){i64 _li=_lv0_0>>8;i64 _ll=5;{
#if defined(__clang__)
#pragma clang loop unroll_count(8)
#endif
while((_li<_ll)){if(_li>=36028797018963967LL){_lv0_0=cof_to_dec(_li);_lv0_0=any_to_add(_lv0_0,any_to_dec(1,0));goto _ln0;}_li++;}}_lv0_0=cof_to_dec(_li);goto _ld0;}_ln0:;{
#if defined(__clang__)
#pragma clang loop unroll_count(8)
#endif
while((val_order(_lv0_0,any_to_dec(5,0))<0)){_lv0_0=any_to_add(_lv0_0,any_to_dec(1,0));}}_ld0:;arv[1]=_lv0_0;}}}}}}}}}}}while(0);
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
static i64 fun1_i(i64 arc,p64 arv,p64 art){art=env_to_get(art,p64);i64 rax=0;p64 pax=0;i08 eax=0;do{{{{p64 agv=arv;{{}}}_ts2:;{{{{{{{{i64 rsi=0;i64 rdi=0;p64 rbp=0;{pax=&arv[0];*pax=rax;i64 rbx=rax;p64 pbx=pax;{rax=any_to_dec(0,0);*pbx=rax;}}while(1){{pax=&arv[0];rax=*pax;i64 rbx=rax;p64 pbx=pax;{rax=any_to_dec(4,0);rax=any_to_ltn(rbx,rax);}}i64 zfg=any_to_bit(rax,i64);if(!zfg)break;{{{{{i64 _il0[2]={0};{{{{{pax=&ars[1];rax=*pax;i64 rbx=rax;p64 pbx=pax;{rbx=*pax=any_to_add(rbx,any_to_dec(1,0));}}}{{pax=&_il0[0];*pax=rax;i64 rbx=rax;p64 pbx=pax;{rax=any_to_dec(100,0);*pbx=rax;}}}{{{{{i64 _lv1_0=_il0[1];_lv1_0=any_to_dec(0,0);i64 _lwok=1;if((_lv1_0&255)!=0)_lwok=0;if(_lwok){i64 _lc1_0=_lv1_0>>8;{_lc1_0=({i64 _wf=(0LL);if(_wf>36028797018963967LL||_wf<-36028797018963968LL){_lv1_0=_lc1_0<<8;goto _lw1;}_wf;});
#if defined(__clang__)
#pragma clang loop unroll_count(8)
#endif
while((((_lc1_0)<((5LL))))){_lc1_0=({i64 _wa=_lc1_0,_wb=1LL,_wr;if(__builtin_add_overflow(_wa,_wb,&_wr)||_wr>36028797018963967LL||_wr<-36028797018963968LL){_lv1_0=_lc1_0<<8;goto _lw1;}_wr;});}}_lv1_0=_lc1_0<<8;goto _ld1;}_lw1:;if(1&&(i08)_lv1_0!=-128&&(_lv1_0&255)==0){i64 _li=_lv1_0>>8;i64 _ll=5;{
#if defined(__clang__)
#pragma clang loop unroll_count(8)
#endif
while((_li<_ll)){if(_li>=36028797018963967LL){_lv1_0=cof_to_dec(_li);_lv1_0=any_to_add(_lv1_0,any_to_dec(1,0));goto _ln1;}_li++;}}_lv1_0=cof_to_dec(_li);goto _ld1;}_ln1:;{
#if defined(__clang__)
#pragma clang loop unroll_count(8)
#endif
while((val_order(_lv1_0,any_to_dec(5,0))<0)){_lv1_0=any_to_add(_lv1_0,any_to_dec(1,0));}}_ld1:;_il0[1]=_lv1_0;}}}}}}}}_ie0:;}}}}}{pax=&arv[0];rax=*pax;i64 rbx=rax;p64 pbx=pax;{rbx=*pax=any_to_add(rbx,any_to_dec(1,0));}}}}}}}}}}}}}}while(0);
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
static i64 fun2_i(i64 arc,p64 arv,p64 art){art=env_to_get(art,p64);i64 rax=0;p64 pax=0;i08 eax=0;do{i64 rsi=0;i64 rdi=4;i64 f1[10]={0};p64 rbp=f1;p64 rsp=rbp+6;{{{p64 agv=arv;{{}}}_ts3:;{{{{{pax=&f1[6];*pax=rax;i64 rbx=rax;p64 pbx=pax;{rax=any_to_dec(7,0);*pbx=rax;}}}{{pax=&f1[7];*pax=rax;i64 rbx=rax;p64 pbx=pax;{rax=any_to_dec(0,0);*pbx=rax;}}}{i64 rsi=0;i64 rdi=3;i64 f2[9]={0};p64 rbp=f2;p64 rsp=rbp+6;{{{{i64 rsi=0;i64 rdi=0;p64 rbp=0;{pax=&f2[8];*pax=rax;i64 rbx=rax;p64 pbx=pax;{rax=any_to_dec(0,0);*pbx=rax;}}while(1){{pax=&f2[8];rax=*pax;i64 rbx=rax;p64 pbx=pax;{rax=any_to_dec(3,0);rax=any_to_ltn(rbx,rax);}}i64 zfg=any_to_bit(rax,i64);if(!zfg)break;{{{{{pax=&arv[3];*pax=rax;i64 rbx=rax;p64 pbx=pax;{rax=any_to_dec(1,0);*pbx=rax;}}}{{i64 _il1[2]={0};{{{{{pax=&ars[1];rax=*pax;i64 rbx=rax;p64 pbx=pax;{rbx=*pax=any_to_add(rbx,any_to_dec(1,0));}}}{{pax=&_il1[0];*pax=rax;i64 rbx=rax;p64 pbx=pax;{rax=any_to_dec(100,0);*pbx=rax;}}}{{{{{i64 _lv2_0=_il1[1];_lv2_0=any_to_dec(0,0);i64 _lwok=1;if((_lv2_0&255)!=0)_lwok=0;if(_lwok){i64 _lc2_0=_lv2_0>>8;{_lc2_0=({i64 _wf=(0LL);if(_wf>36028797018963967LL||_wf<-36028797018963968LL){_lv2_0=_lc2_0<<8;goto _lw2;}_wf;});
#if defined(__clang__)
#pragma clang loop unroll_count(8)
#endif
while((((_lc2_0)<((5LL))))){_lc2_0=({i64 _wa=_lc2_0,_wb=1LL,_wr;if(__builtin_add_overflow(_wa,_wb,&_wr)||_wr>36028797018963967LL||_wr<-36028797018963968LL){_lv2_0=_lc2_0<<8;goto _lw2;}_wr;});}}_lv2_0=_lc2_0<<8;goto _ld2;}_lw2:;if(1&&(i08)_lv2_0!=-128&&(_lv2_0&255)==0){i64 _li=_lv2_0>>8;i64 _ll=5;{
#if defined(__clang__)
#pragma clang loop unroll_count(8)
#endif
while((_li<_ll)){if(_li>=36028797018963967LL){_lv2_0=cof_to_dec(_li);_lv2_0=any_to_add(_lv2_0,any_to_dec(1,0));goto _ln2;}_li++;}}_lv2_0=cof_to_dec(_li);goto _ld2;}_ln2:;{
#if defined(__clang__)
#pragma clang loop unroll_count(8)
#endif
while((val_order(_lv2_0,any_to_dec(5,0))<0)){_lv2_0=any_to_add(_lv2_0,any_to_dec(1,0));}}_ld2:;_il1[1]=_lv2_0;}}}}}}}}_ie1:;}}{{pax=&f1[7];rax=*pax;i64 rbx=rax;p64 pbx=pax;{rax=any_to_dec(1,0);rax=any_to_add(rbx,rax);*pbx=rax;}}}}}}{pax=&f2[8];rax=*pax;i64 rbx=rax;p64 pbx=pax;{rbx=*pax=any_to_add(rbx,any_to_dec(1,0));}}}}}}}}{{pax=&f1[8];*pax=rax;i64 rbx=rax;p64 pbx=pax;{rax=any_to_dec(0,0);*pbx=rax;}}}{i64 rsi=0;i64 rdi=3;i64 f3[9]={0};p64 rbp=f3;p64 rsp=rbp+6;{{{rax=true;i64 zfg=any_to_bit(rax,i64);if(zfg){{{{{pax=&arv[3];*pax=rax;i64 rbx=rax;p64 pbx=pax;{rax=any_to_dec(2,0);*pbx=rax;}}}{{i64 _il2[2]={0};{{{{{pax=&ars[1];rax=*pax;i64 rbx=rax;p64 pbx=pax;{rbx=*pax=any_to_add(rbx,any_to_dec(1,0));}}}{{pax=&_il2[0];*pax=rax;i64 rbx=rax;p64 pbx=pax;{rax=any_to_dec(100,0);*pbx=rax;}}}{{{{{i64 _lv3_0=_il2[1];_lv3_0=any_to_dec(0,0);i64 _lwok=1;if((_lv3_0&255)!=0)_lwok=0;if(_lwok){i64 _lc3_0=_lv3_0>>8;{_lc3_0=({i64 _wf=(0LL);if(_wf>36028797018963967LL||_wf<-36028797018963968LL){_lv3_0=_lc3_0<<8;goto _lw3;}_wf;});
#if defined(__clang__)
#pragma clang loop unroll_count(8)
#endif
while((((_lc3_0)<((5LL))))){_lc3_0=({i64 _wa=_lc3_0,_wb=1LL,_wr;if(__builtin_add_overflow(_wa,_wb,&_wr)||_wr>36028797018963967LL||_wr<-36028797018963968LL){_lv3_0=_lc3_0<<8;goto _lw3;}_wr;});}}_lv3_0=_lc3_0<<8;goto _ld3;}_lw3:;if(1&&(i08)_lv3_0!=-128&&(_lv3_0&255)==0){i64 _li=_lv3_0>>8;i64 _ll=5;{
#if defined(__clang__)
#pragma clang loop unroll_count(8)
#endif
while((_li<_ll)){if(_li>=36028797018963967LL){_lv3_0=cof_to_dec(_li);_lv3_0=any_to_add(_lv3_0,any_to_dec(1,0));goto _ln3;}_li++;}}_lv3_0=cof_to_dec(_li);goto _ld3;}_ln3:;{
#if defined(__clang__)
#pragma clang loop unroll_count(8)
#endif
while((val_order(_lv3_0,any_to_dec(5,0))<0)){_lv3_0=any_to_add(_lv3_0,any_to_dec(1,0));}}_ld3:;_il2[1]=_lv3_0;}}}}}}}}_ie2:;}}{{pax=&f1[8];rax=*pax;i64 rbx=rax;p64 pbx=pax;{rax=any_to_dec(2,0);*pbx=rax;}}}}}}if(!zfg){if(!zfg){{{{{pax=&arv[3];*pax=rax;i64 rbx=rax;p64 pbx=pax;{rax=any_to_dec(5,0);*pbx=rax;}}}{{pax=&f1[8];rax=*pax;i64 rbx=rax;p64 pbx=pax;{rax=any_to_dec(5,0);*pbx=rax;}}}}}zfg=1;}zfg=1;}}}}}{{pax=&f1[9];*pax=rax;i64 rbx=rax;p64 pbx=pax;{rax=any_to_dec(0,0);*pbx=rax;}}}{i64 rsi=0;i64 rdi=4;i64 f4[10]={0};p64 rbp=f4;p64 rsp=rbp+6;{{{while(1){{{{{{pax=&arv[4];*pax=rax;i64 rbx=rax;p64 pbx=pax;{rax=any_to_dec(2,0);*pbx=rax;}}}{{i64 _il3[2]={0};{{{{{pax=&ars[1];rax=*pax;i64 rbx=rax;p64 pbx=pax;{rbx=*pax=any_to_add(rbx,any_to_dec(1,0));}}}{{pax=&_il3[0];*pax=rax;i64 rbx=rax;p64 pbx=pax;{rax=any_to_dec(100,0);*pbx=rax;}}}{{{{{i64 _lv4_0=_il3[1];_lv4_0=any_to_dec(0,0);i64 _lwok=1;if((_lv4_0&255)!=0)_lwok=0;if(_lwok){i64 _lc4_0=_lv4_0>>8;{_lc4_0=({i64 _wf=(0LL);if(_wf>36028797018963967LL||_wf<-36028797018963968LL){_lv4_0=_lc4_0<<8;goto _lw4;}_wf;});
#if defined(__clang__)
#pragma clang loop unroll_count(8)
#endif
while((((_lc4_0)<((5LL))))){_lc4_0=({i64 _wa=_lc4_0,_wb=1LL,_wr;if(__builtin_add_overflow(_wa,_wb,&_wr)||_wr>36028797018963967LL||_wr<-36028797018963968LL){_lv4_0=_lc4_0<<8;goto _lw4;}_wr;});}}_lv4_0=_lc4_0<<8;goto _ld4;}_lw4:;if(1&&(i08)_lv4_0!=-128&&(_lv4_0&255)==0){i64 _li=_lv4_0>>8;i64 _ll=5;{
#if defined(__clang__)
#pragma clang loop unroll_count(8)
#endif
while((_li<_ll)){if(_li>=36028797018963967LL){_lv4_0=cof_to_dec(_li);_lv4_0=any_to_add(_lv4_0,any_to_dec(1,0));goto _ln4;}_li++;}}_lv4_0=cof_to_dec(_li);goto _ld4;}_ln4:;{
#if defined(__clang__)
#pragma clang loop unroll_count(8)
#endif
while((val_order(_lv4_0,any_to_dec(5,0))<0)){_lv4_0=any_to_add(_lv4_0,any_to_dec(1,0));}}_ld4:;_il3[1]=_lv4_0;}}}}}}}}_ie3:;}}{{pax=&f1[9];rax=*pax;i64 rbx=rax;p64 pbx=pax;{rax=any_to_dec(2,0);rax=any_to_add(rbx,rax);*pbx=rax;}}}}}}{pax=&f1[9];rax=*pax;i64 rbx=rax;p64 pbx=pax;{rax=any_to_dec(6,0);rax=any_to_ltn(rbx,rax);}}i64 zfg=any_to_bit(rax,i64);if(!zfg)break;}}}}}{i64 rsi=0;i64 rdi=4;p64 rsp;p64 rbp=arr_lit_new(rdi,&rsp);len_to_set(rbp,rdi);{{{{rax=any_to_dec(7,0);}rsp[0]=rax;}{{pax=&f1[7];rax=*pax;}rsp[1]=rax;}{{pax=&f1[8];rax=*pax;}rsp[2]=rax;}{{pax=&f1[9];rax=*pax;}rsp[3]=rax;}}rax=mem_to_any(rbp);}return rax;}}}}}}}while(0);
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

#include "runtime-noinline.h"
int main(int argc, char** argv){i64 rax=0;p64 pax=0;i08 eax=0;_argc=argc;_argv=argv;art=(p64)_re;ars=(p64)_rs;ars_end=ars+sizeof(_rs)/sizeof(i64);are=(p64)_re;arv=ars+1030;do{{{{{i64 mod_v=mod_sys();p64 pbx=&mod_v;{p64 mod=any_to_obj(*pbx,1);rax=str_to_any(_s0);static i64 rsi;p64 slt;rax=any_to_key(rax,*pbx,&slt,mod,&rsi,rsi,0);pax=slt;pax=&ars[0];*pax=rax;}}}{{pax=&ars[1];*pax=rax;i64 rbx=rax;p64 pbx=pax;{rax=any_to_dec(0,0);*pbx=rax;}}}{{pax=&ars[2];*pax=rax;i64 rbx=rax;p64 pbx=pax;{{static i64 rbp[4];fun_to_set(rbp,&fun0);len_to_set(rbp,0);env_to_set(rbp,art);rax=fun_to_any(rbp);}*pbx=rax;}}}{{pax=&ars[3];*pax=rax;i64 rbx=rax;p64 pbx=pax;{{static i64 rbp[4];fun_to_set(rbp,&fun1);len_to_set(rbp,0);env_to_set(rbp,art);rax=fun_to_any(rbp);}*pbx=rax;}}}{{pax=&ars[4];*pax=rax;i64 rbx=rax;p64 pbx=pax;{{p64 rbp=new_to_get(0,8);blk_kind_set(rbp,KIND_FUN);fun_to_set(rbp,&fun2);len_to_set(rbp,0);env_to_set(rbp,art);rax=fun_to_any(rbp);}*pbx=rax;}}}{{i64 _il4[1]={0};p64 _iv4=arv;i64 _ia4[1];arv=_ia4;{{{{{{{
#include "runtime-inline.h"
{i64 rsi=0;i64 rdi=0;p64 rbp=0;{pax=&_il4[0];*pax=rax;i64 rbx=rax;p64 pbx=pax;{rax=any_to_dec(0,0);*pbx=rax;}}while(1){{pax=&_il4[0];rax=*pax;i64 rbx=rax;p64 pbx=pax;{rax=any_to_dec(4,0);rax=any_to_ltn(rbx,rax);}}i64 zfg=any_to_bit(rax,i64);if(!zfg)break;{{{{{i64 _il5[2]={0};{{{{{pax=&ars[1];rax=*pax;i64 rbx=rax;p64 pbx=pax;{rbx=*pax=any_to_add(rbx,any_to_dec(1,0));}}}{{pax=&_il5[0];*pax=rax;i64 rbx=rax;p64 pbx=pax;{rax=any_to_dec(100,0);*pbx=rax;}}}{{{{{i64 _lv5_0=_il5[1];_lv5_0=any_to_dec(0,0);i64 _lwok=1;if((_lv5_0&255)!=0)_lwok=0;if(_lwok){i64 _lc5_0=_lv5_0>>8;{_lc5_0=({i64 _wf=(0LL);if(_wf>36028797018963967LL||_wf<-36028797018963968LL){_lv5_0=_lc5_0<<8;goto _lw5;}_wf;});
#if defined(__clang__)
#pragma clang loop unroll_count(8)
#endif
while((((_lc5_0)<((5LL))))){_lc5_0=({i64 _wa=_lc5_0,_wb=1LL,_wr;if(__builtin_add_overflow(_wa,_wb,&_wr)||_wr>36028797018963967LL||_wr<-36028797018963968LL){_lv5_0=_lc5_0<<8;goto _lw5;}_wr;});}}_lv5_0=_lc5_0<<8;goto _ld5;}_lw5:;if(1&&(i08)_lv5_0!=-128&&(_lv5_0&255)==0){i64 _li=_lv5_0>>8;i64 _ll=5;{
#if defined(__clang__)
#pragma clang loop unroll_count(8)
#endif
while((_li<_ll)){if(_li>=36028797018963967LL){_lv5_0=cof_to_dec(_li);_lv5_0=any_to_add(_lv5_0,any_to_dec(1,0));goto _ln5;}_li++;}}_lv5_0=cof_to_dec(_li);goto _ld5;}_ln5:;{
#if defined(__clang__)
#pragma clang loop unroll_count(8)
#endif
while((val_order(_lv5_0,any_to_dec(5,0))<0)){_lv5_0=any_to_add(_lv5_0,any_to_dec(1,0));}}_ld5:;_il5[1]=_lv5_0;}}}}}}}}_ie5:;}}}}}{pax=&_il4[0];rax=*pax;i64 rbx=rax;p64 pbx=pax;{rbx=*pax=any_to_add(rbx,any_to_dec(1,0));}}}}
#include "runtime-noinline.h"
}}}}}}}_ie4:;arv=_iv4;}}{{pax=&ars[0];rax=*pax;i64 _br=rax;static i64 _bf6;i64 rbx;p64 pbx=0;if(_bf6)rbx=_bf6;else{rbx=_br;pbx=any_to_obj(rbx,1);rax=str_to_any(_s1);static i64 rsi;p64 slt;rax=any_to_key(rax,rbx,&slt,pbx,&rsi,rsi,0);pax=slt;_bf6=rax;rbx=rax;}{i64 _sv6=call_recv_get();call_recv_set(_br);i64 rsi=0;i64 rdi=1;p64 rbp=0;p64 rsp=arv+5;{{{{pax=&ars[1];rax=*pax;}rsp[0]=rax;}}}pbx=any_to_obj(rbx,1);rax=fun_to_get(pbx,x64)(rdi,rsp,pbx);call_recv_set(_sv6);}}}{{pax=&ars[0];rax=*pax;i64 _br=rax;static i64 _bf7;i64 rbx;p64 pbx=0;if(_bf7)rbx=_bf7;else{rbx=_br;pbx=any_to_obj(rbx,1);rax=str_to_any(_s1);static i64 rsi;p64 slt;rax=any_to_key(rax,rbx,&slt,pbx,&rsi,rsi,0);pax=slt;_bf7=rax;rbx=rax;}{i64 _sv7=call_recv_get();call_recv_set(_br);i64 rsi=0;i64 rdi=1;p64 rbp=0;p64 rsp=arv+5;{{{{{pax=&ars[4];rax=*pax;i64 rbx=rax;p64 pbx=0;{i64 rsi=0;i64 rdi=0;p64 rbp=0;p64 rsp=arv+6;{{}}pbx=any_to_obj(rbx,1);rax=fun2_i(rdi,rsp,pbx);
#if !defined(__clang__) || defined(__TINYC__)
rax=ally_tail_finish(rax);
#endif
}}}rsp[0]=rax;}}}pbx=any_to_obj(rbx,1);rax=fun_to_get(pbx,x64)(rdi,rsp,pbx);call_recv_set(_sv7);}}}{{pax=&ars[5];*pax=rax;i64 rbx=rax;p64 pbx=pax;{rax=any_to_dec(0,0);*pbx=rax;}}}{{{{
#include "runtime-inline.h"
{i64 rsi=0;i64 rdi=0;p64 rbp=0;{pax=&arv[6];*pax=rax;i64 rbx=rax;p64 pbx=pax;{rax=any_to_dec(0,0);*pbx=rax;}}while(1){{pax=&arv[6];rax=*pax;i64 rbx=rax;p64 pbx=pax;{rax=any_to_dec(3,0);rax=any_to_ltn(rbx,rax);}}i64 zfg=any_to_bit(rax,i64);if(!zfg)break;{{{{{i64 _il8[2]={0};{{{{{pax=&ars[1];rax=*pax;i64 rbx=rax;p64 pbx=pax;{rbx=*pax=any_to_add(rbx,any_to_dec(1,0));}}}{{pax=&_il8[0];*pax=rax;i64 rbx=rax;p64 pbx=pax;{rax=any_to_dec(100,0);*pbx=rax;}}}{{{{{i64 _lv6_0=_il8[1];_lv6_0=any_to_dec(0,0);i64 _lwok=1;if((_lv6_0&255)!=0)_lwok=0;if(_lwok){i64 _lc6_0=_lv6_0>>8;{_lc6_0=({i64 _wf=(0LL);if(_wf>36028797018963967LL||_wf<-36028797018963968LL){_lv6_0=_lc6_0<<8;goto _lw6;}_wf;});
#if defined(__clang__)
#pragma clang loop unroll_count(8)
#endif
while((((_lc6_0)<((5LL))))){_lc6_0=({i64 _wa=_lc6_0,_wb=1LL,_wr;if(__builtin_add_overflow(_wa,_wb,&_wr)||_wr>36028797018963967LL||_wr<-36028797018963968LL){_lv6_0=_lc6_0<<8;goto _lw6;}_wr;});}}_lv6_0=_lc6_0<<8;goto _ld6;}_lw6:;if(1&&(i08)_lv6_0!=-128&&(_lv6_0&255)==0){i64 _li=_lv6_0>>8;i64 _ll=5;{
#if defined(__clang__)
#pragma clang loop unroll_count(8)
#endif
while((_li<_ll)){if(_li>=36028797018963967LL){_lv6_0=cof_to_dec(_li);_lv6_0=any_to_add(_lv6_0,any_to_dec(1,0));goto _ln6;}_li++;}}_lv6_0=cof_to_dec(_li);goto _ld6;}_ln6:;{
#if defined(__clang__)
#pragma clang loop unroll_count(8)
#endif
while((val_order(_lv6_0,any_to_dec(5,0))<0)){_lv6_0=any_to_add(_lv6_0,any_to_dec(1,0));}}_ld6:;_il8[1]=_lv6_0;}}}}}}}}_ie8:;}}{{pax=&ars[5];rax=*pax;i64 rbx=rax;p64 pbx=pax;{rbx=*pax=any_to_add(rbx,any_to_dec(1,0));}}}}}}{pax=&arv[6];rax=*pax;i64 rbx=rax;p64 pbx=pax;{rbx=*pax=any_to_add(rbx,any_to_dec(1,0));}}}}
#include "runtime-noinline.h"
}}}}{{pax=&ars[0];rax=*pax;i64 _br=rax;static i64 _bf9;i64 rbx;p64 pbx=0;if(_bf9)rbx=_bf9;else{rbx=_br;pbx=any_to_obj(rbx,1);rax=str_to_any(_s1);static i64 rsi;p64 slt;rax=any_to_key(rax,rbx,&slt,pbx,&rsi,rsi,0);pax=slt;_bf9=rax;rbx=rax;}{i64 _sv9=call_recv_get();call_recv_set(_br);i64 rsi=0;i64 rdi=2;p64 rbp=0;p64 rsp=arv+6;{{{{pax=&ars[5];rax=*pax;}rsp[0]=rax;}{{pax=&ars[1];rax=*pax;}rsp[1]=rax;}}}pbx=any_to_obj(rbx,1);rax=fun_to_get(pbx,x64)(rdi,rsp,pbx);call_recv_set(_sv9);}}}}}}while(0);ally_loop_drain();return 0;}