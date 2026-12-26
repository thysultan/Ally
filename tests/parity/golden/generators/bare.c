#include "runtime.h"
static i64 _re[1];
static i64 _rs[8388608];
static c32 _c0[]={99,111,110,115,111,108,101,0};static i64 _s0[4]={0,(i64)_c0,(i64)(sizeof(_c0)/sizeof(c32)-1),(i64)&fun_of_str};
static c32 _c1[]={112,114,105,110,116,0};static i64 _s1[4]={0,(i64)_c1,(i64)(sizeof(_c1)/sizeof(c32)-1),(i64)&fun_of_str};
static i64 fun0(i64,p64,p64);static i64 fun0_g(i64,p64,p64);
static i64 fun0(i64 arc,p64 arv,p64 art){return ally_gen(fun0_g,arc,arv,art);}
static i64 fun0_g(i64 arc,p64 arv,p64 art){art=env_to_get(art,p64);i64 rax=0;p64 pax=0;i08 eax=0;do{{{{p64 agv=arv;{{}}}{{{{rax=null;rax=any_to_yield(rax);}{{i64 rbx=rax;p64 pbx=pax;{rax=any_to_dec(1,0);rax=any_to_yield(rax);}}}}}}}}}while(0);return rax;}
#include "cold.h"
int main(int argc, char** argv){i64 rax=0;p64 pax=0;i08 eax=0;_argc=argc;_argv=argv;art=(p64)_re;ars=(p64)_rs;ars_end=ars+sizeof(_rs)/sizeof(i64);are=(p64)_re;arv=ars+1026;do{{{{{i64 mod_v=mod_sys();p64 pbx=&mod_v;{p64 mod=any_to_obj(*pbx,1);rax=str_to_any(_s0);static i64 rsi;p64 slt;rax=any_to_key(rax,*pbx,&slt,mod,&rsi,rsi,0);pax=slt;pax=&ars[0];*pax=rax;}}}{{pax=&ars[1];*pax=rax;i64 rbx=rax;p64 pbx=pax;{{static i64 rbp[4];fun_to_set(rbp,&fun0);len_to_set(rbp,0);env_to_set(rbp,art);rax=fun_to_any(rbp);}*pbx=rax;}}}{i64 rsi=0;i64 rdi=3;i64 f1[9]={0};p64 rbp=f1;p64 rsp=rbp+6;{{{
#include "hot.h"
{i64 rsi=0;i64 rdi=0;p64 rbp=0;{{{pax=&ars[1];rax=*pax;i64 rbx=rax;p64 pbx=pax;{i64 rsi=0;i64 rdi=0;p64 rbp=0;p64 rsp=arv+3;{{}}pbx=any_to_obj(rbx,1);rax=fun_to_get(pbx,x64)(rdi,rsp,pbx);}}}rsi=rax;}if(any_is_gen(rsi)){while(1){if(!gen_to_step(rsi,&rax))break;{pax=&f1[8];*pax=rax;i64 rbx=rax;p64 pbx=pax;*pbx=rax;}{{{{{{pax=&ars[0];rax=*pax;i64 rbx=rax;p64 pbx=pax;{rax=str_to_any(_s1);pbx=any_to_obj(rbx,1);static i64 rsi;p64 slt;rax=any_to_key(rax,rbx,&slt,pbx,&rsi,rsi,0);pax=slt;}}i64 rbx=rax;p64 pbx=pax;{i64 rsi=0;i64 rdi=1;p64 rbp=0;p64 rsp=arv+3;{{{{pax=&f1[8];rax=*pax;}rsp[0]=rax;}}}pbx=any_to_obj(rbx,1);rax=fun_to_get(pbx,x64)(rdi,rsp,pbx);}}}}}}}}else{rbp=any_to_plain(rsi);while(1){if(rdi>=len_to_get(rbp,i64))break;rax=key_of_obj(rbp,rdi++,rsi);{pax=&f1[8];*pax=rax;i64 rbx=rax;p64 pbx=pax;*pbx=rax;}{{{{{{pax=&ars[0];rax=*pax;i64 rbx=rax;p64 pbx=pax;{rax=str_to_any(_s1);pbx=any_to_obj(rbx,1);static i64 rsi;p64 slt;rax=any_to_key(rax,rbx,&slt,pbx,&rsi,rsi,0);pax=slt;}}i64 rbx=rax;p64 pbx=pax;{i64 rsi=0;i64 rdi=1;p64 rbp=0;p64 rsp=arv+3;{{{{pax=&f1[8];rax=*pax;}rsp[0]=rax;}}}pbx=any_to_obj(rbx,1);rax=fun_to_get(pbx,x64)(rdi,rsp,pbx);}}}}}}}}}
#include "cold.h"
}}}}}}}while(0);ally_loop_drain();return 0;}