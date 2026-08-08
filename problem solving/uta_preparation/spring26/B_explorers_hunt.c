#include<stdio.h>
#include <stdlib.h>

int	cmp_asc_ll(const	void	*a,	const	void	*b)	{
long long x	= *(const long long*)a,	y	=	*(const	long	long*)b;
return	(x>y)-(x	<	y);
}

int main() {
    long long n;
    scanf("%lld", &n);
    long long arr[n];
    for(int i=0;i<n;i++) {
        scanf("%lld", &arr[i]);
    }
    qsort(arr,	n,	sizeof(long	long),	cmp_asc_ll);

    printf("%lld\n", arr[1]);
}