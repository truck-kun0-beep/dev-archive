#include<stdio.h>

int main() {
    int t;
    scanf("%d", &t);

    while(t--) {
        long long n,k;
        scanf("%lld %lld", &n, &k);

        long long best= 1;

        for(long long i=1;i*i<=n; i++) {
            if(n%i==0) {
                long long d1=i;
                long long d2 = n/i;

                if(d1<=k && d1>best) best = d1;
                if(d2<=k && d2>best) best =d2;
            }
        }
        printf("%lld\n", n / best);
    }
    
    return 0;
}