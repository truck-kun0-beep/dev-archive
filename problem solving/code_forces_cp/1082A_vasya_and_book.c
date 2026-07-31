#include<stdio.h>
#include<stdlib.h>

int main() {
    int t;
    scanf("%d", &t);

    while(t--) {
        long long n,x,y,d; /*the number of pages, the starting page,
        the desired page, and 
        the number of pages scrolled by pressing one button*/
        scanf("%lld %lld %lld %lld", &n, &x, &y, &d);

        long long best = -1;

        long long diff = y-x;
        if(diff%d==0) {
            long long cost = llabs(diff)/d ;
            if(best== -1 || cost<best) {
                best = cost;
            }
        }

        long long cost1 = (n-x+d-1)/d;
        long long diff2 = n-y;
        if ( diff2 % d == 0) {
            long long total = cost1 + diff2/d;
            if(best == -1 || total<best) best = total;
        }

        long long cost2 = (x-1+d-1)/d;
        long long diff3= y-1;
        
        if (diff3 % d == 0) {
            long long total = cost2 + diff3 / d;
            if (best == -1 || total < best) best = total;
        }
        
        printf("%lld\n", best);
    }
    
    return 0;
}