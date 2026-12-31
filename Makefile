CC = gcc
CFLAGS = -Wall -Wextra -g

all: stockmate

stockmate: src/main.c src/utils.c src/auth.c src/product.c src/sales.c src/purchase.c src/reports.c src/backup.c src/supplier.c
	$(CC) $(CFLAGS) -o stockmate src/main.c src/utils.c src/auth.c src/product.c src/sales.c src/purchase.c src/reports.c src/backup.c src/supplier.c

clean:
	rm -f stockmate