#include <stdio.h>
#include <stdlib.h>

int cmp(const void *a, const void *b) {
    if (*(int *)a > *(int *)b) return 1;
    if (*(int *)a < *(int *)b) return -1;
    return 0;
}

int main() {
    int n;
    long long k;
    scanf("%d %lld", &n, &k);

    int a[n];

    for (int i = 0; i < n; i++) {
        scanf("%d", &a[i]);
    }

    qsort(a, n, sizeof(int), cmp);

    int left = 0;
    int right = n - 1;
    int ans = 0;

    while (left <= right) {
        long long need = k / a[right] + 1;

        if (need <= (right - left + 1)) {
            ans++;
            left += (need - 1); // use weakest hunters
            right--;            // use strongest hunter
        } else {
            break;
        }
    }

    printf("%d\n", ans);

    return 0;
}