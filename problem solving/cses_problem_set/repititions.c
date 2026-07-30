#include<stdio.h>
#include<string.h>

#define MAX 1000001

char s[MAX];

int main() {
    scanf("%s",s);
    int n= strlen(s);

    int max_len =1;
    int cur_len = 1;

    for(int i=0; i<n; i++) {
        if (s[i]==s[i-1]) {
            cur_len++;
        } else  {
            cur_len = 1;
        }
        if(cur_len>max_len) {
            max_len = cur_len;
        }
    }

    printf("%d\n", max_len);
    return 0;
}