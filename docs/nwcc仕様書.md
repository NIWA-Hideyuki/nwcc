# nwcc 仕様書

## 1. 概要

nwcc は、`.n` ファイルに記述した構文規則から C/C++ の再帰下降パーサを生成するコンパイラコンパイラです。生成されたプログラムは入力ファイルを解析し、指定された拡張子の出力ファイルを生成します。nwcc 自身も `nwcc.n` と `nwcclex.n` から生成されており、自己ホスト構成です。

主な特徴:

- 文法定義は EBNF 風の記法で記述します。
- 生成コードは既定で C++ (`g++`) 向けですが、`Target C;` で C99 コンパイラでもビルドできるコードを出力します。
- 字句解析ルーチンと実行時ライブラリは `nwcclex.c` / `nwcclex.h` が提供します。
- 解析エラーは行番号付きで報告されます。

## 目次

- [1. 概要](#1-概要)
- [2. ディレクトリ構成](#2-ディレクトリ構成)
- [3. ビルドと実行](#3-ビルドと実行)
- [4. `.n` ファイルの構造](#4-n-ファイルの構造)
- [5. 組み込み字句・非終端](#5-組み込み字句非終端)
- [6. 実行時 API](#6-実行時-api)
- [7. エラー処理](#7-エラー処理)
- [8. 生成コードの構造](#8-生成コードの構造)
- [9. 既知の制約・注意点](#9-既知の制約注意点)
- [10. 使用例](#10-使用例)
- [11. 追加機能（型付き規則・ディレクティブ・C 出力・Include・scaffold）](#11-追加機能型付き規則ディレクティブc-出力includescaffold)
- [12. 著作権](#12-著作権)

## 2. ディレクトリ構成

```
nwcc/
├── Makefile
├── README.md
├── LICENSE
├── NOTICE
├── nwcc.n          # nwcc 自身の文法
├── nwcclex.n       # 字句解析・実行時ライブラリの文法
├── nwcc.c          # nwcc.n から生成されるコード
├── nwcclex.c       # nwcclex.n から生成されるコード
├── nwcc.h
├── nwcclex.h
├── nwcc_rt.h       # 再利用ランタイム（ヘッダオンリー）
├── bin/
│   └── nwcc        # Linux 実行ファイル (make でコピー)
├── docs/
│   ├── nwcc仕様書.md
│   ├── nwcc使用手引書.md
│   └── tiny-pascal作成手引き書.md
├── example/        # tiny-basic / tiny-forth / tiny-pascal / tiny-scheme
└── tests/          # run_tests.sh / Makefile（回帰テスト）
```

## 3. ビルドと実行

### 3.1 nwcc 自体のビルド

```
make clean
make
```

生成された `nwcc` が `bin/` にもコピーされます。

### 3.2 文法からパーサを生成

```
./nwcc grammar.n
```

入力ファイルの拡張子は `Suffix` 宣言の第 1 引数と一致している必要があります。出力ファイル名は拡張子を第 2 引数に置換した名前になります。第 2 引数を省略した場合は出力ファイルは作成されず、`pr` は標準出力になります。

### 3.3 生成パーサのコンパイルと実行

```
g++ -c -g grammar.c
g++ -c -g /path/to/nwcclex.c -o nwcclex.o
g++ -o grammar grammar.o nwcclex.o
./grammar input.n
```

生成パーサは次の引数を受け付けます。

```
./grammar <source> [-o <output>] [--trace]
```

- `-o <output>`: 出力ファイルを明示します。`-o -` なら標準出力。
- `-`: 標準入力を入力にします（内部的に一時ファイルへ読み込むため先読み可能）。出力は標準出力（`-o` 指定時はその先）。
- `--trace`: 生成パーサの各規則の入退場を標準エラーへ `> Rule` / `< Rule` で出力します。
- `OutputSuffix` が空で引数なしの場合は標準入力から REPL として動作します（`NwccIsRepl = 1`）。

## 4. `.n` ファイルの構造

### 4.1 全体構造

```
Comment "#";          // 任意・複数可
</ ... C/C++ コード ... />
Suffix n, c;
Syntax Entry;
Entry = ... ;
...
```

- 先頭のアクション (`C/C++` コードブロック) は省略できます。必要な場合は先頭に `</ ... />` を置きます。
- ディレクティブ (`Comment`, `BlockComment`, `Space`, `Keywords`, `Target`, `Static`, `Context`, `Include`) は先頭アクションの前後、`Suffix` の前、`Syntax` の後に書けます。
- `Comment "記号";` は言語固有の行コメント記号を追加します（最大 8 個、各 15 文字まで）。
- コメントは `//` と `/* ... */` が使用できます。
- キーワード (`Suffix`, `Syntax`, `UNTIL`, `SKIP`, `CHECK`, `NOT`) は大文字で記述します。
- `Suffix` と `Syntax` は単体で実行するパーサには必要です。`nwcclex.n` のように他の生成パーサとリンクして使う実行時モジュールでは省略できます。

### 4.2 アクション

`</ ... />` で囲んだ C/C++ コードは、生成される関数のその位置にそのまま挿入されます。アクション終端の `/>` は、C/C++ のコメントや文字列・文字リテラル内では終端とみなされません。

```
</ fprintf(pr, "hello\n"); />
```

エラー時のみ実行したいコードは `</! ... />` で記述します (4.15 参照)。

アクション内で利用できる主なグローバル変数:

- `pr`: 出力ファイルの `FILE*`
- `RdFp`: 入力ファイルの `FILE*`
- `TOKEN`: 直近の字句 (`char` 配列)
- `tokenPt`: `TOKEN` の書き込み位置
- `Char`: 内部変数（`nwcclex.c` で定義。ヘッダに宣言がないためアクションからは直接参照できません）
- `ErrorFlg`: エラー状態 (0 = 成功)
- `MESG`: エラーメッセージ

### 4.3 Suffix 宣言

```
Suffix <入力拡張子> [, <出力拡張子>] ;
```

例:

```
Suffix n, c;
```

生成コード:

```
const char* InputSuffix="n";
const char* OutputSuffix="c";
```

出力拡張子は省略できます。省略した場合は `OutputSuffix` は空文字列になり、実行時に出力ファイルは作成されず、`pr` は標準出力 (`stdout`) になります。主にインタプリタなど、出力ファイルを必要としない生成プログラムで使います。

```
Suffix scm;
```

生成コード:

```
const char* InputSuffix="scm";
const char* OutputSuffix="";
```

`InputSuffix` と `OutputSuffix` が同じ値だと実行時エラーになります。

### 4.4 Syntax 宣言

```
Syntax <エントリ非終端名>;
```

例:

```
Syntax Nwcc;
```

生成される `NwccMain()` はこの非終端を呼び出します。`Syntax` の後（キーワードとエントリ名の間、およびエントリ名の後）にはアクションを置けます。`Suffix` 宣言と `Syntax` の間にはアクションを置けません。

### 4.5 非終端定義

```
<名前> = <式> ;
```

- 名前は英字または `_` で始まる識別子です。
- `=` の前後にもアクションを置けます。
- 生成される関数は `int <名前>()` です。

### 4.6 式の構成

| 構文 | 意味 |
|------|------|
| `Term \| Term` | 選択 (alternation) |
| `Factor Factor ...` | 連接 (sequence) |
| `( ... )` | グループ化 (block) |
| `[ ... ]` | 省略可能 (optional) |
| `{ ... }` | 繰り返し (loop, 0 回以上) |
| `"..."` / `'...'` | リテラル文字列 |
| `UNTIL("...")` | 区切りまでコピー |
| `SKIP("...")` | 区切りまで読み飛ばし |
| `CHECK("...")` | 非消費先読み |
| `&Factor` | 肯定先読み（入力を消費しない） |
| `!Factor` | 否定先読み（入力を消費しない。`!("...")` のように括弧で書く） |
| `?{ C 条件式 }` | 意味述語（条件が偽ならその Factor を失敗させる） |
| `~` | カット（以降のバックトラックを禁止する） |
| `ID` 等 | 非終端・組み込み字句の呼び出し |
| `</ ... />` | アクション |
| `</! ... />` | エラー時アクション |
| `! "..."` | エラーメッセージ設定 |

### 4.7 選択 (`|`)

```
S = A | B ;
```

左から順に試します。左が成功すれば右は試されません。失敗した枝は入力位置とエラー状態を保存した位置へ復元してから次の枝を試すため、非終端が入力を一部消費してから失敗した場合もバックトラックできます。

ただし、枝の中でアクションが実行された場合はその枝をコミット済みとみなし、失敗しても次の枝は試しません（副作用の重複を防ぐため）。明示的にコミットする `~` も用意しています。

### 4.8 連接とエラー伝播

```
S = "a" "b" </ fprintf(pr,"AB\n"); /> "c" ;
```

- 最初の要素が失敗した場合は呼び出し元にエラーを返します (バックトラック可能)。
- 2 つ目以降の要素が失敗した場合も規則の失敗として呼び出し元へ伝播します。外側の選択・省略・繰り返しがあればそこでバックトラックし、なければ最上位でエラー終了します。
- アクションは、直前までの解析が成功している場合に実行されます。アクションを実行した枝はコミット扱いになります。

### 4.9 繰り返し (`{ }`)

```
S = { "a" </ fprintf(pr,"A\n"); /> } ;
```

内側の式が成功する限り繰り返します。失敗した時点で失敗した回の入力位置を復元してループを抜け、`ErrorFlg` は 0 にリセットされます。ただし、その回にアクションが実行されていた場合はコミット済みとして失敗を伝播し、ループをエラー終了させます。入力位置が進まないまま成功が続くと "endless loop occured" で停止します。

ループの先頭に `NOT` を置いて負の先読み条件を記述できます:

```
S = { NOT("}") "a" } ;
```

### 4.10 省略 (`[ ]`)

```
S = "a" [ "b" ] "c" ;
```

内側の式が失敗した場合は入力位置を `[` の直前へ復元して成功扱い (`ErrorFlg = 0`) にします。内側でアクションが実行された後に失敗した場合はコミット済みとして失敗を伝播します。

### 4.11 グループ (`( )`)

```
S = ( "a" | "b" ) "c" ;
```

式を 1 つの単位にまとめます。グループの後ろにエラーメッセージやエラー時アクションを付けられます。

### 4.12 `UNTIL` / `SKIP` / `CHECK`

- `UNTIL("区切り")`: 入力を 1 文字ずつ出力 (`pr`) にコピーしながら読み、区切り文字列を消費した時点で停止します。区切りが見つからないまま EOF に達するとエラー終了します。
- `SKIP("区切り")`: `UNTIL` と同じですが、コピーせず破棄します。区切りが見つからないまま EOF に達するとエラー終了します。
- `CHECK("文字列")`: 消費せずに字句マッチを試みます (先読み)。

### 4.13 `NOT` 先読み

ループ内でのみ使用でき、指定文字列が次に来ない場合にループを継続します:

```
{ NOT("}") Term }
```

### 4.14 エラーメッセージ (`! "..."`)

Factor の直後に `! "メッセージ"` を置くと、その Factor が失敗したときの `MESG` を上書きします:

```
S = "a" ! "need a" ;
```

### 4.15 エラー時アクション (`</! ... />`)

Factor の直後に `</! ... />` を置くと、その Factor が失敗したときに実行されます:

```
S = "a" </! fprintf(stderr, "FAILED A\n"); /> ;
```

## 5. 組み込み字句・非終端

| 名前 | 意味 |
|------|------|
| `ID` | 識別子 (`[A-Za-z_][A-Za-z0-9_]*`) |
| `WRD` | 英数字列 (`[A-Za-z0-9_]+`) |
| `NUM` | 整数 (`[0-9]+`) |
| `FNUM` | 小数・指数付き数値 (`1.5`, `1e5`, `.5`, `1.` など)。内容を `TOKEN` に格納。`.` や `1e+` などは失敗 |
| `HEXNUM` | 16進数 (`0x1F`, `0x1F_a` など)。内容を `TOKEN` に格納 |
| `BINNUM` | 2進数 (`0b1010`, `0b1010_01` など)。内容を `TOKEN` に格納 |
| `ANY` | 英数字列 (`[A-Za-z0-9_]*`, 0 文字でも成功) |
| `A` | 英字または `_` 1 文字 |
| `AN` | 英数字または `_` 1 文字 |
| `N` | 数字 1 文字 |
| `SPACE` | 空白文字 1 文字 |
| `STRINGS` | クォート文字列 (`'...'` または `"..."`)。内容を `TOKEN` に格納 (クォートは除く。コメント記号や `/>` もそのまま格納) |
| `CSTRINGS` | C の文字列・文字リテラル (`'...'` または `"..."`)。C のエスケープシーケンス (改行・タブ・16 進など) を解釈して `TOKEN` に格納 (クォートは除く) |
| `CR` | 行末まで空白を消費 (改行を含む) |
| `C` | 1 文字読み込み (`Char` に格納) |
| `Eof` | 入力の残りが空白とコメントのみなら成功 (EOF) |
| `NotEof` | 入力に空白・コメント以外の文字が残っていれば成功 |
| `CHECK` | キーワード (Factor として使用) |
| `UNTIL` | キーワード (Factor として使用) |
| `SKIP` | キーワード (Factor として使用) |

`ID` / `WRD` / `NUM` / `FNUM` / `STRINGS` / `CSTRINGS` は先頭の空白とコメントを読み飛ばします。`ANY` は読み飛ばしません。`CSTRINGS` は C の文字列・文字リテラルと同様に `\n`, `\t`, `\xHH` などのエスケープを解釈して `TOKEN` に格納します（クォートは除く）。

ヘッダ `nwcclex.h` には `J`, `JA` も宣言されていますが、提供される実行時ライブラリには実装が含まれません。使用する場合は利用者側で実装する必要があります。`CSTRINGS` は実装済みです。

### 5.1 共通式文法 (`nwcclex.n` 提供)

`nwcclex.n` から生成される `nwcclex.c` には、例題から抽出した再利用可能な非終端があります。利用側の文法で `expr = NwccExpr ;` と書くだけで、優先順位付きの式を解析できます。

- 非終端: `NwccExpr` (`NwccExprOr` → `NwccExprAnd` → `NwccExprCmp` → `NwccExprAdd` → `NwccExprMul` → `NwccExprUnary` → `NwccExprPrimary`)。演算子の規則 `NwccExprOrOp`, `NwccExprAndOp`, `NwccExprCmpOp`, `NwccExprAddOp`, `NwccExprMulOp`, `NwccExprUnaryOp` も単独で再利用できます。
- 演算子の優先順位: `||`/`or` < `&&`/`and` < `<= >= != == <> < > =` < `+ -` < `* / % div mod`。単項は `+ - ! not`。数値は `FNUM`/`NUM`、真偽値は `true`/`false`、識別子は変数、括弧で優先順位を変更できます。
- 式の解析後、`NwccExprRoot()` が式木 (`NwccExprNode*`) を返します。`NwccExprEvalRoot(&err)` / `NwccExprValue(node, &err)` は数値評価を行い、未定義変数・ゼロ除算・未知の演算子で `err` を 1 にします。変数表は `NwccExprVarSet` / `NwccExprVarGet` / `NwccExprVarsClear` で操作し、`NwccExprReset()` はビルダの状態を初期化します。
- ビルダ補助 (生成規則から使用): `NwccExprLeftSet`, `NwccExprLeftRestore`, `NwccExprSetOp`, `NwccExprCombine`, `NwccExprAtomNum`, `NwccExprAtomValue`, `NwccExprAtomVar`, `NwccExprUnaryPush`, `NwccExprUnaryWrap`, `NwccExprUnaryRoom`。
- 式木のノード種別: `NWCC_EXPR_NUM`, `NWCC_EXPR_VAR`, `NWCC_EXPR_UNARY`, `NWCC_EXPR_BINARY`。`%`/`mod` は整数剰余、`&&`/`||` は両辺を評価します（短絡評価なし）。

## 6. 実行時 API

生成コードから呼び出せる主な関数です。

| 関数 | 意味 |
|------|------|
| `FilePointSave()` | 現在の入力位置 (`ftell`) を返す |
| `FilePointResume(pos)` | 入力位置を復元する |
| `COMP(s)` | 空白・コメントを読み飛ばしてから `s` をマッチ。成功 0 / 失敗 -1。`s` の末尾が英数字または `_` の場合、後続が英数字または `_` なら単語境界違反として失敗し、失敗時は位置を復元 |
| `NotSkipSpCOMP(s)` | 空白・コメントを読み飛ばさずに `s` をマッチ |
| `CHECK(s)` | `COMP(s)` と同等だが位置を復元 (先読み) |
| `NOT(s)` | `COMP(s)` の否定 (位置を復元) |
| `SkipSpace()` | 空白とコメントを読み飛ばす |
| `GetChar()` | コメントを読み飛ばして 1 文字読み込む (`Char` に格納) |
| `UnGetChar(c)` / `PutChar(c)` | 1 文字戻す / 出力する |
| `UNTIL(s)` / `SKIP(s)` | 区切りまでコピー / 破棄。区切りが見つからず EOF なら `ErrorStop` |
| `LineNumber()` | 現在位置の行番号 |
| `ErrorStop(fmt, ...)` | 書式付きエラーを表示して `exit(1)` (出力は最大 1023 バイトに切り詰め) |
| `ErrorStopMsg(msg)` | 書式解釈なしでエラーメッセージを表示して `exit(1)` |
| `NwccCommit()` | 現在の枝をコミット済みにする（カット `~` が生成） |
| `NwccNoteError(msg)` | 最遠失敗位置のエラーメッセージを記録する |
| `NwccOverrideError(msg)` | 同じ位置ならメッセージを上書きする |
| `NwccGetErrorMsg()` | 記録した最適なエラーメッセージを返す |
| `NwccResetErrors()` | エラー記録とコミットカウンタを初期化する |
| `NwccAddLineComment(s)` / `NwccResetLexerConfig()` | 追加の行コメント記号を登録/初期化する |

### 6.1 共通言語支援 (`nwcclex.n`)

| 関数 / 型 | 意味 |
|-----------|------|
| `NwccKeyword(kw)` / `NwccKeywordPeek(kw)` | 空白を読み飛ばし、大小文字を無視してキーワード `kw` を照合する。成功で 0、失敗で -1。`NwccKeyword` は消費して `TOKEN` に `kw` を入れ、`Peek` は消費も `TOKEN` 更新もしない |
| `NwccOpMatch(ops)` / `NwccOpPeek(ops)` | `NULL` 終端の演算子文字列配列から最長一致を探す。`NwccOpMatch` は消費して `TOKEN` に一致した演算子を入れる |
| `NwccReadAll(fp, &len)` | ストリーム全体を読み込んだ `malloc` 済みバッファを返す |
| `NwccSourceHooks` / `NwccRunSource(&hooks)` | ファイル実行と REPL (行を蓄積し `need_more` で継続判定、`run` で実行) を共通化したドライバ。`RdFp != stdin` なら `NwccReadAll` で読んで `RdFp` を閉じ `run` を呼ぶ |
| `NwccTermRaw()` / `NwccTermRestore()` | 端末を非カノニカル・エコーなしにする / 元に戻す。終了時と SIGINT で自動復元 |
| `NwccInkey()` | 非ブロックのキー入力。押されていれば文字コード、なければ -1.0 |
| `NwccSleep(sec)` | 指定秒だけ停止する（割り込み時は残り時間を再実行） |
| `NwccRandom()` | [0,1) の擬似乱数 (xorshift64*) |
| `NwccClrScreen()` | 画面クリアとカーソルを左上へ移動 |
| `NwccExprNode` / `NwccExprKind` / `NwccExprRoot()` | 共通式文法 `NwccExpr` が組み立てた式木とノード種別 |
| `NwccExprEvalRoot(&err)` / `NwccExprValue(node, &err)` | 式木を数値評価する。エラー時は `err` を 1 にして 0.0 を返す |
| `NwccExprVarSet(name, v)` / `NwccExprVarGet(name, &v)` / `NwccExprVarsClear()` | 式評価で参照する変数表の操作 |
| `NwccExprReset()` | 式ビルダの状態 (根・左辺スタック・単項演算子スタック) を初期化する |

式文法の詳細とビルダ補助関数は 5.1 節を参照してください。

## 7. エラー処理

- `ErrorFlg` が 0 以外のとき解析失敗です。
- `MESG` にエラーメッセージが格納されます。
- `ErrorStop` は `# 行番号:列番号 : error... メッセージ` と該当行・キャレットを標準エラー出力に出力し、出力ファイルを閉じて削除し `exit(1)` します。
- 生成された `NwccMain()` はエントリ非終端の戻り値が非 0 なら `ErrorStopMsg(MESG)` を呼びます。

## 8. 生成コードの構造

- 先頭には標準ヘッダと `nwcc.h`, `nwcclex.h` の include が出力されます。既定 (`Target C;` なし) では `stdio.h`, `ctype.h`, `string.h`, `stdlib.h` に加えて C++ 用の `iostream`, `fstream`, `string`, `vector`, `map` も含み、`Target C;` では C 標準ヘッダ (`stdio.h`, `ctype.h`, `string.h`, `stdlib.h`) のみです。
- その直後に非型付き非終端のプロトタイプ (`extern int 規則名();`) が自動出力され、続いてユーザーの先頭アクション、その後ろに型付き規則のプロトタイプが挿入されます。先頭アクションの C 関数から後方の規則を呼べます。
- `Suffix` 宣言により `InputSuffix` / `OutputSuffix` が定義されます (単体パーサでは必要。`nwcclex.n` のような実行時モジュールでは省略可)。
- `Syntax` 宣言により `NwccMain()` が生成されます (同上)。
- 各非終端定義ごとに `int <名前>()` 関数が生成され、再帰の深さを監視する `NwccDepthEnter`/`NwccDepthLeave` と `--trace` 用の `NwccTraceEnter`/`NwccTraceLeave` 呼び出しを持ちます (`NwccDepthGuard`/`NwccRuleTrace` は C++ 互換用に `nwcclex.h` の `#ifdef __cplusplus` 内に残っています)。
- 実行時の `main()` は `Syntax` 宣言がある文法の生成コード側に出力され、`-o` / `-` / `--trace` を処理して `NwccMain()` を呼びます。`OutputSuffix` が空文字列かつ引数なしのときは `RdFp = stdin`, `pr = stdout`, `NwccIsRepl = 1` で REPL 動作します。`nwcclex.c` は実行時ライブラリ専用で `main` を含みません。

## 9. 既知の制約・注意点

- 選択・省略・繰り返しでは入力位置を復元する完全バックトラックが機能します。ただし枝の中でアクションを実行するとその枝はコミット済みになり、後戻りしません。先頭アクションに `/* NWCC_NO_ACTION_COMMIT */` を書くと自動コミットを無効化できます（nwcc 自身の生成コードはこれを使用）。
- 先読み `&Factor` / `!Factor` の中ではアクションは実行されません（構文のみを判定します）。
- 左再帰は規則本体先頭の直接的な自己参照を生成時に検出してエラーにします。間接左再帰や省略・繰り返し越しの左再帰は検出しない場合があります。
- `J`, `JA` は未実装です。`CSTRINGS` は実装済みです。
- 型付き規則 (`Rule : Type = ... ;`) は使用前に定義する必要があります（後方定義の型は解決されません）。ラベル `x:Rule` は型付き規則の呼び出しにのみ使えます。
- `Include "file.n";` は行頭の単独行をテキスト展開する方式です（アクション内の同じ文字列も展開対象になり得ます）。相対パスはインクルード元ファイルのディレクトリ基準です。
- `Keywords` に登録した語は `ID` が失敗するようになります（リテラル照合へフォールバックさせるため）。
- `Target C` は C99 準拠コードを出力します。生成規則の深さ・トレース管理は `NwccDepthEnter`/`NwccTraceEnter` 関数に移行し、`nwcclex.h` の C++ クラスは `#ifdef __cplusplus` 内にあります。`nwcclex.c` は C コンパイラでもコンパイル可能です。
- `BlockComment` は設定した開始/終了デリミタの非ネストのみ対応します（既定の `/* */` は従来どおりネスト対応）。
- `STRINGS` はエスケープシーケンスを処理しません。
- 文字列リテラルマッチ (`COMP`) は単語境界を検査するため、識別子の一部としてのマッチは失敗します (例: `"a"` は `"ab"` の先頭にマッチしない)。
- ループの終了検出はファイル位置の変化に基づきます。入力位置が進まない成功ループはエラーになります。
- `ErrorStop` はプロセスを終了するため、以降の処理は実行されません。出力ファイルは閉じられ、`OutputFileName` が設定されていれば削除されます。
- 生成パーサの再帰呼び出しが深すぎる場合は `too deep nesting` エラーで終了します (スタックオーバーフロー防止)。
- 文法ファイルが空 (規則が 1 つもない) の場合は `no grammar rules` エラーになります。
- 既定の生成コードは C++ (`g++`) 向けです。`Target C;` を付けると C99 コンパイラ (`cc -std=c99` など) でもビルドできます。
- `TOKEN` は入力バイト列を格納する `char` 配列です。`fgetc` の 1 バイト単位で `SetToken` に渡るため、UTF-8 も Shift-JIS も 1 バイトずつ格納されます (`SetToken` 自体は 256 以上の値を 2 バイトに分割して格納できます)。

## 10. 使用例

以下は、`a` / `b` の 0 回以上の並びを解析する最小例です。

```
</ />
Suffix n, c;
Syntax S;
S = { "a" </ fprintf(pr, "A\n"); />
    | "b" </ fprintf(pr, "B\n"); /> } Eof ;
```

ビルド・実行:

```
./nwcc example.n
g++ -c example.c
g++ -c nwcclex.c -o nwcclex.o
g++ -o example example.o nwcclex.o
printf 'a b a\n' > in.n
./example in.n
cat in.c
```

## 11. 追加機能（型付き規則・ディレクティブ・C 出力・Include・scaffold）

### 11.1 型付き規則とラベル捕捉

```
Num  : long = NUM </ _nwcc_result = atol(TOKEN); /> ;
Pair : Node* = "(" x:Num ")" </ { _nwcc_result = MakeNode(x); } /> ;
Main = p:Pair </ fprintf(pr, "%ld\n", ((Node*)p)->x); /> Eof ;
```

- 戻り値型は `=` の前に `: 型` で書きます。型付き規則の戻り値変数は `_nwcc_result` です。失敗時はゼロ値 `(型)0` を返します。
- 型付き規則のプロトタイプは先頭アクションの後（ユーザの型定義の後）に出力されます。型付き規則は使用前に定義してください（後方定義はエラー）。
- `x:Rule` は型付き規則の戻り値を変数 `x` に捕捉します。ラベル名はそのまま C のローカル変数名になります。
- 値型の字句スナップショットは `NwccSlice NwccSliceFromToken(void)` で取得し、`NwccSliceFree` で解放します。

### 11.2 コンテキスト (`Context;`)

`Context;` を指定すると全規則関数が `NwccCtx* _ctx` を受け取ります。ルートの `_ctx` は `NwccMain()` が `NwccGetCtx()` から取得し、アクションから `_ctx->user` を参照できます。`NwccSetCtx()` / `NwccNewCtx()` で差し替え可能です。プロトタイプも `NwccCtx* _ctx` 付きで出力されます。

### 11.3 安定化・C 出力・静的化

- `Target C;`: C99 でコンパイル可能なヘッダのみを出力（`nwcclex.c` も C コンパイラでビルド可能）。生成コードは C/C++ クラスではなく `NwccDepthEnter/Leave`, `NwccTraceEnter/Leave` 関数を使います。
- `Static;`: 生成する規則関数とプロトタイプを `static` にします。
- `using namespace std;` は出力しません（規則名の std 衝突回避）。

### 11.4 字句ディレクティブと Include

- `Comment "#";`, `BlockComment "(*" "*)";`, `Space " \t\r\n";`, `Keywords "if", "then";`。
  `Space` は C 文字列エスケープを解釈します。`Keywords` 登録語は `ID` を失敗させ、リテラル照合へフォールバックします。
- `HEXNUM` / `BINNUM` を組み込み字句に追加。
- `Include "file.n";` で文法フラグメントをテキスト展開します。

### 11.5 scaffold と共通ランタイム

- `nwcc new <name>`: `<name>/<name>.n`, `Makefile`, `README.md` を生成。`make`, `make test` ですぐ動きます。
- `nwcc -o out.c grammar.grammar`: 文法ファイル名の拡張子を問わず、出力先を明示できます。
- `nwcc_rt.h`: アリーナ、AST ノード、動的値、REPL 継続判定 (`NwccReplNeedMore`)、優先順位表付き数式評価 (`NwccExprEval` / `NwccExprConfig`) を提供するヘッダオンリーライブラリ（C99/C++ 両対応）。
- `nwcclex.n` の共通言語部品: 再利用 EBNF 式文法 `NwccExpr`、キーワード/演算子照合、ファイル/REPL ドライバ `NwccRunSource`、端末・乱数補助 (5.1 節・6.1 節)。

## 12. 著作権

nwcc: `(c) H.Niwa 1993-2026`
nwcclex: `(c) H.Niwa 1993-2026`
