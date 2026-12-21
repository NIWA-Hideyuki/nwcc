#include <stdio.h>
#include <stdint.h>
#include <time.h>
#include <errno.h>
#include <unistd.h>
#include <sys/select.h>
#include <sys/time.h>
#include <termios.h>
#include <stdlib.h>
#include <signal.h>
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
  ts.tv_nsec = (long)(ns % 1000000000LL);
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
  return r == 1 ? (double)c : -1.0;
}
int main(void)
{
  _bk_rng ^= (uint64_t)time(NULL);
  int ex[8];
  int ey[8];
  int ea[8];
  int bx[6];
  int by[6];
  int ba[6];
  int oy[8];
  int ox[8];
  int px;
  int score;
  int lives;
  int cool;
  int state;
  int boomx;
  int k;
  int k2;
  int k3;
  int fired;
  int hit;
  int j;
  int b;
  int f;
  int r;
  int t;
  int i;
  int row;
  int col;
  int dx;
  int dy;
  {
oy[(1) - (1)] = -1;
ox[(1) - (1)] = -1;
oy[(2) - (1)] = -1;
ox[(2) - (1)] = 0;
oy[(3) - (1)] = -1;
ox[(3) - (1)] = 1;
oy[(4) - (1)] = 0;
ox[(4) - (1)] = -1;
oy[(5) - (1)] = 0;
ox[(5) - (1)] = 1;
oy[(6) - (1)] = 1;
ox[(6) - (1)] = -1;
oy[(7) - (1)] = 1;
ox[(7) - (1)] = 0;
oy[(8) - (1)] = 1;
ox[(8) - (1)] = 1;
px = 40;
score = 0;
lives = 3;
cool = 0;
state = 0;
j = 1;
  while (j <= 8) {
  {
ex[(j) - (1)] = _bk_rnd() * 77 + 2;
ey[(j) - (1)] = _bk_rnd() * 12;
ea[(j) - (1)] = 1;
j = j + 1;
  }
  }
  while (lives > 0) {
  {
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
  {
  if (px > 2) {
px = px - 1;
  }
  }
  }
  if (k == 100) {
  {
  if (px < 78) {
px = px + 1;
  }
  }
  }
  if (k == 27) {
  {
k2 = _bk_inkey();
k3 = _bk_inkey();
  if (k3 == 68) {
  {
  if (px > 2) {
px = px - 1;
  }
  }
  }
  if (k3 == 67) {
  {
  if (px < 78) {
px = px + 1;
  }
  }
  }
  }
  }
  if (cool > 0) {
cool = cool - 1;
  }
  if (k == 32) {
  {
  if (cool == 0) {
  {
b = 1;
  while (b <= 6) {
  {
  if (ba[(b) - (1)] == 0) {
  {
  if (fired == 0) {
  {
bx[(b) - (1)] = px;
by[(b) - (1)] = 19;
ba[(b) - (1)] = 1;
fired = 1;
cool = 6;
  }
  }
  }
  }
b = b + 1;
  }
  }
  }
  }
  }
  }
j = 1;
  while (j <= 8) {
  {
  if (ea[(j) - (1)] == 1) {
  {
ey[(j) - (1)] = ey[(j) - (1)] + 1;
  if (ey[(j) - (1)] > 21) {
  {
ex[(j) - (1)] = _bk_rnd() * 77 + 2;
ey[(j) - (1)] = 0;
  }
  }
  }
  }
j = j + 1;
  }
  }
hit = 0;
j = 1;
  while (j <= 8) {
  {
  if (ea[(j) - (1)] == 1) {
  {
  if (hit == 0) {
  {
  if (ey[(j) - (1)] == 20) {
  {
dx = ex[(j) - (1)] - px;
  if (dx > -2) {
  {
  if (dx < 2) {
  {
lives = lives - 1;
hit = 1;
state = 1;
boomx = px;
ex[(j) - (1)] = _bk_rnd() * 77 + 2;
ey[(j) - (1)] = 0;
  }
  }
  }
  }
  }
  }
  }
  }
  }
  }
j = j + 1;
  }
  }
  if (lives < 0) {
lives = 0;
  }
b = 1;
  while (b <= 6) {
  {
  if (ba[(b) - (1)] == 1) {
  {
by[(b) - (1)] = by[(b) - (1)] - 1;
  if (by[(b) - (1)] < 1) {
ba[(b) - (1)] = 0;
  }
  }
  }
b = b + 1;
  }
  }
b = 1;
  while (b <= 6) {
  {
  if (ba[(b) - (1)] == 1) {
  {
j = 1;
  while (j <= 8) {
  {
  if (ea[(j) - (1)] == 1) {
  {
  if (bx[(b) - (1)] == ex[(j) - (1)]) {
  {
dy = by[(b) - (1)] - ey[(j) - (1)];
  if (dy > -2) {
  {
  if (dy < 2) {
  {
ea[(j) - (1)] = 0;
ba[(b) - (1)] = 0;
score = score + 10;
ex[(j) - (1)] = _bk_rnd() * 77 + 2;
ey[(j) - (1)] = 0;
ea[(j) - (1)] = 1;
  }
  }
  }
  }
  }
  }
  }
  }
j = j + 1;
  }
  }
  }
  }
b = b + 1;
  }
  }
  printf("%s", "\033[1;1H\033[97mSCORE=");
  printf("%g", (double)(score));
  printf("%s", "  LIVES=");
  printf("%g", (double)(lives));
  printf("%s\n", "");
j = 1;
  while (j <= 8) {
  {
  if (ea[(j) - (1)] == 1) {
  {
row = ey[(j) - (1)];
  if (row > 0) {
  {
  if (row < 22) {
  {
  printf("%s", "\033[");
  printf("%g", (double)(row));
  printf("%s", ";");
  printf("%g", (double)(ex[(j) - (1)]));
  printf("%s", "H\033[91mV");
  }
  }
  }
  }
  }
  }
j = j + 1;
  }
  }
b = 1;
  while (b <= 6) {
  {
  if (ba[(b) - (1)] == 1) {
  {
  printf("%s", "\033[");
  printf("%g", (double)(by[(b) - (1)]));
  printf("%s", ";");
  printf("%g", (double)(bx[(b) - (1)]));
  printf("%s", "H\033[93m|");
  }
  }
b = b + 1;
  }
  }
  printf("%s", "\033[20;");
  printf("%g", (double)(px));
  printf("%s", "H\033[96mA");
  fflush(stdout);
  _bk_sleep(0.06);
  if (state == 1) {
  {
f = 1;
  while (f <= 24) {
  {
  printf("\033[2J\033[H"); fflush(stdout);
  printf("%s", "\033[1;1H\033[97mSCORE=");
  printf("%g", (double)(score));
  printf("%s", "  LIVES=");
  printf("%g", (double)(lives));
  printf("%s\n", "");
j = 1;
  while (j <= 8) {
  {
  if (ea[(j) - (1)] == 1) {
  {
row = ey[(j) - (1)];
  if (row > 0) {
  {
  if (row < 22) {
  {
  printf("%s", "\033[");
  printf("%g", (double)(row));
  printf("%s", ";");
  printf("%g", (double)(ex[(j) - (1)]));
  printf("%s", "H\033[91mV");
  }
  }
  }
  }
  }
  }
j = j + 1;
  }
  }
b = 1;
  while (b <= 6) {
  {
  if (ba[(b) - (1)] == 1) {
  {
  printf("%s", "\033[");
  printf("%g", (double)(by[(b) - (1)]));
  printf("%s", ";");
  printf("%g", (double)(bx[(b) - (1)]));
  printf("%s", "H\033[93m|");
  }
  }
b = b + 1;
  }
  }
r = f / 4;
  if (r > 3) {
r = 3;
  }
i = 1;
  while (i <= 8) {
  {
row = 20 + oy[(i) - (1)] * r;
col = boomx + ox[(i) - (1)] * r;
  if (row > 0) {
  {
  if (row < 23) {
  {
  if (col > 0) {
  {
  if (col < 81) {
  {
  printf("%s", "\033[");
  printf("%g", (double)(row));
  printf("%s", ";");
  printf("%g", (double)(col));
  if (r < 2) {
  printf("%s", "H\033[93m");
  } else {
  printf("%s", "H\033[91m");
  }
  if (r == 0) {
  printf("%s", "*");
  } else {
  if (r == 1) {
  printf("%s", "+");
  } else {
  printf("%s", "x");
  }
  }
  }
  }
  }
  }
  }
  }
  }
  }
i = i + 1;
  }
  }
  fflush(stdout);
  _bk_sleep(0.125);
f = f + 1;
  }
  }
px = 40;
cool = 0;
state = 0;
  }
  }
  }
  }
  printf("%s", "\033[22;1H\033[97mGAME OVER  SCORE=");
  printf("%g", (double)(score));
  printf("%s\n", "");
  }
  return 0;
}
