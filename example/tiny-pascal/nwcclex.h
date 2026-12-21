/*
 * nwc lexical code operation
 *
 *			(c) H.Niwa 1993
 */

#ifndef __NWCCLEX_H
#define __NWCCLEX_H

#include <stdio.h>

#ifndef MAXPATHLEN
#define MAXPATHLEN  (4096)
#endif

extern int  NwccCommitCount;
extern int  NwccTrace;
extern int  NwccArgc;
extern char** NwccArgv;
extern int  NwccIsRepl;

extern void NwccCommit(void);
extern void NwccResetErrors(void);
extern void NwccNoteError(const char* msg);
extern void NwccOverrideError(const char* msg);
extern const char* NwccGetErrorMsg(void);
extern void NwccResetLexerConfig(void);
extern void NwccAddLineComment(const char* s);
extern void NwccAddBlockComment(const char* start, const char* end);
extern void NwccAddKeyword(const char* s);
extern int  NwccIsKeyword(const char* s);
extern void NwccSetSpaceChars(const char* s);
extern int  NwccIsSpaceChar(int c);
extern void NwccDepthEnter(void);
extern void NwccDepthLeave(void);
extern void NwccTraceEnter(const char* name);
extern void NwccTraceLeave(const char* name);
extern char NwccInputFileName[];

typedef struct NwccCtx { void* user; } NwccCtx;
extern NwccCtx* NwccGetCtx(void);
extern void NwccSetCtx(NwccCtx* ctx);
extern NwccCtx* NwccNewCtx(void* user);

typedef struct NwccSlice { char* ptr; int len; } NwccSlice;
extern NwccSlice NwccSliceFromToken(void);
extern void NwccSliceFree(NwccSlice* s);

extern char OutputFileName[];

extern int HEXNUM(void);
extern int BINNUM(void);

#define	TOKEN_LEN	4096

extern const char* MESG;

extern long FilePointSave();
extern void FilePointResume(long tellpt);
extern int  NotSkipSpCOMP(const char* Pt);
extern int  COMP(const char* Pt);
extern int  LineNumber();
extern void ErrorStop(const char* fmt, ...);
extern void ErrorStopMsg(const char* msg);
extern void UNTIL(const char* s);
extern void SKIP(const char* s);
extern int  NotSkipSpNOT(const char* s);
extern int  NOT(const char* s);
extern int  C();
extern int  Eof();
extern int  NotEof();
extern int  N();
extern int  J();
extern int  A();
extern int  AN();
extern int  SPACE();
extern int  JA();
extern int  ANY();
extern int  WRD();
extern int  NUM();
extern int  ID();
extern int  CSTRINGS();
extern int  STRINGS();
extern int  CR();

void SetToken(int c);
void SkipSpace();

extern int NwccDepth;

#ifdef __cplusplus
struct NwccDepthGuard {
	NwccDepthGuard() {
		if (++NwccDepth > 32768) ErrorStop("too deep nesting ");
	}
	~NwccDepthGuard() { --NwccDepth; }
};

struct NwccRuleTrace {
	const char* name;
	NwccRuleTrace(const char* n) : name(n) {
		if (NwccTrace) fprintf(stderr, "> %s\n", name);
	}
	~NwccRuleTrace() {
		if (NwccTrace) fprintf(stderr, "< %s\n", name);
	}
};
#endif

#endif  /* __NWCCLEX_H */
