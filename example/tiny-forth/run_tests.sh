#!/bin/sh
# tiny-forth テストスイート (インタプリタ方式)
# tests/*.4th を tiny-forth インタプリタで実行し、
# 出力 (標準出力 + 標準エラー) を tests/*.expected と照合する。
cd "$(dirname "$0")" || exit 1

fail=0
total=0
for f in tests/*.4th; do
  base=$(basename "$f" .4th)
  total=$((total + 1))

  # インタプリタで実行 (出力は tests/$base.out へ)
  if ! ./tiny-forth "$f" > "tests/$base.out" 2>&1; then
    echo "FAIL $base (interpreter exited non-zero)"
    sed 's/^/    /' "tests/$base.out"
    fail=$((fail + 1))
    continue
  fi

  # 期待値と比較
  if diff -u "tests/$base.expected" "tests/$base.out" > "tests/$base.diff" 2>&1; then
    echo "ok   $base"
  else
    echo "FAIL $base"
    sed 's/^/    /' "tests/$base.diff"
    fail=$((fail + 1))
  fi
done

echo "-----"
echo "$((total - fail))/$total passed"
[ $fail -eq 0 ]
