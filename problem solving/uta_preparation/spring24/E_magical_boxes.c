#include <stdio.h>

int main() {
    int t;
    scanf("%d", &t);

    while (t--) {
        int n, m;
        scanf("%d %d", &n, &m);

        int vis[n + 1];

        for (int i = 1; i <= n; i++)
            vis[i] = 0;

        int ans[n];
        int idx = 0;

        for (int i = 0; i < m; i++) {
            int x;
            scanf("%d", &x);

            if (!vis[x]) {
                vis[x] = 1;
                ans[idx++] = x;
            }
        }

        for (int i = 0; i < n; i++) {
            printf("%d", ans[i]);
            if (i + 1 != n) printf(" ");
        }
        printf("\n");
    }

    return 0;
}