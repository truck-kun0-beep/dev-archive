#include<stdio.h>
#include<string.h>

int main() {
    int t;
    scanf("%d", &t);

    for(int i=0;  i<t; i++) {
        char s[20];
        scanf("%s", s);

        int len =strlen(s);
        int a=0, b = len-1;;
        int isPalindrome= 1;

        while(a<b) {
            if(s[a] != s[b]) {
                isPalindrome=0;
                break;
            }
            a++;
            b--;
        }

        printf("Case %d: %s\n", i+1, isPalindrome ? "Yes" : "No");
    }
    return 0;
}