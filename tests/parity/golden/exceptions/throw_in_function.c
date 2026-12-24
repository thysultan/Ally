#include "runtime.c"
static i64 _re[1];
static i64 _rs[8388608];
static c32 _c0[]=U"console";static i64 _s0[4]={0,(i64)_c0,(i64)(sizeof(_c0)/sizeof(c32)-1),(i64)&fun_of_str};
static c32 _c1[]=U"deep";static i64 _s1[4]={0,(i64)_c1,(i64)(sizeof(_c1)/sizeof(c32)-1),(i64)&fun_of_str};
static c32 _c2[]=U"print";static i64 _s2[4]={0,(i64)_c2,(i64)(sizeof(_c2)/sizeof(c32)-1),(i64)&fun_of_str};
static i64 fun0(i64,p64,p64);static i64 fun0(i64 arc,p64 arv,p64 art){art=env_to_get(art,p64);do{{{{i64 agn=arc>0?arc:0;i64 ags[agn+1];for(i64 i=0;i<agn;i++)ags[i]=i<arc?arv[i]:null;{{}}}{{{{rax=str_to_any(_s1);ally_throw(rax);}}}}}}}while(0);return rax;}int main(int argc, char** argv){_argc=argc;_argv=argv;art=(p64)_re;ars=(p64)_rs;are=(p64)_re;arv=ars+1026;do{{{{{i64 mod_v=mod_sys();p64 pbx=&mod_v;{p64 mod=any_to_obj(*pbx,1);rax=str_to_any(_s0);static i64 rsi;pax=&nop;rax=any_to_key(rax,*pbx,&pax,mod,&rsi,rsi,0);pax=&ars[0];*pax=rax;}}}{{pax=&ars[1];*pax=rax;i64 rbx=rax;p64 pbx=pax;{{static i64 rbp[4];fun_to_set(rbp,&fun0);len_to_set(rbp,0);env_to_set(rbp,art);rax=fun_to_any(rbp);}*pbx=rax;}}}{i64 rsi=0;i64 rdi=1;i64 rbq[7]={0};p64 rbp=rbq;rbq[4]=8;p64 rsp=rbq+6;mem_to_set(rbp,rsp);len_to_set(rbp,rdi);env_to_set(rbp,art);p64 art=rbp;{{{{i64 tfg;j64 rsi;j64 *rdi=ally_jmp;ally_jmp=&rsi;
#undef return
#define return rcx=rax;longjmp(rsi,-1);
switch(setjmp(rsi)){case -1:tfg=-1;break;case 0:tfg=0;break;case 1:tfg=1;}if(!tfg){{{{{pax=&ars[1];rax=*pax;i64 rbx=rax;p64 pbx=pax;{i64 rsi=0;i64 rdi=0;p64 rbp=0;p64 rsp=arv+0;{{}}pbx=any_to_obj(rbx,1);rax=fun_to_get(pbx,x64)(rdi,rsp,pbx);}}}}}}
#undef return
ally_jmp=rdi;if(tfg>0){rax=ally_err;pax=art;eax=0;while(eax--)pax=env_to_get(pax,p64);pax=&mem_to_get(pax,p64)[0];*pax=rax;tfg=0;{{{{{pax=&ars[0];rax=*pax;i64 rbx=rax;p64 pbx=pax;{rax=str_to_any(_s2);pbx=any_to_obj(rbx,1);static i64 rsi;pax=&nop;rax=any_to_key(rax,rbx,&pax,pbx,&rsi,rsi,0);}}i64 rbx=rax;p64 pbx=pax;{i64 rsi=0;i64 rdi=1;p64 rbp=0;p64 rsp=arv+0;{{{{pax=art;eax=0;while(eax--)pax=env_to_get(pax,p64);pax=&mem_to_get(pax,p64)[0];rax=*pax;}rsp[0]=rax;}}}pbx=any_to_obj(rbx,1);rax=fun_to_get(pbx,x64)(rdi,rsp,pbx);}}}}}}if(tfg>0)ally_throw(ally_err);}}}}}}}}while(0);return 0;}