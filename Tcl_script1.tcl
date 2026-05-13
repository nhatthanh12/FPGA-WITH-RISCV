set_location_assignment PIN_24 -to clk_i
set_location_assignment PIN_88 -to rstn_i
set_location_assignment PIN_10 -to uart0_txd_o
set_location_assignment PIN_23 -to uart0_rxd_i
set_location_assignment PIN_112 -to trig_o
set_location_assignment PIN_113 -to echo_i
set_location_assignment PIN_121 -to led_r_o
set_location_assignment PIN_120 -to led_y_o
set_location_assignment PIN_125 -to led_g_o

# Chân giao tiếp I2C cho cảm biến AHT10
set_location_assignment PIN_132 -to i2c_sda_io
set_location_assignment PIN_133 -to i2c_scl_io

# Thiết lập mức logic 3.3V cho tất cả các chân
set_instance_assignment -name IO_STANDARD "3.3-V LVCMOS" -to clk_i
set_instance_assignment -name IO_STANDARD "3.3-V LVCMOS" -to rstn_i
set_instance_assignment -name IO_STANDARD "3.3-V LVCMOS" -to uart0_txd_o
set_instance_assignment -name IO_STANDARD "3.3-V LVCMOS" -to uart0_rxd_i
set_instance_assignment -name IO_STANDARD "3.3-V LVCMOS" -to trig_o
set_instance_assignment -name IO_STANDARD "3.3-V LVCMOS" -to echo_i
set_instance_assignment -name IO_STANDARD "3.3-V LVCMOS" -to led_r_o
set_instance_assignment -name IO_STANDARD "3.3-V LVCMOS" -to led_y_o
set_instance_assignment -name IO_STANDARD "3.3-V LVCMOS" -to led_g_o
set_instance_assignment -name IO_STANDARD "3.3-V LVCMOS" -to i2c_sda_io
set_instance_assignment -name IO_STANDARD "3.3-V LVCMOS" -to i2c_scl_io

# BẬT ĐIỆN TRỞ KÉO LÊN NỘI BỘ CHO I2C (QUAN TRỌNG ĐỂ FIX LỖI 7F)
set_instance_assignment -name WEAK_PULL_UP_RESISTOR ON -to i2c_sda_io
set_instance_assignment -name WEAK_PULL_UP_RESISTOR ON -to i2c_scl_io