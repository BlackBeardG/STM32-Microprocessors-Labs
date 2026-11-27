.global calculate_hash
.p2align 2
.type calculate_hash,%function
.data
digit_table:       .word 5, 12, 7, 6, 4, 11, 6, 3, 10, 23   //times gia kathe psifio 0-9
	.global result0
result0: .word 0   //thesi mnimis gia tin apothikeusi tis timis
.text	
calculate_hash:
.fnstart
    PUSH {R1-R7, LR}			//push ta registers kai to LR sti stiva

    MOV R1, R0               
    MOV R2, #0               // R2 =  mikos tis leksis	
length_loop:
    LDRB R3, [R1], #1		//fortosi apo to string kai metakinisi  tou deikti kata 1
    CMP R3, #0				//elegxos gia telos toy string 
    BEQ length_done
    ADD R2, R2, #1			//auksisi mikous
    B length_loop

length_done:
    MOV R4, R2                 // R4 = mikos
	 LDR R5, =digit_table		//fortosi tis dieythinsis tou pinaka
    MOV R1, R0                // reset tou deikti tou string
process_loop:
    LDRB R3, [R1], #1		//fortosi apo to string kai metakinisi  tou deikti kata 1
    CMP R3, #0				// an teliose to string, apothikeusi hash
    BEQ done

    CMP R3, #'A'		//elegxos an den einai kefalaio gia na pai sto not_upper
    BLT not_upper
    CMP R3, #'Z'
    BGT not_upper
    LSL R6, R3, #1			//pollaplasiasmos me 2 (ASCII * 2)
    ADD R4, R4, R6			// prosthesi sto hash
    B process_loop
not_upper:
    CMP R3, #'a'		//elegxos an den einai mikro gia na pai sto not_lower
    BLT not_lower
    CMP R3, #'z'		//elegxos an den einai mikro gia na pai sto not_lower
    BGT not_lower
    SUB R6, R3, #'a'		//diafora apo 'a'
    MUL R6, R6, R6			//tetragwno tis diaforas
    ADD R4, R4, R6			//prosthesi sto hash
    B process_loop
not_lower:
    CMP R3, #'0'			//elegxos an den einai psifio
    BLT process_loop
    CMP R3, #'9'			//elegxos an den einai psifio
    BGT process_loop
    SUB R6, R3, #'0'			//metatropi se arithmo ston ASCII
    LDR R7, [R5, R6, LSL #2]  //fortosi ston R7 toy stoixeioy pou einai sthn diefthinsh toy [r5] + r6 epi 4bits
	ADD R4, R4, R7				//prosthesi sto hash
    B process_loop

done:
    MOV R0, R4                //metakinisi sto r0 prokimenou na gini return
	LDR R1, =result0        // vazi na dixni sto result0
    STR R0, [R1]			//apothikeui tin timi tou r0 sti dieuthinsi tou r1
    POP {R1-R7, LR}
    BX LR
.fnend