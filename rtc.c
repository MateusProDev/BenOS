// BenOS RTC (Real Time Clock) Driver
// Optimized CMOS clock reading with interrupt disable
#include "benos.h"

// Read from CMOS register
static uint8_t cmos_read(uint8_t reg) {
    // Disable interrupts during read
    __asm__ volatile("cli");
    
    // Send register address
    outb(CMOS_ADDRESS_PORT, reg);
    
    // Read data
    uint8_t data = inb(CMOS_DATA_PORT);
    
    // Re-enable interrupts
    __asm__ volatile("sti");
    
    return data;
}

// Initialize RTC driver
void init_rtc(void) {
    // RTC is already initialized by BIOS
    // Just read initial time
    current_time = rtc_get_time();
}

// Get time from RTC
time_t rtc_get_time(void) {
    time_t time;
    
    // Read seconds
    time.seconds = cmos_read(0x00);
    
    // Read minutes
    time.minutes = cmos_read(0x02);
    
    // Read hours
    time.hours = cmos_read(0x04);
    
    // Read day
    time.day = cmos_read(0x07);
    
    // Read month
    time.month = cmos_read(0x08);
    
    // Read year
    time.year = cmos_read(0x09) + 2000;
    
    return time;
}
