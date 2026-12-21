#include <stdio.h>
#include <ctype.h>
#include <string.h>
#include <stdlib.h>
#include "nwcc.h"
#include "nwcclex.h"
extern int ANY();
extern int WRD();
extern int NUM();
extern int ID();

/* NWCC_NO_ACTION_COMMIT */

#include	<stdio.h>
#include	<string.h>
#include	<stdarg.h>


char	TOKEN[TOKEN_LEN];
int	tokenPt = 0;
int	Char;

int	ErrorFlg = 0;
FILE	*RdFp,*pr;
const   char	*MESG = NULL;

int	EndFlg = 0;
int	NwccDepth = 0;

char	OutputFileName[MAXPATHLEN+1];

extern	const char* InputSuffix;
extern  const char* OutputSuffix;

/* ---- backtracking / lookahead / diagnostics support ---- */
int	NwccCommitCount = 0;
int	NwccTrace = 0;
int	NwccArgc = 0;
char**	NwccArgv = NULL;
int	NwccIsRepl = 0;
long	NwccBestPos = -1;
char	NwccBestMsg[8192] = {0};
char	NwccInputFileName[MAXPATHLEN+1] = {0};

void NwccCommit(void)
{
	NwccCommitCount++;
}

void NwccResetErrors(void)
{
	NwccBestPos = -1;
	NwccBestMsg[0] = '\0';
	NwccCommitCount = 0;
	ErrorFlg = 0;
	MESG = NULL;
}

void NwccNoteError(const char* msg)
{
	long pos;

	if (msg == NULL || msg[0] == '\0') {
		return;
	}
	pos = (RdFp != NULL) ? FilePointSave() : 0;
	if (pos > NwccBestPos) {
		NwccBestPos = pos;
		snprintf(NwccBestMsg, sizeof(NwccBestMsg), "%s", msg);
	}
}

void NwccOverrideError(const char* msg)
{
	long pos;

	if (msg == NULL || msg[0] == '\0') {
		return;
	}
	pos = (RdFp != NULL) ? FilePointSave() : 0;
	if (pos >= NwccBestPos) {
		NwccBestPos = pos;
		snprintf(NwccBestMsg, sizeof(NwccBestMsg), "%s", msg);
	}
}

const char* NwccGetErrorMsg(void)
{
	if (NwccBestMsg[0] != '\0') {
		return NwccBestMsg;
	}
	if (MESG != NULL && MESG[0] != '\0') {
		return MESG;
	}
	return "Syntax Error ";
}

#define NWCC_MAX_LINE_COMMENTS 8
#define NWCC_LINE_COMMENT_LEN 16
char NwccLineCommentBuf[NWCC_MAX_LINE_COMMENTS][NWCC_LINE_COMMENT_LEN];
int NwccNLineComments = 0;

void NwccAddLineComment(const char* s)
{
	size_t n;

	if (s == NULL || s[0] == '\0') {
		return;
	}
	if (NwccNLineComments >= NWCC_MAX_LINE_COMMENTS) {
		return;
	}
	n = strlen(s);
	if (n >= NWCC_LINE_COMMENT_LEN) {
		n = NWCC_LINE_COMMENT_LEN - 1;
	}
	memcpy(NwccLineCommentBuf[NwccNLineComments], s, n);
	NwccLineCommentBuf[NwccNLineComments][n] = '\0';
	NwccNLineComments++;
}

#define NWCC_MAX_BLOCK_COMMENTS 4
char NwccBlockCommentStart[NWCC_MAX_BLOCK_COMMENTS][NWCC_LINE_COMMENT_LEN];
char NwccBlockCommentEnd[NWCC_MAX_BLOCK_COMMENTS][NWCC_LINE_COMMENT_LEN];
int NwccNBlockComments = 0;

void NwccAddBlockComment(const char* start, const char* end)
{
	size_t n;

	if (start == NULL || end == NULL || start[0] == '\0' || end[0] == '\0') return;
	if (NwccNBlockComments >= NWCC_MAX_BLOCK_COMMENTS) return;
	n = strlen(start);
	if (n >= NWCC_LINE_COMMENT_LEN) n = NWCC_LINE_COMMENT_LEN - 1;
	memcpy(NwccBlockCommentStart[NwccNBlockComments], start, n);
	NwccBlockCommentStart[NwccNBlockComments][n] = '\0';
	n = strlen(end);
	if (n >= NWCC_LINE_COMMENT_LEN) n = NWCC_LINE_COMMENT_LEN - 1;
	memcpy(NwccBlockCommentEnd[NwccNBlockComments], end, n);
	NwccBlockCommentEnd[NwccNBlockComments][n] = '\0';
	NwccNBlockComments++;
}

