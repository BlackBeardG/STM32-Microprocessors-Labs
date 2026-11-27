#include <stdint.h>
#include <stdbool.h>
#include <string.h>
#include <stdio.h>

#include "platform.h"
#include "uart.h"
#include "queue.h"
#include "gpio.h"
#include "delay.h"
#include "timer.h"

#define PASSWORD "1234"
#define UART_BUFFER_SIZE 32
#define AEM_BUFFER_SIZE 16

#define DHT_PIN     PB_13
#define LED_PIN     PA_10
#define TOUCH_PIN   PC_4

char uart_input_buffer[UART_BUFFER_SIZE];
char aem_buffer[AEM_BUFFER_SIZE];

Queue rx_queue;

volatile char menu_command = 0;

uint8_t print_interval = 2;         // se defterolepta (2s ews 10s)
uint8_t display_mode = 0;           // 0: temp only, 1: humidity only, 2: both

float last_temp = 0.0f, last_hum = 0.0f;
uint8_t mode = 0; // 0 = Normal Mode A, 1 = Alert Mode B
uint8_t profile_change_count = 0;
uint8_t recovery_counter = 0;
uint8_t panic_counter = 0;
uint8_t touch_press_count = 0;
bool touch_event = false;

uint32_t elapsed_ms = 0;

//  DHT11 
int dht11_read(float *temp, float *hum) {
    uint8_t data[5] = {0};

    gpio_set_mode(DHT_PIN, Output);
    gpio_set(DHT_PIN, 0);
    delay_ms(18);
    gpio_set(DHT_PIN, 1);
    delay_us(30);
    gpio_set_mode(DHT_PIN, Input);

    uint32_t timeout = 0;
    while (!gpio_get(DHT_PIN)) {
        if (++timeout > 200) return -1;
    }

    timeout = 0;
    while (gpio_get(DHT_PIN)) {
        if (++timeout > 200) return -2;
    }

    for (int i = 0; i < 5; i++) {
        for (int j = 0; j < 8; j++) {
            timeout = 0;
            while (!gpio_get(DHT_PIN)) {
                if (++timeout > 120) return -3;
            }

            delay_us(35);

            data[i] <<= 1;
            if (gpio_get(DHT_PIN)) {
                data[i] |= 1;
            }

            timeout = 0;
            while (gpio_get(DHT_PIN)) {
                if (++timeout > 120) return -4;
            }
        }
    }

    if (data[4] != (data[0] + data[1] + data[2] + data[3])) {
        return -5;
    }

    *hum = data[0] + data[1] / 10.0;
    *temp = data[2] + data[3] / 10.0;

    return 0;
}

//  TOUCH ISR 
void touch_isr(int status) {
	(void) status;
    touch_event = true;
}

// UART RX ISR 
void uart_rx_isr(uint8_t rx) {
    if (rx >= 0x00 && rx <= 0x7F) {
        if (rx == 'a' || rx == 'b' || rx == 'c' || rx == 'd') {
            menu_command = rx;
        } else if (rx == 's') {
            menu_command = 's';
        } else {
            queue_enqueue(&rx_queue, rx);
        }
    }
}

//  TIMER CALLBACK 
void timer_callback(void) {
    elapsed_ms++;
}

// PASSWORD CHECK 
void wait_for_password(void) {
    while (1) {
        uart_print("\r\nDwse kwdiko: ");
        memset(uart_input_buffer, 0, UART_BUFFER_SIZE);

        uint8_t index = 0;
        char c;

        while (1) {
            while (!queue_dequeue(&rx_queue, (uint8_t*)&c)) __WFI();

            if (c == '\r' || c == '\n') {
                uart_print("\r\n");
                break;
            }

            if (index < UART_BUFFER_SIZE - 1) {
                uart_input_buffer[index++] = c;
                uart_tx(c);
            }
        }

        if (strcmp(uart_input_buffer, PASSWORD) == 0) {
            uart_print("Kwdiikos egkrithike.\r\n");
            break;
        } else {
            uart_print("Lathos kwdikos. Ksana.\r\n");
        }
    }
}

//  AEM INPUT
void get_aem(void) {
    uart_print("Dwse to AEM sou: ");
    memset(aem_buffer, 0, AEM_BUFFER_SIZE);

    uint8_t index = 0;
    char c;

    while (1) {
        while (!queue_dequeue(&rx_queue, (uint8_t*)&c)) __WFI();

        if (c == '\r' || c == '\n') {
            uart_print("\r\n");
            break;
        }

        if (index < AEM_BUFFER_SIZE - 1) {
            aem_buffer[index++] = c;
            uart_tx(c);
        }
    }

    uart_print("AEM apothikeutike: ");
    uart_print(aem_buffer);
    uart_print("\r\n");
}

