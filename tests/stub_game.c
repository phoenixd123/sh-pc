/* A stand-in for a game's executable: it leaves a file in its working folder and exits. See tests/e2e.sh. */
#include <stdio.h>

int main(void) {
    FILE *f = fopen("stub-ran.txt", "wb");
    if (f) {
        fputs("yes\n", f);
        fclose(f);
    }
    return 0;
}