#define NWCC_MAX_KEYWORDS 128
char NwccKeywordBuf[NWCC_MAX_KEYWORDS][32];
int NwccNKeywords = 0;

void NwccAddKeyword(const char* s)
{
	size_t n;

	if (s == NULL || s[0] == '\0') return;
	if (NwccNKeywords >= NWCC_MAX_KEYWORDS) return;
	n = strlen(s);
	if (n >= 32) n = 31;
	memcpy(NwccKeywordBuf[NwccNKeywords], s, n);
	NwccKeywordBuf[NwccNKeywords][n] = '\0';
	NwccNKeywords++;
}

int NwccIsKeyword(const char* s)
{
	int i;

	if (s == NULL) return 0;
	for (i = 0; i < NwccNKeywords; i++) {
		if (strcmp(s, NwccKeywordBuf[i]) == 0) return 1;
	}
	return 0;
}

unsigned char NwccSpaceTable[256];
int NwccSpaceConfigured = 0;

void NwccSetSpaceChars(const char* s)
{
	int i;

	for (i = 0; i < 256; i++) NwccSpaceTable[i] = 0;
	if (s != NULL) {
		for (; *s; s++) NwccSpaceTable[(unsigned char)*s] = 1;
	}
	NwccSpaceConfigured = 1;
}

int NwccIsSpaceChar(int c)
{
	if (c < 0 || c > 255) return 0;
	if (!NwccSpaceConfigured) return isspace((unsigned char)c) ? 1 : 0;
	return NwccSpaceTable[(unsigned char)c] ? 1 : 0;
}

void NwccResetLexerConfig(void)
{
	NwccNLineComments = 0;
	NwccNBlockComments = 0;
	NwccNKeywords = 0;
	NwccSpaceConfigured = 0;
}


/* ---- depth / trace / context / token value helpers ---- */
void NwccDepthEnter(void)
{
	if (++NwccDepth > 32768) ErrorStop("too deep nesting ");
}

void NwccDepthLeave(void)
{
	if (NwccDepth > 0) NwccDepth--;
}

void NwccTraceEnter(const char* name)
{
	if (NwccTrace) fprintf(stderr, "> %s\n", name);
}

void NwccTraceLeave(const char* name)
{
	if (NwccTrace) fprintf(stderr, "< %s\n", name);
}

static NwccCtx NwccDefaultCtx = {0};
static NwccCtx* NwccActiveCtx = NULL;

NwccCtx* NwccGetCtx(void)
{
	if (NwccActiveCtx == NULL) return &NwccDefaultCtx;
	return NwccActiveCtx;
}

void NwccSetCtx(NwccCtx* ctx)
{
	NwccActiveCtx = ctx;
}

NwccCtx* NwccNewCtx(void* user)
{
	NwccCtx* ctx = (NwccCtx*)malloc(sizeof(NwccCtx));
	if (ctx != NULL) ctx->user = user;
	return ctx;
}

NwccSlice NwccSliceFromToken(void)
{
	NwccSlice sl;
	size_t len = strlen(TOKEN);
	sl.len = (int)len;
	sl.ptr = (char*)malloc(len + 1);
	if (sl.ptr != NULL) {
		memcpy(sl.ptr, TOKEN, len + 1);
	} else {
		sl.len = 0;
	}
	return sl;
}

void NwccSliceFree(NwccSlice* s)
{
	if (s != NULL) {
		free(s->ptr);
		s->ptr = NULL;
		s->len = 0;
	}
}

long FilePointSave()
{
	return ftell(RdFp);
}

void FilePointResume(long tellpt)
{
	fseek(RdFp, tellpt, 0);
}


