#include <inttypes.h>
#include <stdio.h>
#include <stdint.h>


int64_t asc_add(int64_t a, int64_t b);


int main(){
    printf("%" PRId64 "\n", asc_add(20, 22));
    return 0;
}