/**
 * @file    test_AMS_adc_average.c
 * @brief   Unit tests for Algorithms/AMS_adc_average.c — pure, no mocks.
 */

#include "unity.h"
#include "Algorithms/AMS_adc_average.h"
#include "AMS_DataTypes.h"   /* ADC1/ADC2 scan layouts (must match AMS_config.ioc) */

TEST_SOURCE_FILE("Algorithms/AMS_adc_average.c")

void setUp(void) {}
void tearDown(void) {}

void test_Three_channels_are_averaged_separately(void)
{
    /* [bat, temp, vref] x 2 samples */
    const uint16_t buf[] = { 100, 900, 1500,
                             300, 1100, 1501 };
    uint16_t out[3] = {0};

    vd_AdcAvg_Interleaved(buf, 2u, 3u, out);

    TEST_ASSERT_EQUAL_UINT16(200,  out[0]);
    TEST_ASSERT_EQUAL_UINT16(1000, out[1]);
    TEST_ASSERT_EQUAL_UINT16(1500, out[2]);   /* 1500.5 truncates */
}

void test_Two_channels_like_adc2(void)
{
    const uint16_t buf[] = { 10, 20, 30, 40, 50, 60 };   /* 3 samples */
    uint16_t out[2] = {0};

    vd_AdcAvg_Interleaved(buf, 3u, 2u, out);

    TEST_ASSERT_EQUAL_UINT16(30, out[0]);
    TEST_ASSERT_EQUAL_UINT16(40, out[1]);
}

void test_Full_scale_counts_do_not_overflow(void)
{
    uint16_t buf[10 * 3];
    for (unsigned i = 0; i < 30u; i++) { buf[i] = 4095u; }
    uint16_t out[3] = {0};

    vd_AdcAvg_Interleaved(buf, 10u, 3u, out);

    TEST_ASSERT_EQUAL_UINT16(4095, out[0]);
    TEST_ASSERT_EQUAL_UINT16(4095, out[1]);
    TEST_ASSERT_EQUAL_UINT16(4095, out[2]);
}

void test_Single_sample_is_copied(void)
{
    const uint16_t buf[] = { 7, 8 };
    uint16_t out[2] = {0};

    vd_AdcAvg_Interleaved(buf, 1u, 2u, out);

    TEST_ASSERT_EQUAL_UINT16(7, out[0]);
    TEST_ASSERT_EQUAL_UINT16(8, out[1]);
}

void test_Invalid_arguments_leave_output_untouched(void)
{
    const uint16_t buf[] = { 1, 2 };
    uint16_t out[2] = { 0xAAAA, 0xAAAA };

    vd_AdcAvg_Interleaved(NULL, 1u, 2u, out);
    vd_AdcAvg_Interleaved(buf, 0u, 2u, out);
    vd_AdcAvg_Interleaved(buf, 1u, 0u, out);
    vd_AdcAvg_Interleaved(buf, 1u, 2u, NULL);

    TEST_ASSERT_EQUAL_UINT16(0xAAAA, out[0]);
    TEST_ASSERT_EQUAL_UINT16(0xAAAA, out[1]);
}

/* Testing_FK1 ADC1 scan: [12 V battery | temp | vref] (no coolant, no ADC2) */
void test_Adc1_three_channel_scan_maps_to_layout_indices(void)
{
    const uint16_t buf[2u * ADC1_NUM_CHANNELS] = { 1000, 900, 1500,
                                                   1002, 902, 1502 };
    uint16_t out[ADC1_NUM_CHANNELS] = {0};

    vd_AdcAvg_Interleaved(buf, 2u, ADC1_NUM_CHANNELS, out);

    TEST_ASSERT_EQUAL_UINT32(3u, ADC1_NUM_CHANNELS);
    TEST_ASSERT_EQUAL_UINT16(1001, out[ADC1_IDX_BATTERY]);
    TEST_ASSERT_EQUAL_UINT16(901,  out[ADC1_IDX_TEMP_SENSOR]);
    TEST_ASSERT_EQUAL_UINT16(1501, out[ADC1_IDX_VREFINT]);
}
