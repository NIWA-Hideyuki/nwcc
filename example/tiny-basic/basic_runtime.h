#ifndef BK_RUNTIME_H
#define BK_RUNTIME_H

/* nwcc ランタイムの宣言 */
#include "nwcc.h"
#include "nwcclex.h"

#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <math.h>
#include <setjmp.h>
#include <stdarg.h>
#include <ctype.h>

/* nwcc が生成する EBNF 規則 (tiny-basic.c) */
int program(void);

/* ------------------------------------------------------------------
 * 生成パーサから呼ばれるトークン・マッチャ (0=成功, 非0=失敗)
 * ---------------------------------------------------------------- */
int BkRem(void);
int BkEnd(void);
int BkIf(void);
int BkThen(void);
int BkElse(void);
int BkEndIf(void);
int BkWhile(void);
int BkWend(void);
int BkFor(void);
int BkTo(void);
int BkStep(void);
int BkNext(void);
int BkPrint(void);
int BkInput(void);
int BkDim(void);
int BkLet(void);
int BkRnd(void);          /* 組み込み乱数 (0引数) */
int BkInkey(void);        /* 組み込みキー入力 (0引数/空括弧) */
int BkClr(void);          /* 画面クリア文 */
int BkSleep(void);        /* sleep 文 */
int BkComma(void);        /* 括弧内のカンマ (添字/次元) */
int BkPrintComma(void);   /* PRINT 区切りのカンマ */
int BkSemi(void);
int BkAssign(void);
int BkOpenParen(void);
int BkCloseParen(void);
int BkCmpOp(void);
int BkAddOp(void);
int BkMulOp(void);
int BkUnaryOp(void);
int BkUnaryStart(void);
int BkNumber(void);
int BkString(void);
int BkIdent(void);
int BkStrIdent(void);
int BkIdentAny(void);
int BkAssignTarget(void);     /* 識別子 (数値/文字列どちらも可) */

/* ------------------------------------------------------------------
 * AST 構築アクション / エントリ
 * ---------------------------------------------------------------- */
void BkMain(void);

void BkNoop(void);
void BkClrStmt(void);
void BkSleepEnd(void);
void BkIfBegin(void);
void BkIfCond(void);
void BkIfThen(void);
void BkIfElse(void);
void BkIfEnd(void);
void BkWhileBegin(void);
void BkWhileCond(void);
void BkWhileEnd(void);
void BkForBegin(void);
void BkForVar(void);
void BkForStart(void);
void BkForLimit(void);
void BkForStep(void);
void BkForEnd(void);
void BkDimName(void);
void BkDimOpen(void);
void BkDimClose(void);
void BkPrintBegin(void);
void BkPrintStart(void);
void BkPrintItem(void);
void BkPrintSep(int comma);
void BkPrintEnd(void);
void BkInputEnd(void);
void BkTargetName(void);
void BkTargetArrayBegin(void);
void BkTargetArrayEnd(void);
void BkAssignEnd(void);

/* 数式ビルダ */
void BkExprNum(void);
void BkExprStr(void);
void BkExprRnd(void);
void BkExprInkey(void);
void BkExprVar(void);
void BkExprName(void);
void BkExprArrayBegin(void);
void BkExprIndex(void);
void BkExprArrayEnd(void);
void BkExprFinishName(void);
void BkLeftSet(void);
void BkLeftRestore(void);
void BkOpSet(void);
void BkCombine(void);
void BkUnarySet(void);
void BkUnaryApply(void);

#endif  /* BK_RUNTIME_H */