void SkipComment(void)
{
	for (;;) {
		int ci;
		int matchedComment = 0;

		for (ci = 0; ci < NwccNLineComments; ci++) {
			const char* m = NwccLineCommentBuf[ci];
			int n, k, ok;
			char got[NWCC_LINE_COMMENT_LEN];

			if ((char)Char != m[0]) continue;
			n = (int)strlen(m);
			if (n <= 1) { matchedComment = 1; break; }
			ok = 0;
			for (k = 1; k < n; k++) {
				int c2 = fgetc(RdFp);
				if (c2 == EOF || (char)c2 != m[k]) break;
				got[k - 1] = (char)c2;
			}
			if (k == n) ok = 1;
			if (ok) { matchedComment = 1; break; }
			for (k = k - 2; k >= 0; k--) ungetc((unsigned char)got[k], RdFp);
		}
		if (matchedComment) {
			int c;
			for (;;) {
				c = fgetc(RdFp);
				if (c == '\n' || c == EOF) break;
			}
			if (c == EOF) { Char = EOF; return; }
			Char = fgetc(RdFp);
			if (Char == EOF) return;
			continue;
		}

		for (ci = 0; ci < NwccNBlockComments; ci++) {
			const char* st = NwccBlockCommentStart[ci];
			const char* en = NwccBlockCommentEnd[ci];
			int n, k, ok, elen, mi;
			char got[NWCC_LINE_COMMENT_LEN];

			if ((char)Char != st[0]) continue;
			n = (int)strlen(st);
			if (n <= 1) {
				ok = 1;
			} else {
				ok = 0;
				for (k = 1; k < n; k++) {
					int c2 = fgetc(RdFp);
					if (c2 == EOF || (char)c2 != st[k]) break;
					got[k - 1] = (char)c2;
				}
				if (k == n) ok = 1;
				if (!ok) {
					for (k = k - 2; k >= 0; k--)
						ungetc((unsigned char)got[k], RdFp);
				}
			}
			if (ok) {
				elen = (int)strlen(en);
				mi = 0;
				for (;;) {
					int c = fgetc(RdFp);
					if (c == EOF) ErrorStop("unterminated comment ");
					if ((char)c == en[mi]) {
						mi++;
						if (mi == elen) break;
					} else if ((char)c == en[0]) {
						mi = 1;
					} else {
						mi = 0;
					}
				}
				Char = fgetc(RdFp);
				if (Char == EOF) return;
				matchedComment = 1;
				break;
			}
		}
		if (matchedComment) continue;

		if (Char != '/') return;
		{
			int c = fgetc(RdFp);
			if (c == '/') {
				for (;;) {
					c = fgetc(RdFp);
					if (c == '\n' || c == EOF) break;
				}
				if (c == EOF) { Char = EOF; return; }
				Char = fgetc(RdFp);
				if (Char == EOF) return;
				continue;
			} else if (c == '*') {
				int depth = 1;
				int prev = 0;
				while (depth > 0) {
					c = fgetc(RdFp);
					if (c == EOF) ErrorStop("unterminated comment ");
					if (prev == '/' && c == '*') {
						depth++;
						prev = 0;
					} else if (prev == '*' && c == '/') {
						depth--;
						prev = 0;
					} else {
						prev = c;
					}
				}
				Char = fgetc(RdFp);
				if (Char == EOF) return;
				continue;
			} else {
				if (c != EOF) ungetc(c, RdFp);
				return;
			}
		}
	}
}

int GetChar()
{
	Char = fgetc(RdFp);

	SkipComment();
	return Char;
}

void UnGetChar(int c)
{
	ungetc(c, RdFp);
}

void PutChar(int Char)
{
	if(fputc(Char,pr) == EOF){
		ErrorStop("can't write file ");
	}
}

void SkipSpace()
{
	int c;

	do{
		c = GetChar();
	}while(NwccIsSpaceChar(c));
	UnGetChar(c);

}

int CHECK(const char* Pt)
{
	long	TelSav;
	int	r;

	TelSav = FilePointSave();
	r = COMP(Pt);
	FilePointResume(TelSav);
	return r;	
}


int NotSkipSpCOMP(const char* Pt)
{
	long	TelSav;
	int	c;

	if (Pt == NULL || *Pt == '\0') {
		return -1;
	}

	TelSav = FilePointSave();
	while (*Pt) {
		c = fgetc(RdFp);
		if (c == EOF || (char)c != *Pt) {
			FilePointResume(TelSav);
			return -1;
		}
		Pt++;
	}
	return 0;
}

