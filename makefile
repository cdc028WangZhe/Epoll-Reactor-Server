Epoll_Server:Epoll_Server.cpp
	g++ -o $@ $^ -std=c++11 -lpthread
.PHONY:clean
clean:
	rm Epoll_Server
