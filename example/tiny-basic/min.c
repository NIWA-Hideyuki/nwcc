#include <stdio.h>
#include <math.h>
#include <string.h>
#include <stdlib.h>
static char* strconcat(const char* a, const char* b) {
  size_t la = strlen(a), lb = strlen(b);
  char* r = (char*)malloc(la + lb + 1);
  memcpy(r, a, la);
  memcpy(r + la, b, lb + 1);
  return r;
}
  double x = 0;
int main(void)
{
  x = 3.5;
  return 0;
}
