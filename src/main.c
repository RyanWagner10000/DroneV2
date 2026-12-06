/*
 * file: main.c
 * description: file that contains the main loop for the whole device
 * author: Ryan Wagner
 * date: August 8, 2026
 * notes:
 */

#include "main.h"
#include <math.h> // Required for powf()
#include <errno.h>

#define BARO_CAP (30)

// Global variables
uint8_t ONE_SEC_COUNTER = 0;
uint8_t LOGGING_ENABLE = 0;

// Global IMU variables
AccelGyroData accel_data;
Record accel_record;
AccelGyroData gyro_data;
Record gyro_record;
// int16_t mag_xyz[3] = {0, 0, 0};

// Global baro variables
float pressure_ground = 0.0;
RollingAverage relative_height;
float ra_buffer[BARO_CAP] = {0};
BaroData baro_data;
Record baro_record;

// Global SD Card File variables
static FATFS fs;
static FIL logfile;

/**
 * @brief Function to return error number for math.h library
 *
 * @param None
 *
 * @return Error number
 */
int *__errno(void)
{
    return &errno;
}

/**
 * @brief Function to init all the standard peripherals and report success/fail
 *
 * @param None
 *
 * @return None
 */
static void init_peripherals(void)
{
    init_rcc();
    init_fpu();

    init_green_led();
    init_red_led();
    init_blue_led();
    off_led(GREEN_LED);
    off_led(RED_LED);
    off_led(BLUE_LED);

    init_usart();
    usart_write_string("\n\n--------------------------------------------------\n");
    usart_write_string("USART2 Working!\n");

    init_timer2();
    init_timer3();
    init_timer5();
    init_timer10();
    usart_write_string("Timers Setup!\n");

    init_spi1();
    init_spi2();
    init_spi3();
    usart_write_string("SPI's Setup!\n");

    // init_i2c1();
    // usart_write_string("I2C Setup!\n");

    // Upon success/fail, play noise
    // Implement logic for pass/fail
    success_noise();
}

/**
 * @brief Function to init all the modules/sensor boards and report success/fail
 *
 * @param None
 *
 * @return None
 */
static void init_modules(void)
{
    // Init Micro SD Card reader
    // 1 = mount now: runs disk_initialize, reads boot sector
    FRESULT fr = f_mount(&fs, "", 1);
    if (fr == FR_OK)
    {
        usart_write_string("SD Card Reader Initialized!\n");

        fr = f_open(&logfile, "LOG.bin", FA_WRITE | FA_OPEN_ALWAYS);

        if (fr == FR_OK)
        {
            usart_write_string("  SD Card File Init Successful!\n");

            // Write test
            UINT bw;
            uint8_t test_write_buffer[] = "This is a test write to the SD card.\n";
            FRESULT fr = f_write(&logfile, test_write_buffer, sizeof test_write_buffer, &bw);

            if (fr != FR_OK || bw != sizeof test_write_buffer)
            {
                usart_write_string("Failure to write test sentence to SD card file\n");
            }
            else
            {
                usart_write_string("  SD Card File Write Successful!\n");
            }

            f_close(&logfile);

            // Enable global flag that logging is setup
            LOGGING_ENABLE = 1;
        }
        else
        {
            usart_write_string("  SD Card File Initialization was NOT successful\n");
        }
    }
    else
    {
        usart_write_string("!!!!! !!!!! !!!!!  ");
        usart_write_string("SD Card NOT Setup");
        usart_write_string("  !!!!! !!!!! !!!!!\n");
    }

    // Init IMU module
    init_lsm9ds1();
    init_imu_exti();
    usart_write_string("Initialized IMU Module\n");

    uint8_t pass = init_radio(0);
    if (pass)
    {
        usart_write_string("Radio Setup!\n");
        // print_radio_settings();
        init_radio_exti();
    }
    else
    {
        usart_write_string("!!!!! !!!!! !!!!!  ");
        usart_write_string("Radio NOT Setup");
        usart_write_string("  !!!!! !!!!! !!!!!\n");
    }

    // Init Barometer module
    pass = init_bmp388();
    if (pass)
    {
        // Setup rolling average
        relative_height.buffer = ra_buffer;
        relative_height.capacity = BARO_CAP;
        relative_height.count = 0;
        relative_height.head = 0;
        relative_height.sum = 0;

        init_bmp_exti();
        reset_bmp_ready();
        usart_write_string("Altimeter Setup!\n");
    }
    else
    {
        usart_write_string("!!!!! !!!!! !!!!!  ");
        usart_write_string("Altimeter NOT Setup");
        usart_write_string("  !!!!! !!!!! !!!!!\n");
    }

    return;
}

/**
 * @brief Function to gather some initial data to prime the filters and whatnot
 *
 * @param None
 *
 * @return None
 */
static void module_averaging(void)
{
    // Sensor start up, getting the averages going before takeoff
    uint8_t break_out = 0;
    float avg_num = 0.0;
    uint16_t avg_den = 0;

    restart_tenth_sec_timer();
    on_led(BLUE_LED);

    while (break_out < 5)
    {
        if (get_radio_ready() == 1U)
        {
            reset_radio_ready();
        }

        if (get_imu_XL_flag() == 1U)
        {
            reset_imu_XL_flag();
            get_accel_data(accel_data.data.xyz);
        }

        if (get_imu_GY_flag() == 1U)
        {
            reset_imu_GY_flag();
            get_gyro_data(gyro_data.data.xyz);
        }

        if (get_bmp_ready() == 1U)
        {
            reset_bmp_ready();

            // Contribute to base pressure average
            avg_num += get_pressure_data();
            avg_den++;
        }

        if (get_tenth_sec_flag())
        {
            reset_tenth_sec_flag();
            // Increment 1 second counter
            ++ONE_SEC_COUNTER;
            if (ONE_SEC_COUNTER == 4)
            {
                ONE_SEC_COUNTER = 0;
                set_one_sec_flag();
            }
        }

        if (get_one_sec_flag())
        {
            reset_one_sec_flag();

            break_out++;
        }
    }

    off_led(BLUE_LED);

    // Set base height/pressure
    pressure_ground = avg_num / (float)avg_den;

    return;
}

