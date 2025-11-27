FLAGS := -O3
OUT := target/libcarsi.a
CC := cc
AR := ar

all: ${OUT}

install: ${OUT}
	sudo cp ${OUT} /usr/local/lib
	sudo cp carsi.h /usr/local/include

${OUT}: target/carsi.o target
	${AR} -rcs $@ $<

target/%.o: %.c target
	${CC} -c -o $@ $< ${FLAGS}

target:
	mkdir target
