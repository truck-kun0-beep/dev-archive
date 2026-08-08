#include <stdio.h>
#include <limits.h>

int main() {
    int n;
    long long k;

    scanf("%d %lld", &n, &k);

    int a[n], b[n];

    for (int i = 0; i < n; i++)
        scanf("%d", &a[i]);

    for (int i = 0; i < n; i++)
        scanf("%d", &b[i]);

    long long sum = 0;

    int largestZero = -1;
    int smallestOne = INT_MAX;

    for (int i = 0; i < n; i++) {

        if (b[i]) {
            sum += a[i];
            if (a[i] < smallestOne)
                smallestOne = a[i];
        } else {
            if (a[i] > largestZero)
                largestZero = a[i];
        }
    }

    if (k % 2 == 0) {
        printf("%lld\n", sum);
    } else {

        long long ans = -1;

        if (largestZero != -1)
            ans = sum + largestZero;

        if (smallestOne != INT_MAX) {
            long long temp = sum - smallestOne;
            if (temp > ans)
                ans = temp;
        }

        printf("%lld\n", ans);
    }

    return 0;
}