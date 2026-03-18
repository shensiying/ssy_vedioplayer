all : registry discovery

registry : registry.cc ../../common/etcd.cc ../../common/log.cc ../../common/util.cc
	g++  $^ -o $@ -std=c++17 -lfmt -lspdlog -ljsoncpp -lcpprest -letcd-cpp-api

discovery : discovery.cc ../../common/etcd.cc ../../common/log.cc ../../common/util.cc
	g++  $^ -o $@ -std=c++17 -lfmt -lspdlog -ljsoncpp -lcpprest -letcd-cpp-api
