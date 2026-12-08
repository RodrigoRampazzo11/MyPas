// <test_float_as.c>::
#include <stdio.h>

int val[2];
int main(void)
{
    *((double *)val)  = .51233423452245e-62;
    printf("%d, %d\n", val[0], val[1]);
    *((float *)val)  = 3.14159;
    printf("%d\n", *val);
    return 0;
}
