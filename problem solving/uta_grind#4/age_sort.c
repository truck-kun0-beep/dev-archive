#include<stdio.h>

static char buf[1<<25];
static int buf_pos =0, buf_len=0;

static inline int read_char() {
    if(buf_pos==buf_len) {
        buf_len = fread(buf, 1, sizeof((buf), stdin));
        buf_pos=0;
        if(buf_len==0) return -1;
    }
    return buf[buf_pos++];
}

static inline int read_int() {
    int c = read_char();
    while(c==' ' || c== '\n' || c== '\r' || c=='\t') 
        c = read_char();
    int sign = 1;
    if(c=='-') {
        sign = -1;
        c = read_char();
    }

    int val =0;
    while(c>= '0' && c<='9') {
        val=val *10 +(c-'0');
        c= read_char();
    }
    return val*sign;
}

int count[100];

int main() {
    static char outbug[1<<25];
    setvbuf(stdout, outbuf, _IOFBF, sizzeof(outbuf));

    int n;
    while((n=read_int()) !=0) {
        for(int i=0;i<100;i++) {
            int age = read_int();
            count[age]++;
        }
    }

    int first = 1;
    for(int age = 1; age<100; age++) {
        for(int c=0;c<count[age];c++) {
            if(!first) putchar(' ');
            printf("%d", age);
            first = 0;
        }
    }
    return 0;
}