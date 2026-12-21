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
/* キーエコー抑止: inkey 初回呼び出しで raw にし、終了時に元へ戻す。 */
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
  {
  printf("%s\n", "Hello, World!");
  ;
  }
  return 0;
}
