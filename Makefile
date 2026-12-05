# Nome do executável final
TARGET = nesktop

# Compilador
CXX = g++

# Diretórios
SRC_DIR = src
INC_DIR = include
OBJ_DIR = obj

# Flags de compilação:
# -std=c++17: Padrão C++17 (recomendado para olcPixelGameEngine)
# -Wall -Wextra: Habilita avisos de compilação para código limpo
# -g -O2: Habilita símbolos de depuração e otimização
# -I$(INC_DIR): Ensina o compilador a procurar os headers (.h) na pasta include/
CXXFLAGS = -std=c++17 -Wall -Wextra -g -O2 -I$(INC_DIR)

# -MMD -MP: gera um obj/*.d por arquivo listando os headers incluídos,
# para que alterar um .h recompile todos os .cpp que dependem dele
DEPFLAGS = -MMD -MP

# Flags de Linkagem obrigatórias para o olcPixelGameEngine no Linux
LDLIBS = -lX11 -lGL -lpthread -lpng -lstdc++fs

# Lista todos os arquivos .cpp dentro da pasta src/
SRCS = $(wildcard $(SRC_DIR)/*.cpp)

# Converte os caminhos de 'src/arquivo.cpp' para 'obj/arquivo.o'
OBJS = $(patsubst $(SRC_DIR)/%.cpp, $(OBJ_DIR)/%.o, $(SRCS))

# Alvo principal (padrão ao rodar apenas `make`)
all: $(TARGET)

# Cria o executável final ligando todos os arquivos .o
$(TARGET): $(OBJS)
	$(CXX) $(OBJS) -o $@ $(LDLIBS)
	@echo "========================================"
	@echo "Build concluído! Executável: ./$(TARGET)"
	@echo "========================================"

# Regra para compilar cada .cpp em .o na pasta obj/
$(OBJ_DIR)/%.o: $(SRC_DIR)/%.cpp | $(OBJ_DIR)
	$(CXX) $(CXXFLAGS) $(DEPFLAGS) -c $< -o $@

# Cria o diretório obj/ caso ele não exista
$(OBJ_DIR):
	mkdir -p $(OBJ_DIR)

# Alvo utilitário para limpar os arquivos de build
clean:
	rm -rf $(OBJ_DIR) $(TARGET)
	@echo "Arquivos de build limpos."

# Alvo para compilar e executar direto (usando `make run`)
run: all
	./$(TARGET)

# Evita conflitos com arquivos de mesmo nome no sistema
.PHONY: all clean run

# Dependências de headers geradas pelo compilador
-include $(OBJS:.o=.d)
