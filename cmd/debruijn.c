#include <stdio.h>
#include <stdint.h>
#define MAX 40

int Zeros(uint8_t a[], int n) {
    for (uint8_t i=1; i<=n; i++) if (a[i] == 1) return 0;
    return 1;
}

int IsNecklace(uint8_t b[], int n) {
    uint8_t p=1;

    for (uint16_t i=2; i<=n; i++) {
        if (b[i-p] > b[i]) return 0;
        if (b[i-p] < b[i]) p = i;
    }
    if (n % p != 0) return 0;
    return 1;
}

int PCR3(uint8_t a[], int n) {
    uint8_t i,b[MAX];
    
    for (i=1; i<n; i++) b[i] = a[i+1];
    b[n] = 1;
    
    if (IsNecklace(b,n)) return 1-a[1];
    return a[1];
}

void DeBruijn(int n) {
    uint8_t i, new_bit, a[MAX];

    for (i=1; i<=n; i++) a[i] = 0; // First n bits
    do {
        printf("%d", a[1]);
        new_bit = PCR3(a,n);
        for (i=1; i<=n; i++) 
            a[i] = a[i+1];
        a[n] = new_bit;
    } while (!Zeros(a,n));
    printf("\n");
}


int main(int argc, char **argv) {
    DeBruijn(8);
    return 0;
}
