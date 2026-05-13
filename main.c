#include <neorv32.h>

#define AHT10_ADDR 0x38

// =======================================================================
// HÀM GIAO TIẾP UART
// =======================================================================
void uart_print(char *s) {
    while (*s) { neorv32_uart0_putc(*s++); }
}

void uart_print_int(uint32_t n) {
    char buf[11];
    int i = 0;
    if (n == 0) { 
        buf[i++] = '0'; 
    } else {
        while (n > 0) {
            buf[i++] = (n % 10) + '0';
            n /= 10;
        }
    }
    while (i > 0) { neorv32_uart0_putc(buf[--i]); }
}

void uart_print_int_aligned(uint32_t n) {
    char buf[11];
    int i = 0;
    if (n == 0) { 
        buf[i++] = '0'; 
    } else {
        while (n > 0) {
            buf[i++] = (n % 10) + '0';
            n /= 10;
        }
    }
    int padding = 3 - i;
    while (padding-- > 0) { neorv32_uart0_putc(' '); }
    while (i > 0) { neorv32_uart0_putc(buf[--i]); }
}

// =======================================================================
// HÀM TIỆN ÍCH I2C (WRAPPER CHO NEORV32)
// =======================================================================
void delay_nop(uint32_t loops) {
    for (volatile uint32_t i = 0; i < loops; i++) { 
        __asm__ volatile ("nop"); 
    }
}

// Hàm ghi 1 byte ra bus I2C
void i2c_write_byte(uint8_t val) {
    uint8_t data = val;
    neorv32_twi_transfer(&data, 0); 
}

// Hàm đọc 1 byte từ bus I2C
uint8_t i2c_read_byte(int ack) {
    uint8_t data = 0xFF; 
    neorv32_twi_transfer(&data, ack); 
    return data;
}

// =======================================================================
// HÀM GIAO TIẾP AHT10
// =======================================================================
void aht10_init(void) {
    // Cài đặt bộ chia clock để giảm tốc độ I2C xuống mức an toàn
    neorv32_twi_setup(3, 15, 0); 
    neorv32_twi_enable();
    
    delay_nop(4000000); // Chờ AHT10 ổn định nguồn

    // Soft Reset
    neorv32_twi_generate_start();
    i2c_write_byte((AHT10_ADDR << 1) | 0); 
    i2c_write_byte(0xBA); 
    neorv32_twi_generate_stop();
    delay_nop(2000000); 

    // Calibrate
    neorv32_twi_generate_start();
    i2c_write_byte((AHT10_ADDR << 1) | 0); 
    i2c_write_byte(0xE1);                  
    i2c_write_byte(0x08);
    i2c_write_byte(0x00);
    neorv32_twi_generate_stop();
    delay_nop(2000000); 
}

void aht10_read(int32_t *temp_10, uint32_t *humi_10) {
    // 1. Kích hoạt đo
    neorv32_twi_generate_start();
    i2c_write_byte((AHT10_ADDR << 1) | 0); 
    i2c_write_byte(0xAC);                  
    i2c_write_byte(0x33);
    i2c_write_byte(0x00);
    neorv32_twi_generate_stop();

    // 2. Chờ đo xong (~100ms)
    delay_nop(6000000);

    // 3. Đọc 6 byte dữ liệu từ cảm biến
    uint8_t raw_out[6];
    neorv32_twi_generate_start();
    i2c_write_byte((AHT10_ADDR << 1) | 1); 
    
    for (int i = 0; i < 6; i++) {
        int mack = (i < 5) ? 1 : 0; // Gửi ACK, byte cuối gửi NACK
        raw_out[i] = i2c_read_byte(mack);
    }
    neorv32_twi_generate_stop();

    // 4. Giải mã dữ liệu
    uint32_t h_raw = ((uint32_t)raw_out[1] << 12) | ((uint32_t)raw_out[2] << 4) | (raw_out[3] >> 4);
    uint32_t t_raw = (((uint32_t)(raw_out[3] & 0x0F)) << 16) | ((uint32_t)raw_out[4] << 8) | raw_out[5];

    // 5. Tính toán
    *humi_10 = (uint32_t)(((uint64_t)h_raw * 1000) >> 20); 
    *temp_10 = (int32_t)(((uint64_t)t_raw * 2000) >> 20) - 500;
}

