/**
 * @file    test_AMS_can_router.c
 * @brief   Unit tests for Algorithms/AMS_can_router.c — pure, no mocks.
 *          Literal IDs on purpose: the test pins the bus map, it does not
 *          repeat the AMS_CanConfig.h macros.
 */

#include "unity.h"
#include "Algorithms/AMS_can_router.h"

TEST_SOURCE_FILE("Algorithms/AMS_can_router.c")

void setUp(void) {}
void tearDown(void) {}

void test_Inverter_tpdos_route_to_the_sevcon_parser(void)
{
    TEST_ASSERT_EQUAL(CAN_ROUTE_SEVCON_PDO, e_CanRouter_Classify(0x181u));
    TEST_ASSERT_EQUAL(CAN_ROUTE_SEVCON_PDO, e_CanRouter_Classify(0x281u));
    TEST_ASSERT_EQUAL(CAN_ROUTE_SEVCON_PDO, e_CanRouter_Classify(0x381u));
    TEST_ASSERT_EQUAL(CAN_ROUTE_SEVCON_PDO, e_CanRouter_Classify(0x481u));
}

void test_Ivt_results_route_to_the_ivt_parser(void)
{
    TEST_ASSERT_EQUAL(CAN_ROUTE_IVT_RESULT, e_CanRouter_Classify(0x521u));   /* I */
    TEST_ASSERT_EQUAL(CAN_ROUTE_IVT_RESULT, e_CanRouter_Classify(0x525u));   /* T */
    TEST_ASSERT_EQUAL(CAN_ROUTE_IVT_RESULT, e_CanRouter_Classify(0x527u));   /* As */
    TEST_ASSERT_EQUAL(CAN_ROUTE_UNKNOWN, e_CanRouter_Classify(0x526u));      /* W: needs voltage, U0 has none */
    TEST_ASSERT_EQUAL(CAN_ROUTE_UNKNOWN, e_CanRouter_Classify(0x528u));      /* Wh */
    TEST_ASSERT_EQUAL(CAN_ROUTE_UNKNOWN, e_CanRouter_Classify(0x520u));
    TEST_ASSERT_EQUAL(CAN_ROUTE_UNKNOWN, e_CanRouter_Classify(0x522u));   /* U1: not enabled on our U0 sensor */
    TEST_ASSERT_EQUAL(CAN_ROUTE_UNKNOWN, e_CanRouter_Classify(0x511u));   /* response / alive */
}

void test_Neighbour_ids_are_unknown(void)
{
    TEST_ASSERT_EQUAL(CAN_ROUTE_UNKNOWN, e_CanRouter_Classify(0x180u));
    TEST_ASSERT_EQUAL(CAN_ROUTE_UNKNOWN, e_CanRouter_Classify(0x182u));
    TEST_ASSERT_EQUAL(CAN_ROUTE_UNKNOWN, e_CanRouter_Classify(0x482u));
    TEST_ASSERT_EQUAL(CAN_ROUTE_UNKNOWN, e_CanRouter_Classify(0x580u));  /* no SDO on the bus (team, 2026-11-18) */
    TEST_ASSERT_EQUAL(CAN_ROUTE_UNKNOWN, e_CanRouter_Classify(0x581u));  /* standard SDO reply ID of node 1 */
    TEST_ASSERT_EQUAL(CAN_ROUTE_UNKNOWN, e_CanRouter_Classify(0x000u));
    TEST_ASSERT_EQUAL(CAN_ROUTE_UNKNOWN, e_CanRouter_Classify(0x7FFu));
}

void test_Extended_id_never_matches_a_standard_route(void)
{
    TEST_ASSERT_EQUAL(CAN_ROUTE_UNKNOWN, e_CanRouter_Classify(0x18FEF181u));
    TEST_ASSERT_EQUAL(CAN_ROUTE_UNKNOWN, e_CanRouter_Classify(0x00000181u | 0x10000000u));
}
