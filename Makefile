all	: nwcc.c nwcclex.c
	g++ -o nwcc -g nwcc.c nwcclex.c
	cp nwcc bin/.

nwcc	: nwcc.o nwcclex.o
	g++ -o nwcc -g  nwcc.o  nwcclex.o
	cp nwcc bin/.

nwcc.o	:	nwcc.c nwcc.h nwcclex.h
	./nwcc nwcc.n
	#indent nwcc.c
	g++ -c -g   nwcc.c 

nwcclex.o	:	nwcclex.c nwcclex.h nwcc.h
	g++ -c -g   nwcclex.c

nwcc.c		:	nwcc.n
	./nwcc nwcc.n
	#indent nwcc.c

nwcclex.c		:	nwcclex.n
	./nwcc nwcclex.n
	#indent nwcclex.c

.PHONY: test clean

test	: nwcc
	$(MAKE) -C tests test

clean	:
	rm -f nwcc.o
	rm -f nwcclex.o
	rm -f *~
	rm -f '#'*
