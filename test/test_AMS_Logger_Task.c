/**
 * @file    test_AMS_Logger_Task.c
 * @brief   Unit tests for Middleware/AMS_Logger_Task.c (one wake =
 *          vd_Logger_Task_Step()).
 *
 *          Mocks the SD driver, the Broker and CMSIS-RTOS (Testing_FK1: no LED manager),
 *          each replaced by a small fake (CMock _Stub callbacks). The pure
 *          parts (block pool, payloads, logger policy) are linked for real:
 *          every block the task writes is parsed here record by record, the
 *          way the PC decoder reads the file.
 *
 *          The module state is file-static: setUp() re-inits the pool and
 *          stops any recording a previous test left running. The first test
 *          runs before any init on purpose.
 */

#include <string.h>
#include "unity.h"
#include "mock_AMS_SD_driver.h"
#include "mock_AMS_DataBroker.h"
#include "mock_cmsis_os.h"
#include "Middleware/AMS_Logger_Task.h"
#include "Algorithms/AMS_log_format.h"
#include "AMS_DataTypes.h"

TEST_SOURCE_FILE("Middleware/AMS_Logger_Task.c")
TEST_SOURCE_FILE("Algorithms/AMS_log_buffer.c")
TEST_SOURCE_FILE("Algorithms/AMS_log_payloads.c")
TEST_SOURCE_FILE("Algorithms/AMS_logger_policy.c")
TEST_SOURCE_FILE("Algorithms/AMS_log_file_list.c")

#define FLAG_BLOCK_READY    0x0001u   /* LOG_FLAG_BLOCK_READY in AMS_Logger_Task.c */
#define FLAG_RECORD_CHANGED 0x0002u   /* LOG_FLAG_RECORD_CHANGED */
#define LATENCY_MS          2000u     /* LOG_MAX_LATENCY_MS */
#define MAX_BLOCKS          8u
#define T0_MS               5000u

/* --- fake time / RTOS --- */
static uint32_t s_ui32_now_ms;
static uint32_t s_ui32_ipsr;
static int      s_thread_token;
static int      s_flags_ready_calls;
static int      s_flags_record_calls;

/* --- fake SD card --- */
static bool     s_b_mount_ok;
static bool     s_b_open_ok;
static bool     s_b_write_ok;
static bool     s_b_sync_ok;
static uint32_t s_ui32_names_taken;     /* the first N names already exist */
static uint32_t s_ui32_exists_calls;
static int      s_open_calls;
static int      s_close_calls;
static int      s_sync_calls;
static int      s_write_calls;          /* every call, failed ones included */
static char     s_s_opened_name[32];
static uint8_t  s_aui8_written[MAX_BLOCKS][LOG_BLOCK_SIZE_B];
static uint32_t s_ui32_blocks_written;  /* successful writes */

/* --- fake card folder (FILES page list) --- */
#define FAKE_DIR_MAX 6u
static SD_DirEntry_t s_fake_dir[FAKE_DIR_MAX];
static uint32_t s_ui32_fake_dir_count;
static uint32_t s_ui32_fake_dir_pos;
static bool     s_b_dir_ok;
static int      s_mount_calls;
static int      s_open_dir_calls;
static int      s_close_dir_calls;

/* --- fake Broker / LEDs --- */
static uint32_t s_ui32_broker_faults;
static GPS_Data_t s_gps;                /* zero = no GPS date -> session_NNN.bin */
static bool     s_b_gps_ok;
static bool     s_b_gps_fresh;

/* =========================================================================
 * Fakes
 * ========================================================================= */

/* Prototypes in the stubs main.h / task.h (TickType_t = uint32_t). Not
 * included here: Ceedling would look for a main.c / task.c to link. */
uint32_t __get_IPSR(void);
uint32_t xTaskGetTickCount(void);
uint32_t xTaskGetTickCountFromISR(void);
uint32_t __get_IPSR(void)               { return s_ui32_ipsr; }
uint32_t xTaskGetTickCount(void)        { return s_ui32_now_ms; }
uint32_t xTaskGetTickCountFromISR(void) { return s_ui32_now_ms + 1u; } /* tells the two paths apart */

static uint32_t prv_tick(int n) { (void)n; return s_ui32_now_ms; }
static osThreadId_t prv_thread_id(int n) { (void)n; return &s_thread_token; }

