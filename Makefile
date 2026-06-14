# ************************************************************************************ #
#                                                                                      #
#                                                       :::::::::: :::::::::   ::::::: #
#    Makefile                                          :+:        :+:    :+: :+:    :+ #
#                                                     +:+        +:+    +:+ +:+        #
#    By: flaviobc <github.com/GitFlaviobc>           :#::+::#   +#++:++#+  +#+         #
#                                                   +#+        +#+    +#+ +#+          #
#    Created: 2026/06/12 17:43:06 by flaviobc      #+#        #+#    #+# #+#    #+#    #
#    Updated: 2026/06/13 17:07:19 by flaviobc     ###        #########   ########      #
#                                                                                      #
# ************************************************************************************ #

CXX      := c++
CXXFLAGS := -Wall -Wextra -Werror -std=c++17

OBJ_DIR  := obj
BIN_DIR  := bin

SRCS     := src/array.cpp \
            src/function.cpp \
            src/gcd.cpp \
            src/get_holds.cpp \
            src/hash.cpp \
            src/move.cpp \
            src/nullopt.cpp \
            src/optional.cpp \
            src/pair.cpp \
            src/sharedptr.cpp \
            src/stringview.cpp \
            src/transform.cpp \
            src/umap.cpp \
            src/variant.cpp \
            src/vector.cpp \
            src/visit.cpp

# Transforma 'src/array.cpp' em 'obj/src/array.o'
OBJS     := $(patsubst %.cpp, $(OBJ_DIR)/%.o, $(SRCS))

# Transforma 'src/array.cpp' em 'bin/array' (nome do executável)
BINS     := $(patsubst src/%.cpp, $(BIN_DIR)/%, $(SRCS))

# O alvo 'all' agora depende de TODOS os executáveis
all: $(BINS)

# Regra para linkar cada executável individualmente a partir do seu arquivo .o
$(BIN_DIR)/%: $(OBJ_DIR)/src/%.o
	@mkdir -p $(dir $@)
	$(CXX) $(CXXFLAGS) -o $@ $<

# Regra para compilar cada arquivo .cpp em um arquivo .o
$(OBJ_DIR)/%.o: %.cpp
	@mkdir -p $(dir $@)
	$(CXX) $(CXXFLAGS) -c $< -o $@

clean:
	rm -rf $(OBJ_DIR)

fclean: clean
	rm -rf $(BIN_DIR)

re: fclean all

.PHONY: all clean fclean re