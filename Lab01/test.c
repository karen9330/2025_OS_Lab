#include <stdio.h>

int gcd(int a, int b) {
  if (a < b) {
    int tmp = a;
    a = b;
    b = tmp;
  }
  if (b == 0) return a;
  a = a % b;
  return gcd(b, a);
}

int main() {
    printf("%d", gcd(20, 2000));
}