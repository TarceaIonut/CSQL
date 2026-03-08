
#include <stdio.h>
#include <stdlib.h>
char s[256];
int main() {
    
    sprintf(s, "%s%d", "something", 10);
    for (int i = 0; i < 256; i++){
        printf("%d %c\n", i, s[i]);
    }
}