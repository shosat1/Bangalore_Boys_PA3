LEXFILE = Bangalore_Boys_PA3.l
YACCFILE = Bangalore_Boys_PA3.y
TRANS_SRC = Bangalore_Boys_PA3_translator.c
TRANS_HDR = Bangalore_Boys_PA3_translator.h
OUT = translator
CFLAGS = -std=c11 -O2 -Wall -Wextra -Wno-unused-parameter -Wno-unused-function

all: $(OUT)

$(OUT): Bangalore_Boys_PA3.tab.c lex.yy.c $(TRANS_SRC) $(TRANS_HDR)
	gcc $(CFLAGS) Bangalore_Boys_PA3.tab.c lex.yy.c $(TRANS_SRC) -o $(OUT)

Bangalore_Boys_PA3.tab.c: $(YACCFILE) $(TRANS_HDR)
	bison -d $(YACCFILE)

lex.yy.c: $(LEXFILE) $(TRANS_HDR)
	flex -o lex.yy.c $(LEXFILE)

clean:
	rm -f lex.yy.c Bangalore_Boys_PA3.tab.c Bangalore_Boys_PA3.tab.h $(OUT) *.o Bangalore_Boys_PA3_quads.out

.PHONY: all clean
