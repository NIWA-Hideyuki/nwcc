/*
 * tf_runtime.c - tiny-forth インタプリタ・ランタイム (nwcc example)
 *
 * tiny-forth は Forth 系の小規模言語で、tiny-forth.n の EBNF 規則から
 * 生成されたパーサがトークン列を読み、このランタイムが解釈実行します。
 * tiny-scheme と同じ方式で、生成コードは tf_runtime.h を include し、
 * このファイルは独立した tf_runtime.o としてリンクされます。
 *
 * 値は double (数値) / char* (文字列) / double* (変数) の 3 種類。
 * EBNF の各規則はアクションで「実行ノード (AST)」を組み立て、
 * TfMain がそれをツリー走査で実行します。制御構造はネストに対応。
 *
 * エラーは tf_error() が longjmp します。TfMain は 1 行 (REPL では
 * 1 入力) ごとに tf_try() で囲み、エラー後はその行を読み飛ばします。
 */
#include "tf_runtime.h"
#include <time.h>
#include <stdint.h>
#include <errno.h>
#include <unistd.h>
#include <sys/select.h>
#include <sys/time.h>
#include <termios.h>
#include <signal.h>

#ifndef TF_RUNTIME_C
#define TF_RUNTIME_C

#ifndef TF_STACK_MAX
#define TF_STACK_MAX 8192
#endif

#define TF_TOKLEN   4096
#define TF_MAX_WORD 4096
#define TF_WORD_MAX 4096
#define TF_MAX_VAR  4096
#define TF_MAX_LIST 64
#define TF_CALL_MAX 1024

/* パーサ用状態 (後段のトークナイザ/カーソル定義を参照) */
static int  is_ident(const char* s);
static int  is_number(const char* s);
static const char* tok = "";
static int  tok_line = 0;
static char tf_atom[TF_TOKLEN];
static char tf_name[512];
static int  tf_qdo = 0;
static int  tf_loop_plus = 0;

/* 実行状態 (tf_try / ビルダから参照) */
static uint64_t tf_rng_state = 0x9e3779b97f4a7c15ULL;
static double tf_loop_idx[TF_MAX_LIST];
static double tf_loop_lim[TF_MAX_LIST];
static int    tf_loop_depth = 0;
static int    tf_call_depth = 0;
static int    tf_exit_flag = 0;
static int    tf_leave_flag = 0;
int TfNext(void);

/* ======================================================================
 * 値とスタック
 * ==================================================================== */

typedef enum { T_NUM, T_STR, T_VAR } TfType;

typedef struct {
  TfType type;
  double num;      /* T_NUM */
  char* str;       /* T_STR */
  int len;         /* T_STR */
  double* var;     /* T_VAR */
} TfCell;

static TfCell tf_stk[TF_STACK_MAX];
static int tf_sp = 0;

/* ======================================================================
 * エラーと行復帰
 * ==================================================================== */

static jmp_buf tf_jmp;
static int tf_jmp_ok = 0;
static int tf_line = 0;

static void tf_error(const char* fmt, ...) {
  va_list ap;
  fprintf(stderr, "# %d : error... ", tf_line);
  va_start(ap, fmt);
  vfprintf(stderr, fmt, ap);
  va_end(ap);
  fprintf(stderr, "\n");
  if (tf_jmp_ok) longjmp(tf_jmp, 1);
  exit(1);
}

/* エラー復帰時の状態リセット */
static void tf_recover(void) {
  tf_sp = 0;
  tf_exit_flag = 0;
  tf_leave_flag = 0;
  tf_loop_depth = 0;
  tf_call_depth = 0;
}

static void tf_init(void) {
  static int seeded = 0;
  if (!seeded) {
    seeded = 1;
    tf_rng_state ^= (uint64_t)time(NULL);
    if (!tf_rng_state) tf_rng_state = 0x9e3779b97f4a7c15ULL;
  }
  tf_sp = 0;
  tf_line = 0;
  tf_jmp_ok = 1;
}

/* ======================================================================
 * スタック基本
 * ==================================================================== */

static void tf_push_num(double n) {
  if (tf_sp >= TF_STACK_MAX) tf_error("stack overflow");
  memset(&tf_stk[tf_sp], 0, sizeof(TfCell));
  tf_stk[tf_sp].type = T_NUM;
  tf_stk[tf_sp].num = n;
  tf_sp++;
}

static void tf_push_str(const char* s) {
  if (tf_sp >= TF_STACK_MAX) tf_error("stack overflow");
  memset(&tf_stk[tf_sp], 0, sizeof(TfCell));
  tf_stk[tf_sp].type = T_STR;
  tf_stk[tf_sp].str = (char*)strdup(s ? s : "");
  tf_stk[tf_sp].len = (int)strlen(tf_stk[tf_sp].str);
  tf_sp++;
}

static void tf_push_var(double* v) {
  if (tf_sp >= TF_STACK_MAX) tf_error("stack overflow");
  memset(&tf_stk[tf_sp], 0, sizeof(TfCell));
  tf_stk[tf_sp].type = T_VAR;
  tf_stk[tf_sp].var = v;
  tf_sp++;
}

static void tf_push_cell_copy(TfCell* c) {
  if (tf_sp >= TF_STACK_MAX) tf_error("stack overflow");
  tf_stk[tf_sp] = *c;
  if (c->type == T_STR) tf_stk[tf_sp].str = (char*)strdup(c->str);
  tf_sp++;
}

static TfCell* tf_pop_cell(void) {
  if (tf_sp <= 0) tf_error("stack underflow");
  return &tf_stk[--tf_sp];
}

static double tf_pop_num(void) {
  TfCell* c = tf_pop_cell();
  if (c->type != T_NUM) tf_error("not a number on stack");
  return c->num;
}

/* ======================================================================
 * 表示
 * ==================================================================== */

static void tf_print_num(double n) {
  if (n == floor(n) && fabs(n) < 1e15) printf("%.0f", n);
  else printf("%g", n);
}

/* ======================================================================
 * 算術
 * ==================================================================== */

