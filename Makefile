CXX      = g++
CXXFLAGS = -std=c++17 -Wall -Wextra -O2
OBJ      = formula.o normais.o argumento.o

all: questao1 questao2 testes

questao1: questao1.o $(OBJ)
	$(CXX) $(CXXFLAGS) -o $@ $^

questao2: questao2.o $(OBJ)
	$(CXX) $(CXXFLAGS) -o $@ $^

testes: testes.o $(OBJ)
	$(CXX) $(CXXFLAGS) -o $@ $^

%.o: %.cpp logica.hpp
	$(CXX) $(CXXFLAGS) -c $<

test: testes
	./testes

clean:
	rm -f *.o questao1 questao2 testes

.PHONY: all test clean
