CXX      = g++
CXXFLAGS = -std=c++17 -Wall -Wextra -g

TARGET   = analisador_semantico_tonto

# Arquivos gerados pelo Bison e Flex
GEN_SRCS = parser.cpp lexer.cpp
GEN_HDRS = tokens.h

# Arquivos fonte da aplicação (ajuste caso 'main' esteja dentro de outro .cpp)
APP_SRCS = main.cpp ast.cpp symbol_table.cpp error_handler.cpp semantic_analyzer.cpp
APP_HDRS = ast.h symbol_table.h error_handler.h semantic_analyzer.h

SRCS     = $(GEN_SRCS) $(APP_SRCS)
HDRS     = $(GEN_HDRS) $(APP_HDRS)

# Objetos correspondentes (.cpp -> .o) para compilação incremental
OBJS     = $(SRCS:.cpp=.o)

.PHONY: all run clean rebuild

all: $(TARGET)

# Gera parser.cpp e tokens.h a partir de parser.y
parser.cpp tokens.h: parser.y
	bison -d --defines=tokens.h parser.y -o parser.cpp

# Gera lexer.cpp a partir de lexer.l (depende de tokens.h já existir)
lexer.cpp: lexer.l tokens.h
	flex -o lexer.cpp lexer.l

# Garante que os headers gerados existam antes de compilar qualquer .cpp
$(OBJS): $(GEN_HDRS)

%.o: %.cpp $(HDRS)
	$(CXX) $(CXXFLAGS) -c $< -o $@

$(TARGET): $(OBJS)
	$(CXX) $(CXXFLAGS) $(OBJS) -o $(TARGET)

run: $(TARGET)
	./$(TARGET) exemplo.tonto

rebuild: clean all

clean:
	rm -f $(TARGET) $(OBJS) $(GEN_SRCS) $(GEN_HDRS) lex.yy.c