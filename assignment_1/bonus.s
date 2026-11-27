.global calculate_checksum
.p2align 2
.type calculate_checksum,%function
	.data
	.global result3
result3: .word 0   //thesi mnimis gia tin apothikeusi tis timis
.text	
calculate_checksum:
.fnstart
    PUSH {R1, R2, LR}

    MOV R1, R0                // String pointer
    MOV R0, #0               //Checksum=0

checksum_loop:
    LDRB R2, [R1], #1		//fortosi apo to string kai metakinisi  tou deikti kata 1
    CMP R2, #0				//elegxos gia 0
    BEQ done	
    EOR R0, R0, R2				 //XOR to checksum
    B checksum_loop

done:
LDR R1, =result3       // vazi na dixni sto result3
    STR R0, [R1]		//apothikeui tin timi tou r0 sti dieuthinsi tou r1
    POP {R1, R2, LR}
    BX LR
.fnend