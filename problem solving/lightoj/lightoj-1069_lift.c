#include <stdio.h>
#include <stdlib.h>

int main() {
    int t;
    scanf("%d",&t);
    
    for (int i=1;i<=t; i++) {
        int y, l;
        scanf("%d%d",&y, &l);
        
        int diff = abs(y-l);
        int time = 4*(diff+y) + 19;
        
        printf("Case %d: %d\n", i, time);
    }
    
    return 0;
}