int COMP(const char* Pt)
{
	long	TelSav;
	int	r, c;
	size_t	len;
	unsigned char last;

	if (Pt == NULL || *Pt == '\0') {
		return -1;
	}

	TelSav = FilePointSave();

	SkipSpace();

	r = NotSkipSpCOMP(Pt);

	if (r != 0) {
		FilePointResume(TelSav);
		return r;
	}

	len = strlen(Pt);
	last = (unsigned char)Pt[len - 1];
	if (isalnum(last) || last == '_') {
		c = fgetc(RdFp);
		if (c != EOF) {
			if (isalnum((unsigned char)c) || c == '_') {
				FilePointResume(TelSav);
				return -1;
			}
			ungetc(c, RdFp);
		}
	}

	return 0;
}

int 	LineNumber()
{
	int	LineNo = 1;
	long	TelSav;
	int	c;

	TelSav = FilePointSave();
	rewind(RdFp);
	while(TelSav != FilePointSave()){
		c = fgetc(RdFp);
		if(c == '\n') {
			LineNo++;
		}
		if (c == EOF) break;
	}
	FilePointResume(TelSav);
	return LineNo;
}

static void ErrorStopExit(const char* msg)
{
	int	LineNo = 1;
	int	ColNo = 1;
	long	pos;
	char	linebuf[256];
	int	nread, i;

	if (msg == NULL || msg[0] == '\0') {
		msg = "Syntax Error ";
	}

	pos = (RdFp != NULL) ? ftell(RdFp) : -1;
	if (pos >= 0) {
		long line_start = 0;
		int c;
		rewind(RdFp);
		while (ftell(RdFp) < pos) {
			c = fgetc(RdFp);
			if (c == EOF) break;
			if (c == '\n') {
				LineNo++;
				ColNo = 1;
				line_start = ftell(RdFp);
			} else {
				ColNo++;
			}
		}
		fseek(RdFp, line_start, SEEK_SET);
		nread = 0;
		while (nread < (int)sizeof(linebuf) - 1) {
			c = fgetc(RdFp);
			if (c == EOF || c == '\n') break;
			if (c == '\t') c = ' ';
			linebuf[nread++] = (char)c;
		}
		linebuf[nread] = '\0';
		fseek(RdFp, pos, SEEK_SET);
		fprintf(stderr, "# %d:%d : error... %s\n", LineNo, ColNo, msg);
		if (nread > 0) {
			int caret = ColNo - 1;
			if (caret > nread) caret = nread;
			fprintf(stderr, "    %s\n    ", linebuf);
			for (i = 0; i < caret; i++) fputc(' ', stderr);
			fprintf(stderr, "^\n");
		}
	} else {
		fprintf(stderr, "# %d : error... %s\n", LineNo, msg);
	}

	if (pr != NULL && pr != stdout) {
		fclose(pr);
	}
	pr = NULL;
	if (OutputFileName[0] != '\0') {
		remove(OutputFileName);
	}
	ErrorFlg = -1;
	exit(1);
}

void ErrorStop(const char* fmt, ...)
{
	va_list	argptr;
	char msg[1024];

	if (fmt == NULL) {
		fmt = "Syntax Error ";
	}

	va_start(argptr, fmt);
	vsnprintf(msg, sizeof(msg), fmt, argptr);
	va_end(argptr);

	ErrorStopExit(msg);
}

void ErrorStopMsg(const char* msg)
{
	ErrorStopExit(msg);
}

void	UNTIL(const char* s)
{
	const	char	*Pt;
	int	c;
	int	matchFlg = 0;
	long	tellsave;

	if (s == NULL || *s == '\0') {
		return;
	}

	while (matchFlg == 0) {
		c = fgetc(RdFp);
		if (c == EOF) {
			ErrorStop("end of file while looking for \"%s\"", s);
		}
		if ((char)c != *s) {
			PutChar(c);
			continue;
		}

		Pt = s + 1;
		tellsave = FilePointSave() - 1;
		matchFlg = 1;
		while (*Pt) {
			c = fgetc(RdFp);
			if (c == EOF) {
				ErrorStop("end of file while looking for \"%s\"", s);
			}
			if ((char)c != *Pt) {
				FilePointResume(tellsave);
				c = fgetc(RdFp);
				PutChar(c);
				matchFlg = 0;
				break;
			}
			Pt++;
		}
	}
}