static uint32_t prv_flags_set(osThreadId_t id, uint32_t ui32_flags, int n)
{
    (void)n;
    TEST_ASSERT_EQUAL_PTR(&s_thread_token, id);
    if (ui32_flags == FLAG_BLOCK_READY)    { s_flags_ready_calls++; }
    if (ui32_flags == FLAG_RECORD_CHANGED) { s_flags_record_calls++; }
    return ui32_flags;
}

static bool prv_mount(int n) { (void)n; s_mount_calls++; return s_b_mount_ok; }

static bool prv_get_flags(AMS_Safety_Flags_t *p_flags, int n)
{
    (void)n;
    (void)memset(p_flags, 0, sizeof(*p_flags));
    p_flags->b_gps_data_fresh = s_b_gps_fresh;
    return true;
}

static bool prv_open_dir(int n) { (void)n; s_open_dir_calls++; s_ui32_fake_dir_pos = 0u; return s_b_dir_ok; }

static bool prv_read_dir(SD_DirEntry_t *p_entry, int n)
{
    (void)n;
    if (s_ui32_fake_dir_pos >= s_ui32_fake_dir_count) {
        return false;
    }
    *p_entry = s_fake_dir[s_ui32_fake_dir_pos++];
    return true;
}

static void prv_close_dir(int n) { (void)n; s_close_dir_calls++; }

static bool prv_exists(const char *s_name, int n)
{
    (void)s_name; (void)n;
    s_ui32_exists_calls++;
    return s_ui32_exists_calls <= s_ui32_names_taken;
}

static bool prv_open(const char *s_name, int n)
{
    (void)n;
    s_open_calls++;
    (void)strncpy(s_s_opened_name, s_name, sizeof(s_s_opened_name) - 1u);
    return s_b_open_ok;
}

static bool prv_write(const uint8_t *p_data, uint32_t ui32_len_B, int n)
{
    (void)n;
    s_write_calls++;
    TEST_ASSERT_EQUAL_UINT32(LOG_BLOCK_SIZE_B, ui32_len_B);
    if (!s_b_write_ok) {
        return false;
    }
    if (s_ui32_blocks_written < MAX_BLOCKS) {
        (void)memcpy(s_aui8_written[s_ui32_blocks_written], p_data, LOG_BLOCK_SIZE_B);
    }
    s_ui32_blocks_written++;
    return true;
}

static bool prv_sync(int n)  { (void)n; s_sync_calls++; return s_b_sync_ok; }
static void prv_close(int n) { (void)n; s_close_calls++; }

static bool prv_get_gps(GPS_Data_t *p_gps, int n)
{
    (void)n;
    *p_gps = s_gps;
    return s_b_gps_ok;
}

static uint32_t prv_fault_count(int n) { (void)n; return s_ui32_broker_faults; }

/* =========================================================================
 * Helpers
 * ========================================================================= */

static void prv_install_fakes(void)
{
    osKernelGetTickCount_Stub(prv_tick);
    osThreadGetId_Stub(prv_thread_id);
    osThreadFlagsSet_Stub(prv_flags_set);
    b_SD_Card_Mount_Stub(prv_mount);
    b_SD_Card_FileExists_Stub(prv_exists);
    b_SD_Card_OpenLogFile_Stub(prv_open);
    b_SD_Card_WriteBlock_Stub(prv_write);
    b_SD_Card_Sync_Stub(prv_sync);
    vd_SD_Card_CloseLogFile_Stub(prv_close);
    b_Broker_Get_SafetyFlags_Stub(prv_get_flags);
    b_SD_Card_OpenRootDir_Stub(prv_open_dir);
    b_SD_Card_ReadDirEntry_Stub(prv_read_dir);
    vd_SD_Card_CloseDir_Stub(prv_close_dir);
    b_Broker_Get_GPSData_Stub(prv_get_gps);
    ui32_Broker_GetFaultCount_Stub(prv_fault_count);
}

static void prv_reset_fakes(void)
{
    s_ui32_now_ms = T0_MS;
    s_ui32_ipsr = 0u;
    s_flags_ready_calls = 0;
    s_flags_record_calls = 0;
    s_b_mount_ok = true;
    s_b_open_ok = true;
    s_b_write_ok = true;
    s_b_sync_ok = true;
    s_ui32_names_taken = 0u;
    s_ui32_exists_calls = 0u;
    s_open_calls = 0;
    s_close_calls = 0;
    s_sync_calls = 0;
    s_write_calls = 0;
    (void)memset(s_s_opened_name, 0, sizeof(s_s_opened_name));
    (void)memset(s_aui8_written, 0, sizeof(s_aui8_written));
    s_ui32_blocks_written = 0u;
    (void)memset(s_fake_dir, 0, sizeof(s_fake_dir));
    s_ui32_fake_dir_count = 0u;
    s_ui32_fake_dir_pos = 0u;
    s_b_dir_ok = true;
    s_mount_calls = 0;
    s_open_dir_calls = 0;
    s_close_dir_calls = 0;
    (void)memset(&s_gps, 0, sizeof(s_gps));
    s_b_gps_ok = true;
    s_b_gps_fresh = true;
}

