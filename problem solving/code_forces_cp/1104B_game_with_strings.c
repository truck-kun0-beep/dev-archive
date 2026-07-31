#include<stdio.h>
#include<string.h>

#define MAX 100005

char s[MAX];
char stack_arr[MAX];

int main() {
    scanf("%s", s);
    int n = strlen(s);

    int top = -1;
    long long moves =0;

    for(int i=0;i<n;i++) {
        if(top>=0 && stack_arr[top] == s[i]) {
            top--;
            moves++;
        } else {
            top++;
            stack_arr[top] = s[i];
        }
    }

    if(moves%2==1) {
        printf("Yes\n");
    } else {
        printf("No\n");
    }
    
    return 0;
}