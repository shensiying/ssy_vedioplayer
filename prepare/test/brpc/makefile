.PHONY : all
all : client server

client : client.cc ../../common/brpc.cc ../../common/log.cc ../../demo/brpc/cal.pb.cc
	g++ -o $@ $^ -std=c++17 -lbrpc -lleveldb -lprotobuf -lpthread -ldl -lssl -lcrypto -lspdlog -lfmt -lgflags

server : server.cc ../../common/brpc.cc ../../common/log.cc ../../demo/brpc/cal.pb.cc
	g++ -o $@ $^ -std=c++17 -lbrpc -lleveldb -lprotobuf -lpthread -ldl -lssl -lcrypto -lspdlog -lfmt -lgflags