static void prv_add_fake_file(const char *s_name, uint32_t ui32_size_B, uint16_t ui16_date, uint16_t ui16_time, bool b_dir)
{
    TEST_ASSERT_TRUE(s_ui32_fake_dir_count < FAKE_DIR_MAX);
    SD_DirEntry_t *p = &s_fake_dir[s_ui32_fake_dir_count++];
    (void)strncpy(p->s_name, s_name, sizeof(p->s_name) - 1u);
    p->ui32_size_B = ui32_size_B;
    p->ui16_fat_date = ui16_date;
    p->ui16_fat_time = ui16_time;
    p->b_is_dir = b_dir;
}

static LogFileList_t prv_file_list(void)
{
    LogFileList_t list;
    (void)memset(&list, 0xA5, sizeof(list));
    vd_Logger_GetFileList(&list);
    return list;
}

/* Starts a recording on a fresh card and clears the fake counters. */
static void prv_start(void)
{
    vd_Logger_SetRecording(true);
    vd_Logger_Task_Step();
    TEST_ASSERT_TRUE(b_Logger_IsRecording());
    s_open_calls = 0;
    s_sync_calls = 0;
    s_write_calls = 0;
    s_ui32_exists_calls = 0u;
}

/* Appends 200 B records until one seals a block. */
static void prv_fill_one_block(uint8_t ui8_marker)
{
    uint8_t aui8_payload[LOG_MAX_PAYLOAD_B];
    (void)memset(aui8_payload, ui8_marker, sizeof(aui8_payload));
    const int before = s_flags_ready_calls;
    for (int i = 0; (i < 40) && (s_flags_ready_calls == before); i++) {
        TEST_ASSERT_TRUE(b_Logger_WriteEvent(LOG_SRC_SENSORS_ADC, aui8_payload, (uint8_t)sizeof(aui8_payload)));
    }
    TEST_ASSERT_EQUAL_INT(before + 1, s_flags_ready_calls);
}

/* Walks the records of one written block. Returns how many it found and
 * the source of the first one; counts records of ui8_count_src. */
static uint32_t prv_parse_block(const uint8_t *p_block, uint8_t *p_first_src,
                                uint8_t ui8_count_src, uint32_t *p_count)
{
    uint32_t ui32_records = 0u;
    uint32_t ui32_pos = 0u;
    *p_count = 0u;
    while ((ui32_pos + sizeof(LogRecordHeader_t)) <= LOG_BLOCK_SIZE_B) {
        LogRecordHeader_t header;
        (void)memcpy(&header, &p_block[ui32_pos], sizeof(header));
        if (header.ui8_source_id == LOG_SRC_PAD) {
            break;
        }
        if (ui32_records == 0u) {
            *p_first_src = header.ui8_source_id;
        }
        if (header.ui8_source_id == ui8_count_src) {
            (*p_count)++;
        }
        ui32_records++;
        ui32_pos += sizeof(header) + header.ui8_payload_len;
    }
    return ui32_records;
}

static LogPayloadStats_t prv_last_stats(const uint8_t *p_block)
{
    LogPayloadStats_t stats;
    (void)memset(&stats, 0, sizeof(stats));
    uint32_t ui32_pos = 0u;
    while ((ui32_pos + sizeof(LogRecordHeader_t)) <= LOG_BLOCK_SIZE_B) {
        LogRecordHeader_t header;
        (void)memcpy(&header, &p_block[ui32_pos], sizeof(header));
        if (header.ui8_source_id == LOG_SRC_PAD) {
            break;
        }
        if (header.ui8_source_id == LOG_SRC_LOGGER_STATS) {
            (void)memcpy(&stats, &p_block[ui32_pos + sizeof(header)], sizeof(stats));
        }
        ui32_pos += sizeof(header) + header.ui8_payload_len;
    }
    return stats;
}

void setUp(void)
{
    prv_install_fakes();
    prv_reset_fakes();
    vd_Logger_Task_Init();
    vd_Logger_SetRecording(false);
    vd_Logger_Task_Step();          /* stops what a previous test left running */
    vd_Logger_Task_Init();          /* clean pool and stats */
    prv_reset_fakes();
}

