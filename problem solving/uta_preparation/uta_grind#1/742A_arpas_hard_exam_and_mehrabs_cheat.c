#include<stdio.h>

int main() {
    long long n;
    scanf("%lld", &n);

    if(n==0) {
        printf("1\n");
        return 0;
    }

    int cycle[4] ={8, 4, 2, 6};

    int r= n%4;
    if(r==0) r=4;

    printf("%d\n", cycle[r-1]);

    return 0;
}