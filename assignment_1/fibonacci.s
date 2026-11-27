.global calculate_fibonacci
.p2align 2	
.type calculate_fibonacci,%function
	.data
	.global result2
result2: .word 0   //thesi mnimis gia tin apothikeusi tis timis
.text	
	
calculate_fibonacci:
.fnstart
    PUSH {R1, R2, LR}

    CMP R0, #0			//elegxos an  einai iso me 0
    BEQ fib_zero
    CMP R0, #1
    BEQ fib_one   //elegxos an  einai iso me 1

    SUB R1, R0, #1
    MOV R0, R1
    BL calculate_fibonacci			// kali tin fib(n-1)
    MOV R1, R0
    SUB R0, R0, #1
    BL calculate_fibonacci			// kali fib(n-2)
    ADD R0, R0, R1					// teliko fib(n)
    POP {R1, R2, LR}
    BX LR

fib_zero:
    MOV R0, #0			 //fib(0) = 0
    POP {R1, R2, LR}
    BX LR

fib_one:
    MOV R0, #1        // fib(1) = 1
	LDR R1, =result2       /// vazi na dixni sto result2
    STR R0, [R1]			//apothikeui tin timi tou r0 sti dieuthinsi tou r1
    POP {R1, R2, LR}
    BX LR
	.fnend