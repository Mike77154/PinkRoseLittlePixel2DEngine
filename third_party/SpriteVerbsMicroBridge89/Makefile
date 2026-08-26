CC ?= cc
CFLAGS ?= -std=c89 -pedantic-errors -Wall -Wextra -Werror

INCS = -Iinclude \
 -I../SpriteVerbs89/include -I../SpriteAsset89/include \
 -I../staticsprite89/include -I../imagesequencer89/include \
 -I../renlist89/include -I../tilecell89/include -I../GMSpritestrip89/include

SRCS = ../SpriteAsset89/src/spriteasset89.c \
 ../SpriteVerbs89/src/spriteverbs89.c \
 ../staticsprite89/src/staticsprite89.c \
 ../imagesequencer89/src/imagesequencer89.c \
 ../renlist89/src/renlist89.c \
 ../tilecell89/src/tilecell89.c \
 ../GMSpritestrip89/src/gmspritestrip89.c \
 src/spriteverbs_microbridge89.c

all: test

test: build/test_spriteverbs_microbridge89
	./build/test_spriteverbs_microbridge89

build/test_spriteverbs_microbridge89: $(SRCS) tests/test_spriteverbs_microbridge89.c
	mkdir -p build
	$(CC) $(CFLAGS) $(INCS) $(SRCS) tests/test_spriteverbs_microbridge89.c -o $@

clean:
	rm -rf build
