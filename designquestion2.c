#include <stdlib.h>
#include <stdio.h>

int main() {
    int *ptr = malloc(sizeof(int));
    *ptr = 777;
    free(ptr);
    printf("%d", *ptr);
    return 0;
}