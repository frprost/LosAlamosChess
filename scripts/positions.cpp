#include <bits/stdc++.h>
using namespace std; typedef long double D; mt19937_64 G(1);
struct M{int P,Q,R,N,B,x;}; int Z,H,nR,nN,nB0,nB1; // cote, cases, pieces initiales (fous par couleur de case)
 struct S{int r,f;};
D C(int n,int k){if(k<0||k>n)return 0;D r=1;for(int i=0;i<k;i++)r=r*(n-i)/(i+1);return r;}
int b[64]; // blanc +, noir -: 1P 2N 3R 4Q 5K 6B
bool att(int s,int c,int&cnt){cnt=0;int r=s/Z,f=s%Z;auto at=[&](int a,int e){return a<0||a>=Z||e<0||e>=Z?0:b[a*Z+e]*c;};
 for(int d:{-1,1})if(at(r-c,f+d)==1)cnt++;
 for(int i=-2;i<=2;i++)for(int j=-2;j<=2;j++)if(abs(i*j)==2&&at(r+i,f+j)==2)cnt++;
 for(int i=-1;i<=1;i++)for(int j=-1;j<=1;j++)if(i||j)for(int k=1;k<Z;k++){int a=r+i*k,e=f+j*k;if(a<0||a>=Z||e<0||e>=Z)break;int v=at(a,e);if(v){if(v==4||(v==3&&!(i*j))||(v==6&&i*j)||(v==5&&k==1))cnt++;break;}}
 return cnt;}
vector<S> W,B; unordered_set<uint64_t> bad;
// per origin file, fate: survivor idx, promoted, dead
bool dfs2(int,int,int,int,int,int,int);
bool dfs(int f,int uw,int ub,int pw,int pb,int cw,int cb){if(cw<0||cb<0)return 0;uint64_t k=f;for(int v:{uw,ub})k=k<<8|v;for(int v:{pw,pb,cw,cb})k=k<<5|v;if(bad.count(k))return 0;if(dfs2(f,uw,ub,pw,pb,cw,cb))return 1;bad.insert(k);return 0;}
bool dfs2(int f,int uw,int ub,int pw,int pb,int cw,int cb){ // remaining proms, capture budgets
 if(cw<0||cb<0)return 0;
 int left=Z-f;
 int rw=W.size()-__builtin_popcount(uw),rb=B.size()-__builtin_popcount(ub);
 if(rw+pw>left||rb+pb>left)return 0; if(!left)return 1;
 for(int i=-2;i<(int)W.size();i++){ if(i>=0&&(uw>>i&1))continue; if(i==-1&&!pw)continue;
  int a=i>=0?abs(W[i].f-f):0; if(i>=0&&a>W[i].r-1)continue; if(a>cw)continue;
  for(int j=-2;j<(int)B.size();j++){ if(j>=0&&(ub>>j&1))continue; if(j==-1&&!pb)continue;
   int c=j>=0?abs(B[j].f-f):0; if(j>=0&&c>Z-2-B[j].r)continue; if(c>cb)continue;
   int nu=i>=0?uw|1<<i:uw,nb=j>=0?ub|1<<j:ub,qw=pw-(i==-1),qb=pb-(j==-1);
   bool conf=i!=-2&&j!=-2&&!a&&!c&&(i==-1||j==-1||W[i].r>B[j].r);
   if(!conf){if(dfs(f+1,nu,nb,qw,qb,cw-a,cb-c))return 1;}
   else{ if(i==-1&&dfs(f+1,nu,nb,qw,qb,cw-1,cb))return 1; if(j==-1&&dfs(f+1,nu,nb,qw,qb,cw,cb-1))return 1;}
  }} return 0;}
int main(int ac,char**av){ // usage: ./positions 5|6|8 [echantillons] [graine]
 Z=ac>1?atoi(av[1]):6;long n=ac>2?atol(av[2]):5000000;G.seed(ac>3?atoi(av[3]):1);H=Z*Z;
 if(Z==5)nR=nN=1,nB0=1,nB1=0;else if(Z==6)nR=nN=2,nB0=nB1=0;else if(Z==8)nR=nN=2,nB0=nB1=1;else return 1;
 int nB=nB0+nB1,U=2+nR+nN+nB+Z,A=Z*(Z-2);
 vector<M> m;for(int P=0;P<=Z;P++)for(int Q=0;Q<=Z+1;Q++)for(int R=0;R<=Z+nR;R++)for(int N=0;N<=Z+nN;N++)for(int F=0;F<=(nB?Z+nB:0);F++){int x=max(0,Q-1)+max(0,R-nR)+max(0,N-nN)+max(0,F-nB);if(x+P<=Z)m.push_back({P,Q,R,N,F,x});}
 vector<double> w;w.reserve(m.size()*m.size());D T=0;
 for(auto&a:m)for(auto&c:m){int l=H-a.P-c.P;D v=C(A,a.P)*C(A-a.P,c.P);for(int k:{1,1,a.Q,a.R,a.N,a.B,c.Q,c.R,c.N,c.B}){v*=C(l,k);l-=k;}T+=v;w.push_back(T);}
 long k1=0,k2=0,k20=0,s2=0;uniform_real_distribution<double> u(0,(double)T);
 for(long t=0;t<n;t++){size_t z=min<size_t>(upper_bound(w.begin(),w.end(),u(G))-w.begin(),w.size()-1);M a=m[z/m.size()],c=m[z%m.size()];memset(b,0,sizeof b);W.clear();B.clear();
  vector<int>p(A),e;iota(p.begin(),p.end(),Z);shuffle(p.begin(),p.end(),G);
  for(int i=0;i<a.P;i++){b[p[i]]=1;W.push_back({p[i]/Z,p[i]%Z});}for(int i=0;i<c.P;i++){int s=p[a.P+i];b[s]=-1;B.push_back({s/Z,s%Z});}
  for(int i=0;i<H;i++)if(!b[i])e.push_back(i);shuffle(e.begin(),e.end(),G);int q=0,K=e[q++],L=e[q++];b[K]=5;b[L]=-5;
  auto put=[&](int k,int v){while(k--)b[e[q++]]=v;};put(a.Q,4);put(a.R,3);put(a.N,2);put(a.B,6);put(c.Q,-4);put(c.R,-3);put(c.N,-2);put(c.B,-6);
  int x,y;att(K,-1,x);att(L,1,y);int ok=(y==0&&x<=2)+(x==0&&y<=2);if(!ok)continue;k1+=ok;
  int g[2][2]={};for(int i=0;i<H;i++)if(abs(b[i])==6)g[b[i]<0][(i/Z+i%Z)&1]++;
  auto fix=[&](M&o,int*h){o.x+=max(0,h[0]-nB0)+max(0,h[1]-nB1)-max(0,o.B-nB);return o.x+o.P<=Z;};
  if(!fix(a,g[0])||!fix(c,g[1]))continue;
  int nw=1+a.P+a.Q+a.R+a.N+a.B,nb=1+c.P+c.Q+c.R+c.N+c.B;bad.clear();
  if(dfs(0,0,0,a.x,c.x,U-nb,U-nw)){k2+=ok;s2+=ok*ok;if(!a.x&&!c.x)k20+=ok;}}
 printf("%dx%d: materiel/camp %zu; placements x2 %.3Le; rois ok %.3Le; pions ok %.3Le +- %.1f%% (n=%ld; sans promotion n=%ld)\n",Z,Z,m.size(),2*T,T*k1/n,T*k2/n,k2?100*sqrt((double)s2)/k2:0.,k2,k20);}