void tearDown(void) {}

/* =========================================================================
 * Tests
 * ========================================================================= */

/* Runs first: Unity runs tests in file order. setUp has already called Init,
 * so this checks the request path with a known thread instead. */
void test_SetRecording_wakes_the_logger_thread(void)
{
    vd_Logger_SetRecording(true);
    TEST_ASSERT_EQUAL_INT(1, s_flags_record_calls);
    TEST_ASSERT_FALSE(b_Logger_IsRecording());   /* acted on only by the thread */
}

void test_Idle_step_only_lists_the_card_once(void)
{
    vd_Logger_Task_Step();
    vd_Logger_Task_Step();
    TEST_ASSERT_FALSE(b_Logger_IsRecording());
    TEST_ASSERT_EQUAL_INT(1, s_mount_calls);
    TEST_ASSERT_EQUAL_INT(1, s_open_dir_calls);
    TEST_ASSERT_EQUAL_INT(1, s_close_dir_calls);
    TEST_ASSERT_EQUAL_INT(0, s_open_calls);
    TEST_ASSERT_EQUAL_INT(0, s_write_calls);
}

void test_WriteEvent_refused_while_not_recording(void)
{
    const uint8_t aui8_payload[4] = {1u, 2u, 3u, 4u};
    TEST_ASSERT_FALSE(b_Logger_WriteEvent(LOG_SRC_SENSORS_ADC, aui8_payload, 4u));
    TEST_ASSERT_EQUAL_INT(0, s_flags_ready_calls);
}

void test_Start_opens_a_new_session_file(void)
{
    vd_Logger_SetRecording(true);
    vd_Logger_Task_Step();
    TEST_ASSERT_TRUE(b_Logger_IsRecording());
    TEST_ASSERT_EQUAL_INT(1, s_open_calls);
    TEST_ASSERT_EQUAL_STRING("session_000.bin", s_s_opened_name);
    TEST_ASSERT_EQUAL_INT(0, s_write_calls);      /* header still in RAM */
}

void test_Start_skips_names_already_on_the_card(void)
{
    s_ui32_names_taken = 2u;
    vd_Logger_SetRecording(true);
    vd_Logger_Task_Step();
    TEST_ASSERT_TRUE(b_Logger_IsRecording());
    TEST_ASSERT_EQUAL_STRING("session_002.bin", s_s_opened_name);
}

void test_Start_gives_up_when_every_name_is_taken(void)
{
    s_ui32_names_taken = 1000u;
    vd_Logger_SetRecording(true);
    vd_Logger_Task_Step();
    TEST_ASSERT_FALSE(b_Logger_IsRecording());
    TEST_ASSERT_EQUAL_INT(0, s_open_calls);
}

void test_Start_without_card_is_retried_on_the_next_wake(void)
{
    s_b_mount_ok = false;
    vd_Logger_SetRecording(true);
    vd_Logger_Task_Step();
    TEST_ASSERT_FALSE(b_Logger_IsRecording());

    s_b_mount_ok = true;                          /* card inserted */
    vd_Logger_Task_Step();
    TEST_ASSERT_TRUE(b_Logger_IsRecording());
}

void test_Start_with_open_failure_stays_stopped(void)
{
    s_b_open_ok = false;
    vd_Logger_SetRecording(true);
    vd_Logger_Task_Step();
    TEST_ASSERT_FALSE(b_Logger_IsRecording());
}

void test_Stop_writes_header_and_stats_then_closes(void)
{
    prv_start();
    vd_Logger_SetRecording(false);
    vd_Logger_Task_Step();

    TEST_ASSERT_FALSE(b_Logger_IsRecording());
    TEST_ASSERT_EQUAL_UINT32(1u, s_ui32_blocks_written);
    TEST_ASSERT_EQUAL_INT(1, s_sync_calls);
    TEST_ASSERT_EQUAL_INT(1, s_close_calls);

    uint8_t ui8_first = 0u;
    uint32_t ui32_stats = 0u;
    TEST_ASSERT_EQUAL_UINT32(2u, prv_parse_block(s_aui8_written[0], &ui8_first, LOG_SRC_LOGGER_STATS, &ui32_stats));
    TEST_ASSERT_EQUAL_HEX8(LOG_SRC_FILE_HEADER, ui8_first);
    TEST_ASSERT_EQUAL_UINT32(1u, ui32_stats);

    const uint8_t aui8_payload[1] = {0u};
    TEST_ASSERT_FALSE(b_Logger_WriteEvent(LOG_SRC_SENSORS_ADC, aui8_payload, 1u));
}

