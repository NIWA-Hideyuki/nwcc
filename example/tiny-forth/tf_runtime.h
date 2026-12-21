#ifndef TF_RUNTIME_H
#define TF_RUNTIME_H

/* nwcc ランタイム (RdFp など) の宣言 */
#include "nwcc.h"
#include "nwcclex.h"

#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <math.h>
#include <setjmp.h>
#include <stdarg.h>
#include <ctype.h>

/* nwcc が生成する EBNF 規則 (tiny-forth.c) */
int program(void);
int word_definition(void);
int declaration(void);
int token(void);

/* ------------------------------------------------------------------
 * tf_runtime.c が提供し、生成パーサから呼ばれる関数
 * ------------------------------------------------------------------ */
int  TfPeek(void);
int  TfNext(void);
int  TfNotTerminator(void);
int  TfColon(void);
int  TfSemi(void);
int  TfVariable(void);
int  TfConstant(void);
int  TfLBracket(void);
int  TfRBracket(void);
int  TfIf(void);
int  TfElse(void);
int  TfFi(void);
int  TfBegin(void);
int  TfAgain(void);
int  TfUntil(void);
int  TfWhile(void);
int  TfRepeat(void);
int  TfLoop(void);
int  TfPlusLoop(void);
int  TfOr(void);
int  TfAnd(void);
int  TfLParen(void);
int  TfRParen(void);
int  TfDo(void);
int  TfQDo(void);
int  TfCmpOp(void);
int  TfAddOp(void);
int  TfMulOp(void);
int  TfUnaryOp(void);
int  TfNumber(void);
int  TfIdent(void);

void ReadWordName(void);
void TfUnit(void);
void TfMain(void);

void TfExprNum(void);
void TfExprVar(void);
void TfLeftSet(void);
void TfLeftRestore(void);
void TfOpSet(void);
void TfCombine(void);
void TfExprUnarySet(void);
void TfExprUnaryApply(void);
void TfExprEnd(void);
void TfWordNode(void);
void TfVarNode(void);
void TfConstNode(void);
void TfIfBegin(void);
void TfIfElse(void);
void TfIfEnd(void);
void TfBeginBegin(void);
void TfBeginWhile(void);
void TfBeginEnd(int mode);
void TfDoBegin(void);
void TfDoEnd(void);
void TfBeginWord(void);
void TfEndWord(void);

#endif  /* TF_RUNTIME_H */
