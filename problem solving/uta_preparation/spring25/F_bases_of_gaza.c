#include <stdio.h>
#include <stdlib.h>

#define MAXN 100005
#define MAXM 200005

typedef struct Node {
    int v;
    struct Node *next;
} Node;

Node *graph[MAXN];
Node *revGraph[MAXN];

int visited[MAXN];
int order[MAXN];
int idx = 0;

void addEdge(Node *adj[], int u, int v) {
    Node *newNode = (Node *)malloc(sizeof(Node));
    newNode->v = v;
    newNode->next = adj[u];
    adj[u] = newNode;
}

void dfs1(int u) {
    visited[u] = 1;

    Node *cur = graph[u];
    while (cur != NULL) {
        if (!visited[cur->v])
            dfs1(cur->v);
        cur = cur->next;
    }

    order[idx++] = u;
}

void dfs2(int u) {
    visited[u] = 1;

    Node *cur = revGraph[u];
    while (cur != NULL) {
        if (!visited[cur->v])
            dfs2(cur->v);
        cur = cur->next;
    }
}

int main() {
    int N, M;
    scanf("%d %d", &N, &M);

    for (int i = 0; i < M; i++) {
        int v, u;
        scanf("%d %d", &v, &u);

        // Edge: u -> v
        addEdge(graph, u, v);
        addEdge(revGraph, v, u);
    }

    // First DFS
    for (int i = 1; i <= N; i++) {
        if (!visited[i])
            dfs1(i);
    }

    // Reset visited
    for (int i = 1; i <= N; i++)
        visited[i] = 0;

    int scc = 0;

    // Second DFS in reverse finishing order
    for (int i = idx - 1; i >= 0; i--) {
        if (!visited[order[i]]) {
            dfs2(order[i]);
            scc++;
        }
    }

    printf("%d\n", scc);

    return 0;
}