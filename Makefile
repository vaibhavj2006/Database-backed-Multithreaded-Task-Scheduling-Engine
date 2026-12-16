all:
	g++ -std=c++17 -Wall -pthread engine.cpp -o engine `pkg-config --cflags --libs mysqlclient`

clean:
	rm -f engine
