all : rpc_client rpc_server

rpc_client : rpc_client.cc ../../common/etcd.cc ../../common/log.cc ../../common/util.cc ../../common/brpc.cc  ../../demo/brpc/cal.pb.cc
	g++ -o $@ $^ -std=c++17 -lbrpc -lleveldb -lprotobuf -lpthread -ldl -lssl -lcrypto -lspdlog -lfmt -lgflags -ljsoncpp -lcpprest -letcd-cpp-api
rpc_server : rpc_server.cc ../../common/etcd.cc ../../common/log.cc ../../common/util.cc ../../common/brpc.cc  ../../demo/brpc/cal.pb.cc
	g++ -o $@ $^ -std=c++17 -lbrpc -lleveldb -lprotobuf -lpthread -ldl -lssl -lcrypto -lspdlog -lfmt -lgflags -ljsoncpp -lcpprest -letcd-cpp-api

.PHONY : clean
clean :
	rm -f rpc_client rpc_server