static void tf_add(void) { double b = tf_pop_num(), a = tf_pop_num(); tf_push_num(a + b); }
static void tf_sub(void) { double b = tf_pop_num(), a = tf_pop_num(); tf_push_num(a - b); }
static void tf_mul(void) { double b = tf_pop_num(), a = tf_pop_num(); tf_push_num(a * b); }
static void tf_div(void) {
  double b = tf_pop_num(), a = tf_pop_num();
  if (b == 0) tf_error("division by zero");
  tf_push_num(a / b);
}
static void tf_negate(void) { tf_push_num(-tf_pop_num()); }
static void tf_abs(void) { tf_push_num(fabs(tf_pop_num())); }
static void tf_min(void) { double b = tf_pop_num(), a = tf_pop_num(); tf_push_num(a < b ? a : b); }
static void tf_max(void) { double b = tf_pop_num(), a = tf_pop_num(); tf_push_num(a > b ? a : b); }
static void tf_1plus(void) { tf_push_num(tf_pop_num() + 1); }
static void tf_1minus(void) { tf_push_num(tf_pop_num() - 1); }
static void tf_2star(void) { tf_push_num(tf_pop_num() * 2); }
static void tf_2slash(void) { tf_push_num(tf_pop_num() / 2); }
static void tf_mod(void) {
  double b = tf_pop_num(), a = tf_pop_num();
  if (b == 0) tf_error("division by zero");
  tf_push_num(fmod(a, b));
}
static void tf_divmod(void) {
  double b = tf_pop_num(), a = tf_pop_num();
  if (b == 0) tf_error("division by zero");
  tf_push_num(fmod(a, b));     /* 剰余 */
  tf_push_num(trunc(a / b));   /* 商 */
}
static void tf_sqrt(void) { tf_push_num(sqrt(tf_pop_num())); }

/* ======================================================================
 * 比較
 * ==================================================================== */

static void tf_eq(void) { double b = tf_pop_num(), a = tf_pop_num(); tf_push_num(a == b ? 1 : 0); }
static void tf_ne(void) { double b = tf_pop_num(), a = tf_pop_num(); tf_push_num(a != b ? 1 : 0); }
static void tf_lt(void) { double b = tf_pop_num(), a = tf_pop_num(); tf_push_num(a < b ? 1 : 0); }
static void tf_gt(void) { double b = tf_pop_num(), a = tf_pop_num(); tf_push_num(a > b ? 1 : 0); }
static void tf_le(void) { double b = tf_pop_num(), a = tf_pop_num(); tf_push_num(a <= b ? 1 : 0); }
static void tf_ge(void) { double b = tf_pop_num(), a = tf_pop_num(); tf_push_num(a >= b ? 1 : 0); }
static void tf_0eq(void) { tf_push_num(tf_pop_num() == 0 ? 1 : 0); }
static void tf_0ne(void) { tf_push_num(tf_pop_num() != 0 ? 1 : 0); }
static void tf_0lt(void) { tf_push_num(tf_pop_num() < 0 ? 1 : 0); }
static void tf_0gt(void) { tf_push_num(tf_pop_num() > 0 ? 1 : 0); }

/* ======================================================================
 * 論理・ビット
 * ==================================================================== */

static void tf_and(void) { long long b = (long long)tf_pop_num(), a = (long long)tf_pop_num(); tf_push_num((double)(a & b)); }
static void tf_or(void)  { long long b = (long long)tf_pop_num(), a = (long long)tf_pop_num(); tf_push_num((double)(a | b)); }
static void tf_xor(void) { long long b = (long long)tf_pop_num(), a = (long long)tf_pop_num(); tf_push_num((double)(a ^ b)); }
static void tf_invert(void) { tf_push_num((double)(~((long long)tf_pop_num()))); }
static void tf_lshift(void) { long long n = (long long)tf_pop_num(), a = (long long)tf_pop_num(); tf_push_num((double)(a << n)); }
static void tf_rshift(void) { long long n = (long long)tf_pop_num(), a = (long long)tf_pop_num(); tf_push_num((double)(a >> n)); }

/* ======================================================================
 * スタック操作
 * ==================================================================== */

static void tf_dup(void) { if (tf_sp < 1) tf_error("stack underflow"); tf_push_cell_copy(&tf_stk[tf_sp - 1]); }
static void tf_drop(void) { tf_pop_cell(); }
static void tf_swap(void) {
  TfCell t;
  if (tf_sp < 2) tf_error("stack underflow");
  t = tf_stk[tf_sp - 1]; tf_stk[tf_sp - 1] = tf_stk[tf_sp - 2]; tf_stk[tf_sp - 2] = t;
}
static void tf_over(void) { if (tf_sp < 2) tf_error("stack underflow"); tf_push_cell_copy(&tf_stk[tf_sp - 2]); }
static void tf_rot(void) {
  TfCell a;
  if (tf_sp < 3) tf_error("stack underflow");
  a = tf_stk[tf_sp - 3];
  tf_stk[tf_sp - 3] = tf_stk[tf_sp - 2];
  tf_stk[tf_sp - 2] = tf_stk[tf_sp - 1];
  tf_stk[tf_sp - 1] = a;
}
static void tf_nip(void) {
  if (tf_sp < 2) tf_error("stack underflow");
  tf_stk[tf_sp - 2] = tf_stk[tf_sp - 1];
  tf_sp--;
}
static void tf_tuck(void) {
  TfCell a, b;
  if (tf_sp < 2) tf_error("stack underflow");
  a = tf_stk[tf_sp - 2];
  b = tf_stk[tf_sp - 1];
  tf_stk[tf_sp - 2] = b;
  tf_stk[tf_sp - 1] = a;
  tf_push_cell_copy(&b);
}
static void tf_2dup(void) {
  if (tf_sp < 2) tf_error("stack underflow");
  tf_push_cell_copy(&tf_stk[tf_sp - 2]);
  tf_push_cell_copy(&tf_stk[tf_sp - 2]);
}
static void tf_2drop(void) { tf_pop_cell(); tf_pop_cell(); }
static void tf_2swap(void) {
  TfCell t;
  if (tf_sp < 4) tf_error("stack underflow");
  t = tf_stk[tf_sp - 1]; tf_stk[tf_sp - 1] = tf_stk[tf_sp - 3]; tf_stk[tf_sp - 3] = t;
  t = tf_stk[tf_sp - 2]; tf_stk[tf_sp - 2] = tf_stk[tf_sp - 4]; tf_stk[tf_sp - 4] = t;
}
static void tf_qdup(void) {
  if (tf_sp < 1) tf_error("stack underflow");
  if (tf_stk[tf_sp - 1].type == T_NUM && tf_stk[tf_sp - 1].num != 0) tf_push_cell_copy(&tf_stk[tf_sp - 1]);
}

/* ======================================================================
 * 変数・メモリ
 * ==================================================================== */

static void tf_fetch(void) {
  TfCell* c = tf_pop_cell();
  if (c->type != T_VAR) tf_error("@: not a variable");
  tf_push_num(*c->var);
}
static void tf_store(void) {
  TfCell* c = tf_pop_cell();
  double v;
  if (c->type != T_VAR) tf_error("!: not a variable");
  v = tf_pop_num();
  *c->var = v;
}
static void tf_plusstore(void) {
  TfCell* c = tf_pop_cell();
  double n;
  if (c->type != T_VAR) tf_error("+!: not a variable");
  n = tf_pop_num();
  *c->var += n;
}

