#include <stdio.h>
#include <math.h>
#include <string.h>
#include <stdlib.h>
#include <stdint.h>
#include <time.h>
#include <errno.h>
static char* strconcat(const char* a, const char* b) {
  size_t la = strlen(a), lb = strlen(b);
  char* r = (char*)malloc(la + lb + 1);
  memcpy(r, a, la);
  memcpy(r + la, b, lb + 1);
  return r;
}
static uint64_t _bk_rng = 0x9e3779b97f4a7c15ULL;
static double _bk_rnd(void) {
  uint64_t z = (_bk_rng += 0x9e3779b97f4a7c15ULL);
  z = (z ^ (z >> 30)) * 0xbf58476d1ce4e5b9ULL;
  z = (z ^ (z >> 27)) * 0x94d049bb133111ebULL;
  z = z ^ (z >> 31);
  return (double)(z >> 11) * (1.0 / 9007199254740992.0);
}
static void _bk_sleep(double sec) {
  struct timespec ts;
  long long ns;
  if (!(sec > 0)) return;
  ns = (long long)(sec * 1000000000.0);
  if (ns < 0) ns = 0;
  ts.tv_sec = (time_t)(ns / 1000000000LL);
  ts.tv_nsec = (long)(ns % 1000000000L);
  while (nanosleep(&ts, &ts) != 0 && errno == EINTR) { }
}
  double delay = 0;
  double expandN = 0;
  double holdN = 0;
  double fadeN = 0;
  double cycleN = 0;
  double i = 0;
  double t = 0;
  double q = 0;
  double z = 0;
  double phase = 0;
  double frame = 0;
  double g = 0;
  double x = 0;
  double y = 0;
