/**
 * @file    AMS_UiEvents.c
 * @brief   See AMS_UiEvents.h. Single writer (AMS_Algorithms_Task), any reader.
 */
#include "Middleware/AMS_UiEvents.h"

static volatile uint32_t s_ui32_next_page_count = 0u;
static volatile bool     s_b_record_armed       = false;

void vd_UiEvents_PostNextPage(void)
{
    s_ui32_next_page_count = s_ui32_next_page_count + 1u;   /* single writer */
}

uint32_t ui32_UiEvents_GetNextPageCount(void)
{
    return s_ui32_next_page_count;
}

void vd_UiEvents_SetRecordArmed(bool b_armed)
{
    s_b_record_armed = b_armed;
}

bool b_UiEvents_IsRecordArmed(void)
{
    return s_b_record_armed;
}