/**
 * @brief Function to calculate and update the relative height rolling average
 *
 * @param None
 *
 * @return None
 */
static float calculate_relative_height(void)
{
    // Better but slower approx.
    float new_value = 44307.7f * (1.0f - powf(baro_data.pressure / pressure_ground, 0.190284f)); // meters

    // Update checks
    if (relative_height.count < relative_height.capacity)
    {
        // Window isn't full yet
        relative_height.sum += new_value;
        relative_height.buffer[relative_height.head] = new_value;
        relative_height.head = (relative_height.head + 1) % relative_height.capacity;
        relative_height.count++;
    }
    else
    {
        // Reached the limit to the window, subtract old value
        float old_value = relative_height.buffer[relative_height.head];
        relative_height.sum -= old_value;
        relative_height.sum += new_value;
        relative_height.buffer[relative_height.head] = new_value;
        relative_height.head = (relative_height.head + 1) % relative_height.capacity;
    }

    return (float)relative_height.sum / (float)relative_height.count;
}

// static void print_imu_data(int16_t *xyz)
// {
//     usart_write_string("X: ");
//     usart_write_number((int32_t)xyz[0]);
//     usart_write_string("  Y: ");
//     usart_write_number((int32_t)xyz[1]);
//     usart_write_string("  Z: ");
//     usart_write_number((int32_t)xyz[2]);
//     usart_write_char('\n');
// }

static void log_record(const Record *record)
{
    UINT bw;

    FRESULT fr = f_write(&logfile, record, sizeof *record, &bw);

    if (fr != FR_OK || bw != sizeof *record)
    {
        usart_write_string("Failure to write sensor data to SD card\n");
    }

    return;
}

/**
 * @brief Main forever while-loop
 *
 * @param None
 *
 * @return None
 */
int main(void)
{
    init_peripherals();

    delay_millisecond(100);

    init_modules();

    delay_millisecond(100);

    accel_record.type = ACCELEROMETER;
    accel_record.length = 6;
    gyro_record.type = GYROSCOPE;
    gyro_record.length = 6;
    baro_record.type = RELATIVE_HEIGHT;
    baro_record.length = 4;

    // Struct to hold TxRx data from ground-station
    RadioPacket packet = {0, 0, 0, 0, 0, 0, 255, 0};
    set_rx_mode();
    read_radio(&packet, P0_PACKET_SIZE);

    // Get inital sensor data
    module_averaging();

    // Restart timers to 0
    restart_timer5();
    restart_tenth_sec_timer();
    ONE_SEC_COUNTER = 0;

    // Try to open file for logging
    FRESULT fr = f_open(&logfile, "LOG.bin", FA_WRITE | FA_OPEN_APPEND);
    if (fr != FR_OK)
    {
        on_led(RED_LED);
        LOGGING_ENABLE = 0;
    }

    while (1)
    {
        if (get_radio_ready() == 1U)
        {
            // Reset Flag
            reset_radio_ready();

            // Read Rx data
            read_radio(&packet, P0_PACKET_SIZE);

            // Print packet for confirmation
            // print_packet(packet);
        }

        // Acceleromter Data
        if (get_imu_XL_flag() == 1U)
        {
            // Reset Flag
            reset_imu_XL_flag();

            // Get Sensor Data
            get_accel_data(accel_data.data.xyz);

            // Log Data to Black Box
            if (LOGGING_ENABLE)
            {
                accel_record.time = get_timer5();
                memcpy(accel_record.payload, accel_data.data.bytes, accel_record.length);
                accel_record.payload[31] = '\n';

                log_record(&accel_record);
            }
        }

        // Gyroscope Data
        if (get_imu_GY_flag() == 1U)
        {
            // Reset Flag
            reset_imu_GY_flag();

            // Get Sensor Data
            get_gyro_data(gyro_data.data.xyz);
            
            // Log Data to Black Box
            if (LOGGING_ENABLE)
            {
                gyro_record.time = get_timer5();
                memcpy(gyro_record.payload, gyro_data.data.bytes, gyro_record.length);
                gyro_record.payload[31] = '\n';

                log_record(&gyro_record);
            }
        }

        // Barometer Data
        if (get_bmp_ready() == 1U)
        {
            reset_bmp_ready();

            baro_data.pressure = get_pressure_data();
            baro_data.data.height = calculate_relative_height();

            if (LOGGING_ENABLE)
            {
                baro_record.time = get_timer5();
                memcpy(baro_record.payload, baro_data.data.bytes, baro_record.length);
                baro_record.payload[31] = '\n';

                log_record(&baro_record);
            }
        }

        // 1/10th Second Logging Update
        if (get_tenth_sec_flag())
        {
            reset_tenth_sec_flag();
            // Increment 1 second counter
            ++ONE_SEC_COUNTER;
            if (ONE_SEC_COUNTER == 10)
            {
                ONE_SEC_COUNTER = 0;
                set_one_sec_flag();
            }

            // Perform SD Card Sync
            f_sync(&logfile);
        }

        // 1 Second Status Update
        if (get_one_sec_flag())
        {
            reset_one_sec_flag();
            toggle_led(GREEN_LED);
        }
    }

    return 0;
}