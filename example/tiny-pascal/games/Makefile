# games/ - Tiny Pascal ports of the tiny-basic animations
#   make run       digital rain
#   make star      starfield (parallax)
#   make fire      fireworks (particle burst)
#   make shoot     shooter (シューティングゲーム)
#   make all-c     convert all three to C and compile them
#   make clean
#
# Run these from this games/ directory (the compiler is ../tiny-pascal).

.PHONY: all run star fire shoot run-c star-c fire-c shoot-c all-c clean

all: run

run: run-c
	./digitalrain

run-c:
	../tiny-pascal digitalrain.pas
	g++ -o digitalrain digitalrain.c

star: star-c
	./starfield

star-c:
	../tiny-pascal starfield.pas
	g++ -o starfield starfield.c

fire: fire-c
	./fireworks

fire-c:
	../tiny-pascal fireworks.pas
	g++ -o fireworks fireworks.c

shoot: shoot-c
	./shooter

shoot-c:
	../tiny-pascal shooter.pas
	g++ -o shooter shooter.c

all-c: run-c star-c fire-c shoot-c

clean:
	rm -f digitalrain starfield fireworks shooter digitalrain.c starfield.c fireworks.c shooter.c
