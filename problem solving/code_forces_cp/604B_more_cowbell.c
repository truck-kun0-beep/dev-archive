#include<stdio.h>

int s[100005];

int main() {
    int n,k;
    scanf("%d %d", &n, &k);

    for(int i=0; i<n; i++) {
        scanf("%d", &s[i]);
    }

    if(n<=k) {
        printf("%d\n", s[n-1]);
        return 0;
    }

    int pairs = n-k;
    int pairCount = pairs *2;

    int best = 0;

    if(pairCount<n) {
        best = s[n-1];
    }

    int lo=0, hi=pairCount-1;
    while(lo<hi) {
        int sum = s[lo] + s[hi];
        if(sum>best) best=sum;
        lo++;
        hi--;
    }
    printf("%d\n", best);

    return 0;
}