/* ======================================================================
 * 入出力
 * ==================================================================== */

static void tf_dot(void) { tf_print_num(tf_pop_num()); printf("\n"); }
static void tf_emit(void) { putchar((int)tf_pop_num()); }
static void tf_cr(void) { putchar('\n'); }
static void tf_flush(void) { fflush(stdout); }
static void tf_space(void) { putchar(' '); }
static void tf_spaces(void) { int n = (int)tf_pop_num(); while (n-- > 0) putchar(' '); }
static void tf_type(void) {
  TfCell* c = tf_pop_cell();
  if (c->type != T_STR) tf_error("type: not a string");
  fwrite(c->str, 1, c->len, stdout);
}
/* ファイル実行中は端末を raw (ICANON/ECHO オフ) に保つ。
 * inkey は 1 バイト読むたびに端末設定を元に戻すため、その隙に
 * 矢印キー (ESC [ D / ESC [ C) の 2 バイト目以降がエコーされ、
 * 画面にゴミ文字が出る。実行中は raw のままにし、通常終了と
 * Ctrl-C の両方で元の設定へ戻す。 */
static struct termios tf_term_orig;
static int tf_term_saved = 0;

static void tf_term_restore(void) {
  if (tf_term_saved) {
    tcsetattr(STDIN_FILENO, TCSANOW, &tf_term_orig);
    tf_term_saved = 0;
  }
}

static void tf_term_sigint(int sig) {
  (void)sig;
  tf_term_restore();
  signal(SIGINT, SIG_DFL);
  raise(SIGINT);
}

static void tf_term_raw(void) {
  struct termios t;
  if (!isatty(STDIN_FILENO)) return;
  if (tcgetattr(STDIN_FILENO, &tf_term_orig) != 0) return;
  t = tf_term_orig;
  t.c_lflag &= ~(tcflag_t)(ICANON | ECHO);
  t.c_cc[VMIN] = 0;
  t.c_cc[VTIME] = 0;
  if (tcsetattr(STDIN_FILENO, TCSANOW, &t) == 0) {
    tf_term_saved = 1;
    atexit(tf_term_restore);
    signal(SIGINT, tf_term_sigint);
  }
}

static void tf_key(void) { tf_push_num(fgetc(stdin)); }
/* inkey: 非ブロックのキー入力。ASCII (0-255) を返し、キーがなければ -1。
 * ファイル実行時は tf_term_raw() が既に raw にしてあるので、ここでの
 * 切り替えは元の raw 設定へ戻すだけ (REPL 等では部分的に有効)。 */
