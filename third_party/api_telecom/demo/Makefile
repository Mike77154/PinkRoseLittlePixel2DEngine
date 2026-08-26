CC ?= cc
CFLAGS ?= -std=c89 -Wall -Wextra -I..

all: demo

demo: demo_main.o demo_audio.o ../api_telecom.o
	$(CC) $(CFLAGS) -o demo demo_main.o demo_audio.o ../api_telecom.o

../api_telecom.o: ../api_telecom.c ../api_telecom.h
	$(CC) $(CFLAGS) -c ../api_telecom.c -o ../api_telecom.o

demo_main.o: demo_main.c ../api_telecom.h
	$(CC) $(CFLAGS) -c demo_main.c -o demo_main.o

demo_audio.o: demo_audio.c ../api_telecom.h ../api_telecom_bind.h
	$(CC) $(CFLAGS) -c demo_audio.c -o demo_audio.o

clean:
	rm -f demo *.o ../api_telecom.o

.PHONY: all clean
