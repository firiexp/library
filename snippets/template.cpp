// My library: https://firiexp.github.io/library/
// template with fastio: https://firiexp.github.io/library/snippets/template.cpp
#ifdef LOCAL
#undef NDEBUG
#elif !defined(NDEBUG)
#define NDEBUG
#endif
#include <bits/stdc++.h>
using namespace std;
static const int MOD = 998244353;
template<class T> constexpr T INF=numeric_limits<T>::max()/32*15+208;
using ll = long long;
using uint = unsigned;
using ull = unsigned long long;
constexpr int dx[4]={1,0,-1,0},dy[4]={0,1,0,-1},dx8[8]={1,1,0,-1,-1,-1,0,1},dy8[8]={0,1,1,1,0,-1,-1,-1};
#ifndef FIRIEXP_LIBRARY_UTIL_BASIC_IFLOOR_CPP
#define FIRIEXP_LIBRARY_UTIL_BASIC_IFLOOR_CPP
template<class T> T ifloor(T x,T y){return x/y-(x%y?(x<0)^(y<0):0);}
template<class T> T iceil(T x,T y){return x/y+(x%y?(x>=0)^(y<0):0);}
#endif
#ifndef FIRIEXP_LIBRARY_CHMIN_CHMAX_DEFINED
#define FIRIEXP_LIBRARY_CHMIN_CHMAX_DEFINED
template<class T> bool chmax(T&a,const T&b){return a<b?(a=b,1):0;}
template<class T> bool chmin(T&a,const T&b){return a>b?(a=b,1):0;}
#endif

#ifndef FIRIEXP_LIBRARY_UTIL_BASIC_FASTIO_CPP
#define FIRIEXP_LIBRARY_UTIL_BASIC_FASTIO_CPP
extern "C" int fileno(FILE *); extern "C" int isatty(int);
template<class T, class = void> struct FastIoUnsigned {};
template<class T> struct FastIoUnsigned<T, enable_if_t<is_integral_v<T>>>
    : make_unsigned<conditional_t<is_same_v<T, bool>, unsigned, T>> {};
#ifdef __SIZEOF_INT128__
template<> struct FastIoUnsigned<__int128> { using type = unsigned __int128; };
template<> struct FastIoUnsigned<unsigned __int128> : FastIoUnsigned<__int128> {};
#endif

