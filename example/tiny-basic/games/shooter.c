#include <stdio.h>
#include <math.h>
#include <string.h>
#include <stdlib.h>
#include <stdint.h>
#include <time.h>
#include <errno.h>
#include <unistd.h>
#include <sys/select.h>
#include <sys/time.h>
#include <termios.h>
#include <signal.h>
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

static struct termios _bk_term_orig;
static int _bk_term_ready = 0;
static void _bk_term_restore(void) {
  if (_bk_term_ready) {
    tcsetattr(0, TCSANOW, &_bk_term_orig);
    _bk_term_ready = 0;
  }
}
static void _bk_term_sigint(int sig) {
  (void)sig;
  _bk_term_restore();
  signal(SIGINT, SIG_DFL);
  raise(SIGINT);
}
static void _bk_term_raw(void) {
  struct termios t;
  if (_bk_term_ready || !isatty(0)) return;
  if (tcgetattr(0, &_bk_term_orig) != 0) return;
  t = _bk_term_orig;
  t.c_lflag &= ~(tcflag_t)(ICANON | ECHO);
  t.c_cc[VMIN] = 0;
  t.c_cc[VTIME] = 0;
  if (tcsetattr(0, TCSANOW, &t) == 0) {
    _bk_term_ready = 1;
    atexit(_bk_term_restore);
    signal(SIGINT, _bk_term_sigint);
  }
}
static double _bk_inkey(void) {
  int fd = 0;
  fd_set rds;
  struct timeval tv;
  struct termios oldt, t;
  int have_old = 0;
  unsigned char c = 0;
  ssize_t r = -1;
  _bk_term_raw();
  if (isatty(fd) && tcgetattr(fd, &oldt) == 0) {
    t = oldt;
    t.c_lflag &= ~(tcflag_t)(ICANON | ECHO);
    t.c_cc[VMIN] = 0;
    t.c_cc[VTIME] = 0;
    if (tcsetattr(fd, TCSANOW, &t) == 0) have_old = 1;
  }
  FD_ZERO(&rds);
  FD_SET(fd, &rds);
  tv.tv_sec = 0;
  tv.tv_usec = 0;
  if (select(fd + 1, &rds, NULL, NULL, &tv) > 0) r = read(fd, &c, 1);
  if (have_old) tcsetattr(fd, TCSANOW, &oldt);
  if (r == 1) return (double)c;
  return -1.0;
}
  double delay = 0;
  double boomN = 0;
  double boomDelay = 0;
  double state = 0;
  double boomx = 0;
  double px = 0;
  double score = 0;
  double lives = 0;
  double cool = 0;
  double j = 0;
  double t = 0;
  double q = 0;
  double z = 0;
  double k = 0;
  double fired = 0;
  double k2 = 0;
  double k3 = 0;
  double b = 0;
  double hit = 0;
  double dx = 0;
  double dy = 0;
  double row = 0;
  double f = 0;
  double r = 0;
  double col = 0;
