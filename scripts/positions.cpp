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
   else{ if(i==-1&&dfs(f+1,nu,nb,qw,qb,cw-1,cb))return 1; if(j==-1&&dfs(f+1,nu,nb,qw,qb,cw,cb-1))return 1;
    // deux pions croises sur leur colonne d'origine : l'un est sorti par une prise et revenu par une autre
    if(i>=0&&W[i].r>=3&&dfs(f+1,nu,nb,qw,qb,cw-2,cb))return 1; if(j>=0&&Z-2-B[j].r>=2&&dfs(f+1,nu,nb,qw,qb,cw,cb-2))return 1;}
  }} return 0;}
// Dernier coup : le camp c (+1 ou -1) vient de jouer. Existe-t-il un coup a reprendre, tel que le roi adverse k
// n'etait pas en echec avant ? cap : une prise est possible (l'adversaire a perdu au moins une piece).
bool dernier(int c,int k,bool cap){int cnt;
 auto essai=[&](int s,int t,int avant,bool pris,bool vide){int v=b[s];b[t]=avant;b[s]=0;bool ok=vide&&!att(k,c,cnt);
  if(!ok&&pris&&cap)for(int x:{2,3,4,6,1}){if(x==6&&!(nB0+nB1))continue;if(x==1&&(s/Z==0||s/Z==Z-1))continue;b[s]=-c*x;if(!att(k,c,cnt)){ok=1;break;}}
  b[t]=0;b[s]=v;return ok;};
 for(int s=0;s<H;s++){int v=b[s]*c;if(v<=0)continue;int r=s/Z,f=s%Z;auto in=[&](int a,int e){return a>=0&&a<Z&&e>=0&&e<Z&&!b[a*Z+e];};
  int fin=c>0?Z-1:0,deb=c>0?1:Z-2;
  if(v==1||(r==fin&&v!=5)){int a=r-c;if(!(v==1&&r==deb)){ // coup de pion ou promotion
    if(in(a,f)&&essai(s,a*Z+f,c,0,1))return 1;
    for(int d:{-1,1})if(in(a,f+d)&&essai(s,a*Z+f+d,c,1,0))return 1;
    if(Z==8&&v==1&&r==deb+2*c&&in(a,f)&&in(a-c,f)&&essai(s,(a-c)*Z+f,c,0,1))return 1;}}
  if(v==1)continue;
  if(v==2){for(int i=-2;i<=2;i++)for(int j=-2;j<=2;j++)if(abs(i*j)==2&&in(r+i,f+j)&&essai(s,(r+i)*Z+f+j,v*c,1,1))return 1;continue;}
  for(int i=-1;i<=1;i++)for(int j=-1;j<=1;j++)if((i||j)&&!(v==3&&i*j)&&!(v==6&&!(i*j)))for(int q=1;q<(v==5?2:Z);q++){int a=r+i*q,e=f+j*q;if(!in(a,e))break;
    if(v==5&&max(abs(a-k/Z),abs(e-k%Z))<2)continue;if(essai(s,a*Z+e,v*c,1,1))return 1;}
 }return 0;}
