all : get put dir_get dir_put

get:get.cc
	g++ -std=c++17 $^ -o $@ -lcpprest -letcd-cpp-api
put:put.cc
	g++ -std=c++17 $^ -o $@ -lcpprest -letcd-cpp-api

dir_get:dir_get.cc
	g++ -std=c++17 $^ -o $@ -lcpprest -letcd-cpp-api
dir_put:dir_put.cc
	g++ -std=c++17 $^ -o $@ -lcpprest -letcd-cpp-api

clean:
	rm -rf get put dir_get dir_put