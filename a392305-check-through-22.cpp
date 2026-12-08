// Exact minimax threshold search for OEIS A392305, "Fill Your Basket".
// Build: c++ -O3 -std=c++20 a392305-check-through-22.cpp -o basket
// Run: ./basket 21 9; ./basket 21 10; ./basket 22 9; ./basket 22 10
// The memo table uses about 620 MiB at 21 coins and 1,476 MiB at 22.
// Game definition: https://oeis.org/A392305
// The presenter chooses the basket before the placer chooses a remaining coin.
// can() is true when every basket choice admits at least one coin that keeps
// the target margin achievable against optimal play.
//
// With R total remaining and g the current gap, the final gap is in
// [g-R,g+R]: the top two order statistics each increase by 0 to R.
// If the presenter asks for the same basket on every remaining turn, the
// final totals are known whichever order coins are placed. If either of
// the lower baskets gives a final gap below t this way, the placer loses.
// With one coin left, the top basket gives g+R and the other two were
// already checked, so after the early returns the threshold is achievable.
// Sorted sums remove basket-label symmetry. For a mask, the placed total s
// is fixed. For each smallest sum a, the middle sum ranges from a to (s-a)/2,
// giving a collision-free index. Two bits store unknown, false, or true.
#include <algorithm>
#include <bit>
#include <cstdio>
#include <cstdlib>
#include <cstdint>
#include <vector>
#include <chrono>
using namespace std;
struct Solver {
 int n, t, total;
 vector<uint16_t> sums; vector<uint64_t> offset;
 uint16_t row[400][140]={}; vector<uint8_t> memo;
 uint64_t states=0;
 Solver(int n,int t): n(n),t(t),total(n*(n+1)/2),sums(1u<<n),offset((1u<<n)+1) {
   for(int s=0;s<=total;s++)for(int a=0;3*a<=s;a++)row[s][a+1]=row[s][a]+(s-a)/2-a+1;
   for(unsigned m=0;m<sums.size();m++){
     if(m)sums[m]=sums[m&(m-1)]+countr_zero(m)+1;
     int s=total-sums[m];offset[m+1]=offset[m]+row[s][s/3+1];
   }
   memo.resize((offset.back()+3)/4);
 }
 bool can(unsigned m,int a,int b,int c){
   if(a>b)swap(a,b);
   if(b>c)swap(b,c);
   if(a>b)swap(a,b);
   int R=sums[m],g=c-b;
   if(g+R<t)return false;
   if(g-R>=t)return true;
   if (abs(c-b-R)<t || abs(c-max(a+R,b))<t) return false;
   if(!(m&(m-1))) return true;
   uint64_t pos=offset[m]+row[total-R][a]+b-a;
   uint8_t &cell=memo[pos>>2];unsigned shift=(pos&3)*2, cached=(cell>>shift)&3;
   if(cached)return cached==2;
   ++states;
   auto test=[&](int which){
     for(unsigned q=m;q;q&=q-1){
       unsigned k=q&-q;int d=countr_zero(k)+1;
       if(can(m^k,a+(which==0?d:0),b+(which==1?d:0),c+(which==2?d:0)))return true;
     }
     return false;
   };
   bool ok=test(2)&&(b==c||test(1))&&(a==b||test(0));
   cell|=(ok?2:1)<<shift;return ok;
 }
};
int main(int argc,char**argv){
 if(argc!=3){fprintf(stderr,"Usage: %s coins threshold\n",argv[0]);return 2;}
 int n=atoi(argv[1]),t=atoi(argv[2]);
 if(n<1||n>23||t<1||t>n*(n+1)/2){fprintf(stderr,"Use 1 to 23 coins and a positive threshold at most the total.\n");return 2;}
 Solver s(n,t);
 fprintf(stderr,"start n=%d threshold=%d table=%.0f MiB\n",n,t,s.memo.size()/1048576.0);
 auto begin=chrono::steady_clock::now();
 bool possible=s.can((1u<<n)-1,0,0,0);
 printf("n=%d threshold=%d can_force=%s states=%llu elapsed=%.3f s\n",n,t,possible?"true":"false",(unsigned long long)s.states,chrono::duration<double>(chrono::steady_clock::now()-begin).count());
}