template<int K> struct FastIoTag:FastIoTag<K-1>{};
template<> struct FastIoTag<0>{};
struct FastIOTb{char n[40000]{};constexpr FastIOTb(){for(int i=0;i<10000;++i){int x=i;for(int j=3;j>=0;--j)n[i*4+j]=char('0'+x%10),x/=10;}}};
struct Scanner{
    static constexpr int B=1<<17,O=64,Q=1024,D=16; char b[B+1]; int I=0,S=0;unsigned char M=isatty(fileno(stdin))?2:0;string nt;
    __attribute__((always_inline)) static uint p8(const char*p){ull x;memcpy(&x,p,8);
#if defined(__BYTE_ORDER__) && __BYTE_ORDER__ == __ORDER_BIG_ENDIAN__
        x=__builtin_bswap64(x);
#endif
        x-=0x3030303030303030ULL;x=(x*10+(x>>8))&0x00ff00ff00ff00ffULL;x=(x*100+(x>>16))&0x0000ffff0000ffffULL;return uint(x*10000+(x>>32));}
    __attribute__((always_inline)) static bool d8(const char*p){ull x;memcpy(&x,p,8);return (((x+0x4646464646464646ULL)|(x-0x3030303030303030ULL))&0x8080808080808080ULL)==0;}
    template<class U> __attribute__((noinline)) U lng(char c){const char*p=b+I-1,*e=b+S;U y=0;if(c>='0'&&e-p>=16&&p[15]>='0'&&d8(p)&&d8(p+8)){
        y=U(p8(p))*100000000+p8(p+8);p+=16;while(*p>='0')y=U(y*10+(*p&15)),++p;I=(int)(p-b)+1;return y;}while(c>='0')y=U(y*10+(c&15)),c=b[I++];return y;}
    void ld(){int l=S-I;memmove(b,b+I,l);if(M==2)S=l+(fgets(b+l,B+1-l,stdin)?(int)strlen(b+l):0);else{S=l+(int)fread(b+l,1,B-l,stdin);int n=min(S,Q),s=0,m=0;
        for(int i=0;i<n;++i){s+=b[i]<=' ';m+=b[i]=='-';}M=s*D<n-m;}I=0;b[S]=0;}
    void nd(){if(I+(M==2?1:O)>S) ld();} void bk(){nd();while(b[I]&&b[I]<=' '){++I;nd();}} char skip(){bk(); return b[I++];}
    template<class T,class U=typename FastIoUnsigned<remove_cv_t<T>>::type> void read(T&x){
        char c=skip();bool neg=T(-1)<T(0)&&c=='-';if(neg){if(M==2)nd();c=b[I++];}U y=0;
        if(__builtin_expect(M,0)){if(M==1)y=lng<U>(c);else while(c>='0')y=U(y*10+(c&15)),nd(),c=b[I++];}else while(c>='0')y=U(y*10+(c&15)),c=b[I++];
        x=neg&&y?-T(y-1)-1:T(y);}
    template<class T,enable_if_t<is_floating_point_v<T>,int> =0> void read(T&x){read(nt);const char*f=nt.data(),*l=f+nt.size();auto r=from_chars(f,l,x);if(r.ec!=errc{}||r.ptr!=l)__builtin_trap();}
    template<class T,size_t I=0> void rt(T&t){if constexpr(I<tuple_size<T>::value){read(std::get<I>(t));rt<T,I+1>(t);}}
    template<class T> auto get(T&a,FastIoTag<3>)->decltype(a.begin(),a.end(),void()){for(auto&x:a)read(x);}
    template<class T> auto get(T&x,FastIoTag<2>)->decltype(declval<const T&>().value(),void()){ll v;read(v);x=T(v);}
    template<class T> auto get(T&t,FastIoTag<1>)->decltype(tuple_size<T>::value,void()){rt(t);}
    template<class T> auto get(T&x,FastIoTag<0>)->decltype(x.assign(declval<const string&>()),void()){string s;read(s);if(!x.assign(s))__builtin_trap();}
    template<class T> auto read(T&x)->decltype(get(x,FastIoTag<3>{})){get(x,FastIoTag<3>{});}
    template<class H,class N,class... T> void read(H&h,N&n,T&...t){read(h);read(n,t...);}
    void read(char&c){c=skip();}
    void read(string &s){s.clear();bk();for(;;){int l=I;while(I<S&&b[I]>' ')++I;s.append(b+l,I-l);if(I<S){++I;break;}ld();if(!S) break;}}
} din; template<class T> Scanner& operator>>(Scanner&in,T&x){ in.read(x); return in; }
struct Printer{
    static constexpr int B=1<<17,O=64,P=15;char b[B];int I=0;bool o=isatty(fileno(stdout));string nb;inline static constexpr FastIOTb Tb{};
    ~Printer(){flush();} void flush(){if(I) fwrite(b,1,I,stdout),I=0; }
    void pc(char c){if(I>B-O) flush(); b[I++]=c; if(o&&c=='\n') flush(); }
    void pr(const char*s,size_t n){if(o){for(size_t i=0;i<n;++i)pc(s[i]);return;}while(n){if(I==B)flush();size_t k=min(n,(size_t)(B-I));memcpy(b+I,s,k);I+=(int)k;s+=k;n-=k;}}
    void print(bool x){pc(char('0'+x));}void print(char c){pc(c);}void print(const char* s){pr(s,strlen(s));}void print(const string&s){pr(s.data(),s.size());}
    char* wt(char*q,uint x){if(x>=1000)return memcpy(q,Tb.n+(x<<2),4),(q+4);if(x>=100)return memcpy(q,Tb.n+(x<<2)+1,3),(q+3);
        if(x>=10){uint y=(x*205)>>11;*q++=char('0'+y);*q++=char('0'+x-y*10);return q;}*q=char('0'+x);return q+1;}
    void w4(char*q,uint x){memcpy(q,Tb.n+(x<<2),4);}void w8(char*q,uint x){w4(q,x/10000);w4(q+4,x%10000);}
    char* w32(char*q,uint x){if(x>=100000000){q=wt(q,x/100000000);w8(q,x%100000000);return q+8;}
        if(x>=10000){q=wt(q,x/10000);w4(q,x%10000);return q+4;}return wt(q,x);}
    __attribute__((noinline)) char* w64(char*q,ull x){
        if(x<=0xffffffffULL)return w32(q,uint(x));
        ull y=x/100000000;
        if(y<=0xffffffffULL)q=w32(q,uint(y));
        else{q=w32(q,y/100000000);w8(q,y%100000000);q+=8;}
        w8(q,x%100000000);return q+8;
    }
    template<class T,class U=typename FastIoUnsigned<T>::type> void print(T x){ if(I>B-O) flush(); U y=U(x);
        if constexpr(T(-1)<T(0))if(x<0)b[I++]='-',y=U(0)-y;
        if(!y){b[I++]='0';return;}char*q;
        if constexpr(sizeof(U)<=4)q=w32(b+I,(uint)y);else if constexpr(sizeof(U)<=8)q=w64(b+I,(ull)y);
        else{char W[3*sizeof(U)];int p=sizeof(W);while(y>=10000)p-=4,w4(W+p,y%10000),y/=10000;q=wt(b+I,(uint)y);memcpy(q,W+p,sizeof(W)-p);q+=sizeof(W)-p;}I=(int)(q-b);
    }
    template<class T,enable_if_t<is_floating_point_v<T>,int> =0> void wf(T x,int p){
        if(p<0)__builtin_trap();
        size_t z=size_t(p)+(sizeof(T)>8?5120:512);
        if(nb.size()<z)nb.resize(z);
        char*f=nb.data();auto r=to_chars(f,f+z,x,chars_format::fixed,p);
        if(r.ec!=errc{})__builtin_trap();
        pr(f,r.ptr-f);
    }
    void print_fixed(double x,int p=P){wf(x,p);}
    template<class T,enable_if_t<is_floating_point_v<T>&&!is_same_v<T,double>,int> =0> void print_fixed(T x,int p=P){wf(x,p);}
    template<class T,enable_if_t<is_floating_point_v<T>,int> =0> void print(T x){wf(x,P);}
    template<class T,size_t I=0> void pt(const T&t){if constexpr(I<tuple_size<T>::value){if constexpr(I>0)pc(' ');print(std::get<I>(t));pt<T,I+1>(t);}}
    template<class T> auto put(const T&a,FastIoTag<3>)->decltype(a.begin(),a.end(),void()){bool f=0;for(auto&&x:a){if(f)pc(' ');f=1;print(x);}}
    template<class T> auto put(const T&x,FastIoTag<2>)->decltype(x.value(),void()){print(x.value());}
    template<class T> auto put(const T&t,FastIoTag<1>)->decltype(tuple_size<T>::value,void()){pt(t);}
    template<class T> auto put(const T&x,FastIoTag<0>)->decltype(x.to_string(),void()){print(x.to_string());}
    template<class T> auto print(const T&x)->decltype(put(x,FastIoTag<3>{})){put(x,FastIoTag<3>{});}
    void puts(){pc('\n');}
    template<class H,class... T> void puts(const H&h,const T&...t){ print(h); ((pc(' '),print(t)),...); pc('\n'); }
    void puts_fixed(double x,int p=P){wf(x,p);pc('\n');}
    template<class T,enable_if_t<is_floating_point_v<T>&&!is_same_v<T,double>,int> =0> void puts_fixed(T x,int p=P){wf(x,p);pc('\n');}
} dout; template<class T> Printer& operator<<(Printer&out,const T&x){ out.print(x); return out; }
#endif