void	SKIP(const char* s)
{
	const	char	*Pt;
	int	c;

	if (s == NULL || *s == '\0') {
		return;
	}

	for (;;) {
		do {
			c = fgetc(RdFp);
			if (c == EOF) {
				ErrorStop("end of file while looking for \"%s\"", s);
			}
		} while ((char)c != *s);

		Pt = s + 1;
		while (*Pt) {
			c = fgetc(RdFp);
			if (c == EOF) {
				ErrorStop("end of file while looking for \"%s\"", s);
			}
			if ((char)c != *Pt) {
				break;
			}
			Pt++;
		}
		if (*Pt == '\0') {
			return;
		}
	}
}


int	NotSkipSpNOT(const char* s)
{
	long	TelSav;
	int	rc;

	TelSav = FilePointSave();
	rc = !NotSkipSpCOMP(s);
	FilePointResume(TelSav);
	return rc;
}

int	NOT(const char* s)
{
	long	TelSav;
	int	rc;

	TelSav = FilePointSave();
	rc = !COMP(s);
	FilePointResume(TelSav);
	return rc;
}

int C()
{
	Char = fgetc(RdFp);

	return 0;
}


int	Eof()
{
	long TelSav = FilePointSave();
	int saveChar = Char;
	int c;

	do {
		c = GetChar();
	} while (c != EOF && NwccIsSpaceChar(c));

	Char = saveChar;
	FilePointResume(TelSav);

	return (c == EOF) ? 0 : -1;
}

int	NotEof()
{
	long TelSav = FilePointSave();
	int saveChar = Char;
	int c;

	do {
		c = GetChar();
	} while (c != EOF && NwccIsSpaceChar(c));

	Char = saveChar;
	FilePointResume(TelSav);

	return (c == EOF) ? -1 : 0;
}


int N()
{
	C();

	if (!isdigit(Char)) {
		UnGetChar(Char);
		return -1;
	}

	return 0;
}

int A()
{
	C();

	if (!isalpha(Char) && (Char != '_') ) {
		UnGetChar(Char);
		return -1;
	}

	return 0;
}

int AN()
{
	C();

	if (!isalnum(Char) && (Char != '_')) {
		UnGetChar(Char);
		return -1;
	}

	return 0;
}

int SPACE()
{
	C();

	if (!NwccIsSpaceChar(Char)) {
		UnGetChar(Char);
		return -1;
	}

	return 0;
}

void SetToken(int c)
{
	if (c < 0) {
		c = 0;
	}
	if (c & 0xff00) {
		if (tokenPt > TOKEN_LEN - 2) {
			ErrorStop("Too long token ");
		}
		TOKEN[tokenPt] = (char)((c >> 8) & 0xff);
		tokenPt++;
		TOKEN[tokenPt] = (char)(c & 0xff);
		tokenPt++;
	} else {
		if (tokenPt >= TOKEN_LEN) {
			ErrorStop("Too long token ");
		}
		TOKEN[tokenPt] = (char)c;
		tokenPt++;
	}
}



int FNUM()
{
	long	tellsave;
	int	saw_dot = 0;
	int	had_digit = 0;

	tellsave = FilePointSave();
	SkipSpace();
	tokenPt = 0;

	C();
	if (Char == '.') {
		saw_dot = 1;
		SetToken(Char);
		C();
	} else if (!isdigit(Char)) {
		FilePointResume(tellsave);
		tokenPt = 0;
		TOKEN[0] = '\0';
		return -1;
	}

	while (isdigit(Char)) {
		had_digit = 1;
		SetToken(Char);
		C();
	}

	if (!saw_dot && Char == '.') {
		saw_dot = 1;
		SetToken(Char);
		C();
		while (isdigit(Char)) {
			had_digit = 1;
			SetToken(Char);
			C();
		}
	}

	if (!had_digit) {
		FilePointResume(tellsave);
		tokenPt = 0;
		TOKEN[0] = '\0';
		return -1;
	}

	if (Char == 'e' || Char == 'E') {
		SetToken(Char);
		C();
		if (Char == '+' || Char == '-') {
			SetToken(Char);
			C();
		}
		if (!isdigit(Char)) {
			FilePointResume(tellsave);
			tokenPt = 0;
			TOKEN[0] = '\0';
			return -1;
		}
		while (isdigit(Char)) {
			SetToken(Char);
			C();
		}
	}

	if (Char == '.') {
		FilePointResume(tellsave);
		tokenPt = 0;
		TOKEN[0] = '\0';
		return -1;
	}

	if (Char != EOF) {
		UnGetChar(Char);
	}
	SetToken('\0');
	return 0;
}