void test_Partial_block_waits_for_the_latency_bound(void)
{
    prv_start();
    s_ui32_now_ms += LATENCY_MS - 1u;
    vd_Logger_Task_Step();
    TEST_ASSERT_EQUAL_INT(0, s_write_calls);

    s_ui32_now_ms += 1u;
    vd_Logger_Task_Step();
    TEST_ASSERT_EQUAL_UINT32(1u, s_ui32_blocks_written);
    TEST_ASSERT_EQUAL_INT(1, s_sync_calls);        /* > LOGGER_SD_SYNC_PERIOD_MS since start */
}

void test_Full_block_wakes_the_thread_and_is_written(void)
{
    prv_start();
    prv_fill_one_block(0xA5u);
    vd_Logger_Task_Step();
    TEST_ASSERT_EQUAL_UINT32(1u, s_ui32_blocks_written);
    TEST_ASSERT_EQUAL_INT(0, s_sync_calls);        /* 1 block, period not over */

    uint8_t ui8_first = 0u;
    uint32_t ui32_adc = 0u;
    (void)prv_parse_block(s_aui8_written[0], &ui8_first, LOG_SRC_SENSORS_ADC, &ui32_adc);
    TEST_ASSERT_EQUAL_HEX8(LOG_SRC_FILE_HEADER, ui8_first);
    TEST_ASSERT_TRUE(ui32_adc > 0u);
}

void test_Sync_after_four_blocks_before_the_period(void)
{
    prv_start();
    prv_fill_one_block(1u);
    prv_fill_one_block(2u);
    prv_fill_one_block(3u);
    vd_Logger_Task_Step();
    TEST_ASSERT_EQUAL_UINT32(3u, s_ui32_blocks_written);
    TEST_ASSERT_EQUAL_INT(0, s_sync_calls);

    prv_fill_one_block(4u);
    vd_Logger_Task_Step();
    TEST_ASSERT_EQUAL_UINT32(4u, s_ui32_blocks_written);
    TEST_ASSERT_EQUAL_INT(1, s_sync_calls);
}

void test_Sync_after_the_period_with_one_block(void)
{
    prv_start();
    prv_fill_one_block(1u);
    vd_Logger_Task_Step();
    TEST_ASSERT_EQUAL_INT(0, s_sync_calls);

    s_ui32_now_ms += LOGGER_SD_SYNC_PERIOD_MS;
    vd_Logger_Task_Step();
    TEST_ASSERT_EQUAL_INT(1, s_sync_calls);
}

void test_Write_error_reopens_a_file_and_keeps_the_block(void)
{
    prv_start();
    prv_fill_one_block(0x5Au);
    s_b_write_ok = false;
    vd_Logger_Task_Step();
    TEST_ASSERT_EQUAL_UINT32(0u, s_ui32_blocks_written);
    TEST_ASSERT_EQUAL_INT(1, s_close_calls);
    TEST_ASSERT_EQUAL_INT(1, s_open_calls);
    TEST_ASSERT_TRUE(b_Logger_IsRecording());

    s_b_write_ok = true;                           /* new file works */
    vd_Logger_Task_Step();
    TEST_ASSERT_EQUAL_UINT32(1u, s_ui32_blocks_written);
    uint8_t ui8_first = 0u;
    uint32_t ui32_adc = 0u;
    (void)prv_parse_block(s_aui8_written[0], &ui8_first, LOG_SRC_SENSORS_ADC, &ui32_adc);
    TEST_ASSERT_EQUAL_HEX8(LOG_SRC_FILE_HEADER, ui8_first); /* the kept block, not a new one */

    vd_Logger_SetRecording(false);
    vd_Logger_Task_Step();
    const LogPayloadStats_t stats = prv_last_stats(s_aui8_written[s_ui32_blocks_written - 1u]);
    TEST_ASSERT_EQUAL_UINT8(1u, stats.ui8_write_errors);
}

void test_Write_error_with_failed_reopen_keeps_recording_state(void)
{
    prv_start();
    prv_fill_one_block(1u);
    s_b_write_ok = false;
    s_b_open_ok = false;
    vd_Logger_Task_Step();
    TEST_ASSERT_TRUE(b_Logger_IsRecording());      /* retried on the next wake */
    TEST_ASSERT_EQUAL_INT(1, s_open_calls);
}