#ifdef LOCAL
namespace dbg_io{
template<class T> void pr(const T&x);
void pr(const string&s){cerr<<'"'<<s<<'"';}
void pr(string_view s){cerr<<'"'<<s<<'"';}
void pr(const char*s){cerr<<'"'<<s<<'"';}
void pr(char c){cerr<<'\''<<c<<'\'';}
void pr(bool b){cerr<<(b?"true":"false");}
#ifdef __SIZEOF_INT128__
void pr(unsigned __int128 x){if(!x){cerr<<'0';return;}string s;while(x)s.push_back(char('0'+x%10)),x/=10;reverse(s.begin(),s.end());cerr<<s;}
void pr(__int128 x){if(x<0)cerr<<'-',pr((unsigned __int128)0-x);else pr((unsigned __int128)x);}
#endif
template<class T> auto pv(const T&x,int)->decltype(cerr<<x,void()){cerr<<x;}
template<class T,size_t I=0> void pt(const T&t){if constexpr(I<tuple_size<T>::value){if constexpr(I>0)cerr<<", ";pr(std::get<I>(t));pt<T,I+1>(t);}}
template<class T> auto pv(const T&a,long)->decltype(a.begin(),a.end(),void()){cerr<<'[';bool f=0;for(auto&&x:a){if(f)cerr<<", ";f=1;pr(x);}cerr<<']';}
template<class T> auto pv(const T&t,...)->decltype(tuple_size<T>::value,void()){cerr<<'(';pt(t);cerr<<')';}
template<class T> void pr(const T&x){pv(x,0);}
void out(const char*){}
template<class H,class... T> void out(const char*s,const H&h,const T&...t){
    int d=0;const char*p=s;
    while(*p&&(*p!=','||d)){d+=(*p=='('||*p=='['||*p=='{')-(*p==')'||*p==']'||*p=='}');++p;}
    while(s<p&&*s<=' ')++s;
    cerr.write(s,p-s)<<" = ";pr(h);
    if constexpr(sizeof...(t))cerr<<", ",out(p+1,t...);else cerr<<'\n';
}
}
#define dbg(...) (cerr<<"[L"<<__LINE__<<"] ",dbg_io::out(#__VA_ARGS__,__VA_ARGS__))
#else
#define dbg(...) ((void)0)
#endif

int main(){
    return 0;
}