int STRINGS()
{
	char	qt;
	int	c;

	SkipSpace();
	tokenPt = 0;

	C();
	if ((Char != '"') && (Char != '\'')) {
		UnGetChar(Char);
		return -1;
	}
	qt = Char;

	for (;;) {
		c = fgetc(RdFp);
		if (c == EOF) {
			ErrorStop("unterminated string ");
		}
		if (c == qt) {
			Char = c;
			SetToken(0);
			return 0;
		}
		SetToken(c);
	}
}


int HEXNUM(void)
{
	long tellsave;
	int c;
	int ndig = 0;

	tellsave = FilePointSave();
	SkipSpace();
	tokenPt = 0;
	c = fgetc(RdFp);
	if (c != '0') { FilePointResume(tellsave); tokenPt = 0; TOKEN[0] = '\0'; return -1; }
	SetToken(c);
	c = fgetc(RdFp);
	if (c != 'x' && c != 'X') { FilePointResume(tellsave); tokenPt = 0; TOKEN[0] = '\0'; return -1; }
	SetToken(c);
	for (;;) {
		c = fgetc(RdFp);
		if ((c >= '0' && c <= '9') || (c >= 'a' && c <= 'f') || (c >= 'A' && c <= 'F')) {
			SetToken(c);
			ndig++;
		} else if (c == '_' && ndig > 0) {
			SetToken(c);
		} else {
			break;
		}
	}
	if (ndig == 0) { FilePointResume(tellsave); tokenPt = 0; TOKEN[0] = '\0'; return -1; }
	if (c != EOF) ungetc(c, RdFp);
	SetToken('\0');
	return 0;
}

int BINNUM(void)
{
	long tellsave;
	int c;
	int ndig = 0;

	tellsave = FilePointSave();
	SkipSpace();
	tokenPt = 0;
	c = fgetc(RdFp);
	if (c != '0') { FilePointResume(tellsave); tokenPt = 0; TOKEN[0] = '\0'; return -1; }
	SetToken(c);
	c = fgetc(RdFp);
	if (c != 'b' && c != 'B') { FilePointResume(tellsave); tokenPt = 0; TOKEN[0] = '\0'; return -1; }
	SetToken(c);
	for (;;) {
		c = fgetc(RdFp);
		if (c == '0' || c == '1') {
			SetToken(c);
			ndig++;
		} else if (c == '_' && ndig > 0) {
			SetToken(c);
		} else {
			break;
		}
	}
	if (ndig == 0) { FilePointResume(tellsave); tokenPt = 0; TOKEN[0] = '\0'; return -1; }
	if (c != EOF) ungetc(c, RdFp);
	SetToken('\0');
	return 0;
}

int CSTRINGS(void)
{
	char	qt;
	int	c;

	SkipSpace();
	tokenPt = 0;

	C();
	if ((Char != '"') && (Char != '\'')) {
		UnGetChar(Char);
		tokenPt = 0;
		TOKEN[0] = '\0';
		return -1;
	}
	qt = Char;

	for (;;) {
		c = fgetc(RdFp);
		if (c == EOF) {
			ErrorStop("unterminated string ");
		}
		if (c == qt) {
			Char = c;
			SetToken(0);
			return 0;
		}
		if (c == '\\') {
			int e = fgetc(RdFp);
			if (e == EOF) {
				ErrorStop("unterminated string ");
			}
			switch (e) {
			case 'n': SetToken('\n'); break;
			case 't': SetToken('\t'); break;
			case 'r': SetToken('\r'); break;
			case 'a': SetToken('\a'); break;
			case 'b': SetToken('\b'); break;
			case 'f': SetToken('\f'); break;
			case 'v': SetToken('\v'); break;
			case 'x': {
				int v = 0;
				int k;
				for (k = 0; k < 2; k++) {
					int h = fgetc(RdFp);
					int d;
					if (h >= '0' && h <= '9') d = h - '0';
					else if (h >= 'a' && h <= 'f') d = h - 'a' + 10;
					else if (h >= 'A' && h <= 'F') d = h - 'A' + 10;
					else { if (h != EOF) ungetc(h, RdFp); break; }
					v = v * 16 + d;
				}
				SetToken(v);
				break;
			}
			default: SetToken(e); break;
			}
		} else {
			SetToken(c);
		}
	}
}

