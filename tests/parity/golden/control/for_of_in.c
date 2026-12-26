#include "runtime.h"
static i64 _re[1];
static i64 _rs[8388608];
static c32 _c0[]={99,111,110,115,111,108,101,0};static i64 _s0[4]={0,(i64)_c0,(i64)(sizeof(_c0)/sizeof(c32)-1),(i64)&fun_of_str};
static c32 _c1[]={112,114,105,110,116,0};static i64 _s1[4]={0,(i64)_c1,(i64)(sizeof(_c1)/sizeof(c32)-1),(i64)&fun_of_str};

#include "cold.h"
int main(int argc, char** argv){i64 rax=0;p64 pax=0;i08 eax=0;_argc=argc;_argv=argv;art=(p64)_re;ars=(p64)_rs;ars_end=ars+sizeof(_rs)/sizeof(i64);are=(p64)_re;arv=ars+1025;do{{{{{i64 mod_v=mod_sys();p64 pbx=&mod_v;{p64 mod=any_to_obj(*pbx,1);rax=str_to_any(_s0);static i64 rsi;p64 slt;rax=any_to_key(rax,*pbx,&slt,mod,&rsi,rsi,0);pax=slt;pax=&ars[0];*pax=rax;}}}{i64 rsi=0;i64 rdi=2;i64 f1[8]={0};p64 rbp=f1;p64 rsp=rbp+6;{{{
#include "hot.h"
{i64 rsi=0;i64 rdi=0;p64 rbp=0;{{i64 rsi=0;i64 rdi=2;p64 rbp=new_to_get(0,8);p64 rsp=new_to_get(rdi*1,8);mem_to_set(rbp,rsp);len_to_set(rbp,rdi);{{{{rax=any_to_dec(10,0);}rsp[0]=rax;}{{rax=any_to_dec(20,0);}rsp[1]=rax;}}rax=mem_to_any(rbp);}}rsi=rax;}if(any_is_gen(rsi)){while(1){if(!gen_to_step(rsi,&rax))break;{pax=&f1[7];*pax=rax;i64 rbx=rax;p64 pbx=pax;*pbx=rax;}{{{{{{pax=&ars[0];rax=*pax;i64 rbx=rax;p64 pbx=pax;{rax=str_to_any(_s1);pbx=any_to_obj(rbx,1);static i64 rsi;p64 slt;rax=any_to_key(rax,rbx,&slt,pbx,&rsi,rsi,0);pax=slt;}}i64 rbx=rax;p64 pbx=pax;{i64 rsi=0;i64 rdi=1;p64 rbp=0;p64 rsp=arv+2;{{{{pax=&f1[7];rax=*pax;}rsp[0]=rax;}}}pbx=any_to_obj(rbx,1);rax=fun_to_get(pbx,x64)(rdi,rsp,pbx);}}}}}}}}else{rbp=any_to_plain(rsi);while(1){if(rdi>=len_to_get(rbp,i64))break;rax=key_of_obj(rbp,rdi++,rsi);{pax=&f1[7];*pax=rax;i64 rbx=rax;p64 pbx=pax;*pbx=rax;}{{{{{{pax=&ars[0];rax=*pax;i64 rbx=rax;p64 pbx=pax;{rax=str_to_any(_s1);pbx=any_to_obj(rbx,1);static i64 rsi;p64 slt;rax=any_to_key(rax,rbx,&slt,pbx,&rsi,rsi,0);pax=slt;}}i64 rbx=rax;p64 pbx=pax;{i64 rsi=0;i64 rdi=1;p64 rbp=0;p64 rsp=arv+2;{{{{pax=&f1[7];rax=*pax;}rsp[0]=rax;}}}pbx=any_to_obj(rbx,1);rax=fun_to_get(pbx,x64)(rdi,rsp,pbx);}}}}}}}}}
#include "cold.h"
}}}}{i64 rsi=0;i64 rdi=2;i64 f2[8]={0};p64 rbp=f2;p64 rsp=rbp+6;{{{
#include "hot.h"
{i64 rsi=0;i64 rdi=0;p64 rbp=0;while(1){{pax=&f2[7];*pax=rax;i64 rbx=rax;p64 pbx=pax;{if(rbp==0){{i64 rsi=0;i64 rdi=2;p64 rbp=new_to_get(0,8);p64 rsp=new_to_get(rdi*1,8);mem_to_set(rbp,rsp);len_to_set(rbp,rdi);{{{{rax=any_to_dec(10,0);}rsp[0]=rax;}{{rax=any_to_dec(20,0);}rsp[1]=rax;}}rax=mem_to_any(rbp);}}rsi=rax;rbp=any_to_plain(rax);}if(rdi<len_to_get(rbp,i64)){rax=*pbx=key_in_obj(rbp,rdi++,rsi);}else{break;}}}{{{{{{pax=&ars[0];rax=*pax;i64 rbx=rax;p64 pbx=pax;{rax=str_to_any(_s1);pbx=any_to_obj(rbx,1);static i64 rsi;p64 slt;rax=any_to_key(rax,rbx,&slt,pbx,&rsi,rsi,0);pax=slt;}}i64 rbx=rax;p64 pbx=pax;{i64 rsi=0;i64 rdi=1;p64 rbp=0;p64 rsp=arv+2;{{{{pax=&f2[7];rax=*pax;}rsp[0]=rax;}}}pbx=any_to_obj(rbx,1);rax=fun_to_get(pbx,x64)(rdi,rsp,pbx);}}}}}}}}
#include "cold.h"
}}}}}}}while(0);ally_loop_drain();return 0;}