# nwcc 使用手引書

nwcc を使って「文法を書いて、パーサを生成して、動かす」ための手引きです。文法・生成コード・実行時 API の完全な仕様は `nwcc仕様書.md` にあります。この手引書は、実際に言語を実装するときに開くことを想定しています。

---

## 目次

- [1. nwcc とは](#1-nwcc-とは)
- [2. セットアップ](#2-セットアップ)
- [3. クイックスタート](#3-クイックスタート)
- [4. .n ファイルの基礎](#4-n-ファイルの基礎)
- [5. 機能リファレンス](#5-機能リファレンス)
- [6. サンプル集](#6-サンプル集)
- [7. エラーのトラブルシューティング](#7-エラーのトラブルシューティング)
- [8. 既知の制限と注意点](#8-既知の制限と注意点)
- [9. テストの実行](#9-テストの実行)
- [10. ファイル構成](#10-ファイル構成)
- [11. 関連資料](#11-関連資料)

---

## 1. nwcc とは

nwcc は、`.n` ファイルに書いた EBNF 風の文法から、C/C++ の再帰下降パーサを生成するコンパイラ・コンパイラです。nwcc 自身も `nwcc.n`（生成器）と `nwcclex.n`（実行時ライブラリ）から生成される自己ホスト構成です。

```text
grammar.n --(nwcc)--> parser.c --(cc / cc++)--> parser
                                                        |
入力ソース ---------------------------------------------> 解析・実行・コード生成
```

- 文法は `Suffix` / `Syntax` と規則定義 `Name = ... ;` で書きます。
- アクション `</ ... />` に C/C++ コードを書けます。
- 失敗した枝は入力位置を復元してバックトラックします（アクション実行後はコミット）。
- 生成パーサは単体で実行でき、`-o` / `-` / `--trace` と REPL をサポートします。
- 型付き規則、ラベル捕捉、コンテキスト、字句ディレクティブ、C99 出力、Include、scaffold（`nwcc new`）に対応しています。

---

## 2. セットアップ

### 2.1 必要環境

- C++ コンパイラ（`g++`）と `make`（nwcc 自体のビルド用）
- C コンパイラ（`cc` / `gcc`）。`Target C;` を付けたパーサは C99 でビルドできます
- このリポジトリの nwcc バイナリ（`./nwcc` および `bin/nwcc`）

### 2.2 nwcc 自体のビルド

```sh
make clean
make
```

実際の出力:

```text
g++ -o nwcc -g nwcc.c nwcclex.c
cp nwcc bin/.
```

引数なしで実行すると使用方法を表示します。

```sh
./nwcc
```

```text
 ./nwcc <source> [-o <output>] [--trace] 
```

（終了コードは 1 です。）

以下では nwcc のリポジトリを `$NWCC_ROOT` と書きます（例: `export NWCC_ROOT=/home/user/nwcc/nwcc`）。生成パーサのビルドには `nwcc.h` / `nwcclex.h` の探索パスと `nwcclex.c` が必要です。

---

## 3. クイックスタート

最小の文法 `hello.n` を作ります。

```c
Target C;
Suffix hello;
Syntax Main;
Main = "hello" </ fprintf(pr, "Hello, nwcc!\n"); /> Eof ;
```

- `Target C;`: C99 でコンパイルできるヘッダだけを出力します。
- `Suffix hello;`: 出力拡張子を省略すると `pr` は標準出力になります。
- `Main` が `"hello"` にマッチしたらアクションが `pr` に文字列を書きます。

生成・コンパイル・実行:

```sh
$NWCC_ROOT/nwcc hello.n
cc -std=c99 -I "$NWCC_ROOT" -o hello hello.c "$NWCC_ROOT/nwcclex.c"
printf 'hello' > greet.hello
./hello greet.hello
```

実際の出力:

```text
Hello, nwcc!
```

生成されたパーサは次のオプションも使えます。

```sh
./hello -o copy.txt greet.hello   # 出力先を明示
cat copy.txt
```

```text
Hello, nwcc!
```

```sh
printf 'hello' | ./hello -         # 標準入力（'-'）
```

```text
Hello, nwcc!
```

```sh
./hello --trace greet.hello 2>&1   # 規則の入退場を表示
```

```text
> Main
< Main
Hello, nwcc!
```

### 3.1 簡単な Makefile の例

`nwcc new` が生成する Makefile は次の形です（パスは絶対パスに展開されます）。

```make
NWCC ?= $NWCC_ROOT/nwcc
RUNTIME ?= $NWCC_ROOT/nwcclex.c
INCLUDES = -I$NWCC_ROOT
CC ?= cc
all: mini
mini: mini.c nwcclex.o
	$(CC) $(INCLUDES) -o $@ mini.c nwcclex.o
mini.c: mini.n
	$(NWCC) mini.n
nwcclex.o: $(RUNTIME)
	$(CC) $(INCLUDES) -c $(RUNTIME) -o nwcclex.o
test: mini
	printf 'print "hello";\n' > hello.mini
	./mini hello.mini | grep -q hello
clean:
	rm -f mini mini.c nwcclex.o hello.mini
```

---

## 4. `.n` ファイルの基礎

### 4.1 全体構造

```text
[ディレクティブ]
[先頭アクション </ ... />]
[追加ディレクティブ]
Suffix 入力拡張子 [, 出力拡張子];
Syntax エントリ規則;
[追加ディレクティブ]
規則名 = 式 ;
規則名 = 式 ;
...
```

- `Comment "..." ;` などのディレクティブは先頭アクションの前後、`Suffix` の前、`Syntax` の後に置けます。
- 先頭アクションはファイルスコープの C/C++ コード（宣言・ヘルパ関数）になります。
- `Suffix in, out;` の出力拡張子を省略すると出力ファイルは作られず `pr` は標準出力になります。
- 入力拡張子と出力拡張子は同じ値にできません（実行時に `input/output suffix error` になります）。

### 4.2 規則の書き方

| 構文 | 意味 |
|------|------|
| `A B C` | 連接 |
| `A \| B` | 選択（左から試し、失敗した枝は位置を戻す） |
| `( ... )` | グループ化 |
| `[ ... ]` | 省略可能（0 回か 1 回） |
| `{ ... }` | 繰り返し（0 回以上） |
| `"..."` / `'...'` | リテラル（単語境界を検査） |
| `ID`, `NUM`, `FNUM`, `STRINGS`, `CSTRINGS`, `HEXNUM`, `BINNUM` など | 組み込み字句 |
| `</ ... />` | アクション（生成された関数内に挿入） |
| `</! ... />` | エラー時アクション |
| `! "メッセージ"` | Factor 失敗時のメッセージ上書き |
| `&Factor` / `!Factor` | 肯定 / 否定先読み |
| `?{ C条件式 }` | 意味述語（偽なら失敗） |
| `~` | カット（この枝でコミット） |

### 4.3 アクション内で使える主な変数

- `pr`: 出力先（`OutputSuffix` があれば出力ファイル、なければ標準出力）
- `RdFp`: 入力ファイル
- `TOKEN`: 直近の字句（`ID` / `NUM` / `STRINGS` / `CSTRINGS` などが設定）
- `ErrorFlg` / `MESG`: エラー状態とメッセージ
- `_nwcc_result`: 型付き規則の戻り値を入れる変数
- `_ctx`: `Context;` 指定時のコンテキスト引数

アクションは実行された時点でその枝をコミットします。文法全体で自動コミットを無効にしたい場合は先頭アクションに `/* NWCC_NO_ACTION_COMMIT */` を書きます（通常は不要です）。

---

## 5. 機能リファレンス

各例は実際にビルド・実行した結果を載せています。`$NWCC_ROOT` は nwcc リポジトリのパス、`g.n` は文法ファイルです。

### 5.1 選択・連接・省略・繰り返し（バックトラック）

文法:

```c
Target C;
Suffix in;
Syntax Main;
Main = { [ "-" ] ID </ fprintf(pr, "[%s]\n", TOKEN); /> } Eof ;
```

実行:

```sh
$NWCC_ROOT/nwcc g.n
cc -std=c99 -I "$NWCC_ROOT" -o p g.c "$NWCC_ROOT/nwcclex.c"
printf '%s' '- foo bar' | ./p -
```

出力:

```text
[foo]
[bar]
```

### 5.2 アクションと出力ファイル

`Suffix in, out;` とすると、入力 `a.in` に対して `a.out` を開き、`pr` はその出力ファイルを指します。

```c
Target C;
Suffix in, out;
Syntax Main;
Main = "def" ID </ fprintf(pr, "int %s = 0;\n", TOKEN); /> Eof ;
```

```sh
printf '%s' 'def count' > a.in
./p a.in
cat a.out
```

```text
int count = 0;
```

### 5.3 先読み・意味述語・カット

```c
Target C;
Suffix in, out;
Syntax Main;
Main = &( "a" "b" ) !("x") "a" ?{ 1 == 1 } "b" </ fprintf(pr, "ok\n"); /> Eof ;
```

成功例:

```sh
printf '%s' 'a b' > good.in
./p good.in && cat good.out
```

```text
ok
```

失敗例（入力 `x a b`）:

```text
# 1:1 : error... "a" is missing 
    x a b
    ^
```

カット `~` は、その枝の途中で失敗したときに後続の選択肢へ戻らないようにします。

```c
Target C;
Suffix in, out;
Syntax Main;
Main = ( "a" ~ "b" | "a" "c" ) </ fprintf(pr, "cut-example\n"); /> Eof ;
```

入力 `a c` の実行結果:

```text
# 1:2 : error... "b" is missing 
    a c
     ^
```

`~` がなければ `"a" "b"` の失敗後に `"a" "c"` を試して成功します。また、アクションを実行した枝も自動的にコミットされます。

### 5.4 型付き規則とラベル捕捉

`Rule : 型 = ... ;` と書くと規則が値を返します。関数内では `_nwcc_result` に値を設定します。呼び出し側は `名前:Rule` で戻り値を捕捉できます。

```c
Target C;
Suffix in;
Syntax Main;
Num : long = NUM </ _nwcc_result = atol(TOKEN); /> ;
Main = n:Num </ fprintf(pr, "%ld\n", n * 2); /> Eof ;
```

```sh
printf '%s' '21' | ./p -
```

```text
42
```

注意: 型付き規則は使用前に定義してください。ラベル捕捉は型付き規則の呼び出しにのみ使えます。型付き規則のプロトタイプは先頭アクションの後（ユーザの型定義の後）に出力されます。

### 5.5 Context / Static / Target C

```c
Context;
Static;
Target C;
Suffix in;
Syntax Main;
Helper = "b" </ _ctx->user = (void*)((long)_ctx->user + 1); /> ;
Main = </ _ctx->user = (void*)41; /> "a" Helper </ fprintf(pr, "%ld\n", (long)_ctx->user); /> Eof ;
```

```sh
printf '%s' 'a b' | ./p -
```

```text
42
```

生成コードの確認:

```sh
grep -n 'static int Main' g.c
```

```text
8:static int Main(NwccCtx* _ctx);
48:static int Main(NwccCtx* _ctx)
```

- `Context;` は全規則に `NwccCtx* _ctx` を渡します。ルートは `NwccGetCtx()` が返す既定コンテキストで、`_ctx->user` を自由に使えます。`NwccSetCtx()` / `NwccNewCtx()` で差し替えも可能です。
- `Static;` は規則関数とプロトタイプを `static` にします。
- `Target C;` は C99 コンパイラでビルドできるコードを出力します。`nwcclex.c` も C コンパイラでビルドできます。

### 5.6 字句ディレクティブと組み込み字句

```c
Target C;
Comment "#";
BlockComment "(*" "*)";
Keywords "if", "then";
Space " \t\r\n";
Suffix in;
Syntax Main;
Main = ( ID </ fprintf(pr, "ID:%s\n", TOKEN); /> | "if" </ fprintf(pr, "KW:if\n"); /> ) Eof ;
```

```sh
printf '# c\n(* c *) if' | ./p -
```

```text
KW:if
```

```sh
printf 'foo' | ./p -
```

```text
ID:foo
```

- `Keywords` に登録した語は `ID` が失敗するため、`ID` を先に書いてもリテラル照合へ進みます。
- `BlockComment` はカスタムのブロックコメント（非ネスト）を追加します。既定の `//` と `/* */` は常に有効です。
- `Space` は C 文字列エスケープを解釈します。

文字列と数値:

```c
Target C;
Suffix in;
Syntax Main;
Main = CSTRINGS </ fprintf(pr, "[%s]\n", TOKEN); /> Eof ;
```

```sh
printf '%s' '"a\x41\tb"' | ./p -
```

```text
[aA	b]
```

（`a` と `b` の間はタブです。`CSTRINGS` が `\x41` と `\t` を解釈しています。）

```c
Target C;
Suffix in;
Syntax Main;
Main = ( HEXNUM </ fprintf(pr, "H:%s\n", TOKEN); /> | BINNUM </ fprintf(pr, "B:%s\n", TOKEN); /> ) Eof ;
```

```sh
printf '%s' '0x1F_a' | ./p -
printf '%s' '0b1010_01' | ./p -
```

```text
H:0x1F_a
B:0b1010_01
```

### 5.7 Include による文法の分割

`grammar/parts.n`:

```c
Part = "a" </ fprintf(pr, "INC\n"); /> ;
```

`grammar/main.n`:

```c
Target C;
Suffix in;
Syntax Main;
Include "parts.n";
Main = Part Eof ;
```

```sh
cd grammar
$NWCC_ROOT/nwcc main.n
cc -std=c99 -I "$NWCC_ROOT" -o p main.c "$NWCC_ROOT/nwcclex.c"
printf '%s' 'a' | ./p -
```

```text
INC
```

`Include "file.n";` は行頭の単独行をテキスト展開します。相対パスはインクルード元ファイルのディレクトリ基準です。

### 5.8 生成パーサのコマンドライン

生成パーサの `main` は生成コード側にあります（`Syntax` 宣言がある場合）。

```text
parser <source> [-o <output>] [--trace]
```

- `-o <output>`: 出力ファイルを指定。`-o -` なら標準出力。
- `-`: 標準入力を読む（一時ファイル経由で先読み可能）。
- `--trace`: 規則の入退場を標準エラーへ `> Rule` / `< Rule` で出力。
- `OutputSuffix` が空で引数なしの場合: `RdFp = stdin`, `pr = stdout` の REPL モード。
- `--trace` はデバッグ時に「どの規則まで進んだか」を確認するのに便利です。

### 5.9 既有の nwcc を CLI として使うときのオプション

nwcc 自体も同じドライバで動作します。

```sh
$NWCC_ROOT/nwcc grammar.n               # grammar.n -> grammar.c
$NWCC_ROOT/nwcc -o out.c custom.grammar # 出力名と文法ファイル名を自由に指定
$NWCC_ROOT/nwcc grammar.n --trace       # 文法の解析をトレース
```

`-o` を指定すれば文法ファイルの拡張子は `.n` でなくても構いません。

---

## 6. サンプル集

### 6.1 scaffold で新しい言語を始める

```sh
$NWCC_ROOT/nwcc new mini
ls mini
```

```text
created mini/ (mini.n, Makefile, README.md)
Makefile
README.md
mini.n
```

生成された `mini.n`:

```c
/* mini: generated by nwcc new */
Comment "#";
Target C;
Suffix mini;
Syntax Main;
Main = { stmt } Eof ;
stmt = "print" CSTRINGS ";" </ fprintf(pr, "%s\n", TOKEN); /> ;
```

ビルドとテスト:

```sh
cd mini
make
make test
./mini hello.mini
```

```text
printf 'print "hello";\n' > hello.mini
./mini hello.mini | grep -q hello
hello
```

`make` の出力（パスは環境に合わせて絶対パスになります）:

```text
$NWCC_ROOT/nwcc mini.n
cc -I$NWCC_ROOT -c $NWCC_ROOT/nwcclex.c -o nwcclex.o
cc -I$NWCC_ROOT -o mini mini.c nwcclex.o
```

`hello.mini` の内容:

```c
print "hello";
```

### 6.2 共通ランタイム `nwcc_rt.h`

`nwcc_rt.h` はヘッダオンリーの再利用ライブラリです。

- アリーナ: `NwccArena`, `NwccArenaInit`, `NwccArenaAlloc`, `NwccArenaStrdup`, `NwccArenaFree`
- AST: `NwccNode`, `NwccNodeNew`, `NwccNodeInt`, `NwccNodeNum`, `NwccNodeStr`, `NwccNodeSym`, `NwccNodeOp`, `NwccNodeListNew`, `NwccNodeAdd`
- 動的値: `NwccValue`, `NwccValNil`, `NwccValBool`, `NwccValNum`, `NwccValStr`, `NwccValNode`
- REPL 継続判定: `NwccReplNeedMore(buf, "(", ")")`
- 優先順位付き数式評価: `NwccOpInfo` の表とトークンコールバックを `NwccExprConfig` に渡し、`NwccExprEval(&cfg, &err)` を呼びます。

最小の利用例（`gcc -std=c99 -I "$NWCC_ROOT" ...` でビルドして実行）:

```c
#include <stdio.h>
#include "nwcc_rt.h"

typedef struct { int i; } Ud;
static NwccExprToken toks[] = {
    {1, NULL, 1}, {2, "+", 0}, {1, NULL, 2}, {2, "*", 0}, {1, NULL, 3}, {0, NULL, 0}
};
static int nexttok(void* ud, NwccExprToken* out) {
    Ud* u = (Ud*)ud;
    if (toks[u->i].kind == 0) return 0;
    *out = toks[u->i++];
    return out->kind;
}
static double bin(void* ud, const char* op, double a, double b) {
    (void)ud; return op[0] == '+' ? a + b : a * b;
}
int main(void) {
    NwccOpInfo ops[] = { {"+", 1, 0, 0}, {"*", 2, 0, 0} };
    Ud u = {0};
    NwccExprConfig cfg;
    int err = 0;
    cfg.ops = ops; cfg.nops = 2; cfg.next = nexttok; cfg.ud = &u;
    cfg.apply_bin = bin; cfg.apply_unary = NULL;
    printf("%g\n", NwccExprEval(&cfg, &err));
    return err;
}
```

```text
7
```

### 6.3 共通言語部品 `nwcclex.n`

`nwcclex.n` から生成される `nwcclex.c` には、言語作成で繰り返し使う部品があらかじめ入っています。生成パーサは `nwcclex.o` をリンクするだけで、これらを EBNF とアクションから直接使えます。

- **式文法 `NwccExpr`**: 利用側の文法に `expr = NwccExpr ;` と書くだけで、優先順位付きの式 (`||`/`or`, `&&`/`and`, 比較, `+ -`, `* / % div mod`, 単項 `+ - ! not`, 括弧) を解析できます。数値・識別子 (変数)・`true`/`false` に対応し、式木を `NwccExprRoot()`、評価値を `NwccExprEvalRoot(&err)` で取得します。変数は `NwccExprVarSet` / `NwccExprVarGet` / `NwccExprVarsClear` で管理します。
- **キーワードと演算子の照合**: `NwccKeyword("if")` は大小文字を無視してキーワードを消費し、`NwccKeywordPeek` は位置を変えずに調べます。`NwccOpMatch(ops)` は `NULL` 終端の配列から最長の演算子を選び `TOKEN` に入れます。
- **ファイル/REPL ドライバ**: `NwccRunSource(&hooks)` がファイル一括実行と REPL の行蓄積ループを共通化します。`hooks.need_more` で継続行を判定し、`hooks.run` でバッファを解析・実行します。
- **端末・乱数**: `NwccTermRaw` / `NwccTermRestore` / `NwccInkey` / `NwccSleep` / `NwccClrScreen` / `NwccRandom`。

次は「`IF` を大小無視で読み、変数 `ans` を含む式を評価する」最小例です。

```c
</
static int IfKeyword(void) { return NwccKeyword("if"); }
static int InitVar(void) { NwccExprVarSet("ans", 2.0); return 0; }
/>
Target C;
Suffix ex;
Syntax Main;
Main = InitVar IfKeyword NwccExpr </
    int err = 0; double v = NwccExprEvalRoot(&err);
    if (err) ErrorStop("evaluation failed");
    fprintf(pr, "ans * 3 + 1 = %g\n", v);
/> Eof ;
```

`sample.n` として保存し、ビルドして実行します。

```sh
$NWCC_ROOT/nwcc sample.n
cc -std=c99 -I "$NWCC_ROOT" -o sample sample.c "$NWCC_ROOT/nwcclex.c"
printf 'IF ans * 3 + 1' > x.ex
./sample x.ex
```

実際の出力:

```text
ans * 3 + 1 = 7
```

`NwccExpr` は数値式専用です。文字列値や言語固有の組み込み関数まで扱いたい場合は、例題 (`tiny-basic.n` や `tiny-forth.n`) のように自前の式規則を書くか、`NwccExprPrimary` などを参考に拡張してください。

---

## 7. エラーのトラブルシューティング

### 7.1 文法のコンパイル時エラー

エラーは `# 行:列 : error... メッセージ` と該当行・キャレットで表示され、未完成の出力ファイルは削除されます。

左再帰（`Main = Main "x" ;`）:

```text
# 3:12 : error... left recursion in rule Main
    Main = Main "x" ;
               ^
```

型付き規則を定義より前に使用した場合:

```text
# 5:55 : error... typed rule must be defined before use: Later
    Later : long = NUM </ _nwcc_result = atol(TOKEN); /> ;
                                                          ^
```

`Include` 先が見つからない場合:

```text
# 6:1 : error... cannot open include file: missing.n
```

重複規則:

```text
# 4:2 : error... duplicate rule: A
    A = "b" ;
     ^
```

### 7.2 生成パーサの実行時エラー

```c
Target C;
Suffix in, out;
Syntax Main;
Main = "a" Eof ;
```

入力 `zzz`:

```text
# 1:1 : error... "a" is missing 
    zzz
    ^
```

- 終了コードは 1 です。
- 出力ファイル（例: `bad.out`）はエラー時に削除され、途中までの出力は残りません。
- `! "メッセージ"` を Factor の直後に付けると、その因子の失敗メッセージを上書きできます（例: `Main = "a" ! "a が必要です" ;`）。
- 最も遠い失敗位置のメッセージが表示されます（バックトラック中に試した枝の失敗は、より深い位置のものを優先）。

### 7.3 よくあるビルドエラー

| 症状 | 原因と対処 |
|------|-----------|
| `nwcc.h: No such file or directory` | `cc` に `-I "$NWCC_ROOT"` を渡していない |
| `undefined reference to NwccMain` / `main` 関連 | 生成 `.c` と一緒に `$NWCC_ROOT/nwcclex.c` をリンクしていない |
| `input file must be *.in : ...` | `Suffix` の入力拡張子と入力ファイル名が不一致（`-` を使うか拡張子を合わせる。`-o` で回避可） |
| `input/output suffix error a == a` | `Suffix in, in;` のように入力と出力の拡張子が同じ。異なる値にする |
| `"x" is missing` が入力の途中で出る | 文法の順序・空白・リテラル境界（`"if"` は `if1` にマッチしない）を確認する |
| C コンパイルで C++ のエラーが出る | `Target C;` を付けて生成し直す。または `g++` でビルドする |
| 生成パーサが `stdin` からの入力を読めない | `./parser -` を使う。ファイル指定時は拡張子を `Suffix` に合わせる |

---

## 8. 既知の制限と注意点

- バックトラックは選択・省略・繰り返しで機能しますが、枝の中でアクションを実行するとその枝はコミット扱いになり後戻りしません。副作用を避けたい先読みには `&` / `!` を使ってください（先読み内のアクションは生成時に省略されます）。
- 左再帰の静的検出は規則先頭の直接的な自己参照が対象です。間接左再帰などは検出されない場合があり、実行時は `too deep nesting` になります。
- 型付き規則は使用前に定義する必要があります。ラベル捕捉 `x:Rule` は型付き規則の呼び出し専用です。
- `Include "file.n";` は行頭単独行のテキスト展開です。アクション内に同じ形式の行があると展開対象になり得ます。
- `BlockComment` は設定したデリミタの非ネストのみです（`/* */` は従来どおりネスト対応）。
- `Keywords` に登録した語は `ID` で消費されなくなります（キーワードを識別子としても使いたい言語では別の字句を用意してください）。
- `J`, `JA` は未実装です。
- `TOKEN` は共有バッファです。入れ子の解析で上書きされるため、値が必要な場合は `NwccSliceFromToken()` でコピーするか、アクション内で退避してください。
- 生成パーサの再帰が深すぎる場合は `too deep nesting` で停止します。
- 文法ファイルの入力拡張子は既定で `Suffix` に一致する必要があります（`-o` を使えば任意拡張子の文法ファイルを扱えます）。

---

## 9. テストの実行

リポジトリ全体のテスト:

```sh
make test
```

実行結果（末尾）:

```text
ok   HEXNUM and BINNUM are available as builtins
ok   Include directive expands grammar fragments
ok   -o allows arbitrary grammar filenames
ok   nwcc new scaffolds a buildable language
ok   nwcc_rt.h arena, AST, REPL and precedence helpers
-----
48 passed, 0 failed
```

テストは自己ホストの固定点一致（`nwcc.c` / `nwcclex.c` が再生成結果とバイト一致）、4 つの example（tiny-basic / tiny-forth / tiny-pascal / tiny-scheme）、バックトラック・先読み・型付き規則・字句ディレクティブ・Include・scaffold などの回帰テストを含みます。個別の example は `example/<name>/` で `make test` を実行できます。

---

## 10. ファイル構成

```text
nwcc/
├── nwcc.n              # nwcc 自身の文法（生成器）
├── nwcclex.n           # 字句解析・実行時ライブラリ + 共通言語部品 (NwccExpr など) の生成元
├── nwcc.c / nwcclex.c  # 生成済み C++ コード（自己ホスト）
├── nwcc.h / nwcclex.h  # 実行時ヘッダ
├── nwcc_rt.h           # 再利用ランタイム（アリーナ・AST・式評価など）
├── Makefile
├── README.md
├── docs/
│   ├── nwcc仕様書.md
│   └── nwcc使用手引書.md   # この文書
├── tests/
│   ├── Makefile
│   └── run_tests.sh
└── example/
    ├── tiny-basic/
    ├── tiny-forth/
    ├── tiny-pascal/
    └── tiny-scheme/
```

各 example は `nwcclex.c` / `nwcclex.h` / `nwcc.h` / `nwcc_rt.h` のコピーを持ち、それぞれの `Makefile` で生成・ビルドされます。

---

## 11. 関連資料

- `docs/nwcc仕様書.md`: 文法、組み込み字句、実行時 API、生成コード構造の完全な仕様
- `README.md`: ビルド方法と概要
- `example/tiny-*/README.md`, `example/tiny-*/tiny-*仕様書.md`, `example/tiny-*/tiny-*使用手引書.md`: 実装例
- `nwcc_rt.h`: 再利用ランタイムの API 定義（コメント参照）
- `tests/run_tests.sh`: 機能仕様の実例集（正規の回帰テスト）
