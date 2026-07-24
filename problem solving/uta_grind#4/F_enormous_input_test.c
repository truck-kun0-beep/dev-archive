#include<stdio.h>

int main() {
    long long n,k;
    scanf("%lld %lld", &n, &k);

    long long  count=0;
    for( int i=0; i<n;i++) {
        long long a;
        scanf("%lld", &a);
        if(a%k==0) {
            count++;
        }
    }
    printf("%lld\n", count);
    return 0;

}