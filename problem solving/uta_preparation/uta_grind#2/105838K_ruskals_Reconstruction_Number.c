#include<stdio.h>
#include<string.h>

#define MAX 200005

int main() {
    int t;
    scanf("%d", &t);

    static char s[MAX];

    while(t--) {
        scanf("%s", s);
        int len = strlen(s);
        for(int i=0; i<len-1;i++) {
            if(s[i]<s[i+1]) {
                char tmp = s[i];
                s[i]= s[i+1];
                s[i+1]=tmp;
                break;
            }
        }
        printf("%s\n", s);
    }
    return 0;

}