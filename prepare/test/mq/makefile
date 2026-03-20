all: publish subscribe 

publish : publish.cc ../../common/mq.cc ../../common/log.cc
	g++ -std=c++17 $^ -o $@ -lamqpcpp -lev -lpthread -lspdlog -lgflags -lfmt
subscribe : subscribe.cc ../../common/mq.cc ../../common/log.cc
	g++ -std=c++17 $^ -o $@ -lamqpcpp -lev -lpthread -lspdlog -lgflags -lfmt