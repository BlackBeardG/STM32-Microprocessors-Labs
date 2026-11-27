.global calculate_mod7_sum
.p2align 2
.type calculate_mod7_sum,%function
	.data
	.global result1
result1: .word 0   //thesi mnimis gia tin apothikeusi tis timis
.text	
calculate_mod7_sum:
    PUSH {R1-R3, LR}
    MOV R1, R0                

sum_digits:
.fnstart
    CMP R1, #9				// an einai <= 9 teleiwnei
    BLE mod7_loop
    MOV R2, #0				//R2 = athroisma
sum_loop:
    CMP R1, #0
    BEQ sum_digits
    MOV R3, #10              //vazo to r3=10 gia na boro na kano ta mul meta
    UDIV R4, R1, R3          // R4 = R1 / 10
    MUL R5, R4, R3           //R5 = (R1 / 10) * 10
    SUB R6, R1, R5           //R6 = R1 % 10
    ADD R2, R2, R6            //prosthetoume to psifio
    MOV R1, R4               // nea timi gia to epomeno loop
    B sum_loop

mod7_loop:
    CMP R2, #9				//elegxos gia mono psifio
    BLE done
    MOV R3, #7
    UDIV R4, R2, R3          // R4 = R2 / 7
    MUL R5, R4, R3           //R5 = (R2 / 7) * 7
    SUB R2, R2, R5           //R2 = R2 % 7
    B mod7_loop

done:
    MOV R0, R2               //metakinisi sto r0 prokimenou na gini return
	LDR R1, =result1       // vazi na dixni sto result1
    STR R0, [R1]			//apothikeui tin timi tou r0 sti dieuthinsi tou r1
    POP {R1-R3, LR}
    BX LR
.fnend