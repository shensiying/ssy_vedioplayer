all: publish subscribe 

publish : publish.cc
	g++ -std=c++17 $^ -o $@ -lamqpcpp -lev -lpthread
subscribe : subscribe.cc
	g++ -std=c++17 $^ -o $@ -lamqpcpp -lev -lpthread