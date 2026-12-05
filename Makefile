# Nesktop: núcleo de emulação (biblioteca) + frontends (executáveis)
#
#   src/core/          componentes do NES  -> obj/libnescore.a
#   src/frontend-common/  código compartilhado pelos frontends (áudio com SDL2)
#   src/frontend-pge/  frontend de depuração com olcPixelGameEngine -> ./nesktop
#   src/frontend-qt/   frontend principal com Qt 6 -> ./nesktop-qt
#   third_party/       bibliotecas externas (visíveis apenas aos frontends)

TARGET    = nesktop
QT_TARGET = nesktop-qt

CXX = g++
AR  = ar

SRC_DIR = src
OBJ_DIR = obj

# -MMD -MP: gera obj/*.d com os headers incluídos, para que alterar um .h
# recompile todos os .cpp que dependem dele
COMMON_FLAGS = -std=c++17 -Wall -Wextra -g -O2 -MMD -MP -I$(SRC_DIR)

# Núcleo
CORE_FLAGS = $(COMMON_FLAGS)   # sem third_party: o núcleo não depende de bibliotecas externas
CORE_SRCS  = $(shell find $(SRC_DIR)/core -name '*.cpp')
CORE_OBJS  = $(CORE_SRCS:$(SRC_DIR)/%.cpp=$(OBJ_DIR)/%.o)
CORE_LIB   = $(OBJ_DIR)/libnescore.a

# Código comum dos frontends
SDL_CFLAGS  = $(shell pkg-config --cflags sdl2)
SDL_LIBS    = $(shell pkg-config --libs sdl2)
COMMON_SRCS = $(shell find $(SRC_DIR)/frontend-common -name '*.cpp')
COMMON_OBJS = $(COMMON_SRCS:$(SRC_DIR)/%.cpp=$(OBJ_DIR)/%.o)

# Frontend PGE
PGE_FLAGS  = $(COMMON_FLAGS) -isystem third_party
PGE_SRCS   = $(shell find $(SRC_DIR)/frontend-pge -name '*.cpp')
PGE_OBJS   = $(PGE_SRCS:$(SRC_DIR)/%.cpp=$(OBJ_DIR)/%.o)
PGE_LIBS   = -lX11 -lGL -lpthread -lpng -lstdc++fs

# Frontend Qt (as classes com Q_OBJECT passam pelo moc)
QT_CFLAGS   = $(shell pkg-config --cflags Qt6Widgets) -fPIC
QT_LIBS     = $(shell pkg-config --libs Qt6Widgets)
QT_MOC      = $(shell pkg-config --variable=libexecdir Qt6Core)/moc
QT_FLAGS    = $(COMMON_FLAGS) $(QT_CFLAGS)
QT_SRCS     = $(shell find $(SRC_DIR)/frontend-qt -name '*.cpp')
QT_OBJS     = $(QT_SRCS:$(SRC_DIR)/%.cpp=$(OBJ_DIR)/%.o)
QT_MOC_HDRS = $(shell grep -l Q_OBJECT $(SRC_DIR)/frontend-qt/*.h)
QT_MOC_OBJS = $(patsubst $(SRC_DIR)/frontend-qt/%.h,$(OBJ_DIR)/frontend-qt/moc_%.o,$(QT_MOC_HDRS))
QT_RCC      = $(shell pkg-config --variable=libexecdir Qt6Core)/rcc
QT_QRC      = $(SRC_DIR)/frontend-qt/resources/resources.qrc
QT_QRC_OBJ  = $(OBJ_DIR)/frontend-qt/qrc_resources.o

all: $(TARGET) $(QT_TARGET)

core: $(CORE_LIB)
pge:  $(TARGET)
qt:   $(QT_TARGET)

$(TARGET): $(PGE_OBJS) $(COMMON_OBJS) $(CORE_LIB)
	$(CXX) $(PGE_OBJS) $(COMMON_OBJS) $(CORE_LIB) -o $@ $(PGE_LIBS) $(SDL_LIBS)
	@echo "========================================"
	@echo "Build concluído! Executável: ./$(TARGET)"
	@echo "========================================"

$(QT_TARGET): $(QT_OBJS) $(QT_MOC_OBJS) $(QT_QRC_OBJ) $(COMMON_OBJS) $(CORE_LIB)
	$(CXX) $(QT_OBJS) $(QT_MOC_OBJS) $(QT_QRC_OBJ) $(COMMON_OBJS) $(CORE_LIB) -o $@ $(QT_LIBS) $(SDL_LIBS)
	@echo "Build concluído! Executável: ./$(QT_TARGET)"

$(CORE_LIB): $(CORE_OBJS)
	$(AR) rcs $@ $^

$(OBJ_DIR)/core/%.o: $(SRC_DIR)/core/%.cpp
	@mkdir -p $(dir $@)
	$(CXX) $(CORE_FLAGS) -c $< -o $@

$(OBJ_DIR)/frontend-common/%.o: $(SRC_DIR)/frontend-common/%.cpp
	@mkdir -p $(dir $@)
	$(CXX) $(COMMON_FLAGS) $(SDL_CFLAGS) -c $< -o $@

$(OBJ_DIR)/frontend-qt/moc_%.cpp: $(SRC_DIR)/frontend-qt/%.h
	@mkdir -p $(dir $@)
	$(QT_MOC) -I$(SRC_DIR) $< -o $@

# Recursos embutidos (ícones): o .cpp gerado depende do .qrc e dos arquivos listados nele
$(OBJ_DIR)/frontend-qt/qrc_resources.cpp: $(QT_QRC) $(wildcard $(SRC_DIR)/frontend-qt/resources/icons/*)
	@mkdir -p $(dir $@)
	$(QT_RCC) -name resources $< -o $@

$(OBJ_DIR)/frontend-qt/qrc_resources.o: $(OBJ_DIR)/frontend-qt/qrc_resources.cpp
	$(CXX) $(QT_FLAGS) -c $< -o $@

$(OBJ_DIR)/frontend-qt/moc_%.o: $(OBJ_DIR)/frontend-qt/moc_%.cpp
	$(CXX) $(QT_FLAGS) -c $< -o $@

$(OBJ_DIR)/frontend-qt/%.o: $(SRC_DIR)/frontend-qt/%.cpp
	@mkdir -p $(dir $@)
	$(CXX) $(QT_FLAGS) -c $< -o $@

$(OBJ_DIR)/frontend-pge/%.o: $(SRC_DIR)/frontend-pge/%.cpp
	@mkdir -p $(dir $@)
	$(CXX) $(PGE_FLAGS) -c $< -o $@

clean:
	rm -rf $(OBJ_DIR) $(TARGET) $(QT_TARGET)
	@echo "Arquivos de build limpos."

run: all
	./$(TARGET)

.PHONY: all core pge qt clean run
.SECONDARY: $(QT_MOC_HDRS:$(SRC_DIR)/frontend-qt/%.h=$(OBJ_DIR)/frontend-qt/moc_%.cpp)

-include $(CORE_OBJS:.o=.d) $(COMMON_OBJS:.o=.d) $(PGE_OBJS:.o=.d) $(QT_OBJS:.o=.d) $(QT_MOC_OBJS:.o=.d)
