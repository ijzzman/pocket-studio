#include <stddef.h>
#include <stdarg.h>
void *memset(void*p,int v,size_t n){unsigned char*d=p;while(n--)*d++=(unsigned char)v;return p;}
void *memcpy(void*p,const void*q,size_t n){unsigned char*d=p;const unsigned char*s=q;while(n--)*d++=*s++;return p;}
int memcmp(const void*p,const void*q,size_t n){const unsigned char*a=p,*b=q;while(n--){if(*a!=*b)return (int)*a-(int)*b;a++;b++;}return 0;}
size_t strlen(const char*s){size_t n=0;while(s[n])n++;return n;}
static void put(char*d,size_t n,size_t*i,char c){if(*i+1<n)d[*i]=c;(*i)++;}
int snprintf(char*d,size_t n,const char*f,...){va_list ap;va_start(ap,f);size_t i=0;while(*f){if(*f!='%'){put(d,n,&i,*f++);continue;}f++;if(*f=='%'){put(d,n,&i,*f++);continue;}int zero=0,width=0,precision=-1;if(*f=='0'){zero=1;f++;}while(*f>='0'&&*f<='9'){width=width*10+(*f++-'0');}if(*f=='.'){f++;if(*f=='*'){precision=va_arg(ap,int);f++;}else{precision=0;while(*f>='0'&&*f<='9')precision=precision*10+(*f++-'0');}}char c=*f?*f++:0;if(c=='s'){const char*s=va_arg(ap,const char*);for(int k=0;s[k]&&(precision<0||k<precision);k++)put(d,n,&i,s[k]);}else if(c=='d'||c=='u'){unsigned x;int neg=0;if(c=='d'){int v=va_arg(ap,int);neg=v<0;x=neg?0u-(unsigned)v:(unsigned)v;}else x=va_arg(ap,unsigned);char b[16];int k=0;do{b[k++]=(char)('0'+x%10);x/=10;}while(x);if(neg&&zero)put(d,n,&i,'-');for(int j=k+neg;j<width;j++)put(d,n,&i,zero?'0':' ');if(neg&&!zero)put(d,n,&i,'-');while(k)put(d,n,&i,b[--k]);}else{put(d,n,&i,'?');}}va_end(ap);if(n)d[i<n?i:n-1]=0;return (int)i;}