static double tf_inkey_read(void) {
  int fd = STDIN_FILENO;
  fd_set rds;
  struct timeval tv;
  struct termios oldt, t;
  int have_old = 0;
  unsigned char c = 0;
  ssize_t r = -1;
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
static void tf_inkey(void) { tf_push_num(tf_inkey_read()); }
static void tf_keyq(void) { tf_push_num(1); }

static void tf_dot_s(void) {
  printf("<%d>", tf_sp);
  for (int i = 0; i < tf_sp; i++) {
    printf(" ");
    if (tf_stk[i].type == T_NUM) tf_print_num(tf_stk[i].num);
    else if (tf_stk[i].type == T_STR) printf("\"%s\"", tf_stk[i].str);
    else printf("(var)");
  }
  printf("\n");
}

/* ======================================================================
 * 辞書 (変数・定数・ユーザ定義ワード)
 * ==================================================================== */

typedef struct TfNode TfNode;
typedef struct { TfNode** v; int n, cap; } TfList;

typedef struct {
  char* name;
  int is_const;       /* 1 = constant, 0 = variable */
  double value;
} TfVar;

typedef struct {
  char* name;
  TfList* body;
} TfWord;

static TfVar  tf_vars[TF_MAX_VAR];
static int    tf_nvars = 0;
static TfWord tf_words[TF_MAX_WORD];
static int    tf_nwords = 0;

static TfVar* tf_find_var(const char* name, int* is_const) {
  for (int i = 0; i < tf_nvars; i++) {
    if (strcmp(tf_vars[i].name, name) == 0) {
      if (is_const) *is_const = tf_vars[i].is_const;
      return &tf_vars[i];
    }
  }
  return NULL;
}

static TfWord* tf_find_word(const char* name) {
  for (int i = 0; i < tf_nwords; i++) {
    if (strcmp(tf_words[i].name, name) == 0) return &tf_words[i];
  }
  return NULL;
}

/* ======================================================================
 * 実行ノード (AST)
 * ==================================================================== */

enum {
  NK_WORD,   /* 単純トークン (プリミティブ/変数/数値/文字列/ユーザワード) */
  NK_VAR,    /* variable 宣言 */
  NK_CONST,  /* constant 代入 */
  NK_EXPR,   /* [ ... ] 数式 */
  NK_IF,     /* if / else / fi */
  NK_BEGIN,  /* begin / again / until / while / repeat */
  NK_DO      /* do / ?do / loop / +loop */
};

/* NK_BEGIN の mode: 0=again 1=until 2=while/repeat */
/* NK_DO の mode:  0=do..loop 1=do..+loop 2=?do..loop 3=?do..+loop */

struct TfNode {
  int kind;
  int line;
  char* text;        /* NK_WORD / NK_VAR / NK_CONST */
  struct TfExpr* expr;  /* NK_EXPR */
  TfList* kids;      /* NK_IF の then / NK_BEGIN の本体 / NK_DO の本体 */
  TfList* kids2;     /* NK_IF の else / NK_BEGIN の while 本体 */
  int mode;
};

/* ---------- 数式 AST ---------- */

enum { EX_NUM, EX_VAR, EX_UNARY, EX_BIN };
enum { OP_ADD, OP_SUB, OP_MUL, OP_DIV, OP_LT, OP_GT, OP_LE, OP_GE, OP_EQ, OP_NE, OP_AND, OP_OR, OP_NOT };

typedef struct TfExpr {
  int kind;
  double num;
  char* name;
  int op;
  struct TfExpr* l;
  struct TfExpr* r;
} TfExpr;

/* ---------- 実行状態 ---------- */

static TfWord* tf_call_stack[TF_CALL_MAX];

/* ======================================================================
 * ノード構築
 * ==================================================================== */

static TfList* tf_new_list(void) {
  TfList* l = (TfList*)malloc(sizeof(TfList));
  l->v = NULL; l->n = 0; l->cap = 0;
  return l;
}

static void tf_list_add(TfList* l, TfNode* n) {
  if (l->n == l->cap) {
    l->cap = l->cap ? l->cap * 2 : 8;
    l->v = (TfNode**)realloc(l->v, l->cap * sizeof(TfNode*));
  }
  l->v[l->n++] = n;
}

static TfNode* tf_new_node(int kind, int line) {
  TfNode* n = (TfNode*)calloc(1, sizeof(TfNode));
  n->kind = kind;
  n->line = line;
  return n;
}

static TfExpr* tf_new_expr(int kind) {
  TfExpr* e = (TfExpr*)calloc(1, sizeof(TfExpr));
  e->kind = kind;
  return e;
}

/* リストのネストスタック */
static TfList* tf_cur = NULL;
static TfList* tf_list_stack[TF_MAX_LIST];
static int     tf_list_depth = 0;

static void tf_push_list(void) {
  tf_list_stack[tf_list_depth++] = tf_cur;
  tf_cur = tf_new_list();
}

static TfList* tf_pop_list(void) {
  TfList* l = tf_cur;
  tf_cur = tf_list_stack[--tf_list_depth];
  return l;
}

/* 構築中のノードスタック (if / begin / do) */
static TfNode* tf_open[TF_MAX_LIST];
static int     tf_open_depth = 0;

static void tf_open_push(TfNode* n) { tf_open[tf_open_depth++] = n; }
static TfNode* tf_open_top(void) { return tf_open[tf_open_depth - 1]; }
static TfNode* tf_open_pop(void) { return tf_open[--tf_open_depth]; }

/* ---------- 数式ビルダ ---------- */

static TfExpr* tf_expr = NULL;
static TfExpr* tf_left = NULL;
static TfExpr* tf_left_stack[TF_MAX_LIST];
static int     tf_op_stack[TF_MAX_LIST];
static int     tf_left_depth = 0;
static int tf_op_kind = 0;
static int tf_unary_kind = 0;

static TfExpr* tf_mkbin(int op, TfExpr* l, TfExpr* r) {
  TfExpr* e = tf_new_expr(EX_BIN);
  e->op = op; e->l = l; e->r = r;
  return e;
}

void TfExprNum(void) {
  tf_expr = tf_new_expr(EX_NUM);
  tf_expr->num = strtod(tf_atom, NULL);
}

void TfExprVar(void) {
  tf_expr = tf_new_expr(EX_VAR);
  tf_expr->name = strdup(tf_atom);
}

void TfLeftSet(void) {
  tf_left_stack[tf_left_depth] = tf_left;
  tf_op_stack[tf_left_depth] = tf_op_kind;
  tf_left_depth++;
  tf_left = tf_expr;
}

void TfLeftRestore(void) {
  tf_left_depth--;
  tf_left = tf_left_stack[tf_left_depth];
  tf_op_kind = tf_op_stack[tf_left_depth];
}

void TfOpSet(void) { /* 演算子はマッチャが tf_op_kind に設定する */ }

void TfCombine(void) {
  tf_expr = tf_mkbin(tf_op_kind, tf_left, tf_expr);
  tf_left = tf_expr;
}

void TfExprUnarySet(void) { tf_unary_kind = tf_op_kind; }

void TfExprUnaryApply(void) {
  if (tf_unary_kind != 0) {
    TfExpr* e = tf_new_expr(EX_UNARY);
    e->op = tf_unary_kind;
    e->l = tf_expr;
    tf_expr = e;
  }
  tf_unary_kind = 0;
}

void TfExprEnd(void) {
  TfNode* n = tf_new_node(NK_EXPR, tok_line);
  n->expr = tf_expr;
  tf_list_add(tf_cur, n);
}

/* ---------- 単純トークン / 宣言 ---------- */

void TfWordNode(void) {
  if (TfNext() != 0) return;
  TfNode* n = tf_new_node(NK_WORD, tok_line);
  n->text = strdup(tok);
  tf_list_add(tf_cur, n);
}

void TfVarNode(void) {
  TfNode* n = tf_new_node(NK_VAR, tok_line);
  n->text = strdup(tf_name);
  tf_list_add(tf_cur, n);
}

void TfConstNode(void) {
  TfNode* n = tf_new_node(NK_CONST, tok_line);
  n->text = strdup(tf_name);
  tf_list_add(tf_cur, n);
}

/* ---------- 制御構造 ---------- */

static int tf_if_has_else = 0;

void TfIfBegin(void) {
  TfNode* n = tf_new_node(NK_IF, tok_line);
  tf_list_add(tf_cur, n);
  tf_open_push(n);
  tf_push_list();
  tf_if_has_else = 0;
}

void TfIfElse(void) {
  TfNode* n = tf_open_top();
  n->kids = tf_pop_list();
  tf_push_list();
  tf_if_has_else = 1;
}

void TfIfEnd(void) {
  TfNode* n = tf_open_pop();
  if (tf_if_has_else) n->kids2 = tf_pop_list();
  else                n->kids  = tf_pop_list();
}

void TfBeginBegin(void) {
  TfNode* n = tf_new_node(NK_BEGIN, tok_line);
  tf_list_add(tf_cur, n);
  tf_open_push(n);
  tf_push_list();
}

void TfBeginWhile(void) {
  TfNode* n = tf_open_top();
  n->kids = tf_pop_list();
  tf_push_list();
}

void TfBeginEnd(int mode) {
  TfNode* n = tf_open_pop();
  if (mode == 2) n->kids2 = tf_pop_list();  /* while の中身 */
  else          n->kids  = tf_pop_list();  /* begin の本体 */
  n->mode = mode;
}

void TfDoBegin(void) {
  TfNode* n = tf_new_node(NK_DO, tok_line);
  n->mode = tf_qdo ? 2 : 0;
  tf_list_add(tf_cur, n);
  tf_open_push(n);
  tf_push_list();
}

void TfDoEnd(void) {
  TfNode* n = tf_open_pop();
  n->kids = tf_pop_list();
  if (tf_loop_plus) n->mode |= 1;
}

/* ---------- ワード定義 ---------- */

void TfBeginWord(void) {
  tf_push_list();
}

void TfEndWord(void) {
  TfList* body = tf_pop_list();
  TfWord* w = tf_find_word(tf_name);
  if (!w) {
    w = &tf_words[tf_nwords++];
    w->name = strdup(tf_name);
  }
  w->body = body;
}

/* ======================================================================
 * 数式の評価
 * ==================================================================== */

static double tf_eval(TfExpr* e) {
  if (!e) return 0;
  switch (e->kind) {
  case EX_NUM: return e->num;
  case EX_VAR: {
    int is_const = 0;
    TfVar* v = tf_find_var(e->name, &is_const);
    if (!v) tf_error("undefined variable: %s", e->name);
    return v->value;
  }
  case EX_UNARY: {
    double v = tf_eval(e->l);
    if (e->op == OP_SUB) return -v;
    if (e->op == OP_NOT) return v == 0 ? 1 : 0;
    return v;
  }
  case EX_BIN: {
    double a = tf_eval(e->l);
    double b = tf_eval(e->r);
    switch (e->op) {
    case OP_ADD: return a + b;
    case OP_SUB: return a - b;
    case OP_MUL: return a * b;
    case OP_DIV:
      if (b == 0) tf_error("division by zero");
      return a / b;
    case OP_LT: return a < b ? 1 : 0;
    case OP_GT: return a > b ? 1 : 0;
    case OP_LE: return a <= b ? 1 : 0;
    case OP_GE: return a >= b ? 1 : 0;
    case OP_EQ: return a == b ? 1 : 0;
    case OP_NE: return a != b ? 1 : 0;
    case OP_AND: return (a != 0 && b != 0) ? 1 : 0;
    case OP_OR:  return (a != 0 || b != 0) ? 1 : 0;
    }
    return 0;
  }
  }
  return 0;
}

/* ======================================================================
 * 実行
 * ==================================================================== */

static void tf_exec_list(TfList* l);
static void tf_exec_node(TfNode* n);
static void tf_exec_word(TfWord* w);

/* 文字列のエスケープを解除 (C の文字列リテラルと同じ) */
static char* tf_unescape(const char* s) {
  char* out = (char*)malloc(strlen(s) + 1);
  char* d = out;
  for (const char* p = s; *p; p++) {
    if (*p == '\\' && p[1]) {
      p++;
      switch (*p) {
      case 'n': *d++ = '\n'; break;
      case 't': *d++ = '\t'; break;
      case 'r': *d++ = '\r'; break;
      case '\\': *d++ = '\\'; break;
      case '"': *d++ = '"'; break;
      case 'e': *d++ = '\x1b'; break;
      default: *d++ = '\\'; *d++ = *p; break;
      }
    } else {
      *d++ = *p;
    }
  }
  *d = '\0';
  return out;
}

/* クリーム (文字列リテラル) の中身を取り出す */
static char* tf_strip_quotes(const char* t) {
  char* s = strdup(t);
  int len = (int)strlen(s);
  if (len > 0 && s[len - 1] == '"') s[--len] = '\0';
  if (len > 0 && s[0] == '"') {
    memmove(s, s + 1, len);
    len--;
    s[len] = '\0';
  }
  return s;
}

/* 疑似乱数 [0,1) / 画面クリア / 待機 */
static void tf_rnd(void) {
  uint64_t z = (tf_rng_state += 0x9e3779b97f4a7c15ULL);
  z = (z ^ (z >> 30)) * 0xbf58476d1ce4e5b9ULL;
  z = (z ^ (z >> 27)) * 0x94d049bb133111ebULL;
  z = z ^ (z >> 31);
  tf_push_num((double)(z >> 11) * (1.0 / 9007199254740992.0));
}
static void tf_clr(void) {
  printf("\033[2J\033[H");
  fflush(stdout);
}
static void tf_sleep(void) {
  double sec = tf_pop_num();
  struct timespec ts;
  long long ns;
  if (!(sec > 0)) return;
  ns = (long long)(sec * 1000000000.0);
  if (ns < 0) ns = 0;
  ts.tv_sec = (time_t)(ns / 1000000000LL);
  ts.tv_nsec = (long)(ns % 1000000000LL);
  while (nanosleep(&ts, &ts) != 0 && errno == EINTR) { }
}

typedef struct { const char* name; void (*fn)(void); } TfPrimEnt;

static const TfPrimEnt tf_prims[] = {
  {"+", tf_add}, {"-", tf_sub}, {"*", tf_mul}, {"/", tf_div},
  {"negate", tf_negate}, {"abs", tf_abs}, {"min", tf_min}, {"max", tf_max},
  {"1+", tf_1plus}, {"1-", tf_1minus}, {"2*", tf_2star}, {"2/", tf_2slash},
  {"mod", tf_mod}, {"/mod", tf_divmod}, {"sqrt", tf_sqrt},
  {"=", tf_eq}, {"<>", tf_ne}, {"<", tf_lt}, {">", tf_gt}, {"<=", tf_le}, {">=", tf_ge},
  {"0=", tf_0eq}, {"0<>", tf_0ne}, {"0<", tf_0lt}, {"0>", tf_0gt},
  {"and", tf_and}, {"or", tf_or}, {"xor", tf_xor}, {"invert", tf_invert},
  {"lshift", tf_lshift}, {"rshift", tf_rshift}, {"not", tf_invert},
  {"dup", tf_dup}, {"drop", tf_drop}, {"swap", tf_swap}, {"over", tf_over},
  {"rot", tf_rot}, {"nip", tf_nip}, {"tuck", tf_tuck}, {"2dup", tf_2dup},
  {"2drop", tf_2drop}, {"2swap", tf_2swap}, {"?dup", tf_qdup},
  {".s", tf_dot_s}, {".", tf_dot}, {"emit", tf_emit}, {"cr", tf_cr},
  {"space", tf_space}, {"spaces", tf_spaces}, {"type", tf_type},
  {"key", tf_key}, {"key?", tf_keyq}, {"inkey", tf_inkey},
  {"@", tf_fetch}, {"!", tf_store}, {"+!", tf_plusstore},
  {"rnd", tf_rnd}, {"clr", tf_clr}, {"sleep", tf_sleep}, {"flush", tf_flush},
};
#define TF_NPRIMS ((int)(sizeof(tf_prims)/sizeof(tf_prims[0])))

static void tf_exec_token(const char* t) {
  if (strcmp(t, "exit") == 0) { tf_exit_flag = 1; return; }
  if (strcmp(t, "leave") == 0) { tf_leave_flag = 1; return; }
  if (strcmp(t, "recurse") == 0) {
    if (tf_call_depth > 0) tf_exec_word(tf_call_stack[tf_call_depth - 1]);
    else tf_error("recurse outside word");
    return;
  }
  if (strcmp(t, "i") == 0) {
    if (tf_loop_depth > 0) tf_push_num(tf_loop_idx[tf_loop_depth - 1]);
    else tf_error("i outside do-loop");
    return;
  }
  if (strcmp(t, "j") == 0) {
    if (tf_loop_depth >= 2) tf_push_num(tf_loop_idx[tf_loop_depth - 2]);
    else tf_error("j outside do-loop");
    return;
  }
  if (t[0] == '"') {
    char* body = tf_strip_quotes(t);
    char* s = tf_unescape(body);
    free(body);
    tf_push_str(s);
    free(s);
    return;
  }
  if (strncmp(t, ".\"", 2) == 0) {
    char* body = tf_strip_quotes(t + 1);   /* 先頭の . を残してから quote 除去 */
    char* s = tf_unescape(body);
    free(body);
    fputs(s, stdout);
    free(s);
    return;
  }
  if (strncmp(t, "s\"", 2) == 0) {
    char* body = tf_strip_quotes(t + 1);
    char* s = tf_unescape(body);
    free(body);
    tf_push_str(s);
    free(s);
    return;
  }
  if (is_number(t)) { tf_push_num(strtod(t, NULL)); return; }
  {
    int is_const = 0;
    TfVar* v = tf_find_var(t, &is_const);
    if (v) {
      if (is_const) tf_push_num(v->value);
      else tf_push_var(&v->value);
      return;
    }
  }
  for (int k = 0; k < TF_NPRIMS; k++) {
    if (strcmp(tf_prims[k].name, t) == 0) { tf_prims[k].fn(); return; }
  }
  {
    TfWord* w = tf_find_word(t);
    if (w) { tf_exec_word(w); return; }
  }
  tf_error("undefined word: %s", t);
}

static void tf_exec_word(TfWord* w) {
  if (!w || !w->body) return;
  if (tf_call_depth >= TF_CALL_MAX) tf_error("recursion too deep");
  int save_exit = tf_exit_flag;
  tf_exit_flag = 0;
  tf_call_stack[tf_call_depth++] = w;
  tf_exec_list(w->body);
  tf_call_depth--;
  tf_exit_flag = save_exit;
}

static void tf_exec_node(TfNode* n) {
  switch (n->kind) {
  case NK_WORD:
    tf_exec_token(n->text);
    break;
  case NK_VAR: {
    int is_const = 0;
    if (!tf_find_var(n->text, &is_const)) {
      tf_vars[tf_nvars].name = strdup(n->text);
      tf_vars[tf_nvars].is_const = 0;
      tf_vars[tf_nvars].value = 0;
      tf_nvars++;
    }
    break;
  }
  case NK_CONST: {
    double v = tf_pop_num();
    int is_const = 0;
    TfVar* p = tf_find_var(n->text, &is_const);
    if (p) { p->value = v; p->is_const = 1; }
    else {
      tf_vars[tf_nvars].name = strdup(n->text);
      tf_vars[tf_nvars].is_const = 1;
      tf_vars[tf_nvars].value = v;
      tf_nvars++;
    }
    break;
  }
  case NK_EXPR:
    tf_push_num(tf_eval(n->expr));
    break;
  case NK_IF:
    if (tf_pop_num() != 0) tf_exec_list(n->kids);
    else tf_exec_list(n->kids2);
    break;
  case NK_BEGIN:
    if (n->mode == 0) {
      for (;;) {
        tf_exec_list(n->kids);
        if (tf_exit_flag || tf_leave_flag) break;
      }
    } else if (n->mode == 1) {
      do {
        tf_exec_list(n->kids);
        if (tf_exit_flag || tf_leave_flag) break;
      } while (tf_pop_num() == 0);
    } else {
      for (;;) {
        tf_exec_list(n->kids);
        if (tf_exit_flag || tf_leave_flag) break;
        if (tf_pop_num() == 0) break;
        tf_exec_list(n->kids2);
        if (tf_exit_flag || tf_leave_flag) break;
      }
    }
    break;
  case NK_DO: {
    double idx = tf_pop_num();
    double lim = tf_pop_num();
    if ((n->mode & 2) && lim == idx) break;   /* ?do */
    int d = tf_loop_depth++;
    tf_loop_idx[d] = idx;
    tf_loop_lim[d] = lim;
    int save_leave = tf_leave_flag;
    tf_leave_flag = 0;
    if (n->mode & 1) {
      for (;;) {
        tf_exec_list(n->kids);
        if (tf_leave_flag) break;
        double step = tf_pop_num();
        tf_loop_idx[d] += step;
        if (step >= 0) { if (tf_loop_idx[d] >= tf_loop_lim[d]) break; }
        else           { if (tf_loop_idx[d] <  tf_loop_lim[d]) break; }
      }
    } else {
      do {
        tf_exec_list(n->kids);
        if (tf_leave_flag) break;
        tf_loop_idx[d] += 1;
      } while (tf_loop_idx[d] < tf_loop_lim[d]);
    }
    tf_leave_flag = save_leave;
    tf_loop_depth--;
    break;
  }
  }
}

static void tf_exec_list(TfList* l) {
  if (!l) return;
  for (int i = 0; i < l->n; i++) {
    if (tf_exit_flag || tf_leave_flag) return;
    tf_exec_node(l->v[i]);
  }
}

/* トップレベル: 行ごとのエラー復帰つきで実行 */
static void tf_exec_root(TfList* l) {
  if (!l) return;
  for (int i = 0; i < l->n; ) {
    TfNode* n = l->v[i];
    tf_line = n->line;
    if (setjmp(tf_jmp) != 0) {
      tf_recover();
      int L = l->v[i]->line;
      while (i < l->n && l->v[i]->line == L) i++;
      continue;
    }
    tf_exec_node(n);
    tf_exit_flag = 0;
    i++;
  }
}

/* ======================================================================
 * トークナイザ
 * ==================================================================== */

typedef struct { char* text; int line; long pos; } Tok;

static Tok* toks = NULL;
static int ntoks = 0;
static int tokcap = 0;
static int in_bracket = 0;

static int is_ident(const char* s) {
  if (!s[0]) return 0;
  if (!(isalpha((unsigned char)s[0]) || s[0] == '_')) return 0;
  for (int i = 1; s[i]; i++) {
    if (!(isalnum((unsigned char)s[i]) || s[i] == '_')) return 0;
  }
  return 1;
}

static int is_number(const char* s) {
  if (!s[0]) return 0;
  char* end = NULL;
  strtod(s, &end);
  return end != s && end[0] == '\0';
}

/* ( ... ) コメントを飛ばす */
static void skip_comment(void) {
  int c;
  do { c = fgetc(RdFp); } while (c != ')' && c != EOF);
}

/* RdFp から 1 トークンを読む。成功 1、終端 0。 */
static int read_token(char* buf, int sz, int* out_line, long* out_pos) {
  int c;
  for (;;) {
    c = fgetc(RdFp);
    if (c == EOF) return 0;
    if (isspace(c)) continue;
    if (in_bracket && c == '(') break;
    if (c == '(') { skip_comment(); continue; }
    break;
  }
  *out_line = LineNumber();
  *out_pos = ftell(RdFp) - 1;
  if (c == '[' || c == ']') { buf[0] = (char)c; buf[1] = '\0'; return 1; }
  if (c == '\"' || c == '.' || c == 's') {
    int c2 = fgetc(RdFp);
    if (c != '\"' && c2 == '\"') {
      int i = 0;
      if (i < sz - 1) buf[i++] = (char)c;
      if (i < sz - 1) buf[i++] = '\"';
      for (;;) {
        int ch = fgetc(RdFp);
        if (ch == EOF) break;
        if (ch == '\\') {
          int e = fgetc(RdFp);
          if (e == EOF) break;
          if (i < sz - 1) buf[i++] = '\\';
          if (i < sz - 1) buf[i++] = (char)e;
          continue;
        }
        if (ch == '\"') { if (i < sz - 1) buf[i++] = '\"'; break; }
        if (i < sz - 1) buf[i++] = (char)ch;
      }
      buf[i] = '\0';
      return 1;
    }
    if (c2 != EOF) ungetc(c2, RdFp);
  }
  {
    int i = 0;
    if (i < sz - 1) buf[i++] = (char)c;
    for (;;) {
      c = fgetc(RdFp);
      if (c == EOF) break;
      if (isspace(c)) { ungetc(c, RdFp); break; }
      if (i < sz - 1) buf[i++] = (char)c;
    }
    buf[i] = '\0';
  }
  return 1;
}

/* [ ... ] の中のトークンを読む。演算子を 1 文字単位に分割する。 */
static int read_bracket_token(char* buf, int sz, int* out_line, long* out_pos) {
  int c;
  for (;;) {
    c = fgetc(RdFp);
    if (c == EOF) return 0;
    if (isspace(c)) continue;
    break;
  }
  *out_line = LineNumber();
  *out_pos = ftell(RdFp) - 1;
  int i = 0;
  if (c == '(' || c == ')') { buf[i++] = (char)c; buf[i] = '\0'; return 1; }
  if (c == '<' || c == '>' || c == '=') {
    buf[i++] = (char)c;
    int c2 = fgetc(RdFp);
    if ((c == '<' && (c2 == '=' || c2 == '>')) || (c == '>' && c2 == '=')) {
      if (i < sz - 1) buf[i++] = (char)c2;
    } else if (c2 != EOF) {
      ungetc(c2, RdFp);
    }
    buf[i] = '\0';
    return 1;
  }
  if (c == '+' || c == '-' || c == '*' || c == '/') {
    buf[i++] = (char)c; buf[i] = '\0'; return 1;
  }
  if (isdigit(c) || c == '.') {
    if (i < sz - 1) buf[i++] = (char)c;
    for (;;) {
      c = fgetc(RdFp);
      if (c == EOF) break;
      if (isdigit(c) || c == '.') { if (i < sz - 1) buf[i++] = (char)c; continue; }
      if (c == 'e' || c == 'E') {
        if (i < sz - 1) buf[i++] = (char)c;
        int s = fgetc(RdFp);
        if (s == '+' || s == '-') { if (i < sz - 1) buf[i++] = (char)s; }
        else if (s != EOF) ungetc(s, RdFp);
        continue;
      }
      ungetc(c, RdFp);
      break;
    }
    buf[i] = '\0';
    return 1;
  }
  if (isalpha(c) || c == '_') {
    if (i < sz - 1) buf[i++] = (char)c;
    for (;;) {
      c = fgetc(RdFp);
      if (c == EOF) break;
      if (isalnum(c) || c == '_') { if (i < sz - 1) buf[i++] = (char)c; continue; }
      ungetc(c, RdFp);
      break;
    }
    buf[i] = '\0';
    return 1;
  }
  if (i < sz - 1) buf[i++] = (char)c;
  buf[i] = '\0';
  return 1;
}

static void tok_add(const char* text, int line, long pos) {
  if (ntoks == tokcap) {
    tokcap = tokcap ? tokcap * 2 : 256;
    toks = (Tok*)realloc(toks, tokcap * sizeof(Tok));
  }
  toks[ntoks].text = strdup(text);
  toks[ntoks].line = line;
  toks[ntoks].pos = pos;
  ntoks++;
}

static void read_all_tokens(void) {
  char buf[TF_TOKLEN];
  int line;
  long pos;
  while (read_token(buf, sizeof buf, &line, &pos)) {
    if (strcmp(buf, "[") == 0) {
      in_bracket = 1;
      tok_add(buf, line, pos);
      while (read_bracket_token(buf, sizeof buf, &line, &pos)) {
        tok_add(buf, line, pos);
        if (strcmp(buf, "]") == 0) { in_bracket = 0; break; }
      }
      continue;
    }
    tok_add(buf, line, pos);
  }
}

/* ======================================================================
 * パーサ用カーソル (nwcc のループは RdFp 位置で終了判定するため同期)
 * ==================================================================== */

static int ip = 0;

static void tf_sync(void) {
  if (ip >= ntoks) fseek(RdFp, 0, SEEK_END);
  else fseek(RdFp, toks[ip].pos, SEEK_SET);
}

int TfPeek(void) {
  if (ip >= ntoks) return -1;
  tok = toks[ip].text;
  tok_line = toks[ip].line;
  return 0;
}

int TfNext(void) {
  if (ip >= ntoks) return -1;
  tok = toks[ip].text;
  tok_line = toks[ip].line;
  ip++;
  tf_sync();
  return 0;
}

static int tf_match_word(const char* w) {
  if (TfPeek() != 0) return -1;
  if (strcmp(tok, w) != 0) return -1;
  TfNext();
  return 0;
}

static const char* tf_terminators[] = {
  ";", "else", "fi", "again", "until", "while", "repeat", "loop", "+loop", NULL
};

int TfNotTerminator(void) {
  if (TfPeek() != 0) return -1;
  for (int i = 0; tf_terminators[i]; i++) {
    if (strcmp(tok, tf_terminators[i]) == 0) return -1;
  }
  return 0;
}

/* ---------- キーワード / 演算子マッチャ ---------- */

int TfColon(void)     { return tf_match_word(":"); }
int TfSemi(void)      { return tf_match_word(";"); }
int TfVariable(void)  { return tf_match_word("variable"); }
int TfConstant(void)  { return tf_match_word("constant"); }
int TfLBracket(void)  { return tf_match_word("["); }
int TfRBracket(void)  { return tf_match_word("]"); }
int TfIf(void)        { return tf_match_word("if"); }
int TfElse(void)      { return tf_match_word("else"); }
int TfFi(void)        { return tf_match_word("fi"); }
int TfBegin(void)     { return tf_match_word("begin"); }
int TfAgain(void)     { return tf_match_word("again"); }
int TfUntil(void)     { return tf_match_word("until"); }
int TfWhile(void)     { return tf_match_word("while"); }
int TfRepeat(void)    { return tf_match_word("repeat"); }
int TfLoop(void)      { if (tf_match_word("loop") != 0) return -1; tf_loop_plus = 0; return 0; }
int TfPlusLoop(void)  { if (tf_match_word("+loop") != 0) return -1; tf_loop_plus = 1; return 0; }
int TfOr(void)        { if (tf_match_word("or") != 0) return -1; tf_op_kind = OP_OR; return 0; }
int TfAnd(void)       { if (tf_match_word("and") != 0) return -1; tf_op_kind = OP_AND; return 0; }
int TfLParen(void)    { return tf_match_word("("); }
int TfRParen(void)    { return tf_match_word(")"); }
int TfDo(void)        { if (tf_match_word("do") != 0) return -1; tf_qdo = 0; return 0; }
int TfQDo(void)       { if (tf_match_word("?do") != 0) return -1; tf_qdo = 1; return 0; }

int TfCmpOp(void) {
  if (TfPeek() != 0) return -1;
  if (strcmp(tok, "<>") == 0)      tf_op_kind = OP_NE;
  else if (strcmp(tok, "<=") == 0) tf_op_kind = OP_LE;
  else if (strcmp(tok, ">=") == 0) tf_op_kind = OP_GE;
  else if (strcmp(tok, "<") == 0)  tf_op_kind = OP_LT;
  else if (strcmp(tok, ">") == 0)  tf_op_kind = OP_GT;
  else if (strcmp(tok, "=") == 0)  tf_op_kind = OP_EQ;
  else return -1;
  TfNext();
  return 0;
}

int TfAddOp(void) {
  if (TfPeek() != 0) return -1;
  if (strcmp(tok, "+") == 0)      tf_op_kind = OP_ADD;
  else if (strcmp(tok, "-") == 0) tf_op_kind = OP_SUB;
  else return -1;
  TfNext();
  return 0;
}

int TfMulOp(void) {
  if (TfPeek() != 0) return -1;
  if (strcmp(tok, "*") == 0)      tf_op_kind = OP_MUL;
  else if (strcmp(tok, "/") == 0) tf_op_kind = OP_DIV;
  else return -1;
  TfNext();
  return 0;
}

int TfUnaryOp(void) {
  if (TfPeek() != 0) return -1;
  if (strcmp(tok, "+") == 0)       tf_op_kind = OP_ADD;
  else if (strcmp(tok, "-") == 0)  tf_op_kind = OP_SUB;
  else if (strcmp(tok, "not") == 0) tf_op_kind = OP_NOT;
  else return -1;
  TfNext();
  return 0;
}

int TfNumber(void) {
  if (TfPeek() != 0) return -1;
  if (!is_number(tok)) return -1;
  strncpy(tf_atom, tok, TF_TOKLEN - 1);
  tf_atom[TF_TOKLEN - 1] = '\0';
  TfNext();
  return 0;
}

int TfIdent(void) {
  if (TfPeek() != 0) return -1;
  if (!is_ident(tok)) return -1;
  strncpy(tf_atom, tok, TF_TOKLEN - 1);
  tf_atom[TF_TOKLEN - 1] = '\0';
  TfNext();
  return 0;
}

/* ワード名を読む */
void ReadWordName(void) {
  if (TfNext() != 0) tf_error("word name expected");
  if (!is_ident(tok)) tf_error("word name expected");
  strncpy(tf_name, tok, sizeof(tf_name) - 1);
  tf_name[sizeof(tf_name) - 1] = '\0';
}

/* ---------- ユニットのディスパッチ ---------- */

void TfUnit(void) {
  if (strcmp(tok, ":") == 0) { word_definition(); return; }
  if (strcmp(tok, "variable") == 0) { declaration(); return; }
  if (strcmp(tok, "constant") == 0) { declaration(); return; }
  if (token() != 0) TfNext();
}

/* ======================================================================
 * 入力の実行
 * ==================================================================== */

static char* tf_slurp(FILE* fp, size_t* out_len) {
  size_t cap = 4096, len = 0;
  char* buf = (char*)malloc(cap);
  for (;;) {
    if (len + 1 >= cap) { cap *= 2; buf = (char*)realloc(buf, cap); }
    size_t n = fread(buf + len, 1, cap - len - 1, fp);
    if (n == 0) break;
    len += n;
  }
  buf[len] = '\0';
  *out_len = len;
  return buf;
}

static void tf_run_buffer(char* buf, size_t len) {
  FILE* f = fmemopen(buf, len, "r");
  if (!f) return;
  RdFp = f;
  ntoks = 0;
  in_bracket = 0;
  read_all_tokens();

  tf_list_depth = 0;
  tf_open_depth = 0;
  tf_cur = tf_new_list();
  tf_loop_depth = 0;
  tf_call_depth = 0;
  tf_exit_flag = 0;
  tf_leave_flag = 0;
  ip = 0;
  tf_sync();

  tf_line = 1;
  if (setjmp(tf_jmp) != 0) {
    tf_recover();
    fclose(f);
    RdFp = NULL;
    return;
  }
  program();
  tf_exec_root(tf_cur);
  fclose(f);
  RdFp = NULL;   /* nwcclex 側の fclose(RdFp) を回避 */
}

/* REPL の継続判定: 定義 (: ... ;) が完成するまで入力を継続する */
static int tf_input_complete(const char* s, size_t len) {
  int depth = 0;
  for (size_t i = 0; i < len; i++) {
    char c = s[i];
    if (c == '(') {
      while (i < len && s[i] != ')') i++;
      continue;
    }
    if (c == '"') {
      i++;
      while (i < len && s[i] != '"') { if (s[i] == '\\') i++; i++; }
      continue;
    }
    if (c == ':') depth++;
    else if (c == ';') { if (depth > 0) depth--; }
  }
  return depth <= 0;
}

/* ======================================================================
 * エントリ
 * ==================================================================== */

static int tf_repl_mode = 0;

void TfMain(void) {
  tf_init();
  tf_repl_mode = (RdFp == stdin);

  if (!tf_repl_mode) {
    tf_term_raw();
    size_t len = 0;
    char* buf = tf_slurp(RdFp, &len);
    fclose(RdFp);
    RdFp = NULL;
    if (buf && len > 0) tf_run_buffer(buf, len);
    free(buf);
    return;
  }

  printf("tiny-forth  (REPL: 終わるには EOF / Ctrl-D)\n");
  char* buf = NULL;
  size_t len = 0, cap = 0;
  for (;;) {
    printf("ok ");
    fflush(stdout);
    char* line = NULL;
    size_t lcap = 0;
    ssize_t n = getline(&line, &lcap, stdin);
    if (n < 0) { free(line); break; }
    if (len + (size_t)n + 1 > cap) {
      cap = (len + (size_t)n + 1) * 2;
      buf = (char*)realloc(buf, cap);
    }
    memcpy(buf + len, line, (size_t)n);
    len += (size_t)n;
    buf[len] = '\0';
    free(line);
    if (tf_input_complete(buf, len)) {
      tf_run_buffer(buf, len);
      len = 0;
      buf[0] = '\0';
    }
  }
  if (len > 0) tf_run_buffer(buf, len);
  free(buf);
  printf("\n");
}

#endif /* TF_RUNTIME_C */