void test_Stop_with_dead_card_discards_and_still_closes(void)
{
    prv_start();
    prv_fill_one_block(1u);
    s_b_write_ok = false;
    s_b_sync_ok = false;
    vd_Logger_SetRecording(false);
    vd_Logger_Task_Step();
    TEST_ASSERT_FALSE(b_Logger_IsRecording());
    TEST_ASSERT_EQUAL_INT(1, s_close_calls);

    /* The pool is empty again: the next file starts with its header. */
    s_b_write_ok = true;
    s_b_sync_ok = true;
    s_ui32_blocks_written = 0u;
    prv_start();
    vd_Logger_SetRecording(false);
    vd_Logger_Task_Step();
    uint8_t ui8_first = 0u;
    uint32_t ui32_adc = 0u;
    (void)prv_parse_block(s_aui8_written[0], &ui8_first, LOG_SRC_SENSORS_ADC, &ui32_adc);
    TEST_ASSERT_EQUAL_HEX8(LOG_SRC_FILE_HEADER, ui8_first);
    TEST_ASSERT_EQUAL_UINT32(0u, ui32_adc);
}

void test_Stop_with_every_block_sealed_writes_them_all(void)
{
    prv_start();
    s_b_write_ok = false;                          /* stall: blocks pile up */
    s_b_open_ok = false;
    prv_fill_one_block(1u);
    vd_Logger_Task_Step();
    prv_fill_one_block(2u);
    prv_fill_one_block(3u);
    s_b_write_ok = true;                           /* card back for the stop */
    vd_Logger_SetRecording(false);
    vd_Logger_Task_Step();
    TEST_ASSERT_FALSE(b_Logger_IsRecording());
    TEST_ASSERT_EQUAL_UINT32(4u, s_ui32_blocks_written); /* 3 full + the partial with the stats */
}

void test_Sync_failure_is_counted(void)
{
    prv_start();
    prv_fill_one_block(1u);
    s_b_sync_ok = false;
    s_ui32_now_ms += LOGGER_SD_SYNC_PERIOD_MS;
    vd_Logger_Task_Step();
    TEST_ASSERT_EQUAL_INT(1, s_sync_calls);

    s_b_sync_ok = true;
    vd_Logger_SetRecording(false);
    vd_Logger_Task_Step();
    const LogPayloadStats_t stats = prv_last_stats(s_aui8_written[s_ui32_blocks_written - 1u]);
    TEST_ASSERT_EQUAL_UINT8(1u, stats.ui8_write_errors);
    /* Testing_FK1: the dashboard getter reports the same counter */
    TEST_ASSERT_EQUAL_UINT8(stats.ui8_write_errors, ui8_Logger_GetWriteErrors());
}

void test_Dropped_records_getter_matches_the_pool(void)
{
    /* Testing_FK1: not recording -> nothing is queued, nothing dropped */
    TEST_ASSERT_EQUAL_UINT32(0u, ui32_Logger_GetDroppedRecords());
}

void test_WriteEvent_from_an_ISR_uses_the_ISR_tick(void)
{
    prv_start();
    s_ui32_ipsr = 77u;                             /* CAN2 RX0 */
    const uint8_t aui8_payload[2] = {9u, 9u};
    TEST_ASSERT_TRUE(b_Logger_WriteEvent(LOG_SRC_CAN_INVERTER, aui8_payload, 2u));
    s_ui32_ipsr = 0u;

    vd_Logger_SetRecording(false);
    vd_Logger_Task_Step();
    LogRecordHeader_t header = {0};
    const uint8_t *p_block = s_aui8_written[0];
    uint32_t ui32_pos = 0u;
    bool b_found = false;
    while (!b_found && (p_block[ui32_pos + 6u] != LOG_SRC_PAD)) {
        (void)memcpy(&header, &p_block[ui32_pos], sizeof(header));
        b_found = (header.ui8_source_id == LOG_SRC_CAN_INVERTER);
        ui32_pos += sizeof(header) + header.ui8_payload_len;
    }
    TEST_ASSERT_TRUE(b_found);
    TEST_ASSERT_EQUAL_UINT32(s_ui32_now_ms + 1u, header.ui32_timestamp_ms);
}

void test_WriteEvent_rejects_invalid_arguments(void)
{
    prv_start();
    TEST_ASSERT_FALSE(b_Logger_WriteEvent(LOG_SRC_PAD, NULL, 0u));
    TEST_ASSERT_EQUAL_INT(0, s_flags_ready_calls);
}