int CR()
{
	for(;;) {
		C();
		if (Char == '\n') {
			return 0;
		} else if (Char == EOF) {
			return 0;
		} else if (Char > ' ') {
			UnGetChar(Char);
			return -1;
		}

	}

}


int ANY()
{
NwccDepthEnter();
NwccTraceEnter("ANY");
ErrorFlg = 0;
MESG=NULL;
{
long _nwcc_alt_pos = FilePointSave();
unsigned long _nwcc_alt_commit = NwccCommitCount;
ErrorFlg=0; MESG=NULL;
{
int _nwcc_loop_hard_fail = 0;
for (;;) {
long _nwcc_loop_pos = FilePointSave();
unsigned long _nwcc_loop_commit = NwccCommitCount;
ErrorFlg = 0; MESG = NULL;
{
long _nwcc_alt_pos = FilePointSave();
unsigned long _nwcc_alt_commit = NwccCommitCount;
ErrorFlg=0; MESG=NULL;
extern int AN();
ErrorFlg = AN();
MESG="AN is missing ";
if (ErrorFlg) {
NwccNoteError(MESG);
}
if(!ErrorFlg){
}
_nwcc_seq_end_2: ;
}
if (ErrorFlg) {
 if (NwccCommitCount == _nwcc_loop_commit) {
  FilePointResume(_nwcc_loop_pos);
  ErrorFlg = 0; MESG = NULL;
 } else {
  _nwcc_loop_hard_fail = 1;
 }
 break;
}
if (FilePointSave() == _nwcc_loop_pos)
 ErrorStop("endless loop occured");
}
if (!_nwcc_loop_hard_fail) { ErrorFlg = 0; MESG = NULL; }
}
if(!ErrorFlg){
}
_nwcc_seq_end_1: ;
}
NwccDepthLeave();
NwccTraceLeave("ANY");
return ErrorFlg;
}

int WRD()
{
NwccDepthEnter();
NwccTraceEnter("WRD");
 {
				     long tellsave;
				     tokenPt = 0;
				     tellsave=FilePointSave();
				     SkipSpace();
				
ErrorFlg = 0;
MESG=NULL;
{
long _nwcc_alt_pos = FilePointSave();
unsigned long _nwcc_alt_commit = NwccCommitCount;
ErrorFlg=0; MESG=NULL;
extern int AN();
ErrorFlg = AN();
MESG="AN is missing ";
if (ErrorFlg) {
NwccNoteError(MESG);
{
  FilePointResume(tellsave); 
}
}
if(!ErrorFlg){
   SetToken(Char); 
{
int _nwcc_loop_hard_fail = 0;
for (;;) {
long _nwcc_loop_pos = FilePointSave();
unsigned long _nwcc_loop_commit = NwccCommitCount;
ErrorFlg = 0; MESG = NULL;
{
long _nwcc_alt_pos = FilePointSave();
unsigned long _nwcc_alt_commit = NwccCommitCount;
ErrorFlg=0; MESG=NULL;
extern int AN();
ErrorFlg = AN();
MESG="AN is missing ";
if (ErrorFlg) {
NwccNoteError(MESG);
}
if(!ErrorFlg){
   SetToken(Char); 
}
_nwcc_seq_end_4: ;
}
if (ErrorFlg) {
 if (NwccCommitCount == _nwcc_loop_commit) {
  FilePointResume(_nwcc_loop_pos);
  ErrorFlg = 0; MESG = NULL;
 } else {
  _nwcc_loop_hard_fail = 1;
 }
 break;
}
if (FilePointSave() == _nwcc_loop_pos)
 ErrorStop("endless loop occured");
}
if (!_nwcc_loop_hard_fail) { ErrorFlg = 0; MESG = NULL; }
}
if (ErrorFlg) { NwccNoteError(MESG); goto _nwcc_seq_end_3; }

				     SetToken('\0');
				   }
				
}
_nwcc_seq_end_3: ;
}
NwccDepthLeave();
NwccTraceLeave("WRD");
return ErrorFlg;
}

