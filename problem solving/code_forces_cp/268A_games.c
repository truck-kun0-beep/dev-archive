#include <stdio.h>

int main() {
    int n;
    scanf("%d", &n);
    
    int h[35], a[35];
    for (int i = 0; i < n; i++) {
        scanf("%d %d", &h[i], &a[i]);
    }
    
    int count = 0;
    for (int host = 0; host < n; host++) {
        for (int guest = 0; guest < n; guest++) {
            if (host == guest) continue;
            if (h[host] == a[guest]) {
                count++;
            }
        }
    }
    
    printf("%d\n", count);
    
    return 0;
}