// Controle : parties au hasard. Toute position atteinte doit passer tous les filtres.
int controle(int U,long parties){long np=0,mauvais[4]={},prom=0;const char*dep=Z==5?"32645":Z==6?"324523":"32645623";
 for(long g=0;g<parties;g++){memset(b,0,sizeof b);for(int f=0;f<Z;f++){b[f]=dep[f]-'0';b[Z+f]=1;b[H-Z+f]=-(dep[f]-'0');b[H-2*Z+f]=-1;}
  int c=1;for(int pl=0;pl<300;pl++,c=-c){struct C{int s,t,v;};vector<C> l;int cnt;
   for(int s=0;s<H;s++){int v=b[s]*c;if(v<=0)continue;int r=s/Z,f=s%Z;auto dans=[&](int a,int e){return a>=0&&a<Z&&e>=0&&e<Z;};
    auto aj=[&](int a,int e){int t=a*Z+e;if(v==1&&(a==0||a==Z-1)){for(int x:{2,3,4,6})if(x!=6||nB0+nB1)l.push_back({s,t,x*c});}else l.push_back({s,t,v*c});};
    if(v==1){int a=r+c;if(!b[a*Z+f]){aj(a,f);if(Z==8&&r==(c>0?1:Z-2)&&!b[(a+c)*Z+f])aj(a+c,f);}for(int d:{-1,1})if(dans(a,f+d)&&b[a*Z+f+d]*c<0)aj(a,f+d);}
    else for(int i=-2;i<=2;i++)for(int j=-2;j<=2;j++){bool cv=abs(i*j)==2;if(v==2?!cv:(max(abs(i),abs(j))!=1||(v==3&&i*j)||(v==6&&!(i*j))))continue;
     for(int q=1;q<(v==2||v==5?2:Z);q++){int a=r+i*q,e=f+j*q;if(!dans(a,e)||b[a*Z+e]*c>0)break;aj(a,e);if(b[a*Z+e])break;}}}
   shuffle(l.begin(),l.end(),G);bool joue=0;
   for(auto&m:l){int x=b[m.s],y=b[m.t];b[m.t]=m.v;b[m.s]=0;int k=find(b,b+H,5*c)-b;if(att(k,-c,cnt)){b[m.s]=x;b[m.t]=y;continue;}prom+=x!=m.v;joue=1;break;}
   if(!joue)break;np++;
   int n[2][7]={},g2[2][2]={},tot[2]={};W.clear();B.clear();for(int i=0;i<H;i++)if(b[i]){int d=b[i]<0,v=abs(b[i]);n[d][v]++;tot[d]++;if(v==6)g2[d][(i/Z+i%Z)&1]++;if(v==1)(d?B:W).push_back({i/Z,i%Z});}
   int xs[2];for(int d=0;d<2;d++)xs[d]=max(0,n[d][4]-1)+max(0,n[d][3]-nR)+max(0,n[d][2]-nN)+max(0,g2[d][0]-nB0)+max(0,g2[d][1]-nB1);
   int k=find(b,b+H,-5*c)-b;att(k,c,cnt);mauvais[0]+=cnt>2;bad.clear();mauvais[1]+=!dfs(0,0,0,xs[0],xs[1],U-tot[1],U-tot[0]);
   mauvais[2]+=!dernier(c,k,tot[c>0?1:0]<U);
   if(n[0][1]+n[1][1]+n[0][2]+n[1][2]+n[0][3]+n[1][3]+n[0][4]+n[1][4]+n[0][6]+n[1][6]==0)break;}}
 printf("%dx%d controle : %ld positions atteintes, %ld promotions ; rejets : echecs %ld, pions %ld, dernier coup %ld\n",Z,Z,np,prom,mauvais[0],mauvais[1],mauvais[2]);return mauvais[0]+mauvais[1]+mauvais[2]>0;}