// =======================================================================
// CHƯƠNG TRÌNH CHÍNH
// =======================================================================
int main() {
    neorv32_uart0_setup(19200, 0);
    neorv32_gpio_port_set(0);
    
    aht10_init();

    // In giao diện
    uart_print("\r\n==============================================================================\r\n");
    uart_print("       HE THONG DO KHOANG CACH & NHIET DO DO AM (NEORV32 - AHT10)       \r\n");
    uart_print("==============================================================================\r\n");

    while (1) {
        volatile uint32_t count = 0;
        volatile int timeout = 200000;
        int32_t temp_10 = 0;
        uint32_t humi_10 = 0;

        // Đọc cảm biến AHT10
        aht10_read(&temp_10, &humi_10);

        // Phát xung siêu âm
        neorv32_gpio_pin_set(0, 0);
        delay_nop(200);
        neorv32_gpio_pin_set(0, 1);
        delay_nop(500); 
        neorv32_gpio_pin_set(0, 0);

        // Chờ tín hiệu Echo
        while (!(neorv32_gpio_port_get() & 0x02)) {
            if (timeout-- <= 0) break;
        }

        if (timeout > 0) {
            while (neorv32_gpio_port_get() & 0x02) {
                count++;
                if (count > 1000000) break; 
            }

            uint32_t distance = count / 110; 

            if (distance > 0 && distance < 400) { 
                // In Khoảng cách
                uart_print("[*] Khoang cach: ");
                uart_print_int_aligned(distance);
                uart_print(" cm | ");

                // In Nhiệt độ
                uart_print("Nhiet do: ");
                if (temp_10 < 0) {
                    uart_print("-");
                    temp_10 = -temp_10;
                }
                uart_print_int(temp_10 / 10);
                uart_print(".");
                uart_print_int(temp_10 % 10);
                uart_print(" C | ");

                // In Độ ẩm
                uart_print("Do am: ");
                uart_print_int(humi_10 / 10);
                uart_print(".");
                uart_print_int(humi_10 % 10);
                uart_print(" % | ");

                // In Cảnh báo và cập nhật LED
                uart_print("Trang thai: ");
                if (distance < 10) {
                    uart_print("NGUY HIEM (DO)  \r\n");
                    neorv32_gpio_pin_set(1, 1); 
                    neorv32_gpio_pin_set(2, 0); 
                    neorv32_gpio_pin_set(3, 0);
                } else if (distance <= 30) {
                    uart_print("CANH BAO  (VANG)\r\n");
                    neorv32_gpio_pin_set(1, 0); 
                    neorv32_gpio_pin_set(2, 1); 
                    neorv32_gpio_pin_set(3, 0);
                } else {
                    uart_print("AN TOAN   (XANH)\r\n");
                    neorv32_gpio_pin_set(1, 0); 
                    neorv32_gpio_pin_set(2, 0); 
                    neorv32_gpio_pin_set(3, 1);
                }
            } else {
                uart_print("[!] Ngoai pham vi do!                                                         \r\n");
                neorv32_gpio_pin_set(1, 0); neorv32_gpio_pin_set(2, 0); neorv32_gpio_pin_set(3, 0);
            }
        } else {
            uart_print("[!] Loi: Khong nhan duoc tin hieu Echo!                                       \r\n");
            neorv32_gpio_pin_set(1, 0); neorv32_gpio_pin_set(2, 0); neorv32_gpio_pin_set(3, 0);
        }

        delay_nop(3000000);
    }
    return 0;
}