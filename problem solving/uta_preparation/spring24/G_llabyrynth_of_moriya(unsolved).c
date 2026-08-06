/*
Problem:
1. Build the tree.
2. For every root-to-leaf path, find the maximum reward on that path.
3. Store all those maximum rewards.
4. Remove duplicates.
5. Let U = number of unique rewards.
6. Compute:
       k = ceil(log2(U+1)) + floor(sqrt(U)) - 1
7. Sort unique rewards in descending order.
8. Print the k-th largest reward.
*/

#include <stdio.h>
#include <stdlib.h>
#include <math.h>

#define MAXN 200005

int reward[MAXN];
int head[MAXN];
int to[2 * MAXN];
int nextEdge[2 * MAXN];
int edgeCount = 0;

int result[MAXN];
int resultSize = 0;

/* Add an undirected edge */
void addEdge(int u, int v) {
    to[edgeCount] = v;
    nextEdge[edgeCount] = head[u];
    head[u] = edgeCount++;
}

/* DFS */
void dfs(int node, int parent, int currentMax) {

    if (reward[node] > currentMax)
        currentMax = reward[node];

    int isLeaf = 1;

    for (int e = head[node]; e != -1; e = nextEdge[e]) {

        int child = to[e];

        if (child == parent)
            continue;

        isLeaf = 0;

        dfs(child, node, currentMax);
    }

    if (isLeaf) {
        result[resultSize++] = currentMax;
    }
}

/* Ascending sort */
int cmpAsc(const void *a, const void *b) {

    int x = *(int *)a;
    int y = *(int *)b;

    return x - y;
}

/* Descending sort */
int cmpDesc(const void *a, const void *b) {

    int x = *(int *)a;
    int y = *(int *)b;

    return y - x;
}

int main() {

    int n;

    scanf("%d", &n);

    for (int i = 1; i <= n; i++)
        head[i] = -1;

    for (int i = 1; i <= n; i++)
        scanf("%d", &reward[i]);

    for (int i = 1; i < n; i++) {

        int u, v;

        scanf("%d %d", &u, &v);

        addEdge(u, v);
        addEdge(v, u);
    }

    dfs(1, 0, 0);

    /* Sort collected maximum rewards */
    qsort(result, resultSize, sizeof(int), cmpAsc);

    /* Remove duplicates */
    int unique[MAXN];
    int U = 0;

    for (int i = 0; i < resultSize; i++) {

        if (i == 0 || result[i] != result[i - 1])
            unique[U++] = result[i];
    }

    /* Sort descending */
    qsort(unique, U, sizeof(int), cmpDesc);

    /* Compute k */
    int k = (int)ceil(log2(U + 1.0)) + (int)floor(sqrt((double)U)) - 1;

    printf("%d\n", unique[k - 1]);

    return 0;
}