int NUM()
{
NwccDepthEnter();
NwccTraceEnter("NUM");
 { 
   long tellsave;   
   tokenPt = 0; 
   tellsave=FilePointSave();  
   SkipSpace();     
ErrorFlg = 0;
MESG=NULL;
{
long _nwcc_alt_pos = FilePointSave();
unsigned long _nwcc_alt_commit = NwccCommitCount;
ErrorFlg=0; MESG=NULL;
extern int N();
ErrorFlg = N();
MESG="N is missing ";
if (ErrorFlg) {
NwccNoteError(MESG);
{
  FilePointResume(tellsave); 
}
}
if(!ErrorFlg){
   SetToken(Char); 
{
int _nwcc_loop_hard_fail = 0;
for (;;) {
long _nwcc_loop_pos = FilePointSave();
unsigned long _nwcc_loop_commit = NwccCommitCount;
ErrorFlg = 0; MESG = NULL;
{
long _nwcc_alt_pos = FilePointSave();
unsigned long _nwcc_alt_commit = NwccCommitCount;
ErrorFlg=0; MESG=NULL;
extern int N();
ErrorFlg = N();
MESG="N is missing ";
if (ErrorFlg) {
NwccNoteError(MESG);
}
if(!ErrorFlg){
   SetToken(Char); 
}
_nwcc_seq_end_6: ;
}
if (ErrorFlg) {
 if (NwccCommitCount == _nwcc_loop_commit) {
  FilePointResume(_nwcc_loop_pos);
  ErrorFlg = 0; MESG = NULL;
 } else {
  _nwcc_loop_hard_fail = 1;
 }
 break;
}
if (FilePointSave() == _nwcc_loop_pos)
 ErrorStop("endless loop occured");
}
if (!_nwcc_loop_hard_fail) { ErrorFlg = 0; MESG = NULL; }
}
if (ErrorFlg) { NwccNoteError(MESG); goto _nwcc_seq_end_5; }
   SetToken('\0');   
 
				   }
				
}
_nwcc_seq_end_5: ;
}
NwccDepthLeave();
NwccTraceLeave("NUM");
return ErrorFlg;
}

int ID()
{
NwccDepthEnter();
NwccTraceEnter("ID");
 { 
   long tellsave;   
   tokenPt = 0; 
   tellsave=FilePointSave();  
   SkipSpace();     
ErrorFlg = 0;
MESG=NULL;
{
long _nwcc_alt_pos = FilePointSave();
unsigned long _nwcc_alt_commit = NwccCommitCount;
ErrorFlg=0; MESG=NULL;
extern int A();
ErrorFlg = A();
MESG="A is missing ";
if (ErrorFlg) {
NwccNoteError(MESG);
{
  FilePointResume(tellsave); 
}
}
if(!ErrorFlg){
   SetToken(Char); 
{
int _nwcc_loop_hard_fail = 0;
for (;;) {
long _nwcc_loop_pos = FilePointSave();
unsigned long _nwcc_loop_commit = NwccCommitCount;
ErrorFlg = 0; MESG = NULL;
{
long _nwcc_alt_pos = FilePointSave();
unsigned long _nwcc_alt_commit = NwccCommitCount;
ErrorFlg=0; MESG=NULL;
extern int AN();
ErrorFlg = AN();
MESG="AN is missing ";
if (ErrorFlg) {
NwccNoteError(MESG);
}
if(!ErrorFlg){
   SetToken(Char); 
}
_nwcc_seq_end_8: ;
}
if (ErrorFlg) {
 if (NwccCommitCount == _nwcc_loop_commit) {
  FilePointResume(_nwcc_loop_pos);
  ErrorFlg = 0; MESG = NULL;
 } else {
  _nwcc_loop_hard_fail = 1;
 }
 break;
}
if (FilePointSave() == _nwcc_loop_pos)
 ErrorStop("endless loop occured");
}
if (!_nwcc_loop_hard_fail) { ErrorFlg = 0; MESG = NULL; }
}
if (ErrorFlg) { NwccNoteError(MESG); goto _nwcc_seq_end_7; }
   SetToken('\0');   
   if (NwccIsKeyword(TOKEN)) { FilePointResume(tellsave); TOKEN[0] = '\0'; tokenPt = 0; ErrorFlg = -1; }   
 
				   }
				
}
_nwcc_seq_end_7: ;
}
NwccDepthLeave();
NwccTraceLeave("ID");
return ErrorFlg;
}

