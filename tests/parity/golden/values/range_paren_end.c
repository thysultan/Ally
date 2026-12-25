#include "runtime.h"
static i64 _re[1];
static i64 _rs[8388608];
static c32 _c0[]={99,111,110,115,111,108,101,0};static i64 _s0[4]={0,(i64)_c0,(i64)(sizeof(_c0)/sizeof(c32)-1),(i64)&fun_of_str};
static c32 _c1[]={104,101,108,108,111,0};static i64 _s1[4]={0,(i64)_c1,(i64)(sizeof(_c1)/sizeof(c32)-1),(i64)&fun_of_str};
static c32 _c2[]={112,114,105,110,116,0};static i64 _s2[4]={0,(i64)_c2,(i64)(sizeof(_c2)/sizeof(c32)-1),(i64)&fun_of_str};

#include "cold.h"
int main(int argc, char** argv){i64 rax=0;p64 pax=0;i08 eax=0;_argc=argc;_argv=argv;art=(p64)_re;ars=(p64)_rs;ars_end=ars+sizeof(_rs)/sizeof(i64);are=(p64)_re;arv=ars+1027;do{{{{{i64 mod_v=mod_sys();p64 pbx=&mod_v;{p64 mod=any_to_obj(*pbx,1);rax=str_to_any(_s0);static i64 rsi;p64 slt;rax=any_to_key(rax,*pbx,&slt,mod,&rsi,rsi,0);pax=slt;pax=&ars[0];*pax=rax;}}}{{pax=&ars[1];*pax=rax;i64 rbx=rax;p64 pbx=pax;{rax=str_to_any(_s1);*pbx=rax;}}}{{pax=&ars[2];*pax=rax;i64 rbx=rax;p64 pbx=pax;{rax=any_to_dec(0,0);*pbx=rax;}}}{{{{
#include "hot.h"
{i64 rsi=0;i64 rdi=0;p64 rbp=0;while(1){{pax=&arv[3];*pax=rax;i64 rbx=rax;p64 pbx=pax;{if(rbp==0){{{rax=any_to_dec(0,0);i64 rbx=rax;p64 pbx=pax;{{{{rax=any_to_dec(4,0);}}}rax=any_to_gen(rbx,rax);}}}rsi=rax;rbp=any_to_plain(rax);}if(rdi<len_to_get(rbp,i64)){rax=*pbx=key_of_obj(rbp,rdi++,rsi);}else{break;}}}{{{{{pax=&ars[2];rax=*pax;i64 rbx=rax;p64 pbx=pax;{rax=any_to_dec(1,0);rax=any_to_add(rbx,rax);*pbx=rax;}}}}}}}}
#include "cold.h"
}}}}{{{{
#include "hot.h"
{i64 rsi=0;i64 rdi=0;p64 rbp=0;while(1){{pax=&arv[3];*pax=rax;i64 rbx=rax;p64 pbx=pax;{if(rbp==0){{{rax=any_to_dec(0,0);i64 rbx=rax;p64 pbx=pax;{{{{{{i64 rbx=rax;p64 pbx=pax;{pax=&ars[1];rax=*pax;rax=any_to_len(rbx,rax);}}i64 rbx=rax;p64 pbx=pax;{rax=any_to_dec(1,0);rax=any_to_sub(rbx,rax);}}}}}rax=any_to_gen(rbx,rax);}}}rsi=rax;rbp=any_to_plain(rax);}if(rdi<len_to_get(rbp,i64)){rax=*pbx=key_of_obj(rbp,rdi++,rsi);}else{break;}}}{{{{{pax=&ars[2];rax=*pax;i64 rbx=rax;p64 pbx=pax;{rax=any_to_dec(1,0);rax=any_to_add(rbx,rax);*pbx=rax;}}}}}}}}
#include "cold.h"
}}}}{i64 rsi=0;i64 rdi=4;i64 f1[10]={0};p64 rbp=f1;p64 rsp=rbp+6;{{{
#include "hot.h"
{i64 rsi=0;i64 rdi=0;p64 rbp=0;while(1){{pax=&f1[9];*pax=rax;i64 rbx=rax;p64 pbx=pax;{if(rbp==0){{{{{{rax=any_to_dec(1,0);}}}i64 rbx=rax;p64 pbx=pax;{{{{rax=any_to_dec(3,0);}}}rax=any_to_gen(rbx,rax);}}}rsi=rax;rbp=any_to_plain(rax);}if(rdi<len_to_get(rbp,i64)){rax=*pbx=key_of_obj(rbp,rdi++,rsi);}else{break;}}}{{{{{{pax=&ars[0];rax=*pax;i64 rbx=rax;p64 pbx=pax;{rax=str_to_any(_s2);pbx=any_to_obj(rbx,1);static i64 rsi;p64 slt;rax=any_to_key(rax,rbx,&slt,pbx,&rsi,rsi,0);pax=slt;}}i64 rbx=rax;p64 pbx=pax;{i64 rsi=0;i64 rdi=1;p64 rbp=0;p64 rsp=arv+4;{{{{pax=&f1[9];rax=*pax;}rsp[0]=rax;}}}pbx=any_to_obj(rbx,1);rax=fun_to_get(pbx,x64)(rdi,rsp,pbx);}}}}}}}}
#include "cold.h"
}}}}{{{pax=&ars[0];rax=*pax;i64 rbx=rax;p64 pbx=pax;{rax=str_to_any(_s2);pbx=any_to_obj(rbx,1);static i64 rsi;p64 slt;rax=any_to_key(rax,rbx,&slt,pbx,&rsi,rsi,0);pax=slt;}}i64 rbx=rax;p64 pbx=pax;{i64 rsi=0;i64 rdi=1;p64 rbp=0;p64 rsp=arv+3;{{{{pax=&ars[2];rax=*pax;}rsp[0]=rax;}}}pbx=any_to_obj(rbx,1);rax=fun_to_get(pbx,x64)(rdi,rsp,pbx);}}}}}}while(0);return 0;}