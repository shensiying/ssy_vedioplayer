test:test.cc ../../common/mail.cc ../../common/log.cc
	g++ -std=c++17 $^ -o $@ -lpthread -lcurl -lssl -lcrypto -lspdlog -lgflags -lfmt -pthread


mail:mail.cc
	g++ -std=c++17 $^ -o $@ -lpthread -lcurl -lssl -lcrypto
.PHONY:clean
clean:
	rm -f mail