/* =========================================================================
 * FILES page list
 * ========================================================================= */

#define FAT_DATE(y, m, d)  ((uint16_t)((((y) - 1980u) << 9) | ((m) << 5) | (d)))
#define FAT_TIME(h, mi, s) ((uint16_t)(((h) << 11) | ((mi) << 5) | ((s) / 2u)))

void test_First_wake_lists_the_log_files_on_the_card_newest_first(void)
{
    prv_add_fake_file("20261212_104205.bin", 24000u, FAT_DATE(2026u, 12u, 12u), FAT_TIME(10u, 42u, 45u), false);
    prv_add_fake_file("notes.txt", 10u, 0u, 0u, false);
    prv_add_fake_file("20261212_090000.bin", 0u, 0u, 0u, true);      /* a folder */
    prv_add_fake_file("session_001.bin", 12000u, 0u, 0u, false);
    prv_add_fake_file("20261212_110000.bin", 4096u, 0u, 0u, false);
    vd_Logger_Task_Step();

    const LogFileList_t list = prv_file_list();
    TEST_ASSERT_EQUAL_UINT8(3, list.ui8_count);
    TEST_ASSERT_EQUAL_UINT16(3, list.ui16_total_files);
    TEST_ASSERT_EQUAL_UINT8(11, list.entries[0].ui8_hour);
    TEST_ASSERT_EQUAL_UINT8(LOG_FILE_DURATION_ESTIMATED, list.entries[0].e_duration);
    TEST_ASSERT_EQUAL_UINT8(10, list.entries[1].ui8_hour);
    TEST_ASSERT_EQUAL_UINT8(LOG_FILE_DURATION_EXACT, list.entries[1].e_duration);
    TEST_ASSERT_EQUAL_UINT32(39u, list.entries[1].ui32_duration_s);   /* FAT keeps 2 s steps: :45 -> :44 */
    TEST_ASSERT_EQUAL_UINT32(24000u, list.entries[1].ui32_size_B);
    TEST_ASSERT_FALSE(list.entries[2].b_has_time);
    TEST_ASSERT_EQUAL_UINT32(2u, list.entries[2].ui32_duration_s);
    TEST_ASSERT_FALSE(list.entries[0].b_recording);
}

void test_Folder_that_cannot_be_opened_gives_an_empty_list(void)
{
    s_b_dir_ok = false;
    prv_add_fake_file("session_001.bin", 12000u, 0u, 0u, false);
    vd_Logger_Task_Step();
    TEST_ASSERT_EQUAL_UINT8(0, prv_file_list().ui8_count);
    TEST_ASSERT_EQUAL_INT(0, s_close_dir_calls);
}

void test_No_card_at_boot_lists_the_folder_at_the_first_start(void)
{
    s_b_mount_ok = false;
    vd_Logger_Task_Step();
    TEST_ASSERT_EQUAL_UINT8(0, prv_file_list().ui8_count);
    TEST_ASSERT_EQUAL_INT(0, s_open_dir_calls);

    s_b_mount_ok = true;                            /* card inserted */
    prv_add_fake_file("session_000.bin", 6000u, 0u, 0u, false);
    s_ui32_names_taken = 1u;
    vd_Logger_SetRecording(true);
    vd_Logger_Task_Step();
    const LogFileList_t list = prv_file_list();
    TEST_ASSERT_EQUAL_INT(1, s_open_dir_calls);
    TEST_ASSERT_EQUAL_UINT8(2, list.ui8_count);
    TEST_ASSERT_TRUE(list.entries[0].b_recording);
    TEST_ASSERT_EQUAL_UINT16(1, list.entries[0].ui16_index);   /* session_001.bin */
    TEST_ASSERT_FALSE(list.entries[1].b_recording);
}

