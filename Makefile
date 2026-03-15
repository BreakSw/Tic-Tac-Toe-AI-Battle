all: client server

ttt.h ttt_clnt.c ttt_svc.c: ttt.x
	rpcgen -C ttt.x

client: client.c ttt_clnt.c
	gcc -o client client.c ttt_clnt.c -Wno-incompatible-function-pointer-types

server: server.c ttt_svc.c
	gcc -o server server.c ttt_svc.c -lcurl -Wno-incompatible-function-pointer-types

clean:
	rm -f client server ttt.h ttt_*.c *.o