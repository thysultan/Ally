#include "runtime.h"
static i64 _re[1];
static i64 _rs[8388608];
static unsigned char _c0[]={99,111,110,115,111,108,101,0};static i64 _s0[4]={0,(i64)_c0,(i64)(sizeof(_c0)-1),(i64)&fun_of_str};
static unsigned char _c1[]={112,114,105,110,116,0};static i64 _s1[4]={0,(i64)_c1,(i64)(sizeof(_c1)-1),(i64)&fun_of_str};
static unsigned char _c2[]={102,105,110,97,108,108,121,0};static i64 _s2[4]={0,(i64)_c2,(i64)(sizeof(_c2)-1),(i64)&fun_of_str};
static unsigned char _c3[]={97,102,116,101,114,0};static i64 _s3[4]={0,(i64)_c3,(i64)(sizeof(_c3)-1),(i64)&fun_of_str};
static unsigned char _c4[]={102,0};static i64 _s4[4]={0,(i64)_c4,(i64)(sizeof(_c4)-1),(i64)&fun_of_str};
static unsigned char _c5[]={116,0};static i64 _s5[4]={0,(i64)_c5,(i64)(sizeof(_c5)-1),(i64)&fun_of_str};
static i64 fun0(i64,p64,p64);static i64 fun0_i(i64,p64,p64);static i64 fun1(i64,p64,p64);static i64 fun1_i(i64,p64,p64);static i64 fun0_i(i64 arc,p64 arv,p64 art){art=env_to_get(art,p64);do{{{{p64 agv=arv;{{}}}{{{{{{{while(1){rax=true;i64 zfg=any_to_bit(rax,i64);if(!zfg)break;{{{{{{{{i64 tfg;volatile i64 tst=0;j64 tj1;j64 *tjp=ally_jmp;ally_jmp=&tj1;
#undef return
#define return rcx=rax;ally_longjmp(tj1,-1);
i64 tcr1=call_recv_get();switch(ally_setjmp(tj1)){case -1:tfg=-1;break;case 0:tfg=0;break;case 1:tfg=1;}if(tfg)call_recv_set(tcr1);i64 _jd9=0;if(!tst){tst=1;if(!tfg){{{{_jd9=10;goto _ju9;}}}}}
#undef return
_ju9:;i64 _jv9=rax;if(_jd9)call_recv_set(tcr1);ally_jmp=tjp;{{{{pax=&ars[0];rax=*pax;i64 _br=rax;static i64 _bf4;i64 rbx;p64 pbx=0;if(_bf4)rbx=_bf4;else{rbx=_br;pbx=any_to_obj(rbx,1);rax=str_to_any(_s1);static i64 rsi;p64 slt;rax=any_to_key(rax,rbx,&slt,pbx,&rsi,rsi,0);pax=slt;_bf4=rax;rbx=rax;}{i64 _sv4=call_recv_get();call_recv_set(_br);i64 rsi=0;i64 rdi=1;p64 rbp=0;p64 rsp=arv+0;{{{{rax=str_to_any(_s2);}rsp[0]=rax;}}}pbx=any_to_obj(rbx,1);rax=fun_to_get(pbx,x64)(rdi,rsp,pbx);call_recv_set(_sv4);}}}}}if(_jd9==10){rax=_jv9;goto _j10;}if(tfg>0)ally_throw(ally_err);if(tfg<0){rax=rcx;return rax;}}}}}}}}}}_j10:;}}}}{{pax=&ars[0];rax=*pax;i64 _br=rax;static i64 _bf5;i64 rbx;p64 pbx=0;if(_bf5)rbx=_bf5;else{rbx=_br;pbx=any_to_obj(rbx,1);rax=str_to_any(_s1);static i64 rsi;p64 slt;rax=any_to_key(rax,rbx,&slt,pbx,&rsi,rsi,0);pax=slt;_bf5=rax;rbx=rax;}{i64 _sv5=call_recv_get();call_recv_set(_br);i64 rsi=0;i64 rdi=1;p64 rbp=0;p64 rsp=arv+0;{{{{rax=str_to_any(_s3);}rsp[0]=rax;}}}pbx=any_to_obj(rbx,1);rax=fun_to_get(pbx,x64)(rdi,rsp,pbx);call_recv_set(_sv5);}}}{rax=any_to_dec(1,0);return rax;}}}}}}}while(0);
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
static i64 fun1_i(i64 arc,p64 arv,p64 art){art=env_to_get(art,p64);i64 rax=0;p64 pax=0;i08 eax=0;do{i64 rsi=0;i64 rdi=2;i64 f6[8]={0};p64 rbp=f6;p64 rsp=rbp+6;{{{p64 agv=arv;{{}}}_ts1:;{{{{{i64 _iv=(0LL);pax=&f6[6];*pax=_iv;}}{{i64 _iv=(0LL);pax=&f6[7];*pax=_iv;}}{i64 rsi=0;i64 rdi=2;i64 f7[8]={0};p64 rbp=f7;p64 rsp=rbp+6;{{{while(1){{i64 _il=({pax=&f6[7];*pax;});i64 _ir=(3LL);rax=var_to_any(_il<_ir);}i64 zfg=any_to_bit(rax,i64);if(!zfg)break;{i64 rsi=0;i64 rdi=2;i64 f8[8]={0};p64 rbp=f8;p64 rsp=rbp+6;{{{{i64 _iv=(1LL);pax=&f6[7];_iv=(i64)((u64)(*pax)+(u64)(_iv));*pax=_iv;}}{{pax=&ars[0];rax=*pax;i64 _br=rax;static i64 _bf11;i64 rbx;p64 pbx=0;if(_bf11)rbx=_bf11;else{rbx=_br;pbx=any_to_obj(rbx,1);rax=str_to_any(_s1);static i64 rsi;p64 slt;rax=any_to_key(rax,rbx,&slt,pbx,&rsi,rsi,0);pax=slt;_bf11=rax;rbx=rax;}{i64 _sv11=call_recv_get();call_recv_set(_br);i64 rsi=0;i64 rdi=1;p64 rbp=0;p64 rsp=arv+2;{{{{pax=&f6[7];rax=int_to_any(*pax);}rsp[0]=rax;}}}pbx=any_to_obj(rbx,1);rax=fun_to_get(pbx,x64)(rdi,rsp,pbx);call_recv_set(_sv11);}}}{i64 rsi=0;i64 rdi=3;i64 f9[9]={0};p64 rbp=f9;p64 rsp=rbp+6;{{{{i64 _lv7_0=f9[8];i64 _lv7_1=f6[6];_lv7_0=(0LL);i64 _lwok=1;if(_lwok){{_lv7_0=(0LL);while((((_lv7_0)<((10LL))))){_lv7_1=(i64)((u64)(_lv7_1)+(u64)(_lv7_0));if((((_lv7_0)==((3LL))))){rax=null;f9[8]=_lv7_0;f6[6]=_lv7_1;goto _j17;}_lv7_0=(i64)((u64)(_lv7_0)+(u64)(1LL));}}goto _ld7;}_lw7:;{while(((_lv7_0)<((10LL)))){_lv7_1=(i64)((u64)(_lv7_1)+(u64)(_lv7_0));if(((_lv7_0)==((3LL)))){rax=null;f9[8]=_lv7_0;f6[6]=_lv7_1;goto _j17;}_lv7_0=(i64)((u64)(_lv7_0)+(u64)(1LL));}}_ld7:;f9[8]=_lv7_0;f6[6]=_lv7_1;}}}}}{{i64 _iv=(i64)((u64)(0LL)-(u64)((100LL)));pax=&f6[6];*pax=_iv;}}}}}}_j17:;}}}}{pax=&f6[6];rax=int_to_any(*pax);return rax;}}}}}}}while(0);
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
int main(int argc, char** argv){_argc=argc;_argv=argv;art=(p64)_re;ars=(p64)_rs;ars_end=ars+sizeof(_rs)/sizeof(i64);are=(p64)_re;arv=ars+1035;do{{{{{i64 mod_v=mod_sys();p64 pbx=&mod_v;{p64 mod=any_to_obj(*pbx,1);rax=str_to_any(_s0);static i64 rsi;p64 slt;rax=any_to_key(rax,*pbx,&slt,mod,&rsi,rsi,0);pax=slt;pax=&ars[0];*pax=rax;}}}{{pax=&ars[1];*pax=rax;i64 rbx=rax;p64 pbx=pax;{rax=any_to_dec(0,0);*pbx=rax;}}}{{{{
#include "runtime-inline.h"
{i64 _lv1_0=arv[2];i64 _lv1_1=0;i64 _lv1_2=ars[1];_lv1_0=any_to_dec(0,0);if(1&&(i08)_lv1_0!=-128&&(i08)_lv1_1!=-128&&(i08)_lv1_2!=-128&&(_lv1_0&255)==0){i64 _li=_lv1_0>>8;i64 _ll=3;{while((_li<_ll)){{_lv1_1=any_to_dec(0,0);while((val_order(_lv1_1,any_to_dec(3,0))<0)){if((val_eq(_lv1_1,any_to_dec(1,0)))){goto _j2;}_lv1_2=({i64 _na=_lv1_2,_nb=any_to_dec(1,0);((i08)_na!=-128&&(i08)_nb!=-128)?num_add(_na,_nb,1):any_to_add(_na,_nb);});_lv1_1=({i64 _na=_lv1_1;((i08)_na!=-128)?num_add(_na,any_to_dec(1,0),1):any_to_add(_na,any_to_dec(1,0));});}}_j2:;if(_li>=36028797018963967LL){_lv1_0=cof_to_dec(_li);_lv1_0=any_to_add(_lv1_0,any_to_dec(1,0));goto _ln1;}_li++;}}_lv1_0=cof_to_dec(_li);goto _ld1;}_ln1:;{while((val_order(_lv1_0,any_to_dec(3,0))<0)){_lv1_1=any_to_dec(0,0);{_lv1_1=any_to_dec(0,0);while((val_order(_lv1_1,any_to_dec(3,0))<0)){if((val_eq(_lv1_1,any_to_dec(1,0)))){goto _j3;}_lv1_2=({i64 _na=_lv1_2,_nb=any_to_dec(1,0);((i08)_na!=-128&&(i08)_nb!=-128)?num_add(_na,_nb,1):any_to_add(_na,_nb);});_lv1_1=({i64 _na=_lv1_1;((i08)_na!=-128)?num_add(_na,any_to_dec(1,0),1):any_to_add(_na,any_to_dec(1,0));});}}_j3:;_lv1_0=any_to_add(_lv1_0,any_to_dec(1,0));}}_ld1:;arv[2]=_lv1_0;ars[1]=_lv1_2;}
#include "runtime-noinline.h"
}}}}{{pax=&ars[0];rax=*pax;i64 _br=rax;static i64 _bf0;i64 rbx;p64 pbx=0;if(_bf0)rbx=_bf0;else{rbx=_br;pbx=any_to_obj(rbx,1);rax=str_to_any(_s1);static i64 rsi;p64 slt;rax=any_to_key(rax,rbx,&slt,pbx,&rsi,rsi,0);pax=slt;_bf0=rax;rbx=rax;}{i64 _sv0=call_recv_get();call_recv_set(_br);i64 rsi=0;i64 rdi=1;p64 rbp=0;p64 rsp=arv+2;{{{{pax=&ars[1];rax=*pax;}rsp[0]=rax;}}}pbx=any_to_obj(rbx,1);rax=fun_to_get(pbx,x64)(rdi,rsp,pbx);call_recv_set(_sv0);}}}{{pax=&ars[2];*pax=rax;i64 rbx=rax;p64 pbx=pax;{rax=any_to_dec(0,0);*pbx=rax;}}}{{{{
#include "runtime-inline.h"
{i64 _lv3_0=ars[2];{while((val_order(_lv3_0,any_to_dec(5,0))<0)){_lv3_0=any_to_add(_lv3_0,any_to_dec(1,0));{while(any_to_bit(true,i64)){_lv3_0=any_to_add(_lv3_0,any_to_dec(10,0));rax=null;goto _j5;}}}rax=false;_j5:;}_ld3:;ars[2]=_lv3_0;}
#include "runtime-noinline.h"
}}}}{{pax=&ars[0];rax=*pax;i64 _br=rax;static i64 _bf1;i64 rbx;p64 pbx=0;if(_bf1)rbx=_bf1;else{rbx=_br;pbx=any_to_obj(rbx,1);rax=str_to_any(_s1);static i64 rsi;p64 slt;rax=any_to_key(rax,rbx,&slt,pbx,&rsi,rsi,0);pax=slt;_bf1=rax;rbx=rax;}{i64 _sv1=call_recv_get();call_recv_set(_br);i64 rsi=0;i64 rdi=1;p64 rbp=0;p64 rsp=arv+3;{{{{pax=&ars[2];rax=*pax;}rsp[0]=rax;}}}pbx=any_to_obj(rbx,1);rax=fun_to_get(pbx,x64)(rdi,rsp,pbx);call_recv_set(_sv1);}}}{{pax=&ars[3];*pax=rax;i64 rbx=rax;p64 pbx=pax;{rax=any_to_dec(20,0);*pbx=rax;}}}{{pax=&ars[4];*pax=rax;i64 rbx=rax;p64 pbx=pax;{{{{
#include "runtime-inline.h"
{i64 _lv4_0=ars[3];{while(any_to_bit(true,i64)){rax=any_to_dec(20,0);goto _j6;}rax=false;_j6:;}_ld4:;ars[3]=_lv4_0;}
#include "runtime-noinline.h"
}}}*pbx=rax;}}}{{pax=&ars[0];rax=*pax;i64 _br=rax;static i64 _bf2;i64 rbx;p64 pbx=0;if(_bf2)rbx=_bf2;else{rbx=_br;pbx=any_to_obj(rbx,1);rax=str_to_any(_s1);static i64 rsi;p64 slt;rax=any_to_key(rax,rbx,&slt,pbx,&rsi,rsi,0);pax=slt;_bf2=rax;rbx=rax;}{i64 _sv2=call_recv_get();call_recv_set(_br);i64 rsi=0;i64 rdi=1;p64 rbp=0;p64 rsp=arv+5;{{{{pax=&ars[4];rax=*pax;}rsp[0]=rax;}}}pbx=any_to_obj(rbx,1);rax=fun_to_get(pbx,x64)(rdi,rsp,pbx);call_recv_set(_sv2);}}}{{pax=&ars[5];*pax=rax;i64 rbx=rax;p64 pbx=pax;{{{{
#include "runtime-inline.h"
{{while(any_to_bit(true,i64)){{while(any_to_bit(true,i64)){rax=any_to_dec(42,0);goto _j8;}}}rax=false;_j8:;}_ld6:;}
#include "runtime-noinline.h"
}}}*pbx=rax;}}}{{pax=&ars[0];rax=*pax;i64 _br=rax;static i64 _bf3;i64 rbx;p64 pbx=0;if(_bf3)rbx=_bf3;else{rbx=_br;pbx=any_to_obj(rbx,1);rax=str_to_any(_s1);static i64 rsi;p64 slt;rax=any_to_key(rax,rbx,&slt,pbx,&rsi,rsi,0);pax=slt;_bf3=rax;rbx=rax;}{i64 _sv3=call_recv_get();call_recv_set(_br);i64 rsi=0;i64 rdi=1;p64 rbp=0;p64 rsp=arv+6;{{{{pax=&ars[5];rax=*pax;}rsp[0]=rax;}}}pbx=any_to_obj(rbx,1);rax=fun_to_get(pbx,x64)(rdi,rsp,pbx);call_recv_set(_sv3);}}}{{pax=&ars[6];*pax=rax;i64 rbx=rax;p64 pbx=pax;{{static i64 rbp[4];fun_to_set(rbp,&fun0);len_to_set(rbp,0);env_to_set(rbp,art);rax=fun_to_any(rbp);}*pbx=rax;}}}{{pax=&ars[0];rax=*pax;i64 _br=rax;static i64 _bf6;i64 rbx;p64 pbx=0;if(_bf6)rbx=_bf6;else{rbx=_br;pbx=any_to_obj(rbx,1);rax=str_to_any(_s1);static i64 rsi;p64 slt;rax=any_to_key(rax,rbx,&slt,pbx,&rsi,rsi,0);pax=slt;_bf6=rax;rbx=rax;}{i64 _sv6=call_recv_get();call_recv_set(_br);i64 rsi=0;i64 rdi=1;p64 rbp=0;p64 rsp=arv+7;{{{{{pax=&ars[6];rax=*pax;i64 rbx=rax;p64 pbx=0;{i64 rsi=0;i64 rdi=0;p64 rbp=0;p64 rsp=arv+8;{{}}pbx=any_to_obj(rbx,1);rax=fun0_i(rdi,rsp,pbx);
#if !defined(__clang__) || defined(__TINYC__)
rax=ally_tail_finish(rax);
#endif
}}}rsp[0]=rax;}}}pbx=any_to_obj(rbx,1);rax=fun_to_get(pbx,x64)(rdi,rsp,pbx);call_recv_set(_sv6);}}}{{pax=&ars[7];*pax=rax;i64 rbx=rax;p64 pbx=pax;{rax=any_to_dec(0,0);*pbx=rax;}}}{{{{
#include "runtime-inline.h"
while(1){{pax=&ars[7];rax=*pax;i64 rbx=rax;p64 pbx=pax;{rax=any_to_dec(3,0);rax=any_to_ltn(rbx,rax);}}i64 zfg=any_to_bit(rax,i64);if(!zfg)break;{{{{{pax=&ars[7];rax=*pax;i64 rbx=rax;p64 pbx=pax;{rax=any_to_dec(1,0);rax=any_to_add(rbx,rax);*pbx=rax;}}}{{{{while(1){rax=true;i64 zfg=any_to_bit(rax,i64);if(!zfg)break;{{{{{{{switch(0){default:pax=&ars[7];rax=*pax;i64 zfg=0;i64 cfg=0;i64 sfg=rax;{{{if(!cfg){rax=any_to_dec(1,0);i64 rbx=sfg;rax=any_to_cmp(rbx,rax);if(rax==true)zfg=cfg=1;}if(cfg){{i64 rbx=rax;p64 pbx=pax;{rax=null;goto _j11;break;}}break;}if(!cfg){rax=any_to_dec(2,0);i64 rbx=sfg;rax=any_to_cmp(rbx,rax);if(rax==true)zfg=cfg=1;}if(cfg){{i64 rbx=rax;p64 pbx=pax;{rax=null;goto _j12;break;}}break;}}}}if(!zfg)rax=null;}}}}}{break;}}}}}}}}}}}}_j11:;}_j12:;
#include "runtime-noinline.h"
}}}}{{pax=&ars[0];rax=*pax;i64 _br=rax;static i64 _bf7;i64 rbx;p64 pbx=0;if(_bf7)rbx=_bf7;else{rbx=_br;pbx=any_to_obj(rbx,1);rax=str_to_any(_s1);static i64 rsi;p64 slt;rax=any_to_key(rax,rbx,&slt,pbx,&rsi,rsi,0);pax=slt;_bf7=rax;rbx=rax;}{i64 _sv7=call_recv_get();call_recv_set(_br);i64 rsi=0;i64 rdi=1;p64 rbp=0;p64 rsp=arv+8;{{{{pax=&ars[7];rax=*pax;}rsp[0]=rax;}}}pbx=any_to_obj(rbx,1);rax=fun_to_get(pbx,x64)(rdi,rsp,pbx);call_recv_set(_sv7);}}}{{pax=&ars[8];*pax=rax;i64 rbx=rax;p64 pbx=pax;{rax=any_to_dec(0,0);*pbx=rax;}}}{i64 rsi=0;i64 rdi=10;i64 f3[16]={0};p64 rbp=f3;p64 rsp=rbp+6;{{{
#include "runtime-inline.h"
{i64 rsi=0;i64 rdi=0;p64 rbp=0;{{i64 rsi=0;i64 rdi=3;p64 rsp;p64 rbp=arr_lit_new(rdi,&rsp);len_to_set(rbp,rdi);{{{{rax=any_to_dec(1,0);}rsp[0]=rax;}{{rax=any_to_dec(2,0);}rsp[1]=rax;}{{rax=any_to_dec(3,0);}rsp[2]=rax;}}rax=mem_to_any(rbp);}}rsi=rax;}if(any_is_gen(rsi)){while(1){if(!gen_to_step(rsi,&rax))break;{pax=&f3[15];*pax=rax;i64 rbx=rax;p64 pbx=pax;*pbx=rax;}{i64 rsi=0;i64 rdi=10;i64 f4[16]={0};p64 rbp=f4;p64 rsp=rbp+6;{{{{{{{pax=&f3[15];rax=*pax;i64 rbx=rax;p64 pbx=pax;{rax=any_to_dec(2,0);rax=any_to_cmp(rbx,rax);}}i64 zfg=any_to_bit(rax,i64);if(zfg){{{{goto _j13;}}}}}}}}{{pax=&ars[8];rax=*pax;i64 rbx=rax;p64 pbx=pax;{pax=&f3[15];rax=*pax;rax=any_to_add(rbx,rax);*pbx=rax;}}}}}}_j13:;}}else{rbp=any_to_plain(rsi);while(1){if(rdi>=len_to_get(rbp,i64))break;rax=key_of_obj(rbp,rdi++,rsi);{pax=&f3[15];*pax=rax;i64 rbx=rax;p64 pbx=pax;*pbx=rax;}{i64 rsi=0;i64 rdi=10;i64 f5[16]={0};p64 rbp=f5;p64 rsp=rbp+6;{{{{{{{pax=&f3[15];rax=*pax;i64 rbx=rax;p64 pbx=pax;{rax=any_to_dec(2,0);rax=any_to_cmp(rbx,rax);}}i64 zfg=any_to_bit(rax,i64);if(zfg){{{{goto _j14;}}}}}}}}{{pax=&ars[8];rax=*pax;i64 rbx=rax;p64 pbx=pax;{pax=&f3[15];rax=*pax;rax=any_to_add(rbx,rax);*pbx=rax;}}}}}}_j14:;}}}
#include "runtime-noinline.h"
}}}}{{pax=&ars[0];rax=*pax;i64 _br=rax;static i64 _bf8;i64 rbx;p64 pbx=0;if(_bf8)rbx=_bf8;else{rbx=_br;pbx=any_to_obj(rbx,1);rax=str_to_any(_s1);static i64 rsi;p64 slt;rax=any_to_key(rax,rbx,&slt,pbx,&rsi,rsi,0);pax=slt;_bf8=rax;rbx=rax;}{i64 _sv8=call_recv_get();call_recv_set(_br);i64 rsi=0;i64 rdi=1;p64 rbp=0;p64 rsp=arv+9;{{{{pax=&ars[8];rax=*pax;}rsp[0]=rax;}}}pbx=any_to_obj(rbx,1);rax=fun_to_get(pbx,x64)(rdi,rsp,pbx);call_recv_set(_sv8);}}}{{pax=&ars[9];*pax=rax;i64 rbx=rax;p64 pbx=pax;{rax=any_to_dec(0,0);*pbx=rax;}}}{{{{
#include "runtime-inline.h"
while(1){{pax=&ars[9];rax=*pax;i64 rbx=rax;p64 pbx=pax;{rax=any_to_dec(3,0);rax=any_to_ltn(rbx,rax);}}i64 zfg=any_to_bit(rax,i64);if(!zfg)break;{{{{{pax=&ars[9];rax=*pax;i64 rbx=rax;p64 pbx=pax;{rax=any_to_dec(1,0);rax=any_to_add(rbx,rax);*pbx=rax;}}}{{{{{i64 tfg;volatile i64 tst=0;j64 tj1;j64 *tjp=ally_jmp;ally_jmp=&tj1;
#undef return
#define return rcx=rax;ally_longjmp(tj1,-1);
i64 tcr1=call_recv_get();switch(ally_setjmp(tj1)){case -1:tfg=-1;break;case 0:tfg=0;break;case 1:tfg=1;}if(tfg)call_recv_set(tcr1);i64 _jd15=0;if(!tst){tst=1;if(!tfg){{{{{{{{pax=&ars[9];rax=*pax;i64 rbx=rax;p64 pbx=pax;{rax=any_to_dec(2,0);rax=any_to_cmp(rbx,rax);}}i64 zfg=any_to_bit(rax,i64);if(zfg){{{{_jd15=16;goto _ju15;}}}}}}}}}}}}
#undef return
_ju15:;i64 _jv15=rax;if(_jd15)call_recv_set(tcr1);ally_jmp=tjp;{{{{pax=&ars[0];rax=*pax;i64 _br=rax;static i64 _bf9;i64 rbx;p64 pbx=0;if(_bf9)rbx=_bf9;else{rbx=_br;pbx=any_to_obj(rbx,1);rax=str_to_any(_s1);static i64 rsi;p64 slt;rax=any_to_key(rax,rbx,&slt,pbx,&rsi,rsi,0);pax=slt;_bf9=rax;rbx=rax;}{i64 _sv9=call_recv_get();call_recv_set(_br);i64 rsi=0;i64 rdi=1;p64 rbp=0;p64 rsp=arv+0;{{{{{rax=str_to_any(_s4);i64 rbx=rax;p64 pbx=pax;{pax=&ars[9];rax=*pax;rax=any_to_add(rbx,rax);}}}rsp[0]=rax;}}}pbx=any_to_obj(rbx,1);rax=fun_to_get(pbx,x64)(rdi,rsp,pbx);call_recv_set(_sv9);}}}}}if(_jd15==16){rax=_jv15;goto _j16;}if(tfg>0)ally_throw(ally_err);if(tfg<0){rax=rcx;return rax;}}}}}}}}}_j16:;}
#include "runtime-noinline.h"
}}}}{{pax=&ars[0];rax=*pax;i64 _br=rax;static i64 _bf10;i64 rbx;p64 pbx=0;if(_bf10)rbx=_bf10;else{rbx=_br;pbx=any_to_obj(rbx,1);rax=str_to_any(_s1);static i64 rsi;p64 slt;rax=any_to_key(rax,rbx,&slt,pbx,&rsi,rsi,0);pax=slt;_bf10=rax;rbx=rax;}{i64 _sv10=call_recv_get();call_recv_set(_br);i64 rsi=0;i64 rdi=1;p64 rbp=0;p64 rsp=arv+10;{{{{{rax=str_to_any(_s5);i64 rbx=rax;p64 pbx=pax;{pax=&ars[9];rax=*pax;rax=any_to_add(rbx,rax);}}}rsp[0]=rax;}}}pbx=any_to_obj(rbx,1);rax=fun_to_get(pbx,x64)(rdi,rsp,pbx);call_recv_set(_sv10);}}}{{pax=&ars[10];*pax=rax;i64 rbx=rax;p64 pbx=pax;{{p64 rbp=new_to_get(0,8);blk_kind_set(rbp,KIND_FUN);fun_to_set(rbp,&fun1);len_to_set(rbp,0);env_to_set(rbp,art);rax=fun_to_any(rbp);}*pbx=rax;}}}{{pax=&ars[0];rax=*pax;i64 _br=rax;static i64 _bf12;i64 rbx;p64 pbx=0;if(_bf12)rbx=_bf12;else{rbx=_br;pbx=any_to_obj(rbx,1);rax=str_to_any(_s1);static i64 rsi;p64 slt;rax=any_to_key(rax,rbx,&slt,pbx,&rsi,rsi,0);pax=slt;_bf12=rax;rbx=rax;}{i64 _sv12=call_recv_get();call_recv_set(_br);i64 rsi=0;i64 rdi=1;p64 rbp=0;p64 rsp=arv+11;{{{{{pax=&ars[10];rax=*pax;i64 rbx=rax;p64 pbx=0;{i64 rsi=0;i64 rdi=0;p64 rbp=0;p64 rsp=arv+12;{{}}pbx=any_to_obj(rbx,1);rax=fun1_i(rdi,rsp,pbx);
#if !defined(__clang__) || defined(__TINYC__)
rax=ally_tail_finish(rax);
#endif
}}}rsp[0]=rax;}}}pbx=any_to_obj(rbx,1);rax=fun_to_get(pbx,x64)(rdi,rsp,pbx);call_recv_set(_sv12);}}}}}}while(0);ally_loop_drain();return 0;}