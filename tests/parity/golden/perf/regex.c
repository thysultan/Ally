#include "runtime.h"
static i64 _re[1];
static i64 _rs[8388608];
static unsigned char _c0[]={99,111,110,115,111,108,101,0};static i64 _s0[4]={0,(i64)_c0,(i64)(sizeof(_c0)-1),(i64)&fun_of_str};
static unsigned char _c1[]={116,104,101,32,113,117,105,99,107,32,98,114,111,119,110,32,102,111,120,32,106,117,109,112,115,32,111,118,101,114,32,116,104,101,32,108,97,122,121,32,100,111,103,46,32,0};static i64 _s1[4]={0,(i64)_c1,(i64)(sizeof(_c1)-1),(i64)&fun_of_str};
static unsigned char _c2[]={110,101,101,100,108,101,32,50,48,50,54,45,49,50,45,50,56,32,101,99,104,111,45,101,99,104,111,0};static i64 _s2[4]={0,(i64)_c2,(i64)(sizeof(_c2)-1),(i64)&fun_of_str};
static unsigned char _c3[]={97,108,105,99,101,0};static i64 _s3[4]={0,(i64)_c3,(i64)(sizeof(_c3)-1),(i64)&fun_of_str};
static unsigned char _c4[]={64,101,120,97,109,112,108,101,46,99,111,109,0};static i64 _s4[4]={0,(i64)_c4,(i64)(sizeof(_c4)-1),(i64)&fun_of_str};
static unsigned char _c5[]={97,108,105,99,101,64,101,120,97,109,112,108,101,46,99,111,109,32,49,50,51,44,32,98,111,98,64,101,120,97,109,112,108,101,46,99,111,109,32,52,53,54,44,32,0};static i64 _s5[4]={0,(i64)_c5,(i64)(sizeof(_c5)-1),(i64)&fun_of_str};
static unsigned char _c6[]={97,0};static i64 _s6[4]={0,(i64)_c6,(i64)(sizeof(_c6)-1),(i64)&fun_of_str};
static unsigned char _c7[]={120,0};static i64 _s7[4]={0,(i64)_c7,(i64)(sizeof(_c7)-1),(i64)&fun_of_str};
static unsigned char _c8[]={50,48,50,54,45,49,50,45,50,56,32,101,99,104,111,0};static i64 _s8[4]={0,(i64)_c8,(i64)(sizeof(_c8)-1),(i64)&fun_of_str};
static unsigned char _c9[]={110,97,109,101,0};static i64 _s9[4]={0,(i64)_c9,(i64)(sizeof(_c9)-1),(i64)&fun_of_str};
static unsigned char _c10[]={98,111,100,121,0};static i64 _s10[4]={0,(i64)_c10,(i64)(sizeof(_c10)-1),(i64)&fun_of_str};
static unsigned char _c11[]={114,101,115,117,108,116,0};static i64 _s11[4]={0,(i64)_c11,(i64)(sizeof(_c11)-1),(i64)&fun_of_str};
static unsigned char _c12[]={98,101,115,116,0};static i64 _s12[4]={0,(i64)_c12,(i64)(sizeof(_c12)-1),(i64)&fun_of_str};
static unsigned char _c13[]={110,111,119,0};static i64 _s13[4]={0,(i64)_c13,(i64)(sizeof(_c13)-1),(i64)&fun_of_str};
static unsigned char _c14[]={112,114,105,110,116,0};static i64 _s14[4]={0,(i64)_c14,(i64)(sizeof(_c14)-1),(i64)&fun_of_str};
static unsigned char _c15[]={109,115,0};static i64 _s15[4]={0,(i64)_c15,(i64)(sizeof(_c15)-1),(i64)&fun_of_str};
static unsigned char _c16[]={108,105,116,101,114,97,108,0};static i64 _s16[4]={0,(i64)_c16,(i64)(sizeof(_c16)-1),(i64)&fun_of_str};
static unsigned char _c17[]={40,91,97,45,122,93,43,41,64,40,91,97,45,122,93,43,41,92,46,99,111,109,0};static i64 _s17[4]={0,(i64)_c17,(i64)(sizeof(_c17)-1),(i64)&fun_of_str};
static unsigned char _c18[]={105,0};static i64 _s18[4]={0,(i64)_c18,(i64)(sizeof(_c18)-1),(i64)&fun_of_str};
static unsigned char _c19[]={94,91,97,45,122,93,43,64,91,97,45,122,93,43,92,46,91,97,45,122,93,43,36,0};static i64 _s19[4]={0,(i64)_c19,(i64)(sizeof(_c19)-1),(i64)&fun_of_str};
static unsigned char _c20[]={0};static i64 _s20[4]={0,(i64)_c20,(i64)(sizeof(_c20)-1),(i64)&fun_of_str};
static unsigned char _c21[]={115,111,117,114,99,101,0};static i64 _s21[4]={0,(i64)_c21,(i64)(sizeof(_c21)-1),(i64)&fun_of_str};
static unsigned char _c22[]={102,108,97,103,115,0};static i64 _s22[4]={0,(i64)_c22,(i64)(sizeof(_c22)-1),(i64)&fun_of_str};
static unsigned char _c23[]={97,110,99,104,111,114,101,100,0};static i64 _s23[4]={0,(i64)_c23,(i64)(sizeof(_c23)-1),(i64)&fun_of_str};
static unsigned char _c24[]={116,101,115,116,0};static i64 _s24[4]={0,(i64)_c24,(i64)(sizeof(_c24)-1),(i64)&fun_of_str};
static unsigned char _c25[]={110,101,101,100,108,101,0};static i64 _s25[4]={0,(i64)_c25,(i64)(sizeof(_c25)-1),(i64)&fun_of_str};
static unsigned char _c26[]={115,101,97,114,99,104,0};static i64 _s26[4]={0,(i64)_c26,(i64)(sizeof(_c26)-1),(i64)&fun_of_str};
static unsigned char _c27[]={97,98,115,101,110,116,0};static i64 _s27[4]={0,(i64)_c27,(i64)(sizeof(_c27)-1),(i64)&fun_of_str};
static unsigned char _c28[]={109,105,115,115,0};static i64 _s28[4]={0,(i64)_c28,(i64)(sizeof(_c28)-1),(i64)&fun_of_str};
static unsigned char _c29[]={78,69,69,68,76,69,0};static i64 _s29[4]={0,(i64)_c29,(i64)(sizeof(_c29)-1),(i64)&fun_of_str};
static unsigned char _c30[]={105,103,110,111,114,101,99,97,115,101,0};static i64 _s30[4]={0,(i64)_c30,(i64)(sizeof(_c30)-1),(i64)&fun_of_str};
static unsigned char _c31[]={99,97,116,124,119,111,108,102,124,98,105,114,100,124,102,105,115,104,124,110,101,101,100,108,101,0};static i64 _s31[4]={0,(i64)_c31,(i64)(sizeof(_c31)-1),(i64)&fun_of_str};
static unsigned char _c32[]={97,108,116,101,114,110,97,116,105,111,110,0};static i64 _s32[4]={0,(i64)_c32,(i64)(sizeof(_c32)-1),(i64)&fun_of_str};
static unsigned char _c33[]={92,100,123,52,125,45,92,100,123,50,125,45,92,100,123,50,125,0};static i64 _s33[4]={0,(i64)_c33,(i64)(sizeof(_c33)-1),(i64)&fun_of_str};
static unsigned char _c34[]={100,105,103,105,116,115,0};static i64 _s34[4]={0,(i64)_c34,(i64)(sizeof(_c34)-1),(i64)&fun_of_str};
static unsigned char _c35[]={92,98,40,91,97,45,122,93,43,41,45,92,49,92,98,0};static i64 _s35[4]={0,(i64)_c35,(i64)(sizeof(_c35)-1),(i64)&fun_of_str};
static unsigned char _c36[]={98,97,99,107,114,101,102,0};static i64 _s36[4]={0,(i64)_c36,(i64)(sizeof(_c36)-1),(i64)&fun_of_str};
static unsigned char _c37[]={40,92,100,43,41,0};static i64 _s37[4]={0,(i64)_c37,(i64)(sizeof(_c37)-1),(i64)&fun_of_str};
static unsigned char _c38[]={103,0};static i64 _s38[4]={0,(i64)_c38,(i64)(sizeof(_c38)-1),(i64)&fun_of_str};
static unsigned char _c39[]={114,101,112,108,97,99,101,0};static i64 _s39[4]={0,(i64)_c39,(i64)(sizeof(_c39)-1),(i64)&fun_of_str};
static unsigned char _c40[]={91,36,49,93,0};static i64 _s40[4]={0,(i64)_c40,(i64)(sizeof(_c40)-1),(i64)&fun_of_str};
static unsigned char _c41[]={44,92,115,42,0};static i64 _s41[4]={0,(i64)_c41,(i64)(sizeof(_c41)-1),(i64)&fun_of_str};
static unsigned char _c42[]={115,112,108,105,116,0};static i64 _s42[4]={0,(i64)_c42,(i64)(sizeof(_c42)-1),(i64)&fun_of_str};
static unsigned char _c43[]={94,97,42,97,42,97,42,98,36,0};static i64 _s43[4]={0,(i64)_c43,(i64)(sizeof(_c43)-1),(i64)&fun_of_str};
static unsigned char _c44[]={98,97,99,107,116,114,97,99,107,0};static i64 _s44[4]={0,(i64)_c44,(i64)(sizeof(_c44)-1),(i64)&fun_of_str};
static unsigned char _c45[]={40,63,60,61,50,48,50,54,45,49,50,45,50,56,32,41,101,99,104,111,0};static i64 _s45[4]={0,(i64)_c45,(i64)(sizeof(_c45)-1),(i64)&fun_of_str};
static unsigned char _c46[]={108,111,111,107,98,101,104,105,110,100,0};static i64 _s46[4]={0,(i64)_c46,(i64)(sizeof(_c46)-1),(i64)&fun_of_str};
static unsigned char _rc0[]={40,91,97,45,122,93,43,41,64,40,91,97,45,122,93,43,41,92,46,99,111,109,0};static unsigned char _rk0[]={105,0};static i64 _rb0[]={8,2,3,10,0,2,65,90,97,122,0,576460743847706622,17,0,20,17,31,3,10,0,2,65,90,97,122,0,576460743847706622,18,0,14,31,8,3,1,64,8,4,3,10,0,2,65,90,97,122,0,576460743847706622,17,1,20,52,66,3,10,0,2,65,90,97,122,0,576460743847706622,18,1,49,66,8,5,1,46,1,67,1,79,1,77,11,0};
static i64 _rm0[]={0,0,0,0,5,0,1,0,0,9,65,66,67,68,69,70,71,72,0,134217726,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,1,13,0,0,0,0,0,65,117,0,-1,7,0,2,0,3,2,0,0,6,17,0,0,7,31,3,0,1,33,64,0,7,35,4,0,3,37,0,0,6,52,0,0,7,66,5,0,1,68,46,0,1,70,67,0,1,72,79,0,1,74,77,0,0};
static i64 _r0[10]={(i64)_rc0,(i64)(sizeof(_rc0)-1),(i64)_rk0,(i64)(sizeof(_rk0)-1),(i64)_rb0,77,2,2,2,(i64)_rm0};
static i64 _ri0;
static unsigned char _rc1[]={94,91,97,45,122,93,43,64,91,97,45,122,93,43,92,46,91,97,45,122,93,43,36,0};static unsigned char _rk1[]={0};static i64 _rb1[]={4,3,8,0,1,97,122,0,576460743713488896,17,0,20,14,26,3,8,0,1,97,122,0,576460743713488896,18,0,11,26,1,64,3,8,0,1,97,122,0,576460743713488896,17,1,20,41,53,3,8,0,1,97,122,0,576460743713488896,18,1,38,53,1,46,3,8,0,1,97,122,0,576460743713488896,17,2,20,68,80,3,8,0,1,97,122,0,576460743713488896,18,2,65,80,5,11,0};
static i64 _rm1[]={1,0,0,0,3,0,1,97,122,9,97,98,99,100,101,102,103,104,0,576460743713488896,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,1,10,1,14,64,0,0,65,105,0,-1,8,0,0,0,2,1,97,122,5,14,97,122,1,26,64,0,2,28,97,122,5,41,97,122,1,53,46,0,2,55,97,122,5,68,97,122,9,80,0,0,0};
static i64 _r1[10]={(i64)_rc1,(i64)(sizeof(_rc1)-1),(i64)_rk1,(i64)(sizeof(_rk1)-1),(i64)_rb1,82,0,0,3,(i64)_rm1};
static i64 _ri1;
static unsigned char _rc2[]={110,101,101,100,108,101,0};static unsigned char _rk2[]={0};static i64 _rb2[]={1,110,1,101,1,101,1,100,1,108,1,101,11,0};
static i64 _rm2[]={0,0,1,1,1,0,6,110,0,1,110,0,0,0,0,0,0,0,0,70368744177664,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,1,6,0,0,0,3,4,65,89,0,-1,1,0,110,0,1,2,101,0,1,4,101,0,1,6,100,0,1,8,108,0,1,10,101,0,0};
static i64 _r2[10]={(i64)_rc2,(i64)(sizeof(_rc2)-1),(i64)_rk2,(i64)(sizeof(_rk2)-1),(i64)_rb2,13,0,0,0,(i64)_rm2};
static i64 _ri2;
static unsigned char _rc3[]={97,98,115,101,110,116,0};static unsigned char _rk3[]={0};static i64 _rb3[]={1,97,1,98,1,115,1,101,1,110,1,116,11,0};
static i64 _rm3[]={0,0,1,1,1,0,6,97,0,1,97,0,0,0,0,0,0,0,0,8589934592,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,1,6,0,0,0,1,2,65,89,0,-1,1,0,97,0,1,2,98,0,1,4,115,0,1,6,101,0,1,8,110,0,1,10,116,0,0};
static i64 _r3[10]={(i64)_rc3,(i64)(sizeof(_rc3)-1),(i64)_rk3,(i64)(sizeof(_rk3)-1),(i64)_rb3,13,0,0,0,(i64)_rm3};
static i64 _ri3;
static unsigned char _rc4[]={78,69,69,68,76,69,0};static unsigned char _rk4[]={105,0};static i64 _rb4[]={1,78,1,69,1,69,1,68,1,76,1,69,11,0};
static i64 _rm4[]={0,0,1,1,2,0,6,78,0,1,78,0,0,0,0,0,0,0,0,16384,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,1,6,0,0,0,3,4,65,89,0,-1,1,0,78,0,1,2,69,0,1,4,69,0,1,6,68,0,1,8,76,0,1,10,69,0,0};
static i64 _r4[10]={(i64)_rc4,(i64)(sizeof(_rc4)-1),(i64)_rk4,(i64)(sizeof(_rk4)-1),(i64)_rb4,13,0,2,0,(i64)_rm4};
static i64 _ri4;
static unsigned char _rc5[]={99,97,116,124,119,111,108,102,124,98,105,114,100,124,102,105,115,104,124,110,101,101,100,108,101,0};static unsigned char _rk5[]={0};static i64 _rb5[]={9,3,11,1,99,1,97,1,116,10,62,9,14,24,1,119,1,111,1,108,1,102,10,62,9,27,37,1,98,1,105,1,114,1,100,10,62,9,40,50,1,102,1,105,1,115,1,104,10,62,1,110,1,101,1,101,1,100,1,108,1,101,11,0};
static i64 _rm5[]={0,0,0,0,4,0,0,0,0,5,99,119,98,102,110,0,0,0,0,36099492180656128,0,5,3,14,27,40,50,0,0,0,0,0,0,0,0,0,0,0,-1,-1,-1,-1,-1,0,0,0,0,0,0,0,0,0,0,0,0,1,0,0,0,0,0,65,65,0,65,-1,-1,-1,-1,-1,-1,-1,-1,-1,-1,-1,-1,-70931698425856001,-70650219154374657,144115188075855871,-1,0};
static i64 _r5[10]={(i64)_rc5,(i64)(sizeof(_rc5)-1),(i64)_rk5,(i64)(sizeof(_rk5)-1),(i64)_rb5,63,0,0,0,(i64)_rm5};
static i64 _ri5;
static unsigned char _rc6[]={92,100,123,52,125,45,92,100,123,50,125,45,92,100,123,50,125,0};static unsigned char _rk6[]={0};static i64 _rb6[]={3,8,0,1,48,57,287948901175001088,0,3,8,0,1,48,57,287948901175001088,0,3,8,0,1,48,57,287948901175001088,0,3,8,0,1,48,57,287948901175001088,0,1,45,3,8,0,1,48,57,287948901175001088,0,3,8,0,1,48,57,287948901175001088,0,1,45,3,8,0,1,48,57,287948901175001088,0,3,8,0,1,48,57,287948901175001088,0,11,0};
static i64 _rm6[]={0,0,1,0,1,4,10,45,0,1,45,0,0,0,0,0,0,0,35184372088832,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,1,10,0,0,0,0,0,65,105,0,-1,2,0,48,57,2,8,48,57,2,16,48,57,2,24,48,57,1,32,45,0,2,34,48,57,2,42,48,57,1,50,45,0,2,52,48,57,2,60,48,57,0};
static i64 _r6[10]={(i64)_rc6,(i64)(sizeof(_rc6)-1),(i64)_rk6,(i64)(sizeof(_rk6)-1),(i64)_rb6,69,0,0,0,(i64)_rm6};
static i64 _ri6;
static unsigned char _rc7[]={92,98,40,91,97,45,122,93,43,41,45,92,49,92,98,0};static unsigned char _rk7[]={0};static i64 _rb7[]={6,8,2,3,8,0,1,97,122,0,576460743713488896,17,0,20,16,28,3,8,0,1,97,122,0,576460743713488896,18,0,13,28,8,3,1,45,12,1,6,11,0};
static i64 _rm7[]={0,1,0,0,3,0,1,97,122,9,97,98,99,100,101,102,103,104,0,576460743713488896,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,1,8,1,16,45,0,0,65,97,0,-1,10,0,0,0,7,1,2,0,2,3,97,122,5,16,97,122,7,28,3,0,1,30,45,0,12,32,1,0,10,34,0,0,0};
static i64 _r7[10]={(i64)_rc7,(i64)(sizeof(_rc7)-1),(i64)_rk7,(i64)(sizeof(_rk7)-1),(i64)_rb7,36,1,0,1,(i64)_rm7};
static i64 _ri7;
static unsigned char _rc8[]={40,92,100,43,41,0};static unsigned char _rk8[]={103,0};static i64 _rb8[]={8,2,3,8,0,1,48,57,287948901175001088,0,17,0,20,15,27,3,8,0,1,48,57,287948901175001088,0,18,0,12,27,8,3,11,0};
static i64 _rm8[]={0,0,0,0,3,0,1,48,57,9,48,49,50,51,52,53,54,55,287948901175001088,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,1,4,0,0,0,0,0,65,81,0,-1,7,0,2,0,2,2,48,57,5,15,48,57,7,27,3,0,0};
static i64 _r8[10]={(i64)_rc8,(i64)(sizeof(_rc8)-1),(i64)_rk8,(i64)(sizeof(_rk8)-1),(i64)_rb8,30,1,1,1,(i64)_rm8};
static i64 _ri8;
static unsigned char _rc9[]={44,92,115,42,0};static unsigned char _rk9[]={0};static i64 _rb9[]={1,44,17,0,20,7,37,3,26,0,10,9,13,32,32,160,160,5760,5760,8192,8202,8232,8233,8239,8239,8287,8287,12288,12288,65279,65279,4294983168,0,18,0,4,37,11,0};
static i64 _rm9[]={0,0,0,0,1,0,1,44,0,1,44,0,0,0,0,0,0,0,17592186044416,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,1,2,0,0,0,0,0,65,73,0,-1,1,0,44,0,6,7,0,0,0};
static i64 _r9[10]={(i64)_rc9,(i64)(sizeof(_rc9)-1),(i64)_rk9,(i64)(sizeof(_rk9)-1),(i64)_rb9,38,0,0,1,(i64)_rm9};
static i64 _ri9;
static unsigned char _rc10[]={94,97,42,97,42,97,42,98,36,0};static unsigned char _rk10[]={0};static i64 _rb10[]={4,17,0,20,6,34,1,97,18,0,3,12,17,1,20,17,34,1,97,18,1,14,23,17,2,20,28,34,1,97,18,2,25,34,1,98,5,11,0};
static i64 _rm10[]={1,0,0,0,4,0,0,0,0,2,97,98,0,0,0,0,0,0,0,25769803776,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,1,4,0,0,0,0,0,65,81,0,-1,8,0,0,0,4,6,97,0,1,34,98,0,9,36,0,0,0};
static i64 _r10[10]={(i64)_rc10,(i64)(sizeof(_rc10)-1),(i64)_rk10,(i64)(sizeof(_rk10)-1),(i64)_rb10,38,0,0,3,(i64)_rm10};
static i64 _ri10;
static unsigned char _rc11[]={40,63,60,61,50,48,50,54,45,49,50,45,50,56,32,41,101,99,104,111,0};static unsigned char _rk11[]={0};static i64 _rb11[]={15,28,0,11,11,1,50,1,48,1,50,1,54,1,45,1,49,1,50,1,45,1,50,1,56,1,32,16,1,101,1,99,1,104,1,111,11,0};
static i64 _rm11[]={0,0,0,0,1,0,4,101,0,1,101,0,0,0,0,0,0,0,0,137438953472,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,1,0,0,0,0,0,65,65,0,-1,0};
static i64 _r11[10]={(i64)_rc11,(i64)(sizeof(_rc11)-1),(i64)_rk11,(i64)(sizeof(_rk11)-1),(i64)_rb11,37,0,0,0,(i64)_rm11};
static i64 _ri11;
static i64 _st1[16] __attribute__((section("__DATA,__allyst"), aligned(16)));
static i64 _st2[16] __attribute__((section("__DATA,__allyst"), aligned(16)));
static i64 _st3[16] __attribute__((section("__DATA,__allyst"), aligned(16)));
static i64 _st4[16] __attribute__((section("__DATA,__allyst"), aligned(16)));
static i64 _st5[16] __attribute__((section("__DATA,__allyst"), aligned(16)));
static i64 _st6[16] __attribute__((section("__DATA,__allyst"), aligned(16)));
static i64 _st7[16] __attribute__((section("__DATA,__allyst"), aligned(16)));
static i64 _st8[16] __attribute__((section("__DATA,__allyst"), aligned(16)));
static i64 _st9[16] __attribute__((section("__DATA,__allyst"), aligned(16)));
static i64 _st10[16] __attribute__((section("__DATA,__allyst"), aligned(16)));
static i64 _st11[16] __attribute__((section("__DATA,__allyst"), aligned(16)));
static i64 _sr0_0;
static i64 _sr0_1;
static i64 _sr0_2;
static i64 fun0(i64,p64,p64);static i64 fun0_i(i64,p64,p64);static i64 fun1(i64,p64,p64);static i64 fun1_i(i64,p64,p64);static i64 fun2(i64,p64,p64);static i64 fun2_i(i64,p64,p64);static i64 fun3(i64,p64,p64);static i64 fun3_i(i64,p64,p64);static i64 fun4(i64,p64,p64);static i64 fun4_i(i64,p64,p64);static i64 fun5(i64,p64,p64);static i64 fun5_i(i64,p64,p64);static i64 fun6(i64,p64,p64);static i64 fun6_i(i64,p64,p64);static i64 fun7(i64,p64,p64);static i64 fun7_i(i64,p64,p64);static i64 fun8(i64,p64,p64);static i64 fun8_i(i64,p64,p64);static i64 fun9(i64,p64,p64);static i64 fun9_i(i64,p64,p64);static i64 fun10(i64,p64,p64);static i64 fun10_i(i64,p64,p64);static i64 fun11(i64,p64,p64);static i64 fun11_i(i64,p64,p64);static i64 fun12(i64,p64,p64);static i64 fun12_i(i64,p64,p64);static i64 fun0_i(i64 arc,p64 arv,p64 art){art=env_to_get(art,p64);i64 rax=0;p64 pax=0;i08 eax=0;do{i64 rsi=0;i64 rdi=4;i64 f1[14]={0};p64 rbp=f1;p64 rsp=rbp+6;{{{p64 agv=arv;{{{rax=0<arc?agv[0]:null;pax=&f1[6];*pax=rax;rax=str_to_any(_s9);pax[4]=rax;}{rax=1<arc?agv[1]:null;pax=&f1[7];*pax=rax;rax=str_to_any(_s10);pax[4]=rax;}}}}{{{{{pax=&f1[8];*pax=rax;rax=str_to_any(_s11);pax[4]=rax;i64 rbx=rax;p64 pbx=pax;{rax=null;*pbx=rax;}}}{i64 rsi=0;i64 rdi=4;i64 f2[10]={0};p64 rbp=f2;p64 rsp=rbp+6;{{{{i64 rsi=0;i64 rdi=0;p64 rbp=0;{i64 _iv=(0LL);pax=&f2[9];*pax=_iv;}while(1){{i64 _il=({pax=&f2[9];*pax;});i64 _ir=(3LL);rax=var_to_any(_il<_ir);}i64 zfg=any_to_bit(rax,i64);if(!zfg)break;{{{{{pax=&f1[8];rax=*pax;i64 rbx=rax;p64 pbx=pax;{{pax=&f1[7];rax=*pax;i64 rbx=rax;p64 pbx=pax;{i64 rsi=0;i64 rdi=0;p64 rbp=0;p64 rsp=arv+4;{{}}pbx=any_to_obj(rbx,1);rax=fun_to_get(pbx,x64)(rdi,rsp,pbx);}}*pbx=rax;}}}}}}{i64 _iv=1LL;pax=&f2[9];_iv=(i64)((u64)(*pax)+(u64)(_iv));*pax=_iv;}}}}}}}{{pax=&f1[9];*pax=rax;rax=str_to_any(_s12);pax[4]=rax;i64 rbx=rax;p64 pbx=pax;{rax=any_to_dec(0,0);*pbx=rax;}}}{i64 rsi=0;i64 rdi=5;i64 f3[11]={0};p64 rbp=f3;p64 rsp=rbp+6;{{{{i64 rsi=0;i64 rdi=0;p64 rbp=0;{i64 _iv=(0LL);pax=&f3[10];*pax=_iv;}while(1){{i64 _il=({pax=&f3[10];*pax;});i64 _ir=(3LL);rax=var_to_any(_il<_ir);}i64 zfg=any_to_bit(rax,i64);if(!zfg)break;{i64 rsi=0;i64 rdi=7;i64 f4[13]={0};p64 rbp=f4;p64 rsp=rbp+6;{{{{pax=&f4[11];*pax=rax;i64 rbx=rax;p64 pbx=pax;{{pax=&ars[1];rax=*pax;i64 _br=rax;static i64 _bf3;i64 rbx;p64 pbx=0;if(_bf3)rbx=_bf3;else{rbx=_br;pbx=any_to_obj(rbx,1);rax=str_to_any(_s13);static i64 rsi;p64 slt;rax=any_to_key(rax,rbx,&slt,pbx,&rsi,rsi,0);pax=slt;_bf3=rax;rbx=rax;}{i64 _sv3=call_recv_get();call_recv_set(_br);i64 rsi=0;i64 rdi=0;p64 rbp=0;p64 rsp=arv+6;{{}}pbx=any_to_obj(rbx,1);rax=fun_to_get(pbx,x64)(rdi,rsp,pbx);call_recv_set(_sv3);}}*pbx=rax;}}}{{pax=&f1[8];rax=*pax;i64 rbx=rax;p64 pbx=pax;{{pax=&f1[7];rax=*pax;i64 rbx=rax;p64 pbx=pax;{i64 rsi=0;i64 rdi=0;p64 rbp=0;p64 rsp=arv+6;{{}}pbx=any_to_obj(rbx,1);rax=fun_to_get(pbx,x64)(rdi,rsp,pbx);}}*pbx=rax;}}}{{pax=&f4[12];*pax=rax;i64 rbx=rax;p64 pbx=pax;{{{pax=&ars[1];rax=*pax;i64 _br=rax;static i64 _bf5;i64 rbx;p64 pbx=0;if(_bf5)rbx=_bf5;else{rbx=_br;pbx=any_to_obj(rbx,1);rax=str_to_any(_s13);static i64 rsi;p64 slt;rax=any_to_key(rax,rbx,&slt,pbx,&rsi,rsi,0);pax=slt;_bf5=rax;rbx=rax;}{i64 _sv5=call_recv_get();call_recv_set(_br);i64 rsi=0;i64 rdi=0;p64 rbp=0;p64 rsp=arv+7;{{}}pbx=any_to_obj(rbx,1);rax=fun_to_get(pbx,x64)(rdi,rsp,pbx);call_recv_set(_sv5);}}i64 rbx=rax;p64 pbx=pax;{pax=&f4[11];rax=*pax;rax=any_to_sub(rbx,rax);}}*pbx=rax;}}}{i64 rsi=0;i64 rdi=7;i64 f5[13]={0};p64 rbp=f5;p64 rsp=rbp+6;{{{{{i64 _il=({pax=&f3[10];*pax;});i64 _ir=(0LL);rax=var_to_any(_il==_ir);}i64 rbx=rax;p64 pbx=pax;{if(!any_to_bit(rax,i64)){pax=&f4[12];rax=*pax;i64 rbx=rax;p64 pbx=pax;{pax=&f1[9];rax=*pax;rax=any_to_ltn(rbx,rax);}}}}i64 zfg=any_to_bit(rax,i64);if(zfg){{{{{pax=&f1[9];rax=*pax;i64 rbx=rax;p64 pbx=pax;{pax=&f4[12];rax=*pax;*pbx=rax;}}}}}}}}}}}}}{i64 _iv=1LL;pax=&f3[10];_iv=(i64)((u64)(*pax)+(u64)(_iv));*pax=_iv;}}}}}}}{{pax=&ars[0];rax=*pax;i64 _br=rax;static i64 _bf6;i64 rbx;p64 pbx=0;if(_bf6)rbx=_bf6;else{rbx=_br;pbx=any_to_obj(rbx,1);rax=str_to_any(_s14);static i64 rsi;p64 slt;rax=any_to_key(rax,rbx,&slt,pbx,&rsi,rsi,0);pax=slt;_bf6=rax;rbx=rax;}{i64 _sv6=call_recv_get();call_recv_set(_br);i64 rsi=0;i64 rdi=4;p64 rbp=0;p64 rsp=arv+4;{{{{pax=&f1[6];rax=*pax;}rsp[0]=rax;}{{pax=&f1[9];rax=*pax;}rsp[1]=rax;}{{rax=str_to_any(_s15);}rsp[2]=rax;}{{pax=&f1[8];rax=*pax;}rsp[3]=rax;}}}pbx=any_to_obj(rbx,1);rax=fun_to_get(pbx,x64)(rdi,rsp,pbx);call_recv_set(_sv6);}}}}}}}rbp[4]=64;mem_to_set(rbp,rbp+6);len_to_set(rbp,4);env_to_set(rbp,art);rbp=frame_to_heap(rbp);rax=sub_to_any(rbp);}fun_to_set(rbp,&fun0);}while(0);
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
static i64 fun1_i(i64 arc,p64 arv,p64 art){art=env_to_get(art,p64);i64 rax=0;p64 pax=0;i08 eax=0;do{i64 rsi=0;i64 rdi=1;i64 f6[7]={0};p64 rbp=f6;p64 rsp=rbp+6;{{{p64 agv=arv;{{}}}_ts1:;{{{{{i64 _iv=(0LL);pax=&f6[6];*pax=_iv;}}{i64 rsi=0;i64 rdi=2;i64 f7[8]={0};p64 rbp=f7;p64 rsp=rbp+6;{{{{i64 _lv0_0=f7[7];i64 _lv0_1=f6[6];_lv0_0=(0LL);{while(((_lv0_0)<((1000000LL)))){_sr0_0=str_to_any(_s17);_sr0_1=str_to_any(_s18);_sr0_2=rex_test_value();_lv0_1=(i64)((u64)(_lv0_1)+(u64)(any_to_int(any_to_len(0,_sr0_0))));_lv0_0=(i64)((u64)(_lv0_0)+(u64)(1LL));}}_ld0:;f7[7]=_lv0_0;f6[6]=_lv0_1;}}}}}{pax=&f6[6];rax=int_to_any(*pax);return rax;}}}}}}}while(0);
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
static i64 fun2_i(i64 arc,p64 arv,p64 art){art=env_to_get(art,p64);i64 rax=0;p64 pax=0;i08 eax=0;do{i64 rsi=0;i64 rdi=1;i64 f8[7]={0};p64 rbp=f8;p64 rsp=rbp+6;{{{p64 agv=arv;{{}}}_ts2:;{{{{{i64 _iv=(0LL);pax=&f8[6];*pax=_iv;}}{i64 rsi=0;i64 rdi=2;i64 f9[8]={0};p64 rbp=f9;p64 rsp=rbp+6;{{{{i64 rsi=0;i64 rdi=0;p64 rbp=0;{i64 _iv=(0LL);pax=&f9[7];*pax=_iv;}while(1){{i64 _il=({pax=&f9[7];*pax;});i64 _ir=(200000LL);rax=var_to_any(_il<_ir);}i64 zfg=any_to_bit(rax,i64);if(!zfg)break;{i64 rsi=0;i64 rdi=2;i64 f10[8]={0};p64 rbp=f10;p64 rsp=rbp+6;{{{i64 rsi=0;i64 rdi=2;i64 f11[8]={0};p64 rbp=f11;p64 rsp=rbp+6;{{{{pax=&ars[8];rax=*pax;i64 _br=rax;static i64 _bf7;static i64 _bp7=-1;i64 rbx;p64 pbx=0;if(call_kept(_br,_bf7,_bp7))rbx=_bf7;else{rbx=_br;pbx=any_to_obj(rbx,1);rax=str_to_any(_s24);static i64 rsi;p64 slt;rax=any_to_key(rax,rbx,&slt,pbx,&rsi,rsi,0);pax=slt;rbx=call_keep(rax,slt,_br,&_bf7,&_bp7);}{i64 _sv7=call_recv_get();call_recv_set(_br);i64 rsi=0;i64 rdi=1;p64 rbp=0;p64 rsp=arv+2;{{{{pax=&ars[3];rax=*pax;}rsp[0]=rax;}}}pbx=any_to_obj(rbx,1);rax=fun_to_get(pbx,x64)(rdi,rsp,pbx);call_recv_set(_sv7);}}i64 zfg=any_to_bit(rax,i64);if(zfg){{{{{i64 _iv=(1LL);pax=&f8[6];_iv=(i64)((u64)(*pax)+(u64)(_iv));*pax=_iv;rax=int_to_any(_iv);}}}}}}}}}}}}{i64 _iv=1LL;pax=&f9[7];_iv=(i64)((u64)(*pax)+(u64)(_iv));*pax=_iv;}}}}}}}{pax=&f8[6];rax=int_to_any(*pax);return rax;}}}}}}}while(0);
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
static i64 fun3_i(i64 arc,p64 arv,p64 art){art=env_to_get(art,p64);i64 rax=0;p64 pax=0;i08 eax=0;do{i64 rsi=0;i64 rdi=1;i64 f12[7]={0};p64 rbp=f12;p64 rsp=rbp+6;{{{p64 agv=arv;{{}}}_ts3:;{{{{{i64 _iv=(0LL);pax=&f12[6];*pax=_iv;}}{i64 rsi=0;i64 rdi=2;i64 f13[8]={0};p64 rbp=f13;p64 rsp=rbp+6;{{{{i64 _lv1_0=f13[7];i64 _lv1_1=f12[6];i64 _lv1_2=ars[2];i64 _lv1_3=ars[9];_lv1_0=(0LL);{while(((_lv1_0)<((3000LL)))){_lv1_1=(i64)((u64)(_lv1_1)+(u64)(any_to_int(({i64 _lm0[2];_lm0[0]=_lv1_2;_lm0[1]=_lv1_3;typ_str_search(2,_lm0);}))));_lv1_0=(i64)((u64)(_lv1_0)+(u64)(1LL));}}_ld1:;f13[7]=_lv1_0;f12[6]=_lv1_1;ars[2]=_lv1_2;ars[9]=_lv1_3;}}}}}{pax=&f12[6];rax=int_to_any(*pax);return rax;}}}}}}}while(0);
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
static i64 fun4_i(i64 arc,p64 arv,p64 art){art=env_to_get(art,p64);i64 rax=0;p64 pax=0;i08 eax=0;do{i64 rsi=0;i64 rdi=1;i64 f14[7]={0};p64 rbp=f14;p64 rsp=rbp+6;{{{p64 agv=arv;{{}}}_ts4:;{{{{{i64 _iv=(0LL);pax=&f14[6];*pax=_iv;}}{i64 rsi=0;i64 rdi=2;i64 f15[8]={0};p64 rbp=f15;p64 rsp=rbp+6;{{{{i64 rsi=0;i64 rdi=0;p64 rbp=0;{i64 _iv=(0LL);pax=&f15[7];*pax=_iv;}while(1){{i64 _il=({pax=&f15[7];*pax;});i64 _ir=(3000LL);rax=var_to_any(_il<_ir);}i64 zfg=any_to_bit(rax,i64);if(!zfg)break;{i64 rsi=0;i64 rdi=2;i64 f16[8]={0};p64 rbp=f16;p64 rsp=rbp+6;{{{i64 rsi=0;i64 rdi=2;i64 f17[8]={0};p64 rbp=f17;p64 rsp=rbp+6;{{{{pax=&ars[10];rax=*pax;i64 _br=rax;static i64 _bf8;static i64 _bp8=-1;i64 rbx;p64 pbx=0;if(call_kept(_br,_bf8,_bp8))rbx=_bf8;else{rbx=_br;pbx=any_to_obj(rbx,1);rax=str_to_any(_s24);static i64 rsi;p64 slt;rax=any_to_key(rax,rbx,&slt,pbx,&rsi,rsi,0);pax=slt;rbx=call_keep(rax,slt,_br,&_bf8,&_bp8);}{i64 _sv8=call_recv_get();call_recv_set(_br);i64 rsi=0;i64 rdi=1;p64 rbp=0;p64 rsp=arv+2;{{{{pax=&ars[2];rax=*pax;}rsp[0]=rax;}}}pbx=any_to_obj(rbx,1);rax=fun_to_get(pbx,x64)(rdi,rsp,pbx);call_recv_set(_sv8);}}i64 zfg=any_to_bit(rax,i64);if(zfg){{{{{i64 _iv=(1LL);pax=&f14[6];_iv=(i64)((u64)(*pax)+(u64)(_iv));*pax=_iv;rax=int_to_any(_iv);}}}}}}}}}}}}{i64 _iv=1LL;pax=&f15[7];_iv=(i64)((u64)(*pax)+(u64)(_iv));*pax=_iv;}}}}}}}{pax=&f14[6];rax=int_to_any(*pax);return rax;}}}}}}}while(0);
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
static i64 fun5_i(i64 arc,p64 arv,p64 art){art=env_to_get(art,p64);i64 rax=0;p64 pax=0;i08 eax=0;do{i64 rsi=0;i64 rdi=1;i64 f18[7]={0};p64 rbp=f18;p64 rsp=rbp+6;{{{p64 agv=arv;{{}}}_ts5:;{{{{{i64 _iv=(0LL);pax=&f18[6];*pax=_iv;}}{i64 rsi=0;i64 rdi=2;i64 f19[8]={0};p64 rbp=f19;p64 rsp=rbp+6;{{{{i64 _lv2_0=f19[7];i64 _lv2_1=f18[6];i64 _lv2_2=ars[2];i64 _lv2_3=ars[11];_lv2_0=(0LL);{while(((_lv2_0)<((1500LL)))){_lv2_1=(i64)((u64)(_lv2_1)+(u64)(any_to_int(({i64 _lm1[2];_lm1[0]=_lv2_2;_lm1[1]=_lv2_3;typ_str_search(2,_lm1);}))));_lv2_0=(i64)((u64)(_lv2_0)+(u64)(1LL));}}_ld2:;f19[7]=_lv2_0;f18[6]=_lv2_1;ars[2]=_lv2_2;ars[11]=_lv2_3;}}}}}{pax=&f18[6];rax=int_to_any(*pax);return rax;}}}}}}}while(0);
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
static i64 fun6_i(i64 arc,p64 arv,p64 art){art=env_to_get(art,p64);i64 rax=0;p64 pax=0;i08 eax=0;do{i64 rsi=0;i64 rdi=1;i64 f20[7]={0};p64 rbp=f20;p64 rsp=rbp+6;{{{p64 agv=arv;{{}}}_ts6:;{{{{{i64 _iv=(0LL);pax=&f20[6];*pax=_iv;}}{i64 rsi=0;i64 rdi=2;i64 f21[8]={0};p64 rbp=f21;p64 rsp=rbp+6;{{{{i64 _lv3_0=f21[7];i64 _lv3_1=f20[6];i64 _lv3_2=ars[2];i64 _lv3_3=ars[12];_lv3_0=(0LL);{while(((_lv3_0)<((200LL)))){_lv3_1=(i64)((u64)(_lv3_1)+(u64)(any_to_int(({i64 _lm2[2];_lm2[0]=_lv3_2;_lm2[1]=_lv3_3;typ_str_search(2,_lm2);}))));_lv3_0=(i64)((u64)(_lv3_0)+(u64)(1LL));}}_ld3:;f21[7]=_lv3_0;f20[6]=_lv3_1;ars[2]=_lv3_2;ars[12]=_lv3_3;}}}}}{pax=&f20[6];rax=int_to_any(*pax);return rax;}}}}}}}while(0);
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
static i64 fun7_i(i64 arc,p64 arv,p64 art){art=env_to_get(art,p64);i64 rax=0;p64 pax=0;i08 eax=0;do{i64 rsi=0;i64 rdi=1;i64 f22[7]={0};p64 rbp=f22;p64 rsp=rbp+6;{{{p64 agv=arv;{{}}}_ts7:;{{{{{i64 _iv=(0LL);pax=&f22[6];*pax=_iv;}}{i64 rsi=0;i64 rdi=2;i64 f23[8]={0};p64 rbp=f23;p64 rsp=rbp+6;{{{{i64 _lv4_0=f23[7];i64 _lv4_1=f22[6];i64 _lv4_2=ars[2];i64 _lv4_3=ars[13];_lv4_0=(0LL);{while(((_lv4_0)<((3000LL)))){_lv4_1=(i64)((u64)(_lv4_1)+(u64)(any_to_int(({i64 _lm3[2];_lm3[0]=_lv4_2;_lm3[1]=_lv4_3;typ_str_search(2,_lm3);}))));_lv4_0=(i64)((u64)(_lv4_0)+(u64)(1LL));}}_ld4:;f23[7]=_lv4_0;f22[6]=_lv4_1;ars[2]=_lv4_2;ars[13]=_lv4_3;}}}}}{pax=&f22[6];rax=int_to_any(*pax);return rax;}}}}}}}while(0);
#if defined(__clang__) && !defined(__TINYC__)
return rax;
#else
return ally_tail_finish(rax);
#endif
}static i64 fun7_i(i64,p64,p64);
static i64 fun7(i64 arc,p64 arv,p64 art){if(ally_tail_body()){
#if defined(__clang__) && !defined(__TINYC__)
ally_musttail return fun7_i(arc,arv,art);
#else
return fun7_i(arc,arv,art);
#endif
}return ally_enter(fun7_i,arc,arv,art);}
static i64 fun8_i(i64 arc,p64 arv,p64 art){art=env_to_get(art,p64);i64 rax=0;p64 pax=0;i08 eax=0;do{i64 rsi=0;i64 rdi=1;i64 f24[7]={0};p64 rbp=f24;p64 rsp=rbp+6;{{{p64 agv=arv;{{}}}_ts8:;{{{{{i64 _iv=(0LL);pax=&f24[6];*pax=_iv;}}{i64 rsi=0;i64 rdi=2;i64 f25[8]={0};p64 rbp=f25;p64 rsp=rbp+6;{{{{i64 _lv5_0=f25[7];i64 _lv5_1=f24[6];i64 _lv5_2=ars[2];i64 _lv5_3=ars[14];_lv5_0=(0LL);{while(((_lv5_0)<((400LL)))){_lv5_1=(i64)((u64)(_lv5_1)+(u64)(any_to_int(({i64 _lm4[2];_lm4[0]=_lv5_2;_lm4[1]=_lv5_3;typ_str_search(2,_lm4);}))));_lv5_0=(i64)((u64)(_lv5_0)+(u64)(1LL));}}_ld5:;f25[7]=_lv5_0;f24[6]=_lv5_1;ars[2]=_lv5_2;ars[14]=_lv5_3;}}}}}{pax=&f24[6];rax=int_to_any(*pax);return rax;}}}}}}}while(0);
#if defined(__clang__) && !defined(__TINYC__)
return rax;
#else
return ally_tail_finish(rax);
#endif
}static i64 fun8_i(i64,p64,p64);
static i64 fun8(i64 arc,p64 arv,p64 art){if(ally_tail_body()){
#if defined(__clang__) && !defined(__TINYC__)
ally_musttail return fun8_i(arc,arv,art);
#else
return fun8_i(arc,arv,art);
#endif
}return ally_enter(fun8_i,arc,arv,art);}
static i64 fun9_i(i64 arc,p64 arv,p64 art){art=env_to_get(art,p64);i64 rax=0;p64 pax=0;i08 eax=0;do{i64 rsi=0;i64 rdi=1;i64 f26[7]={0};p64 rbp=f26;p64 rsp=rbp+6;{{{p64 agv=arv;{{}}}_ts9:;{{{{{i64 _iv=(0LL);pax=&f26[6];*pax=_iv;}}{i64 rsi=0;i64 rdi=2;i64 f27[8]={0};p64 rbp=f27;p64 rsp=rbp+6;{{{{i64 rsi=0;i64 rdi=0;p64 rbp=0;{i64 _iv=(0LL);pax=&f27[7];*pax=_iv;}while(1){{i64 _il=({pax=&f27[7];*pax;});i64 _ir=(5000LL);rax=var_to_any(_il<_ir);}i64 zfg=any_to_bit(rax,i64);if(!zfg)break;{{{{{i64 _iv=({{i64 rbx=rax;p64 pbx=pax;{{{i64 rsi=0;i64 rdi=3;p64 rbp=0;p64 rsp=arv+2;{{{{pax=&ars[4];rax=*pax;}rsp[0]=rax;}{{pax=&ars[15];rax=*pax;}rsp[1]=rax;}{{rax=str_to_any(_s40);}rsp[2]=rax;}}}rax=typ_str_replace(rdi,rsp);}}rax=any_to_len(rbx,rax);}}any_to_int(rax);});pax=&f26[6];_iv=(i64)((u64)(*pax)+(u64)(_iv));*pax=_iv;}}}}}{i64 _iv=1LL;pax=&f27[7];_iv=(i64)((u64)(*pax)+(u64)(_iv));*pax=_iv;}}}}}}}{pax=&f26[6];rax=int_to_any(*pax);return rax;}}}}}}}while(0);
#if defined(__clang__) && !defined(__TINYC__)
return rax;
#else
return ally_tail_finish(rax);
#endif
}static i64 fun9_i(i64,p64,p64);
static i64 fun9(i64 arc,p64 arv,p64 art){if(ally_tail_body()){
#if defined(__clang__) && !defined(__TINYC__)
ally_musttail return fun9_i(arc,arv,art);
#else
return fun9_i(arc,arv,art);
#endif
}return ally_enter(fun9_i,arc,arv,art);}
static i64 fun10_i(i64 arc,p64 arv,p64 art){art=env_to_get(art,p64);i64 rax=0;p64 pax=0;i08 eax=0;do{i64 rsi=0;i64 rdi=1;i64 f28[7]={0};p64 rbp=f28;p64 rsp=rbp+6;{{{p64 agv=arv;{{}}}_ts10:;{{{{{i64 _iv=(0LL);pax=&f28[6];*pax=_iv;}}{i64 rsi=0;i64 rdi=2;i64 f29[8]={0};p64 rbp=f29;p64 rsp=rbp+6;{{{{i64 _lv6_0=f29[7];i64 _lv6_1=f28[6];i64 _lv6_2=ars[4];i64 _lv6_3=ars[16];_lv6_0=(0LL);{while(((_lv6_0)<((5000LL)))){_lv6_1=(i64)((u64)(_lv6_1)+(u64)(any_to_int(any_to_len(0,({i64 _lm5[2];_lm5[0]=_lv6_2;_lm5[1]=_lv6_3;typ_str_split(2,_lm5);})))));_lv6_0=(i64)((u64)(_lv6_0)+(u64)(1LL));}}_ld6:;f29[7]=_lv6_0;f28[6]=_lv6_1;ars[4]=_lv6_2;ars[16]=_lv6_3;}}}}}{pax=&f28[6];rax=int_to_any(*pax);return rax;}}}}}}}while(0);
#if defined(__clang__) && !defined(__TINYC__)
return rax;
#else
return ally_tail_finish(rax);
#endif
}static i64 fun10_i(i64,p64,p64);
static i64 fun10(i64 arc,p64 arv,p64 art){if(ally_tail_body()){
#if defined(__clang__) && !defined(__TINYC__)
ally_musttail return fun10_i(arc,arv,art);
#else
return fun10_i(arc,arv,art);
#endif
}return ally_enter(fun10_i,arc,arv,art);}
static i64 fun11_i(i64 arc,p64 arv,p64 art){art=env_to_get(art,p64);i64 rax=0;p64 pax=0;i08 eax=0;do{i64 rsi=0;i64 rdi=1;i64 f30[7]={0};p64 rbp=f30;p64 rsp=rbp+6;{{{p64 agv=arv;{{}}}_ts11:;{{{{{i64 _iv=(0LL);pax=&f30[6];*pax=_iv;}}{i64 rsi=0;i64 rdi=2;i64 f31[8]={0};p64 rbp=f31;p64 rsp=rbp+6;{{{{i64 rsi=0;i64 rdi=0;p64 rbp=0;{i64 _iv=(0LL);pax=&f31[7];*pax=_iv;}while(1){{i64 _il=({pax=&f31[7];*pax;});i64 _ir=(3000LL);rax=var_to_any(_il<_ir);}i64 zfg=any_to_bit(rax,i64);if(!zfg)break;{i64 rsi=0;i64 rdi=2;i64 f32[8]={0};p64 rbp=f32;p64 rsp=rbp+6;{{{i64 rsi=0;i64 rdi=2;i64 f33[8]={0};p64 rbp=f33;p64 rsp=rbp+6;{{{{pax=&ars[17];rax=*pax;i64 _br=rax;static i64 _bf9;static i64 _bp9=-1;i64 rbx;p64 pbx=0;if(call_kept(_br,_bf9,_bp9))rbx=_bf9;else{rbx=_br;pbx=any_to_obj(rbx,1);rax=str_to_any(_s24);static i64 rsi;p64 slt;rax=any_to_key(rax,rbx,&slt,pbx,&rsi,rsi,0);pax=slt;rbx=call_keep(rax,slt,_br,&_bf9,&_bp9);}{i64 _sv9=call_recv_get();call_recv_set(_br);i64 rsi=0;i64 rdi=1;p64 rbp=0;p64 rsp=arv+2;{{{{pax=&ars[5];rax=*pax;}rsp[0]=rax;}}}pbx=any_to_obj(rbx,1);rax=fun_to_get(pbx,x64)(rdi,rsp,pbx);call_recv_set(_sv9);}}i64 zfg=any_to_bit(rax,i64);if(zfg){{{{{i64 _iv=(1LL);pax=&f30[6];_iv=(i64)((u64)(*pax)+(u64)(_iv));*pax=_iv;rax=int_to_any(_iv);}}}}}}}}}}}}{i64 _iv=1LL;pax=&f31[7];_iv=(i64)((u64)(*pax)+(u64)(_iv));*pax=_iv;}}}}}}}{pax=&f30[6];rax=int_to_any(*pax);return rax;}}}}}}}while(0);
#if defined(__clang__) && !defined(__TINYC__)
return rax;
#else
return ally_tail_finish(rax);
#endif
}static i64 fun11_i(i64,p64,p64);
static i64 fun11(i64 arc,p64 arv,p64 art){if(ally_tail_body()){
#if defined(__clang__) && !defined(__TINYC__)
ally_musttail return fun11_i(arc,arv,art);
#else
return fun11_i(arc,arv,art);
#endif
}return ally_enter(fun11_i,arc,arv,art);}
static i64 fun12_i(i64 arc,p64 arv,p64 art){art=env_to_get(art,p64);i64 rax=0;p64 pax=0;i08 eax=0;do{i64 rsi=0;i64 rdi=1;i64 f34[7]={0};p64 rbp=f34;p64 rsp=rbp+6;{{{p64 agv=arv;{{}}}_ts12:;{{{{{i64 _iv=(0LL);pax=&f34[6];*pax=_iv;}}{i64 rsi=0;i64 rdi=2;i64 f35[8]={0};p64 rbp=f35;p64 rsp=rbp+6;{{{{i64 _lv7_0=f35[7];i64 _lv7_1=f34[6];i64 _lv7_2=ars[6];i64 _lv7_3=ars[18];_lv7_0=(0LL);{while(((_lv7_0)<((2000LL)))){_lv7_1=(i64)((u64)(_lv7_1)+(u64)(any_to_int(({i64 _lm6[2];_lm6[0]=_lv7_2;_lm6[1]=_lv7_3;typ_str_search(2,_lm6);}))));_lv7_0=(i64)((u64)(_lv7_0)+(u64)(1LL));}}_ld7:;f35[7]=_lv7_0;f34[6]=_lv7_1;ars[6]=_lv7_2;ars[18]=_lv7_3;}}}}}{pax=&f34[6];rax=int_to_any(*pax);return rax;}}}}}}}while(0);
#if defined(__clang__) && !defined(__TINYC__)
return rax;
#else
return ally_tail_finish(rax);
#endif
}static i64 fun12_i(i64,p64,p64);
static i64 fun12(i64 arc,p64 arv,p64 art){if(ally_tail_body()){
#if defined(__clang__) && !defined(__TINYC__)
ally_musttail return fun12_i(arc,arv,art);
#else
return fun12_i(arc,arv,art);
#endif
}return ally_enter(fun12_i,arc,arv,art);}

#include "runtime-noinline.h"
int main(int argc, char** argv){i64 rax=0;p64 pax=0;i08 eax=0;_argc=argc;_argv=argv;art=(p64)_re;ars=(p64)_rs;ars_end=ars+sizeof(_rs)/sizeof(i64);are=(p64)_re;arv=ars+1043;rex_static_fill(_st1,_r1,str_to_any(_s19),str_to_any(_s20),str_to_any(_s21),str_to_any(_s22));rex_static_fill(_st2,_r2,str_to_any(_s25),str_to_any(_s20),str_to_any(_s21),str_to_any(_s22));rex_static_fill(_st3,_r3,str_to_any(_s27),str_to_any(_s20),str_to_any(_s21),str_to_any(_s22));rex_static_fill(_st4,_r4,str_to_any(_s29),str_to_any(_s18),str_to_any(_s21),str_to_any(_s22));rex_static_fill(_st5,_r5,str_to_any(_s31),str_to_any(_s20),str_to_any(_s21),str_to_any(_s22));rex_static_fill(_st6,_r6,str_to_any(_s33),str_to_any(_s20),str_to_any(_s21),str_to_any(_s22));rex_static_fill(_st7,_r7,str_to_any(_s35),str_to_any(_s20),str_to_any(_s21),str_to_any(_s22));rex_static_fill(_st8,_r8,str_to_any(_s37),str_to_any(_s38),str_to_any(_s21),str_to_any(_s22));rex_static_fill(_st9,_r9,str_to_any(_s41),str_to_any(_s20),str_to_any(_s21),str_to_any(_s22));rex_static_fill(_st10,_r10,str_to_any(_s43),str_to_any(_s20),str_to_any(_s21),str_to_any(_s22));rex_static_fill(_st11,_r11,str_to_any(_s45),str_to_any(_s20),str_to_any(_s21),str_to_any(_s22));do{{{{{i64 mod_v=mod_sys();p64 pbx=&mod_v;{p64 mod=any_to_obj(*pbx,1);rax=str_to_any(_s0);static i64 rsi;p64 slt;rax=any_to_key(rax,*pbx,&slt,mod,&rsi,rsi,0);pax=slt;pax=&ars[0];*pax=rax;}}}{{i64 mod_v=mod_performance();p64 pbx=&mod_v;rax=*pbx;pax=&ars[1];*pax=rax;}}{{pax=&ars[2];*pax=rax;i64 rbx=rax;p64 pbx=pax;{{{{i64 rsi=0;i64 rdi=2;p64 rbp=0;p64 rsp=arv+3;{{{{rax=str_to_any(_s1);}rsp[0]=rax;}{{rax=any_to_dec(100,0);}rsp[1]=rax;}}}rax=typ_str_repeat(rdi,rsp);}}i64 rbx=rax;p64 pbx=pax;{rax=str_to_any(_s2);rax=any_to_add(rbx,rax);}}*pbx=rax;}}}{{pax=&ars[3];*pax=rax;i64 rbx=rax;p64 pbx=pax;{{{{i64 rsi=0;i64 rdi=2;p64 rbp=0;p64 rsp=arv+4;{{{{rax=str_to_any(_s3);}rsp[0]=rax;}{{rax=any_to_dec(1,0);}rsp[1]=rax;}}}rax=typ_str_repeat(rdi,rsp);}}i64 rbx=rax;p64 pbx=pax;{rax=str_to_any(_s4);rax=any_to_add(rbx,rax);}}*pbx=rax;}}}{{pax=&ars[4];*pax=rax;i64 rbx=rax;p64 pbx=pax;{{{i64 rsi=0;i64 rdi=2;p64 rbp=0;p64 rsp=arv+5;{{{{rax=str_to_any(_s5);}rsp[0]=rax;}{{rax=any_to_dec(20,0);}rsp[1]=rax;}}}rax=typ_str_repeat(rdi,rsp);}}*pbx=rax;}}}{{pax=&ars[5];*pax=rax;i64 rbx=rax;p64 pbx=pax;{{{i64 rsi=0;i64 rdi=2;p64 rbp=0;p64 rsp=arv+6;{{{{rax=str_to_any(_s6);}rsp[0]=rax;}{{rax=any_to_dec(12,0);}rsp[1]=rax;}}}rax=typ_str_repeat(rdi,rsp);}}*pbx=rax;}}}{{pax=&ars[6];*pax=rax;i64 rbx=rax;p64 pbx=pax;{{{{i64 rsi=0;i64 rdi=2;p64 rbp=0;p64 rsp=arv+7;{{{{rax=str_to_any(_s7);}rsp[0]=rax;}{{rax=any_to_dec(100,0);}rsp[1]=rax;}}}rax=typ_str_repeat(rdi,rsp);}}i64 rbx=rax;p64 pbx=pax;{rax=str_to_any(_s8);rax=any_to_add(rbx,rax);}}*pbx=rax;}}}{{pax=&ars[7];*pax=rax;i64 rbx=rax;p64 pbx=pax;{{p64 rbp=new_to_get(0,8);blk_kind_set(rbp,KIND_FUN);fun_to_set(rbp,&fun0);len_to_set(rbp,2);env_to_set(rbp,art);rax=fun_to_any(rbp);}*pbx=rax;}}}{{pax=&ars[7];rax=*pax;i64 rbx=rax;p64 pbx=0;{i64 rsi=0;i64 rdi=2;p64 rbp=0;p64 rsp=arv+8;{{{{rax=str_to_any(_s16);}rsp[0]=rax;}{{{p64 rbp=new_to_get(0,8);blk_kind_set(rbp,KIND_FUN);fun_to_set(rbp,&fun1);len_to_set(rbp,0);env_to_set(rbp,art);rax=fun_to_any(rbp);}}rsp[1]=rax;}}}pbx=any_to_obj(rbx,1);rax=fun0_i(rdi,rsp,pbx);
#if !defined(__clang__) || defined(__TINYC__)
rax=ally_tail_finish(rax);
#endif
}}}{{pax=&ars[8];*pax=rax;i64 rbx=rax;p64 pbx=pax;{rax=sub_to_any(_st1+2);*pbx=rax;}}}{{pax=&ars[7];rax=*pax;i64 rbx=rax;p64 pbx=0;{i64 rsi=0;i64 rdi=2;p64 rbp=0;p64 rsp=arv+9;{{{{rax=str_to_any(_s23);}rsp[0]=rax;}{{{p64 rbp=new_to_get(0,8);blk_kind_set(rbp,KIND_FUN);fun_to_set(rbp,&fun2);len_to_set(rbp,0);env_to_set(rbp,art);rax=fun_to_any(rbp);}}rsp[1]=rax;}}}pbx=any_to_obj(rbx,1);rax=fun0_i(rdi,rsp,pbx);
#if !defined(__clang__) || defined(__TINYC__)
rax=ally_tail_finish(rax);
#endif
}}}{{pax=&ars[9];*pax=rax;i64 rbx=rax;p64 pbx=pax;{rax=sub_to_any(_st2+2);*pbx=rax;}}}{{pax=&ars[7];rax=*pax;i64 rbx=rax;p64 pbx=0;{i64 rsi=0;i64 rdi=2;p64 rbp=0;p64 rsp=arv+10;{{{{rax=str_to_any(_s26);}rsp[0]=rax;}{{{p64 rbp=new_to_get(0,8);blk_kind_set(rbp,KIND_FUN);fun_to_set(rbp,&fun3);len_to_set(rbp,0);env_to_set(rbp,art);rax=fun_to_any(rbp);}}rsp[1]=rax;}}}pbx=any_to_obj(rbx,1);rax=fun0_i(rdi,rsp,pbx);
#if !defined(__clang__) || defined(__TINYC__)
rax=ally_tail_finish(rax);
#endif
}}}{{pax=&ars[10];*pax=rax;i64 rbx=rax;p64 pbx=pax;{rax=sub_to_any(_st3+2);*pbx=rax;}}}{{pax=&ars[7];rax=*pax;i64 rbx=rax;p64 pbx=0;{i64 rsi=0;i64 rdi=2;p64 rbp=0;p64 rsp=arv+11;{{{{rax=str_to_any(_s28);}rsp[0]=rax;}{{{p64 rbp=new_to_get(0,8);blk_kind_set(rbp,KIND_FUN);fun_to_set(rbp,&fun4);len_to_set(rbp,0);env_to_set(rbp,art);rax=fun_to_any(rbp);}}rsp[1]=rax;}}}pbx=any_to_obj(rbx,1);rax=fun0_i(rdi,rsp,pbx);
#if !defined(__clang__) || defined(__TINYC__)
rax=ally_tail_finish(rax);
#endif
}}}{{pax=&ars[11];*pax=rax;i64 rbx=rax;p64 pbx=pax;{rax=sub_to_any(_st4+2);*pbx=rax;}}}{{pax=&ars[7];rax=*pax;i64 rbx=rax;p64 pbx=0;{i64 rsi=0;i64 rdi=2;p64 rbp=0;p64 rsp=arv+12;{{{{rax=str_to_any(_s30);}rsp[0]=rax;}{{{p64 rbp=new_to_get(0,8);blk_kind_set(rbp,KIND_FUN);fun_to_set(rbp,&fun5);len_to_set(rbp,0);env_to_set(rbp,art);rax=fun_to_any(rbp);}}rsp[1]=rax;}}}pbx=any_to_obj(rbx,1);rax=fun0_i(rdi,rsp,pbx);
#if !defined(__clang__) || defined(__TINYC__)
rax=ally_tail_finish(rax);
#endif
}}}{{pax=&ars[12];*pax=rax;i64 rbx=rax;p64 pbx=pax;{rax=sub_to_any(_st5+2);*pbx=rax;}}}{{pax=&ars[7];rax=*pax;i64 rbx=rax;p64 pbx=0;{i64 rsi=0;i64 rdi=2;p64 rbp=0;p64 rsp=arv+13;{{{{rax=str_to_any(_s32);}rsp[0]=rax;}{{{p64 rbp=new_to_get(0,8);blk_kind_set(rbp,KIND_FUN);fun_to_set(rbp,&fun6);len_to_set(rbp,0);env_to_set(rbp,art);rax=fun_to_any(rbp);}}rsp[1]=rax;}}}pbx=any_to_obj(rbx,1);rax=fun0_i(rdi,rsp,pbx);
#if !defined(__clang__) || defined(__TINYC__)
rax=ally_tail_finish(rax);
#endif
}}}{{pax=&ars[13];*pax=rax;i64 rbx=rax;p64 pbx=pax;{rax=sub_to_any(_st6+2);*pbx=rax;}}}{{pax=&ars[7];rax=*pax;i64 rbx=rax;p64 pbx=0;{i64 rsi=0;i64 rdi=2;p64 rbp=0;p64 rsp=arv+14;{{{{rax=str_to_any(_s34);}rsp[0]=rax;}{{{p64 rbp=new_to_get(0,8);blk_kind_set(rbp,KIND_FUN);fun_to_set(rbp,&fun7);len_to_set(rbp,0);env_to_set(rbp,art);rax=fun_to_any(rbp);}}rsp[1]=rax;}}}pbx=any_to_obj(rbx,1);rax=fun0_i(rdi,rsp,pbx);
#if !defined(__clang__) || defined(__TINYC__)
rax=ally_tail_finish(rax);
#endif
}}}{{pax=&ars[14];*pax=rax;i64 rbx=rax;p64 pbx=pax;{rax=sub_to_any(_st7+2);*pbx=rax;}}}{{pax=&ars[7];rax=*pax;i64 rbx=rax;p64 pbx=0;{i64 rsi=0;i64 rdi=2;p64 rbp=0;p64 rsp=arv+15;{{{{rax=str_to_any(_s36);}rsp[0]=rax;}{{{p64 rbp=new_to_get(0,8);blk_kind_set(rbp,KIND_FUN);fun_to_set(rbp,&fun8);len_to_set(rbp,0);env_to_set(rbp,art);rax=fun_to_any(rbp);}}rsp[1]=rax;}}}pbx=any_to_obj(rbx,1);rax=fun0_i(rdi,rsp,pbx);
#if !defined(__clang__) || defined(__TINYC__)
rax=ally_tail_finish(rax);
#endif
}}}{{pax=&ars[15];*pax=rax;i64 rbx=rax;p64 pbx=pax;{rax=sub_to_any(_st8+2);*pbx=rax;}}}{{pax=&ars[7];rax=*pax;i64 rbx=rax;p64 pbx=0;{i64 rsi=0;i64 rdi=2;p64 rbp=0;p64 rsp=arv+16;{{{{rax=str_to_any(_s39);}rsp[0]=rax;}{{{p64 rbp=new_to_get(0,8);blk_kind_set(rbp,KIND_FUN);fun_to_set(rbp,&fun9);len_to_set(rbp,0);env_to_set(rbp,art);rax=fun_to_any(rbp);}}rsp[1]=rax;}}}pbx=any_to_obj(rbx,1);rax=fun0_i(rdi,rsp,pbx);
#if !defined(__clang__) || defined(__TINYC__)
rax=ally_tail_finish(rax);
#endif
}}}{{pax=&ars[16];*pax=rax;i64 rbx=rax;p64 pbx=pax;{rax=sub_to_any(_st9+2);*pbx=rax;}}}{{pax=&ars[7];rax=*pax;i64 rbx=rax;p64 pbx=0;{i64 rsi=0;i64 rdi=2;p64 rbp=0;p64 rsp=arv+17;{{{{rax=str_to_any(_s42);}rsp[0]=rax;}{{{p64 rbp=new_to_get(0,8);blk_kind_set(rbp,KIND_FUN);fun_to_set(rbp,&fun10);len_to_set(rbp,0);env_to_set(rbp,art);rax=fun_to_any(rbp);}}rsp[1]=rax;}}}pbx=any_to_obj(rbx,1);rax=fun0_i(rdi,rsp,pbx);
#if !defined(__clang__) || defined(__TINYC__)
rax=ally_tail_finish(rax);
#endif
}}}{{pax=&ars[17];*pax=rax;i64 rbx=rax;p64 pbx=pax;{rax=sub_to_any(_st10+2);*pbx=rax;}}}{{pax=&ars[7];rax=*pax;i64 rbx=rax;p64 pbx=0;{i64 rsi=0;i64 rdi=2;p64 rbp=0;p64 rsp=arv+18;{{{{rax=str_to_any(_s44);}rsp[0]=rax;}{{{p64 rbp=new_to_get(0,8);blk_kind_set(rbp,KIND_FUN);fun_to_set(rbp,&fun11);len_to_set(rbp,0);env_to_set(rbp,art);rax=fun_to_any(rbp);}}rsp[1]=rax;}}}pbx=any_to_obj(rbx,1);rax=fun0_i(rdi,rsp,pbx);
#if !defined(__clang__) || defined(__TINYC__)
rax=ally_tail_finish(rax);
#endif
}}}{{pax=&ars[18];*pax=rax;i64 rbx=rax;p64 pbx=pax;{rax=sub_to_any(_st11+2);*pbx=rax;}}}{{pax=&ars[7];rax=*pax;i64 rbx=rax;p64 pbx=0;{i64 rsi=0;i64 rdi=2;p64 rbp=0;p64 rsp=arv+19;{{{{rax=str_to_any(_s46);}rsp[0]=rax;}{{{p64 rbp=new_to_get(0,8);blk_kind_set(rbp,KIND_FUN);fun_to_set(rbp,&fun12);len_to_set(rbp,0);env_to_set(rbp,art);rax=fun_to_any(rbp);}}rsp[1]=rax;}}}pbx=any_to_obj(rbx,1);rax=fun0_i(rdi,rsp,pbx);
#if !defined(__clang__) || defined(__TINYC__)
rax=ally_tail_finish(rax);
#endif
}}}}}}while(0);ally_loop_drain();return 0;}