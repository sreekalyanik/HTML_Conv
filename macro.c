#include <stdio.h>

#define SQUARE(num)          (num * num)

int main()
{
    int num = 5;

    printf("Square of a given number is %d\n", SQUARE(num));

    return 0;
}