//  MENU 
void print_menu(void) {
    uart_print("\r\n=== Perivallontiko Systima ===\r\n");
    uart_print("Epiloges:\r\n");
    uart_print("a: Auxisi suxnotitas anagnwsis kata 1s (min 2s)\r\n");
    uart_print("b: Meiwsi suxnotitas anagnwsis kata 1s (max 10s)\r\n");
    uart_print("c: Enallagi emfanishs: Thermokrasia / Ugrasia / Kai ta duo\r\n");
    uart_print("d: Ektupwsi teleutaiwn timwn kai katastasis\r\n");
    uart_print("s: Ektupwsi status tou sustimatos\r\n");
}

void handle_menu_command(void) {
    char msg[64];

    switch (menu_command) {
        case 'a':
            if (print_interval > 2) {
                print_interval--;
                snprintf(msg, sizeof(msg), "\r\n[DEBUG] Neo diastima: %ds\r\n", print_interval);
                uart_print(msg);
            } else {
                uart_print("\r\n[DEBUG] Print interval einai idi sto elaxisto (2s)\r\n");
            }
            break;

        case 'b':
            if (print_interval < 10) {
                print_interval++;
                snprintf(msg, sizeof(msg), "\r\n[DEBUG] Neo diastima: %ds\r\n", print_interval);
                uart_print(msg);
            } else {
                uart_print("\r\n[DEBUG] Print interval einai idi sto megisto (10s)\r\n");
            }
            break;

        case 'c':
            display_mode = (display_mode + 1) % 3;
            break;

        case 'd': {
            snprintf(msg, sizeof(msg),
                     "\r\nTeleutaia:\r\nTemp: %.1fC\r\nHum: %.1f%%\r\nMode: %s\r\n",
                     last_temp, last_hum, mode == 0 ? "Normal" : "Alert");
            uart_print(msg);
        } break;

        case 's': {
            snprintf(msg, sizeof(msg),
                     "\r\nSTATUS\r\nKatastasi: %s\r\ntemp:%.1f C\r\nUgrasia:%.1f %%\r\nAllages:%d\r\n",
                     mode == 0 ? "Normal (Mode A)" : "Alert (Mode B)",
                     last_temp, last_hum, profile_change_count);
            uart_print(msg);
        } break;
    }

    menu_command = 0;
}

int main(void) {
    uart_init(115200);
    uart_set_rx_callback(uart_rx_isr);
    uart_enable();
    queue_init(&rx_queue, 128);
    __enable_irq();

    timer_init(1000);
    timer_set_callback(timer_callback);
    timer_enable();

    gpio_set_mode(DHT_PIN, Input);
    gpio_set_mode(LED_PIN, Output);
    gpio_set(LED_PIN, 0);
    gpio_set_mode(TOUCH_PIN, PullDown);
    gpio_set_trigger(TOUCH_PIN, Rising);
    gpio_set_callback(TOUCH_PIN, touch_isr);

    wait_for_password();
    get_aem();
    print_menu();

    uint32_t last_time = elapsed_ms;
char msg1[64];
    while (1) {
        if (menu_command) handle_menu_command();

        if (touch_event) {
					 
            touch_event = false;
            mode ^= 1;
						uart_print("patithike");
            profile_change_count++;
            touch_press_count++;
					snprintf(msg1, sizeof(msg1),
                     "\r\n %u \r\n",
                     touch_press_count);
            uart_print(msg1);

            if (touch_press_count % 3 == 0 && strlen(aem_buffer) >= 2) {
                uint8_t len = strlen(aem_buffer);
                uint8_t last = aem_buffer[len - 1] - '0';
                uint8_t second_last = aem_buffer[len - 2] - '0';
                uint8_t sum = last + second_last;
                if (sum >= 2 && sum <= 10) print_interval = sum;
            }
        }
					
        if (elapsed_ms - last_time >= print_interval * 1000) {
            last_time = elapsed_ms;
            float t, h;
            if (dht11_read(&t, &h) == 0) {
                last_temp = t;
                last_hum = h;

                char msg[64];
                if (display_mode == 0)
                    snprintf(msg, sizeof(msg), "\r\nTemp: %.1fC\r\n", t);
                else if (display_mode == 1)
                    snprintf(msg, sizeof(msg), "\r\nHumidity: %.1f%%\r\n", h);
                else
                    snprintf(msg, sizeof(msg), "\r\nTemp: %.1fC | Hum: %.1f%%\r\n", t, h);
                uart_print(msg);

                if(mode==1){
                    if (t > 25.0f || h > 60.0f) {
                        gpio_toggle(LED_PIN);
                        recovery_counter = 0;
                    } else {
                        recovery_counter++;
                        if (recovery_counter >= 5)
                            gpio_set(LED_PIN, 0);
                    }}

                    if (t > 35.0f || h > 80.0f) {
                        panic_counter++;
                        if (panic_counter >= 3) {
                            uart_print("\r\nPANIC RESET: Temp > 35C or Hum > 80%!\r\n");
                            NVIC_SystemReset();
                        }
                    }
                
            }
        }

        __WFI();
    }
}