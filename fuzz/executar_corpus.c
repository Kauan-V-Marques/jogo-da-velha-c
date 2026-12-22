/* Minimal libFuzzer-compatible driver: runs each file given on the command
   line through LLVMFuzzerTestOneInput once. Lets the fuzz targets and their
   corpus run as regression tests with any compiler (gcc included). */
#include <stdio.h>
#include <stdlib.h>

int LLVMFuzzerTestOneInput(const unsigned char *dados, size_t tamanho);

int main(int argc, char **argv){
    static unsigned char buf[1 << 16];
    int i;
    for(i = 1; i < argc; i++){
        FILE *f = fopen(argv[i], "rb");
        size_t n;
        if(f == NULL){
            fprintf(stderr, "cannot open %s\n", argv[i]);
            return 1;
        }
        n = fread(buf, 1, sizeof buf, f);
        fclose(f);
        LLVMFuzzerTestOneInput(buf, n);
    }
    printf("%d corpus input(s) ok\n", argc - 1);
    return 0;
}
