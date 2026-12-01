ROKIGL_CFLAGS=`roki-gl-config --cflags`
LINK=`roki-gl-config -l`
LINKCXX=`roki-gl-config -lcpp`

CC=gcc
CFLAGS=-ansi -Wall -O3 -funroll-loops ${ROKIGL_CFLAGS}

CXX=g++
CXXFLAGS=-std=c++17 -Wall -O3 -funroll-loops ${ROKIGL_CFLAGS}

%: %.c
	@$(CC) $(CFLAGS) -o $@ $< $(LINK)
%: %.cpp
	@$(CXX) $(CXXFLAGS) -o $@ $< $(LINKCXX)
clean :
	-@rm -f *.o *~ core *test
