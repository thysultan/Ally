#include "runtime.h"
static i64 _re[1];
static i64 _rs[8388608];
static unsigned char _c0[]={99,111,110,115,111,108,101,0};static i64 _s0[4]={0,(i64)_c0,(i64)(sizeof(_c0)-1),(i64)&fun_of_str};
static unsigned char _c1[]={114,101,102,0};static i64 _s1[4]={0,(i64)_c1,(i64)(sizeof(_c1)-1),(i64)&fun_of_str};
static unsigned char _c2[]={97,103,101,0};static i64 _s2[4]={0,(i64)_c2,(i64)(sizeof(_c2)-1),(i64)&fun_of_str};
static unsigned char _c3[]={112,114,105,110,116,0};static i64 _s3[4]={0,(i64)_c3,(i64)(sizeof(_c3)-1),(i64)&fun_of_str};
static unsigned char _c4[]={114,0};static i64 _s4[4]={0,(i64)_c4,(i64)(sizeof(_c4)-1),(i64)&fun_of_str};
static i64 _st0[14] __attribute__((section("__DATA,__allyst"), aligned(16)));
static i64 fun0(i64,p64,p64);static i64 fun0_i(i64,p64,p64);static i64 fun1(i64,p64,p64);static i64 fun1_i(i64,p64,p64);static i64 fun2(i64,p64,p64);static i64 fun2_i(i64,p64,p64);static i64 fun3(i64,p64,p64);static i64 fun3_i(i64,p64,p64);static i64 fun4(i64,p64,p64);static i64 fun4_i(i64,p64,p64);static i64 fun5(i64,p64,p64);static i64 fun5_i(i64,p64,p64);static i64 fun6(i64,p64,p64);static i64 fun6_i(i64,p64,p64);static i64 _ls0;static i64 _ls1;static i64 _ls2;static i64 _ls3;static i64 fun0_i(i64 arc,p64 arv,p64 art){art=env_to_get(art,p64);i64 rax=0;p64 pax=0;i08 eax=0;do{{{{p64 agv=arv;{{{rax=0<arc?agv[0]:null;{i64 rbx=rax;p64 pbx=pax;{{pax=&arv[0];*pax=rax;}rbx=any_to_pat(0,arc-1,agv);rax=*pax=rbx;}}}{rax=arc-1>=0?agv[arc-1]:null;pax=&arv[1];*pax=rax;}}}}{{{{i64 rsi=0;i64 rdi=2;p64 rsp;p64 rbp=arr_lit_new(rdi,&rsp);len_to_set(rbp,rdi);{{{{pax=&arv[0];rax=*pax;}rsp[0]=rax;}{{pax=&arv[1];rax=*pax;}rsp[1]=rax;}}rax=mem_to_any(rbp);}}}}}}}}while(0);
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
static i64 fun1_i(i64 arc,p64 arv,p64 art){art=env_to_get(art,p64);i64 rax=0;p64 pax=0;i08 eax=0;do{{{{p64 agv=arv;{{{rax=0<arc?agv[0]:null;pax=&arv[0];*pax=rax;}{rax=1<arc?agv[1]:null;{i64 rbx=rax;p64 pbx=pax;{{pax=&arv[1];*pax=rax;}rbx=any_to_pat(1,arc-0,agv);rax=*pax=rbx;}}}}}}{{{{i64 rsi=0;i64 rdi=2;p64 rsp;p64 rbp=arr_lit_new(rdi,&rsp);len_to_set(rbp,rdi);{{{{pax=&arv[0];rax=*pax;}rsp[0]=rax;}{{pax=&arv[1];rax=*pax;}rsp[1]=rax;}}rax=mem_to_any(rbp);}}}}}}}}while(0);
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
static i64 fun2_i(i64 arc,p64 arv,p64 art){art=env_to_get(art,p64);i64 rax=0;p64 pax=0;i08 eax=0;do{{{{i64 agn=arc>2?arc:2;i64 ags[agn+1];for(i64 i=0;i<agn;i++)ags[i]=i<arc?arv[i]:null;p64 agv=ags;{{{rax=0<arc?agv[0]:null;{p64 dsv=any_to_obj(rax,1);i64 dsc=len_to_get(dsv,i64);i64 rbx=rax;p64 pbx=dsv;{rax=str_to_any(_s1);static i64 rsi;p64 slt;rax=any_to_key(rax,rbx,&slt,pbx,&rsi,rsi,0);pax=slt;pax=&arv[0];*pax=rax;}{rax=str_to_any(_s2);static i64 rsi;p64 slt;rax=any_to_key(rax,rbx,&slt,pbx,&rsi,rsi,0);pax=slt;pax=&arv[1];*pax=rax;{pax=&arv[1];*pax=rax;i64 rbx=rax;p64 pbx=pax;{if(rax==null){rax=any_to_dec(1,0);*pbx=rax;}}}}}}{rax=1<arc?agv[1]:null;pax=&arv[2];*pax=rax;}}}}{{{{i64 rsi=0;i64 rdi=3;p64 rsp;p64 rbp=arr_lit_new(rdi,&rsp);len_to_set(rbp,rdi);{{{{pax=&arv[0];rax=*pax;}rsp[0]=rax;}{{pax=&arv[1];rax=*pax;}rsp[1]=rax;}{{pax=&arv[2];rax=*pax;}rsp[2]=rax;}}rax=mem_to_any(rbp);}}}}}}}}while(0);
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
static i64 fun3_i(i64 arc,p64 arv,p64 art){art=env_to_get(art,p64);i64 rax=0;p64 pax=0;i08 eax=0;do{{{{i64 agn=arc>2?arc:2;i64 ags[agn+1];for(i64 i=0;i<agn;i++)ags[i]=i<arc?arv[i]:null;p64 agv=ags;{{{rax=0<arc?agv[0]:null;{p64 dsv=any_to_obj(rax,1);i64 dsc=len_to_get(dsv,i64);i64 rbx=rax;p64 pbx=dsv;{rax=str_to_any(_s1);static i64 rsi;p64 slt;rax=any_to_key(rax,rbx,&slt,pbx,&rsi,rsi,0);pax=slt;pax=&arv[0];*pax=rax;}{rax=str_to_any(_s2);static i64 rsi;p64 slt;rax=any_to_key(rax,rbx,&slt,pbx,&rsi,rsi,0);pax=slt;pax=&arv[1];*pax=rax;{pax=&arv[1];*pax=rax;i64 rbx=rax;p64 pbx=pax;{if(rax==null){rax=any_to_dec(1,0);*pbx=rax;}}}}}}{rax=1<arc?agv[1]:null;pax=&arv[2];*pax=rax;}}}}{i64 rsi=0;i64 rdi=3;p64 rsp;p64 rbp=arr_lit_new(rdi,&rsp);len_to_set(rbp,rdi);{{{{pax=&arv[0];rax=*pax;}rsp[0]=rax;}{{pax=&arv[1];rax=*pax;}rsp[1]=rax;}{{pax=&arv[2];rax=*pax;}rsp[2]=rax;}}rax=mem_to_any(rbp);}}}}}while(0);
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
static i64 fun4_i(i64 arc,p64 arv,p64 art){art=env_to_get(art,p64);i64 rax=0;p64 pax=0;i08 eax=0;do{{{{i64 agn=arc>1?arc:1;i64 ags[agn+1];for(i64 i=0;i<agn;i++)ags[i]=i<arc?arv[i]:null;p64 agv=ags;{{{rax=0<arc?agv[0]:null;{p64 dsv=any_to_obj(rax,1);i64 dsc=len_to_get(dsv,i64);i64 rbx=rax;p64 pbx=dsv;{rax=str_to_any(_s1);static i64 rsi;p64 slt;rax=any_to_key(rax,rbx,&slt,pbx,&rsi,rsi,0);pax=slt;pax=&arv[0];*pax=rax;}{rax=str_to_any(_s2);static i64 rsi;p64 slt;rax=any_to_key(rax,rbx,&slt,pbx,&rsi,rsi,0);pax=slt;pax=&arv[1];*pax=rax;}}}}}}{i64 rsi=0;i64 rdi=2;p64 rsp;p64 rbp=arr_lit_new(rdi,&rsp);len_to_set(rbp,rdi);{{{{pax=&arv[0];rax=*pax;}rsp[0]=rax;}{{pax=&arv[1];rax=*pax;}rsp[1]=rax;}}rax=mem_to_any(rbp);}}}}}while(0);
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
static i64 fun5_i(i64 arc,p64 arv,p64 art){art=env_to_get(art,p64);i64 rax=0;p64 pax=0;i08 eax=0;do{{{{p64 agv=arv;{{{rax=0<arc?agv[0]:null;{pax=&arv[0];*pax=rax;i64 rbx=rax;p64 pbx=pax;{if(rax==null){rax=any_to_dec(1,0);*pbx=rax;}}}}}}}{pax=&arv[0];rax=*pax;}}}}while(0);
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
static i64 fun6_i(i64 arc,p64 arv,p64 art){art=env_to_get(art,p64);i64 rax=0;p64 pax=0;i08 eax=0;do{{{{p64 agv=arv;{{{rax=0<arc?agv[0]:null;{pax=&arv[0];*pax=rax;i64 rbx=rax;p64 pbx=pax;{if(rax==null){rax=any_to_dec(2,0);*pbx=rax;}}}}}}}{{pax=&arv[0];rax=*pax;i64 rbx=rax;p64 pbx=pax;{rax=any_to_dec(10,0);rax=any_to_mul(rbx,rax);}}}}}}while(0);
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

#include "runtime-noinline.h"
int main(int argc, char** argv){i64 rax=0;p64 pax=0;i08 eax=0;_argc=argc;_argv=argv;art=(p64)_re;ars=(p64)_rs;ars_end=ars+sizeof(_rs)/sizeof(i64);are=(p64)_re;arv=ars+1032;{i64 rdi=1;p64 rsp;p64 rbp=sub_lit_new(rdi,&rsp);rsp[2]=str_to_any(_s1);_ls0=sub_shape_new(rbp);}{i64 rdi=2;p64 rsp;p64 rbp=sub_lit_new(rdi,&rsp);rsp[2]=str_to_any(_s1);rsp[3]=str_to_any(_s2);_ls1=sub_shape_new(rbp);}{i64 rdi=1;p64 rsp;p64 rbp=sub_lit_new(rdi,&rsp);rsp[2]=str_to_any(_s1);_ls2=sub_shape_new(rbp);}{i64 rdi=2;p64 rsp;p64 rbp=sub_lit_new(rdi,&rsp);rsp[2]=str_to_any(_s1);rsp[3]=str_to_any(_s2);_ls3=sub_shape_new(rbp);}sub_static_obj(_st0,1);do{{{{{i64 mod_v=mod_sys();p64 pbx=&mod_v;{p64 mod=any_to_obj(*pbx,1);rax=str_to_any(_s0);static i64 rsi;p64 slt;rax=any_to_key(rax,*pbx,&slt,mod,&rsi,rsi,0);pax=slt;pax=&ars[0];*pax=rax;}}}{{pax=&ars[1];*pax=rax;i64 rbx=rax;p64 pbx=pax;{{static i64 rbp[4];fun_to_set(rbp,&fun0);len_to_set(rbp,2);env_to_set(rbp,art);rax=fun_to_any(rbp);}*pbx=rax;}}}{{pax=&ars[2];*pax=rax;i64 rbx=rax;p64 pbx=pax;{{static i64 rbp[4];fun_to_set(rbp,&fun1);len_to_set(rbp,2);env_to_set(rbp,art);rax=fun_to_any(rbp);}*pbx=rax;}}}{{pax=&ars[3];*pax=rax;i64 rbx=rax;p64 pbx=pax;{{static i64 rbp[4];fun_to_set(rbp,&fun2);len_to_set(rbp,2);env_to_set(rbp,art);rax=fun_to_any(rbp);}*pbx=rax;}}}{{pax=&ars[4];*pax=rax;i64 rbx=rax;p64 pbx=pax;{{static i64 rbp[4];fun_to_set(rbp,&fun3);len_to_set(rbp,2);env_to_set(rbp,art);rax=fun_to_any(rbp);}*pbx=rax;}}}{{pax=&ars[5];*pax=rax;i64 rbx=rax;p64 pbx=pax;{{static i64 rbp[4];fun_to_set(rbp,&fun4);len_to_set(rbp,1);env_to_set(rbp,art);rax=fun_to_any(rbp);}*pbx=rax;}}}{{pax=&ars[6];*pax=rax;i64 rbx=rax;p64 pbx=pax;{{static i64 rbp[4];fun_to_set(rbp,&fun5);len_to_set(rbp,1);env_to_set(rbp,art);rax=fun_to_any(rbp);}*pbx=rax;}}}{{pax=&ars[7];*pax=rax;i64 rbx=rax;p64 pbx=pax;{{static i64 rbp[4];fun_to_set(rbp,&fun6);len_to_set(rbp,1);env_to_set(rbp,art);rax=fun_to_any(rbp);}*pbx=rax;}}}{{pax=&ars[0];rax=*pax;i64 _br=rax;static i64 _bf0;i64 rbx;p64 pbx=0;if(_bf0)rbx=_bf0;else{rbx=_br;pbx=any_to_obj(rbx,1);rax=str_to_any(_s3);static i64 rsi;p64 slt;rax=any_to_key(rax,rbx,&slt,pbx,&rsi,rsi,0);pax=slt;_bf0=rax;rbx=rax;}{i64 _sv0=call_recv_get();call_recv_set(_br);i64 rsi=0;i64 rdi=4;p64 rbp=0;p64 rsp=arv+8;{{{{{pax=&ars[1];rax=*pax;i64 rbx=rax;p64 pbx=0;{i64 rsi=0;i64 rdi=3;p64 rbp=0;p64 rsp=arv+12;{{{{rax=any_to_dec(1,0);}rsp[0]=rax;}{{rax=any_to_dec(2,0);}rsp[1]=rax;}{{rax=any_to_dec(3,0);}rsp[2]=rax;}}}pbx=any_to_obj(rbx,1);rax=fun0_i(rdi,rsp,pbx);
#if !defined(__clang__) || defined(__TINYC__)
rax=ally_tail_finish(rax);
#endif
}}}rsp[0]=rax;}{{{pax=&ars[2];rax=*pax;i64 rbx=rax;p64 pbx=0;{i64 rsi=0;i64 rdi=3;p64 rbp=0;p64 rsp=arv+12;{{{{rax=any_to_dec(1,0);}rsp[0]=rax;}{{rax=any_to_dec(2,0);}rsp[1]=rax;}{{rax=any_to_dec(3,0);}rsp[2]=rax;}}}pbx=any_to_obj(rbx,1);rax=fun1_i(rdi,rsp,pbx);
#if !defined(__clang__) || defined(__TINYC__)
rax=ally_tail_finish(rax);
#endif
}}}rsp[1]=rax;}{{{pax=&ars[1];rax=*pax;i64 rbx=rax;p64 pbx=0;{i64 rsi=0;i64 rdi=0;p64 rbp=0;p64 rsp=arv+12;{{}}pbx=any_to_obj(rbx,1);rax=fun0_i(rdi,rsp,pbx);
#if !defined(__clang__) || defined(__TINYC__)
rax=ally_tail_finish(rax);
#endif
}}}rsp[2]=rax;}{{{pax=&ars[2];rax=*pax;i64 rbx=rax;p64 pbx=0;{i64 rsi=0;i64 rdi=1;p64 rbp=0;p64 rsp=arv+12;{{{{rax=any_to_dec(1,0);}rsp[0]=rax;}}}pbx=any_to_obj(rbx,1);rax=fun1_i(rdi,rsp,pbx);
#if !defined(__clang__) || defined(__TINYC__)
rax=ally_tail_finish(rax);
#endif
}}}rsp[3]=rax;}}}pbx=any_to_obj(rbx,1);rax=fun_to_get(pbx,x64)(rdi,rsp,pbx);call_recv_set(_sv0);}}}{{pax=&ars[0];rax=*pax;i64 _br=rax;static i64 _bf1;i64 rbx;p64 pbx=0;if(_bf1)rbx=_bf1;else{rbx=_br;pbx=any_to_obj(rbx,1);rax=str_to_any(_s3);static i64 rsi;p64 slt;rax=any_to_key(rax,rbx,&slt,pbx,&rsi,rsi,0);pax=slt;_bf1=rax;rbx=rax;}{i64 _sv1=call_recv_get();call_recv_set(_br);i64 rsi=0;i64 rdi=2;p64 rbp=0;p64 rsp=arv+8;{{{{{pax=&ars[3];rax=*pax;i64 rbx=rax;p64 pbx=0;{i64 rsi=0;i64 rdi=2;p64 rbp=0;p64 rsp=arv+10;{{{{i64 rsi=0;i64 rdi=1;p64 rsp;p64 rbp=sub_lit_new(rdi,&rsp);env_to_set(rbp,art);p64 art=rbp;{{{{pax=&rsp[0];*pax=rax;rax=str_to_any(_s1);pax[2]=rax;i64 rbx=rax;p64 pbx=pax;{rax=str_to_any(_s4);*pbx=rax;}}}}env_to_set(rbp,0);rbp[0]=_ls0;rax=sub_to_any(rbp);}}rsp[0]=rax;}{{rax=any_to_dec(3,0);}rsp[1]=rax;}}}pbx=any_to_obj(rbx,1);rax=fun2_i(rdi,rsp,pbx);
#if !defined(__clang__) || defined(__TINYC__)
rax=ally_tail_finish(rax);
#endif
}}}rsp[0]=rax;}{{{pax=&ars[3];rax=*pax;i64 rbx=rax;p64 pbx=0;{i64 rsi=0;i64 rdi=2;p64 rbp=0;p64 rsp=arv+10;{{{{i64 rsi=0;i64 rdi=2;p64 rsp;p64 rbp=sub_lit_new(rdi,&rsp);env_to_set(rbp,art);p64 art=rbp;{{{{pax=&rsp[0];*pax=rax;rax=str_to_any(_s1);pax[2]=rax;i64 rbx=rax;p64 pbx=pax;{rax=str_to_any(_s4);*pbx=rax;}}}{{pax=&rsp[1];*pax=rax;rax=str_to_any(_s2);pax[2]=rax;i64 rbx=rax;p64 pbx=pax;{rax=any_to_dec(9,0);*pbx=rax;}}}}env_to_set(rbp,0);rbp[0]=_ls1;rax=sub_to_any(rbp);}}rsp[0]=rax;}{{rax=any_to_dec(3,0);}rsp[1]=rax;}}}pbx=any_to_obj(rbx,1);rax=fun2_i(rdi,rsp,pbx);
#if !defined(__clang__) || defined(__TINYC__)
rax=ally_tail_finish(rax);
#endif
}}}rsp[1]=rax;}}}pbx=any_to_obj(rbx,1);rax=fun_to_get(pbx,x64)(rdi,rsp,pbx);call_recv_set(_sv1);}}}{{pax=&ars[0];rax=*pax;i64 _br=rax;static i64 _bf2;i64 rbx;p64 pbx=0;if(_bf2)rbx=_bf2;else{rbx=_br;pbx=any_to_obj(rbx,1);rax=str_to_any(_s3);static i64 rsi;p64 slt;rax=any_to_key(rax,rbx,&slt,pbx,&rsi,rsi,0);pax=slt;_bf2=rax;rbx=rax;}{i64 _sv2=call_recv_get();call_recv_set(_br);i64 rsi=0;i64 rdi=2;p64 rbp=0;p64 rsp=arv+8;{{{{{pax=&ars[4];rax=*pax;i64 rbx=rax;p64 pbx=0;{i64 rsi=0;i64 rdi=2;p64 rbp=0;p64 rsp=arv+10;{{{{i64 rsi=0;i64 rdi=1;p64 rsp;p64 rbp=sub_lit_new(rdi,&rsp);env_to_set(rbp,art);p64 art=rbp;{{{{pax=&rsp[0];*pax=rax;rax=str_to_any(_s1);pax[2]=rax;i64 rbx=rax;p64 pbx=pax;{rax=any_to_dec(1,0);*pbx=rax;}}}}env_to_set(rbp,0);rbp[0]=_ls2;rax=sub_to_any(rbp);}}rsp[0]=rax;}{{rax=any_to_dec(3,0);}rsp[1]=rax;}}}pbx=any_to_obj(rbx,1);rax=fun3_i(rdi,rsp,pbx);
#if !defined(__clang__) || defined(__TINYC__)
rax=ally_tail_finish(rax);
#endif
}}}rsp[0]=rax;}{{{pax=&ars[5];rax=*pax;i64 rbx=rax;p64 pbx=0;{i64 rsi=0;i64 rdi=1;p64 rbp=0;p64 rsp=arv+10;{{{{i64 rsi=0;i64 rdi=2;p64 rsp;p64 rbp=sub_lit_new(rdi,&rsp);env_to_set(rbp,art);p64 art=rbp;{{{{pax=&rsp[0];*pax=rax;rax=str_to_any(_s1);pax[2]=rax;i64 rbx=rax;p64 pbx=pax;{rax=any_to_dec(1,0);*pbx=rax;}}}{{pax=&rsp[1];*pax=rax;rax=str_to_any(_s2);pax[2]=rax;i64 rbx=rax;p64 pbx=pax;{rax=any_to_dec(2,0);*pbx=rax;}}}}env_to_set(rbp,0);rbp[0]=_ls3;rax=sub_to_any(rbp);}}rsp[0]=rax;}}}pbx=any_to_obj(rbx,1);rax=fun4_i(rdi,rsp,pbx);
#if !defined(__clang__) || defined(__TINYC__)
rax=ally_tail_finish(rax);
#endif
}}}rsp[1]=rax;}}}pbx=any_to_obj(rbx,1);rax=fun_to_get(pbx,x64)(rdi,rsp,pbx);call_recv_set(_sv2);}}}{{pax=&ars[0];rax=*pax;i64 _br=rax;static i64 _bf3;i64 rbx;p64 pbx=0;if(_bf3)rbx=_bf3;else{rbx=_br;pbx=any_to_obj(rbx,1);rax=str_to_any(_s3);static i64 rsi;p64 slt;rax=any_to_key(rax,rbx,&slt,pbx,&rsi,rsi,0);pax=slt;_bf3=rax;rbx=rax;}{i64 _sv3=call_recv_get();call_recv_set(_br);i64 rsi=0;i64 rdi=4;p64 rbp=0;p64 rsp=arv+8;{{{{{pax=&ars[6];rax=*pax;i64 rbx=rax;p64 pbx=0;{i64 rsi=0;i64 rdi=0;p64 rbp=0;p64 rsp=arv+12;{{}}pbx=any_to_obj(rbx,1);rax=fun5_i(rdi,rsp,pbx);
#if !defined(__clang__) || defined(__TINYC__)
rax=ally_tail_finish(rax);
#endif
}}}rsp[0]=rax;}{{{pax=&ars[6];rax=*pax;i64 rbx=rax;p64 pbx=0;{i64 rsi=0;i64 rdi=1;p64 rbp=0;p64 rsp=arv+12;{{{{rax=any_to_dec(7,0);}rsp[0]=rax;}}}pbx=any_to_obj(rbx,1);rax=fun5_i(rdi,rsp,pbx);
#if !defined(__clang__) || defined(__TINYC__)
rax=ally_tail_finish(rax);
#endif
}}}rsp[1]=rax;}{{{pax=&ars[7];rax=*pax;i64 rbx=rax;p64 pbx=0;{i64 rsi=0;i64 rdi=0;p64 rbp=0;p64 rsp=arv+12;{{}}pbx=any_to_obj(rbx,1);rax=fun6_i(rdi,rsp,pbx);
#if !defined(__clang__) || defined(__TINYC__)
rax=ally_tail_finish(rax);
#endif
}}}rsp[2]=rax;}{{{pax=&ars[7];rax=*pax;i64 rbx=rax;p64 pbx=0;{i64 rsi=0;i64 rdi=1;p64 rbp=0;p64 rsp=arv+12;{{{{rax=any_to_dec(3,0);}rsp[0]=rax;}}}pbx=any_to_obj(rbx,1);rax=fun6_i(rdi,rsp,pbx);
#if !defined(__clang__) || defined(__TINYC__)
rax=ally_tail_finish(rax);
#endif
}}}rsp[3]=rax;}}}pbx=any_to_obj(rbx,1);rax=fun_to_get(pbx,x64)(rdi,rsp,pbx);call_recv_set(_sv3);}}}}}}while(0);ally_loop_drain();return 0;}