int main(int ac,char**av){ // usage: ./positions 5|6|8 [echantillons] [graine], ou ./positions 5|6|8 controle [parties]
 Z=ac>1?atoi(av[1]):6;long n=ac>2?atol(av[2]):5000000;G.seed(ac>3?atoi(av[3]):1);H=Z*Z;
 if(Z==5)nR=nN=1,nB0=1,nB1=0;else if(Z==6)nR=nN=2,nB0=nB1=0;else if(Z==8)nR=nN=2,nB0=nB1=1;else return 1;
 int nB=nB0+nB1,U=2+nR+nN+nB+Z,A=Z*(Z-2);
 if(ac>2&&!strcmp(av[2],"controle"))return controle(U,ac>3?atol(av[3]):2000);
 vector<M> m;for(int P=0;P<=Z;P++)for(int Q=0;Q<=Z+1;Q++)for(int R=0;R<=Z+nR;R++)for(int N=0;N<=Z+nN;N++)for(int F=0;F<=(nB?Z+nB:0);F++){int x=max(0,Q-1)+max(0,R-nR)+max(0,N-nN)+max(0,F-nB);if(x+P<=Z)m.push_back({P,Q,R,N,F,x});}
 vector<double> w;w.reserve(m.size()*m.size());D T=0;
 for(auto&a:m)for(auto&c:m){int l=H-a.P-c.P;D v=C(A,a.P)*C(A-a.P,c.P);for(int k:{1,1,a.Q,a.R,a.N,a.B,c.Q,c.R,c.N,c.B}){v*=C(l,k);l-=k;}T+=v;w.push_back(T);}
 long ka=0,kc=0,k1=0,k3=0,s3=0,k2=0,k20=0,s2=0;uniform_real_distribution<double> u(0,(double)T);
 for(long t=0;t<n;t++){size_t z=min<size_t>(upper_bound(w.begin(),w.end(),u(G))-w.begin(),w.size()-1);M a=m[z/m.size()],c=m[z%m.size()];memset(b,0,sizeof b);W.clear();B.clear();
  vector<int>p(A),e;iota(p.begin(),p.end(),Z);shuffle(p.begin(),p.end(),G);
  for(int i=0;i<a.P;i++){b[p[i]]=1;W.push_back({p[i]/Z,p[i]%Z});}for(int i=0;i<c.P;i++){int s=p[a.P+i];b[s]=-1;B.push_back({s/Z,s%Z});}
  for(int i=0;i<H;i++)if(!b[i])e.push_back(i);shuffle(e.begin(),e.end(),G);int q=0,K=e[q++],L=e[q++];b[K]=5;b[L]=-5;
  auto put=[&](int k,int v){while(k--)b[e[q++]]=v;};put(a.Q,4);put(a.R,3);put(a.N,2);put(a.B,6);put(c.Q,-4);put(c.R,-3);put(c.N,-2);put(c.B,-6);
  if(max(abs(K/Z-L/Z),abs(K%Z-L%Z))<2)continue;ka+=2;int x,y;att(K,-1,x);att(L,1,y);kc+=(y==0)+(x==0);int ok=(y==0&&x<=2)+(x==0&&y<=2);if(!ok)continue;k1+=ok;
  int g[2][2]={};for(int i=0;i<H;i++)if(abs(b[i])==6)g[b[i]<0][(i/Z+i%Z)&1]++;
  auto fix=[&](M&o,int*h){o.x+=max(0,h[0]-nB0)+max(0,h[1]-nB1)-max(0,o.B-nB);return o.x+o.P<=Z;};
  if(!fix(a,g[0])||!fix(c,g[1]))continue;
  int nw=1+a.P+a.Q+a.R+a.N+a.B,nb=1+c.P+c.Q+c.R+c.N+c.B;bad.clear();
  if(dfs(0,0,0,a.x,c.x,U-nb,U-nw)){k2+=ok;s2+=ok*ok;if(!a.x&&!c.x)k20+=ok;
   int o3=(y==0&&x<=2&&dernier(-1,K,nw<U))+(x==0&&y<=2&&dernier(1,L,nb<U));k3+=o3;s3+=o3*o3;}}
 printf("%dx%d: %zu materiels par camp, %ld tirages\n",Z,Z,m.size(),n);
 auto li=[&](const char*t,double k,double q){printf("  %-46s %.3Le  (reste %.4g %%)%s",t,T*k/n,50.*k/n,q>0?"":"\n");if(q>0)printf("  +- %.1f %%\n",100*sqrt(q)/k);};
 li("placements, trait compris",2.*n,0);li("rois non voisins",ka,0);li("camp sans le trait pas en echec",kc,0);li("au plus deux pieces donnent echec",k1,0);
 li("pions, prises et promotions possibles",k2,s2);li("un dernier coup legal existe",k3,s3);
 printf("BRUT %d %ld %ld %ld %ld\n",Z,n,k2,k3,s3);}
