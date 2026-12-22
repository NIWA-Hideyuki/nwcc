# nwcc

nwcc は、`.n` ファイルに記述した構文規則から C/C++ の再帰下降パーサを生成するコンパイラコンパイラです。nwcc 自身も `nwcc.n` と `nwcclex.n` から生成されており、自己ホスト構成です。

## ビルド

```sh
make clean
make
```

生成された実行ファイルは `nwcc` で、`bin/nwcc` にコピーされます。リポジトリ全体のテストは `make test` で実行できます。

## 使い方

```sh
./nwcc grammar.n
```

入力ファイルの拡張子は `Suffix` 宣言の第 1 引数と一致している必要があります。出力ファイル名は拡張子を第 2 引数に置換した名前になります。第 2 引数を省略 (`Suffix scm;`) した場合は出力ファイルは作成されず、`pr` は標準出力になります。

生成されたパーサのコンパイル例:

```sh
g++ -c -g grammar.c
g++ -c -g nwcclex.c -o nwcclex.o
g++ -o grammar grammar.o nwcclex.o
./grammar input.n
```

## 文法定義 (.n) の概要

```text
Comment "#";          // 追加の行コメント記号（任意・複数可）
</ ... C/C++ コード ... />
Suffix n, c;
Syntax Entry;
Entry = ... ;
```

- 先頭アクションは省略できます（必要な場合は先頭に `</ ... />` を置きます）。
- コメントは `//` と `/* ... */` が使用できます。`Comment "#";` で言語固有の行コメント記号を追加できます。
- 選択: `|`（失敗した枝は入力位置を復元して次の枝を試します）
- 連接: 空白区切り
- グループ: `( ... )`
- 省略: `[ ... ]`（失敗時は位置を復元して成功扱い）
- 繰り返し: `{ ... }`（失敗時は位置を復元して終了。先頭に `NOT("...")` で負の先読み可）
- リテラル: `"..."` / `'...'`
- 組み込み字句: `ID`, `WRD`, `NUM`, `FNUM`, `STRINGS`, `CSTRINGS`, `ANY`, `A`, `AN`, `N`, `SPACE`, `CR`, `C`, `Eof`, `NotEof` など
- 入出力制御: `UNTIL("...")`, `SKIP("...")`, `CHECK("...")`
- 先読み: `&Factor`（肯定）, `!Factor`（否定、`!("...")` と括弧で書く）
- 意味述語: `?{ C の条件式 }`（偽ならその枝を失敗させる）
- カット: `~`（以降はバックトラックしない）
- エラー処理: `! "メッセージ"` (エラーメッセージ), `</! ... />` (エラー時アクション)

- アクションは実行されるとその枝をコミット扱いにするため、実行後の失敗では他の枝を試しません。
  文法全体で自動コミットを無効にしたい場合は先頭アクションに `/* NWCC_NO_ACTION_COMMIT */` を書きます。
- 生成されるパーサのコマンドライン: `parser <source> [-o <output>] [--trace]`。
  `-` を入力にすると標準入力から読み、`--trace` で規則の入退場を標準エラーへ表示します。
  `OutputSuffix` が空で引数なしの場合は標準入力から REPL として動作します。
- 各非終端のプロトタイプは生成コードの先頭に自動出力されるため、先頭アクションの C 関数から後方の規則を呼べます。
- 型付き規則: `Expr : Node* = ... ;` のように戻り値型を書けます。関数内では `_nwcc_result` に値を設定し、呼び出し側では `e:Expr` でラベル捕捉できます（型付き規則は使用前に定義してください）。
- ディレクティブ: `Comment "#";`, `BlockComment "(*" "*)";`, `Space " \t\r\n";`, `Keywords "if", "then";`, `Target C;`, `Static;`, `Context;`, `Include "file.n";`。
  `Target C;` で C99 コンパイラ向けコードを出力し、`Static;` で規則関数を static 化、`Context;` で全規則に `NwccCtx* _ctx` を渡します。
- 組み込み字句に `HEXNUM`（0x...）、`BINNUM`（0b...）を追加。
- `nwcc new <name>` で `.n`・Makefile・README の雛形を生成します。`nwcc -o out.c grammar.grammar` のように任意拡張子の文法ファイルを扱えます。
- 再利用ヘッダ `nwcc_rt.h` にアリーナ、AST ノード、動的値、REPL 継続判定、演算子優先順位付き数式評価器を同梱しています。
- 実行時ライブラリ `nwcclex.n` に共通言語部品を同梱しています: 呼び出すだけで優先順位付きの式を読める EBNF 規則 `NwccExpr`、大小無視キーワード照合 `NwccKeyword`、最長一致の演算子照合 `NwccOpMatch`、ファイル/REPL 共通ドライバ `NwccRunSource`、端末・乱数補助 (`NwccTermRaw` / `NwccTermRestore` / `NwccInkey` / `NwccSleep` / `NwccRandom` / `NwccClrScreen`)。

詳細は `docs/nwcc仕様書.md` と `docs/nwcc使用手引書.md` を参照してください。

## 例

`example/` に 4 つの例があります。各ディレクトリで `make` を実行するとビルドできます。

### Tiny Pascal compiler (`example/tiny-pascal/`)

Pascal から C へ変換するコンパイラです。

```sh
cd example/tiny-pascal
make
./tiny-pascal hello.pas
g++ -o hello hello.c
./hello
```

### Tiny BASIC interpreter (`example/tiny-basic/`)

BASIC インタプリタです。`tiny-basic.n` の EBNF 規則から生成したパーサが AST を組み立て、`basic_runtime.c` が解釈実行します。引数なしで起動すると REPL になります。旧コンパイラ版（BASIC → C）の文法は `tiny-basic-compiler.n` に保存してあります。

```sh
cd example/tiny-basic
make
./tiny-basic tests/hello.bas   # ファイル実行
./tiny-basic             # REPL (終了は EOF / Ctrl-D)
```

### Tiny Scheme interpreter (`example/tiny-scheme/`)

Scheme インタプリタです。実行本体は `ts_runtime.c`、トークン処理と AST 構築は `ts_parser.c` にあり、生成されるパーサは薄い文法ファイルのみです。

```sh
cd example/tiny-scheme
make
./tiny-scheme hello.scm
```

### Tiny Forth interpreter (`example/tiny-forth/`)

Forth 系のインタプリタです (tiny-basic と同じく EBNF 規則からパーサを生成し、AST を解釈実行します)。`tf_runtime.c` がスタック・プリミティブ・REPL を提供します。`make test` でテストスイート (`tests/*.4th` と `tests/*.expected` の照合) が走ります。

```sh
cd example/tiny-forth
make
./tiny-forth hello.4th   # ファイル実行
./tiny-forth             # REPL (終了は EOF / Ctrl-D)
make test
```

## ライセンス

Apache License, Version 2.0. 詳細は `LICENSE` および `NOTICE` を参照してください。
