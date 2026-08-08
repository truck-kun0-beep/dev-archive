#include <stdio.h>

int main() {
    int n, W;
    scanf("%d %d", &n, &W);

    long long dp[W + 1];

    for (int i = 0; i <= W; i++)
        dp[i] = 0;

    for (int i = 0; i < n; i++) {
        long long value;
        int weight;

        scanf("%lld %d", &value, &weight);

        for (int j = W; j >= weight; j--) {
            if (dp[j] < dp[j - weight] + value)
                dp[j] = dp[j - weight] + value;
        }
    }

    printf("%lld\n", dp[W]);

    return 0;
}