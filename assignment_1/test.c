

	#include <stdio.h>

	// dilosi sinartiseon apo Assembly
	extern int calculate_hash(char *str);
	extern int calculate_mod7_sum(int hash);
	extern int calculate_fibonacci(int n);
	extern int calculate_checksum(char *str);

	int main(void) {
			char input[100];
			int hash, mod7, fib, checksum;

			printf("===== Ypologismos Hash =====\n");
			printf("Doste ena string (megistos 99 xaraktires): ");
			scanf("%99s", input);

			// ===== upologismos Hash =====
			hash = calculate_hash(input);
			printf("Hash: %d\n", hash);

			// ===== ypologismos Mod7 =====
			mod7 = calculate_mod7_sum(hash);
			printf("Mod7: %d\n", mod7);

			// ===== ypologismos Fibonacci =====
			fib = calculate_fibonacci(mod7);
			printf("Fibonacci: %d\n", fib);

			// ===== ypologismos Checksum =====
			checksum = calculate_checksum(input);
			printf("Checksum (XOR): 0x%02X\n", checksum);

			while (1);  // gia na meni anixto to simulation
	}