#include <stdio.h>
#include <stdlib.h>

int	cmp_asc_ll(const	void	*a,	const	void	*b)	{
long long x	= *(const long long*)a,	y	=	*(const	long	long*)b;
return	(x>y)-(x	<	y);
}

int main() {
    int n;
    scanf("%d", &n);
    long long *arr = (long long*)malloc(n * sizeof(long long));
    for (int i = 0; i < n; i++) {
        scanf("%lld", &arr[i]);
    }

    qsort(arr,	n,	sizeof(long	long),	cmp_asc_ll);

    long long bobble = 0, aloo = 0;
    int lo = 0, hi = n - 1;
    int round = 1;

    while (lo <= hi) {
        if (round % 2 == 1) {
            // odd round: Bobble takes max, Aloo takes min
            bobble += arr[hi];
            aloo += arr[lo];
        } else {
            // even round: Bobble takes min, Aloo takes max
            bobble += arr[lo];
            aloo += arr[hi];
        }
        lo++;
        hi--;
        round++;
    }

    printf("%lld %lld\n", bobble, aloo);

    free(arr);
    return 0;
}