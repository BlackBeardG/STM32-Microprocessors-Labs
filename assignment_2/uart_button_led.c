#include "platform.h"
#include "uart.h"
#include "queue.h"
#include "gpio.h"
#include "timer.h"
#include "stm32f4xx.h"

#include <stdio.h>
#include <stdint.h>
#include <stdbool.h>
#include <string.h>

#define LED_PIN     PA_5
#define BUTTON_PIN  PC_13

#define CLK_FRE        24000000
#define TIMER_INTERVAL  (CLK_FRE/100)   // 100ms
#define BUFF_SIZE 128

Queue rx_queue;

char input_buffer[BUFF_SIZE];
uint8_t digit_index = 0;
bool processing = false;
bool blink_mode = false;

volatile bool led_locked = false;
volatile unsigned long button_press_count = 0;
volatile bool new_input_ready = false;
volatile bool repeat_mode = false;

volatile bool button_event = false;
volatile bool nextdigit_event = false;
volatile bool blink_200ms_flag = false;

void uart_rx_isr(uint8_t rx) {
    if (rx >= 0x00 && rx <= 0x7F) {
        if (processing && !new_input_ready) { // tin proti fora tha nai 0 to processing kai apo ton epomeno etsi tha ginete h diakopi
            new_input_ready = true;
        }
        queue_enqueue(&rx_queue, rx);
    }
}

void button_isr() {
    
    button_event = true;
}

void timer_isr(void) {
    static int counter_500ms = 0;
    static int counter_200ms = 0;

    if ( blink_mode) {
        counter_200ms++;
        if (counter_200ms >= 2) {
            counter_200ms = 0;
            blink_200ms_flag = true;
        }
    }

    counter_500ms++;
    if (counter_500ms >= 5) {
        counter_500ms = 0;
        nextdigit_event = true;
    }
}

void get_number_input() {
    char c;
    uint32_t index = 0;
    repeat_mode = false;

    uart_print("\r\nInput number: ");
    uart_print("\r\nInput: ");
    

    while (1) {
        while (!queue_dequeue(&rx_queue, (uint8_t*)&c))
            __WFI();

        if (c == 0x7F) {
            if (index > 0) {
                index--;
                uart_print("\b \b");
            }
        }
        else if (c == '\r' || c == '\n') {
            input_buffer[index] = '\0';
            uart_print("\r\n");

            if (index > 0 && input_buffer[index - 1] == '-') {
                repeat_mode = true;
                uart_print("Repeat mode\r\n");
            }

            new_input_ready = true;
            break;
        }
        else if (((c >= '0' && c <= '9') || c == '-') && index < BUFF_SIZE - 1) {
            input_buffer[index++] = c;
            uart_tx(c);
        }

        if (index >= BUFF_SIZE)
            uart_print("Stop trying to overflow my buffer! I resent that!\r\n");
    }
}

int main(void) {
    gpio_set_mode(LED_PIN, Output);
    gpio_set(LED_PIN, 0);

    gpio_set_mode(BUTTON_PIN, PullDown);
    gpio_set_trigger(BUTTON_PIN, Rising);
    gpio_set_callback(BUTTON_PIN, button_isr);

    queue_init(&rx_queue, 128);
    uart_init(115200);
    uart_set_rx_callback(uart_rx_isr);
    uart_enable();
		
		NVIC_SetPriority(EXTI15_10_IRQn, 1);   
		NVIC_SetPriority(USART2_IRQn,3);

    timer_init(TIMER_INTERVAL);
    timer_set_callback(timer_isr);
    timer_enable();
    __enable_irq();

    while (1) {
        if (!processing || new_input_ready) {
            get_number_input();
            digit_index = 0;
            blink_mode = false;
            processing = true;
            new_input_ready = false;
        }

        if (button_event) {
            button_event = false;
            button_press_count++;
            led_locked = !led_locked;

            char msg[64];
            snprintf(msg, sizeof(msg),
                     "\r\nInterrupt: Button pressed. LED %s. Count = %lu\r\n",
                     led_locked ? "locked" : "unlocked", button_press_count);
            uart_print(msg);
        }

        if (blink_200ms_flag) {
            blink_200ms_flag = false;
            gpio_toggle(LED_PIN);
        }

        if (nextdigit_event) {
            nextdigit_event = false;

            if (new_input_ready) {
                processing = false;
                blink_mode = false;
                continue;
            }

            char ch = input_buffer[digit_index];

            if (ch == '\0') {
                if (repeat_mode) {
                    digit_index = 0;
                    uart_print("\r\n Last digit - Loop again \r\n");
                } else {
                    uart_print("\r\nEnd of sequence. Waiting for new number...\r\n");
                    processing = false;
                    blink_mode = false;
                }
                continue;
            }

            if (ch < '0' || ch > '9') {// an den aniki to agnoo
                digit_index++;
                continue;
            }

            uint8_t digit = ch - '0';
            char msg[64];

            if (digit % 2 == 0) {
                if (!led_locked) {
									blink_mode = true;
									snprintf(msg, sizeof(msg), "\r\nDigit %d -> Blink LED", digit);
								} else {
								blink_mode = false;
								snprintf(msg, sizeof(msg), "\r\nDigit %d -> Skipped LED action (locked)", digit);
    }
            } else {
                blink_mode = false;
                if (!led_locked) {
                    gpio_toggle(LED_PIN);
                    snprintf(msg, sizeof(msg), "\r\nDigit %d -> Toggle LED", digit);
                } else {
                    snprintf(msg, sizeof(msg), "\r\nDigit %d -> Skipped LED action", digit);
                }
            }

            uart_print(msg);
            digit_index++;
        }
    }
}