int main(void)
{
_bk_rng ^= (uint64_t)time(NULL);
  if (!(_bk_rng & 0xffffffffffffffffULL)) _bk_rng = 0x9e3779b97f4a7c15ULL;
  delay = 0.12;
  expandN = 5;
  holdN = 17;
  fadeN = 6;
  cycleN = 28;
  double px[(long)(240)+1] = {0};
  double py[(long)(240)+1] = {0};
  double vx[(long)(240)+1] = {0};
  double vy[(long)(240)+1] = {0};
  double col[(long)(240)+1] = {0};
  double cx[(long)(3)+1] = {0};
  double cy[(long)(3)+1] = {0};
  char* c_str[(long)(6)+1] = {0};
  c_str[(long)(0)] = strdup(({ char _tmp[4096]; _tmp[0] = 0; strcat(_tmp, "\033[91m"); _tmp; }));
  c_str[(long)(1)] = strdup(({ char _tmp[4096]; _tmp[0] = 0; strcat(_tmp, "\033[93m"); _tmp; }));
  c_str[(long)(2)] = strdup(({ char _tmp[4096]; _tmp[0] = 0; strcat(_tmp, "\033[92m"); _tmp; }));
  c_str[(long)(3)] = strdup(({ char _tmp[4096]; _tmp[0] = 0; strcat(_tmp, "\033[94m"); _tmp; }));
  c_str[(long)(4)] = strdup(({ char _tmp[4096]; _tmp[0] = 0; strcat(_tmp, "\033[95m"); _tmp; }));
  c_str[(long)(5)] = strdup(({ char _tmp[4096]; _tmp[0] = 0; strcat(_tmp, "\033[96m"); _tmp; }));
  { double _start = 0;
  double _end = 239;
  double _step = 1;
  for (i = _start; ; i += _step) {
    if (_step >= 0 ? i > _end : i < _end) break;
  t = _bk_rnd() * 3;
  q = 0;
  { double _start = 0;
  double _end = t;
  double _step = 1;
  for (z = _start; ; z += _step) {
    if (_step >= 0 ? z > _end : z < _end) break;
  q = z;
  }
  }
  vx[(long)(i)] = q - 1;
  t = _bk_rnd() * 3;
  q = 0;
  { double _start = 0;
  double _end = t;
  double _step = 1;
  for (z = _start; ; z += _step) {
    if (_step >= 0 ? z > _end : z < _end) break;
  q = z;
  }
  }
  vy[(long)(i)] = q - 1;
  t = _bk_rnd() * 6;
  q = 0;
  { double _start = 0;
  double _end = t;
  double _step = 1;
  for (z = _start; ; z += _step) {
    if (_step >= 0 ? z > _end : z < _end) break;
  q = z;
  }
  }
  col[(long)(i)] = q;
  }
  }
  phase = 0;
  { double _start = 1;
  double _end = 120;
  double _step = 1;
  for (frame = _start; ; frame += _step) {
    if (_step >= 0 ? frame > _end : frame < _end) break;
  if (phase == 0) {
  { double _start = 0;
  double _end = 2;
  double _step = 1;
  for (g = _start; ; g += _step) {
    if (_step >= 0 ? g > _end : g < _end) break;
  t = _bk_rnd() * 79;
  q = 0;
  { double _start = 0;
  double _end = t;
  double _step = 1;
  for (z = _start; ; z += _step) {
    if (_step >= 0 ? z > _end : z < _end) break;
  q = z;
  }
  }
  cx[(long)(g)] = q + 2;
  t = _bk_rnd() * 7;
  q = 0;
  { double _start = 0;
  double _end = t;
  double _step = 1;
  for (z = _start; ; z += _step) {
    if (_step >= 0 ? z > _end : z < _end) break;
  q = z;
  }
  }
  cy[(long)(g)] = q + 8;
  }
  }
  { double _start = 0;
  double _end = 239;
  double _step = 1;
  for (i = _start; ; i += _step) {
    if (_step >= 0 ? i > _end : i < _end) break;
  g = 0;
  if (i > 79) {
  g = 1;
  }
  if (i > 159) {
  g = 2;
  }
  t = _bk_rnd() * 3;
  q = 0;
  { double _start = 0;
  double _end = t;
  double _step = 1;
  for (z = _start; ; z += _step) {
    if (_step >= 0 ? z > _end : z < _end) break;
  q = z;
  }
  }
  vy[(long)(i)] = q - 1;
  px[(long)(i)] = cx[(long)(g)];
  py[(long)(i)] = cy[(long)(g)];
  }
  }
  }
  if (phase <= expandN) {
  { double _start = 0;
  double _end = 239;
  double _step = 1;
  for (i = _start; ; i += _step) {
    if (_step >= 0 ? i > _end : i < _end) break;
  px[(long)(i)] = px[(long)(i)] + vx[(long)(i)];
  py[(long)(i)] = py[(long)(i)] + vy[(long)(i)];
  }
  }
  }
  printf("\033[2J\033[H"); fflush(stdout);
  { double _start = 0;
  double _end = 239;
  double _step = 1;
  for (i = _start; ; i += _step) {
    if (_step >= 0 ? i > _end : i < _end) break;
  x = px[(long)(i)];
  y = py[(long)(i)];
  if (x > 0) {
  if (x < 81) {
  if (y > 0) {
  if (y < 23) {
  if (phase > expandN + holdN) {
  printf("%s", ({ char _tmp[4096]; _tmp[0] = 0; strcat(_tmp, "\033["); _tmp; }));
  printf("%g", y);
  printf("%s", ({ char _tmp[4096]; _tmp[0] = 0; strcat(_tmp, ";"); _tmp; }));
  printf("%g", x);
  printf("%s", ({ char _tmp[4096]; _tmp[0] = 0; strcat(_tmp, "H\033[90m*"); _tmp; }));
  printf("\n");
  } else {
  printf("%s", ({ char _tmp[4096]; _tmp[0] = 0; strcat(_tmp, "\033["); _tmp; }));
  printf("%g", y);
  printf("%s", ({ char _tmp[4096]; _tmp[0] = 0; strcat(_tmp, ";"); _tmp; }));
  printf("%g", x);
  printf("%s", ({ char _tmp[4096]; _tmp[0] = 0; strcat(_tmp, "H"); _tmp; }));
  printf("%s", ({ char _tmp[4096]; _tmp[0] = 0; strcat(_tmp, c_str[(long)(col[(long)(i)])]); _tmp; }));
  printf("%s", ({ char _tmp[4096]; _tmp[0] = 0; strcat(_tmp, "*"); _tmp; }));
  printf("\n");
  }
  }
  }
  }
  }
  }
  }
  _bk_sleep(delay);
  phase = phase + 1;
  if (phase > cycleN) {
  phase = 0;
  }
  }
  }
  return 0;
}
