# games/ のアニメーション
#   make run        デジタルレイン (インタプリタ)
#   make run-c      デジタルレイン (BASIC→C コンパイラ経由)
#   make star       星空スクロール (インタプリタ)
#   make star-c     星空スクロール (BASIC→C コンパイラ経由)
#   make fire       花火・爆発パーティクル (インタプリタ)
#   make fire-c     花火・爆発パーティクル (BASIC→C コンパイラ経由)
#   make shoot      シューティングゲーム (インタプリタ)
#   make shoot-c    シューティングゲーム (BASIC→C コンパイラ経由)
#   make clean

.PHONY: run run-c c star star-c fire fire-c shoot shoot-c clean

run:
	../tiny-basic digitalrain.bas

run-c:
	../tiny-basic-compiler digitalrain.bas
	cc -o digitalrain digitalrain.c
	./digitalrain

c: run-c

star:
	../tiny-basic starfield.bas

star-c:
	../tiny-basic-compiler starfield.bas
	cc -o starfield starfield.c
	./starfield

fire:
	../tiny-basic fireworks.bas

fire-c:
	../tiny-basic-compiler fireworks.bas
	cc -o fireworks fireworks.c
	./fireworks

shoot:
	../tiny-basic shooter.bas

shoot-c:
	../tiny-basic-compiler shooter.bas
	cc -o shooter shooter.c
	./shooter

clean:
	rm -f digitalrain digitalrain.c starfield starfield.c fireworks fireworks.c shooter shooter.c
