/*
=========================================================
G. Pokémon Path Quest

Solution: Binary Lifting + Lowest Common Ancestor (LCA)

Time Complexity:
Preprocessing: O(N log N)
Each Query:    O(log N)
Total:         O((N + Q) log N)

=========================================================
*/

#include <stdio.h>
#include <string.h>

#define MAXN 100005
#define LOG 17   // 2^17 = 131072 > 100000

typedef struct Node {
    int v;
    struct Node *next;
} Node;

Node nodes[MAXN * 2];
Node *adj[MAXN];
int edgeCnt = 0;

int depth[MAXN];
int parent[MAXN][LOG + 1];

void addEdge(int u, int v) {
    nodes[edgeCnt].v = v;
    nodes[edgeCnt].next = adj[u];
    adj[u] = &nodes[edgeCnt++];
}

void dfs(int u, int p) {
    parent[u][0] = p;

    for (int i = 1; i <= LOG; i++) {
        parent[u][i] = parent[parent[u][i - 1]][i - 1];
    }

    Node *cur = adj[u];

    while (cur) {
        int v = cur->v;

        if (v != p) {
            depth[v] = depth[u] + 1;
            dfs(v, u);
        }

        cur = cur->next;
    }
}

int lift(int node, int k) {
    for (int i = 0; i <= LOG; i++) {
        if (k & (1 << i))
            node = parent[node][i];
    }
    return node;
}

int lca(int u, int v) {

    if (depth[u] < depth[v]) {
        int temp = u;
        u = v;
        v = temp;
    }

    u = lift(u, depth[u] - depth[v]);

    if (u == v)
        return u;

    for (int i = LOG; i >= 0; i--) {
        if (parent[u][i] != parent[v][i]) {
            u = parent[u][i];
            v = parent[v][i];
        }
    }

    return parent[u][0];
}

int main() {

    int N;
    scanf("%d", &N);

    for (int i = 1; i <= N; i++)
        adj[i] = NULL;

    edgeCnt = 0;

    for (int i = 0; i < N - 1; i++) {

        int u, v;
        scanf("%d %d", &u, &v);

        addEdge(u, v);
        addEdge(v, u);
    }

    depth[1] = 0;
    dfs(1, 0);

    int Q;
    scanf("%d", &Q);

    while (Q--) {

        int u, v, k;
        scanf("%d %d %d", &u, &v, &k);

        int L = lca(u, v);

        int up = depth[u] - depth[L];

        if (k <= up + 1) {
            printf("%d\n", lift(u, k - 1));
        } else {

            int down = depth[v] - depth[L];

            int remain = k - (up + 1);

            int moveUp = down - remain;

            printf("%d\n", lift(v, moveUp));
        }
    }

    return 0;
}