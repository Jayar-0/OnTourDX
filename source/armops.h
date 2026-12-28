#pragma once
/* Support for the statically translated ARM instructions in main.h. */
static U plusFlags(U a,U b,U *state){
 U out=a+b;
 *state=(*state&0xfffffff)|(out&0x80000000u)|((out==0)<<30)|((out<a)<<29)|((~(a^b)&(a^out))>>31<<28);
 return out;
}
static U minusFlags(U a,U b,U *state){
 U out=a-b;
 *state=(*state&0xfffffff)|(out&0x80000000u)|((out==0)<<30)|((a>=b)<<29)|(((a^b)&(a^out))>>31<<28);
 return out;
}
static U logicFlags(U out,U carry,U *state){
 *state=(*state&0x1fffffff)|(out&0x80000000u)|((out==0)<<30)|(carry<<29);
 return out;
}
static U shiftLeft(U a,U n,U*c){
 if(!n)return a;
 *c=n<=32?(a>>(32-n))&1:0;
 return n>=32?0:a<<n;
}
static U shiftRight(U a,U n,U*c){
 if(!n)return a;
 *c=n<=32?(a>>(n-1))&1:0;
 return n>=32?0:a>>n;
}
static U arithmeticRight(U a,U n,U*c){
 if(!n)return a;
 *c=n>=32?a>>31:(a>>(n-1))&1;
 return (U)((int32_t)a>>(n>=32?31:n));
}
static U rotateRight(U a,U n,U*c){
 if(!n)return a;
 *c=(a>>((n-1)&31))&1;
 return a>>(n&31)|a<<((-n)&31);
}