int main(void)
{
_bk_rng ^= (uint64_t)time(NULL);
  if (!(_bk_rng & 0xffffffffffffffffULL)) _bk_rng = 0x9e3779b97f4a7c15ULL;
  delay = 0.06;
  boomN = 24;
  boomDelay = 0.125;
  state = 0;
  boomx = 40;
  double oy[(long)(7)+1] = {0};
  double ox[(long)(7)+1] = {0};
  oy[(long)(0)] = -1;
  ox[(long)(0)] = -1;
  oy[(long)(1)] = -1;
  ox[(long)(1)] = 0;
  oy[(long)(2)] = -1;
  ox[(long)(2)] = 1;
  oy[(long)(3)] = 0;
  ox[(long)(3)] = -1;
  oy[(long)(4)] = 0;
  ox[(long)(4)] = 1;
  oy[(long)(5)] = 1;
  ox[(long)(5)] = -1;
  oy[(long)(6)] = 1;
  ox[(long)(6)] = 0;
  oy[(long)(7)] = 1;
  ox[(long)(7)] = 1;
  char* ec_str[(long)(3)+1] = {0};
  ec_str[(long)(0)] = strdup(({ char _tmp[4096]; _tmp[0] = 0; strcat(_tmp, "*"); _tmp; }));
  ec_str[(long)(1)] = strdup(({ char _tmp[4096]; _tmp[0] = 0; strcat(_tmp, "+"); _tmp; }));
  ec_str[(long)(2)] = strdup(({ char _tmp[4096]; _tmp[0] = 0; strcat(_tmp, "x"); _tmp; }));
  ec_str[(long)(3)] = strdup(({ char _tmp[4096]; _tmp[0] = 0; strcat(_tmp, "*"); _tmp; }));
  double ex[(long)(8)+1] = {0};
  double ey[(long)(8)+1] = {0};
  double ea[(long)(8)+1] = {0};
  double bx[(long)(6)+1] = {0};
  double by[(long)(6)+1] = {0};
  double ba[(long)(6)+1] = {0};
  px = 40;
  score = 0;
  lives = 3;
  cool = 0;
  { double _start = 0;
  double _end = 7;
  double _step = 1;
  for (j = _start; ; j += _step) {
    if (_step >= 0 ? j > _end : j < _end) break;
  t = _bk_rnd() * 77;
  q = 0;
  { double _start = 0;
  double _end = t;
  double _step = 1;
  for (z = _start; ; z += _step) {
    if (_step >= 0 ? z > _end : z < _end) break;
  q = z;
  }
  }
  ex[(long)(j)] = q + 2;
  t = _bk_rnd() * 12;
  q = 0;
  { double _start = 0;
  double _end = t;
  double _step = 1;
  for (z = _start; ; z += _step) {
    if (_step >= 0 ? z > _end : z < _end) break;
  q = z;
  }
  }
  ey[(long)(j)] = q;
  ea[(long)(j)] = 1;
  }
  }
  while (lives > 0) {
  printf("\033[2J\033[H"); fflush(stdout);
  k = _bk_inkey();
  fired = 0;
  if (k == 65) {
  k = 97;
  }
  if (k == 68) {
  k = 100;
  }
  if (k == 122) {
  k = 32;
  }
  if (k == 97) {
  if (px > 2) {
  px = px - 1;
  }
  }
  if (k == 100) {
  if (px < 78) {
  px = px + 1;
  }
  }
  if (k == 27) {
  k2 = _bk_inkey();
  k3 = _bk_inkey();
  if (k3 == 68) {
  if (px > 2) {
  px = px - 1;
  }
  }
  if (k3 == 67) {
  if (px < 78) {
  px = px + 1;
  }
  }
  }
  if (cool > 0) {
  cool = cool - 1;
  }
  if (k == 32) {
  if (cool == 0) {
  { double _start = 0;
  double _end = 5;
  double _step = 1;
  for (b = _start; ; b += _step) {
    if (_step >= 0 ? b > _end : b < _end) break;
  if (ba[(long)(b)] == 0) {
  if (fired == 0) {
  bx[(long)(b)] = px;
  by[(long)(b)] = 19;
  ba[(long)(b)] = 1;
  fired = 1;
  cool = 6;
  }
  }
  }
  }
  }
  }
  { double _start = 0;
  double _end = 7;
  double _step = 1;
  for (j = _start; ; j += _step) {
    if (_step >= 0 ? j > _end : j < _end) break;
  if (ea[(long)(j)] == 1) {
  ey[(long)(j)] = ey[(long)(j)] + 1;
  if (ey[(long)(j)] > 21) {
  t = _bk_rnd() * 77;
  q = 0;
  { double _start = 0;
  double _end = t;
  double _step = 1;
  for (z = _start; ; z += _step) {
    if (_step >= 0 ? z > _end : z < _end) break;
  q = z;
  }
  }
  ex[(long)(j)] = q + 2;
  ey[(long)(j)] = 0;
  }
  }
  }
  }
  hit = 0;
  { double _start = 0;
  double _end = 7;
  double _step = 1;
  for (j = _start; ; j += _step) {
    if (_step >= 0 ? j > _end : j < _end) break;
  if (ea[(long)(j)] == 1) {
  if (hit == 0) {
  if (ey[(long)(j)] == 20) {
  dx = ex[(long)(j)] - px;
  if (dx > -2) {
  if (dx < 2) {
  lives = lives - 1;
  hit = 1;
  state = 1;
  boomx = px;
  t = _bk_rnd() * 77;
  q = 0;
  { double _start = 0;
  double _end = t;
  double _step = 1;
  for (z = _start; ; z += _step) {
    if (_step >= 0 ? z > _end : z < _end) break;
  q = z;
  }
  }
  ex[(long)(j)] = q + 2;
  ey[(long)(j)] = 0;
  }
  }
  }
  }
  }
  }
  }
  if (lives < 0) {
  lives = 0;
  }
  { double _start = 0;
  double _end = 5;
  double _step = 1;
  for (b = _start; ; b += _step) {
    if (_step >= 0 ? b > _end : b < _end) break;
  if (ba[(long)(b)] == 1) {
  by[(long)(b)] = by[(long)(b)] - 1;
  if (by[(long)(b)] < 1) {
  ba[(long)(b)] = 0;
  }
  }
  }
  }
  { double _start = 0;
  double _end = 5;
  double _step = 1;
  for (b = _start; ; b += _step) {
    if (_step >= 0 ? b > _end : b < _end) break;
  if (ba[(long)(b)] == 1) {
  { double _start = 0;
  double _end = 7;
  double _step = 1;
  for (j = _start; ; j += _step) {
    if (_step >= 0 ? j > _end : j < _end) break;
  if (ea[(long)(j)] == 1) {
  if (bx[(long)(b)] == ex[(long)(j)]) {
  dy = by[(long)(b)] - ey[(long)(j)];
  if (dy > -2) {
  if (dy < 2) {
  ea[(long)(j)] = 0;
  ba[(long)(b)] = 0;
  score = score + 10;
  t = _bk_rnd() * 77;
  q = 0;
  { double _start = 0;
  double _end = t;
  double _step = 1;
  for (z = _start; ; z += _step) {
    if (_step >= 0 ? z > _end : z < _end) break;
  q = z;
  }
  }
  ex[(long)(j)] = q + 2;
  ey[(long)(j)] = 0;
  ea[(long)(j)] = 1;
  }
  }
  }
  }
  }
  }
  }
  }
  }
  printf("%s", ({ char _tmp[4096]; _tmp[0] = 0; strcat(_tmp, "\033[1;1H\033[97mSCORE="); _tmp; }));
  printf("%g", score);
  printf("%s", ({ char _tmp[4096]; _tmp[0] = 0; strcat(_tmp, "  LIVES="); _tmp; }));
  printf("%g", lives);
  printf("\n");
  { double _start = 0;
  double _end = 7;
  double _step = 1;
  for (j = _start; ; j += _step) {
    if (_step >= 0 ? j > _end : j < _end) break;
  if (ea[(long)(j)] == 1) {
  row = ey[(long)(j)];
  if (row > 0) {
  if (row < 22) {
  printf("%s", ({ char _tmp[4096]; _tmp[0] = 0; strcat(_tmp, "\033["); _tmp; }));
  printf("%g", row);
  printf("%s", ({ char _tmp[4096]; _tmp[0] = 0; strcat(_tmp, ";"); _tmp; }));
  printf("%g", ex[(long)(j)]);
  printf("%s", ({ char _tmp[4096]; _tmp[0] = 0; strcat(_tmp, "H\033[91mV"); _tmp; }));
  printf("\n");
  }
  }
  }
  }
  }
  { double _start = 0;
  double _end = 5;
  double _step = 1;
  for (b = _start; ; b += _step) {
    if (_step >= 0 ? b > _end : b < _end) break;
  if (ba[(long)(b)] == 1) {
  printf("%s", ({ char _tmp[4096]; _tmp[0] = 0; strcat(_tmp, "\033["); _tmp; }));
  printf("%g", by[(long)(b)]);
  printf("%s", ({ char _tmp[4096]; _tmp[0] = 0; strcat(_tmp, ";"); _tmp; }));
  printf("%g", bx[(long)(b)]);
  printf("%s", ({ char _tmp[4096]; _tmp[0] = 0; strcat(_tmp, "H\033[93m|"); _tmp; }));
  printf("\n");
  }
  }
  }
  printf("%s", ({ char _tmp[4096]; _tmp[0] = 0; strcat(_tmp, "\033[20;"); _tmp; }));
  printf("%g", px);
  printf("%s", ({ char _tmp[4096]; _tmp[0] = 0; strcat(_tmp, "H\033[96mA"); _tmp; }));
  printf("\n");
  _bk_sleep(delay);
  if (state == 1) {
  { double _start = 1;
  double _end = boomN;
  double _step = 1;
  for (f = _start; ; f += _step) {
    if (_step >= 0 ? f > _end : f < _end) break;
  printf("\033[2J\033[H"); fflush(stdout);
  printf("%s", ({ char _tmp[4096]; _tmp[0] = 0; strcat(_tmp, "\033[1;1H\033[97mSCORE="); _tmp; }));
  printf("%g", score);
  printf("%s", ({ char _tmp[4096]; _tmp[0] = 0; strcat(_tmp, "  LIVES="); _tmp; }));
  printf("%g", lives);
  printf("\n");
  { double _start = 0;
  double _end = 7;
  double _step = 1;
  for (j = _start; ; j += _step) {
    if (_step >= 0 ? j > _end : j < _end) break;
  if (ea[(long)(j)] == 1) {
  row = ey[(long)(j)];
  if (row > 0) {
  if (row < 22) {
  printf("%s", ({ char _tmp[4096]; _tmp[0] = 0; strcat(_tmp, "\033["); _tmp; }));
  printf("%g", row);
  printf("%s", ({ char _tmp[4096]; _tmp[0] = 0; strcat(_tmp, ";"); _tmp; }));
  printf("%g", ex[(long)(j)]);
  printf("%s", ({ char _tmp[4096]; _tmp[0] = 0; strcat(_tmp, "H\033[91mV"); _tmp; }));
  printf("\n");
  }
  }
  }
  }
  }
  { double _start = 0;
  double _end = 5;
  double _step = 1;
  for (b = _start; ; b += _step) {
    if (_step >= 0 ? b > _end : b < _end) break;
  if (ba[(long)(b)] == 1) {
  printf("%s", ({ char _tmp[4096]; _tmp[0] = 0; strcat(_tmp, "\033["); _tmp; }));
  printf("%g", by[(long)(b)]);
  printf("%s", ({ char _tmp[4096]; _tmp[0] = 0; strcat(_tmp, ";"); _tmp; }));
  printf("%g", bx[(long)(b)]);
  printf("%s", ({ char _tmp[4096]; _tmp[0] = 0; strcat(_tmp, "H\033[93m|"); _tmp; }));
  printf("\n");
  }
  }
  }
  t = f / 4;
  r = 0;
  { double _start = 0;
  double _end = t;
  double _step = 1;
  for (z = _start; ; z += _step) {
    if (_step >= 0 ? z > _end : z < _end) break;
  r = z;
  }
  }
  if (r > 3) {
  r = 3;
  }
  { double _start = 0;
  double _end = 7;
  double _step = 1;
  for (k = _start; ; k += _step) {
    if (_step >= 0 ? k > _end : k < _end) break;
  row = 20 + oy[(long)(k)] * r;
  col = boomx + ox[(long)(k)] * r;
  if (row > 0) {
  if (row < 23) {
  if (col > 0) {
  if (col < 81) {
  if (r < 2) {
  printf("%s", ({ char _tmp[4096]; _tmp[0] = 0; strcat(_tmp, "\033["); _tmp; }));
  printf("%g", row);
  printf("%s", ({ char _tmp[4096]; _tmp[0] = 0; strcat(_tmp, ";"); _tmp; }));
  printf("%g", col);
  printf("%s", ({ char _tmp[4096]; _tmp[0] = 0; strcat(_tmp, "H\033[93m"); _tmp; }));
  printf("%s", ({ char _tmp[4096]; _tmp[0] = 0; strcat(_tmp, ec_str[(long)(r)]); _tmp; }));
  printf("\n");
  } else {
  printf("%s", ({ char _tmp[4096]; _tmp[0] = 0; strcat(_tmp, "\033["); _tmp; }));
  printf("%g", row);
  printf("%s", ({ char _tmp[4096]; _tmp[0] = 0; strcat(_tmp, ";"); _tmp; }));
  printf("%g", col);
  printf("%s", ({ char _tmp[4096]; _tmp[0] = 0; strcat(_tmp, "H\033[91m"); _tmp; }));
  printf("%s", ({ char _tmp[4096]; _tmp[0] = 0; strcat(_tmp, ec_str[(long)(r)]); _tmp; }));
  printf("\n");
  }
  }
  }
  }
  }
  }
  }
  _bk_sleep(boomDelay);
  }
  }
  px = 40;
  cool = 0;
  state = 0;
  }
  }
  printf("%s", ({ char _tmp[4096]; _tmp[0] = 0; strcat(_tmp, "\033[22;1H\033[97mGAME OVER  SCORE="); _tmp; }));
  printf("%g", score);
  printf("\n");
  return 0;
}
