#include <stdio.h>

int main() {

    int n, d;
    scanf("%d %d", &n, &d);

    long long w[n];

    long long low = 0;
    long long high = 0;

    for (int i = 0; i < n; i++) {
        scanf("%lld", &w[i]);

        if (w[i] > low)
            low = w[i];

        high += w[i];
    }

    long long ans = high;

    while (low <= high) {

        long long mid = (low + high) / 2;

        int days = 1;
        long long cur = 0;

        for (int i = 0; i < n; i++) {

            if (cur + w[i] <= mid) {
                cur += w[i];
            } else {
                days++;
                cur = w[i];
            }
        }

        if (days <= d) {
            ans = mid;
            high = mid - 1;
        } else {
            low = mid + 1;
        }
    }

    printf("%lld\n", ans);

    return 0;
}