void test_Recording_file_is_on_top_and_grows_with_each_block(void)
{
    s_gps.ui16_year = 2026u;
    s_gps.ui8_month = 12u;
    s_gps.ui8_day = 12u;
    s_gps.ui8_hour = 10u;
    s_gps.ui8_minute = 42u;
    s_gps.ui8_second = 5u;
    prv_start();
    LogFileList_t list = prv_file_list();
    TEST_ASSERT_EQUAL_UINT8(1, list.ui8_count);
    TEST_ASSERT_TRUE(list.entries[0].b_recording);
    TEST_ASSERT_TRUE(list.entries[0].b_has_time);
    TEST_ASSERT_EQUAL_UINT8(42, list.entries[0].ui8_minute);
    TEST_ASSERT_EQUAL_UINT32(0u, list.entries[0].ui32_size_B);
    TEST_ASSERT_EQUAL_UINT8(LOG_FILE_DURATION_EXACT, list.entries[0].e_duration);

    prv_fill_one_block(1u);
    s_ui32_now_ms += 5000u;
    vd_Logger_Task_Step();
    list = prv_file_list();
    TEST_ASSERT_EQUAL_UINT32(2u, s_ui32_blocks_written);   /* the full block + the latency seal */
    TEST_ASSERT_EQUAL_UINT32(2u * LOG_BLOCK_SIZE_B, list.entries[0].ui32_size_B);
    TEST_ASSERT_EQUAL_UINT32(5u, list.entries[0].ui32_duration_s);

    s_ui32_now_ms += 2000u;
    vd_Logger_SetRecording(false);
    vd_Logger_Task_Step();
    list = prv_file_list();
    TEST_ASSERT_FALSE(list.entries[0].b_recording);
    TEST_ASSERT_EQUAL_UINT32(s_ui32_blocks_written * LOG_BLOCK_SIZE_B, list.entries[0].ui32_size_B);
    TEST_ASSERT_EQUAL_UINT32(7u, list.entries[0].ui32_duration_s);

    s_ui32_now_ms += 9000u;                         /* stopped: no more counting */
    vd_Logger_Task_Step();
    TEST_ASSERT_EQUAL_UINT32(7u, prv_file_list().entries[0].ui32_duration_s);
}

void test_Reopen_after_a_write_error_adds_the_new_file_on_top(void)
{
    prv_start();
    prv_fill_one_block(1u);
    prv_add_fake_file("session_000.bin", 0u, 0u, 0u, false);   /* the closed file, read back */
    s_ui32_names_taken = 1u;
    s_b_write_ok = false;
    vd_Logger_Task_Step();
    const LogFileList_t list = prv_file_list();
    TEST_ASSERT_EQUAL_UINT8(2, list.ui8_count);
    TEST_ASSERT_TRUE(list.entries[0].b_recording);
    TEST_ASSERT_FALSE(list.entries[1].b_recording);
}

void test_Every_start_reads_the_folder_again(void)
{
    vd_Logger_Task_Step();                          /* boot scan: empty card */
    TEST_ASSERT_EQUAL_UINT8(0, prv_file_list().ui8_count);

    prv_add_fake_file("20261212_090000.bin", 6000u, 0u, 0u, false);   /* other card */
    prv_add_fake_file("20261212_080000.bin", 6000u, 0u, 0u, false);
    vd_Logger_SetRecording(true);
    vd_Logger_Task_Step();
    const LogFileList_t list = prv_file_list();
    TEST_ASSERT_EQUAL_INT(2, s_open_dir_calls);
    TEST_ASSERT_EQUAL_UINT8(3, list.ui8_count);
    TEST_ASSERT_EQUAL_UINT16(3, list.ui16_total_files);
    TEST_ASSERT_TRUE(list.entries[0].b_recording);
    TEST_ASSERT_EQUAL_UINT8(9, list.entries[1].ui8_hour);
}

void test_GetFileList_ignores_NULL(void)
{
    vd_Logger_GetFileList(NULL);
    TEST_ASSERT_EQUAL_UINT8(0, prv_file_list().ui8_count);
}

void test_FatTime_comes_from_the_gps_utc(void)
{
    s_gps.ui16_year = 2026u;
    s_gps.ui8_month = 12u;
    s_gps.ui8_day = 12u;
    s_gps.ui8_hour = 10u;
    s_gps.ui8_minute = 42u;
    s_gps.ui8_second = 5u;
    TEST_ASSERT_EQUAL_UINT32(ui32_LogFileList_FatTime(2026u, 12u, 12u, 10u, 42u, 5u), ui32_Logger_GetFatTime());

    s_b_gps_fresh = false;                          /* GPS time frozen */
    TEST_ASSERT_EQUAL_UINT32(0u, ui32_Logger_GetFatTime());
    s_b_gps_fresh = true;
    s_b_gps_ok = false;                             /* Broker timeout */
    TEST_ASSERT_EQUAL_UINT32(0u, ui32_Logger_GetFatTime());
    s_b_gps_ok = true;
    (void)memset(&s_gps, 0, sizeof(s_gps));         /* no GPS date */
    TEST_ASSERT_EQUAL_UINT32(0u, ui32_Logger_GetFatTime());
}
