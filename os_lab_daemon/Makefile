daemon.out : main.o error.o
	gcc main.o error.o -o daemon

main.o :
	gcc main.c -c

error.o : error.c apue.h
	gcc error.c -c

clean :
	rm -f *.out *.o
	
