#include <stdio.h>

int prefix[100005];
int n;

int findPile(long long q) {
    int lo = 0, hi = n - 1;
    while (lo < hi) {
        int mid = (lo + hi) / 2;
        if (prefix[mid] >= q) {
            hi = mid;
        } else {
            lo = mid + 1;
        }
    }
    return lo + 1;  // convert to 1-indexed pile number
}

int main() {
    scanf("%d", &n);
    
    long long sum = 0;
    for (int i = 0; i < n; i++) {
        int a;
        scanf("%d", &a);
        sum += a;
        prefix[i] = sum;
    }
    
    int m;
    scanf("%d", &m);
    
    for (int i = 0; i < m; i++) {
        long long q;
        scanf("%lld", &q);
        printf("%d\n", findPile(q));
    }
    
    return 0;
}