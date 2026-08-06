#include<stdio.h>
#include<stdlib.h>

int cmp_ll(const void *a, const void *b) {
    long long x = *(long long*)a, y = *(long long*)b;
    if (x < y) return -1;
    if (x > y) return 1;
    return 0;
}

int main() {
    long long n;
    scanf("%lld", &n);

    long long arr[n];
    for(int i=0; i<n;i++) {
        scanf("%lld", &arr[i]);
    }

    qsort(arr, n, sizeof(long long), cmp_ll);

    printf("%lld", arr[0]+arr[n-1]);
}