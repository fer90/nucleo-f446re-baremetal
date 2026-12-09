#include "timebase.h"

#include <stdio.h>
#include <stdlib.h>

static int failures;

static void expect_int(const char *name, int got, int want)
{
    if (got != want) {
        fprintf(stderr, "FAIL %s: got %d want %d\n", name, got, want);
        failures++;
    }
}

static void expect_u32(const char *name, uint32_t got, uint32_t want)
{
    if (got != want) {
        fprintf(stderr, "FAIL %s: got %u want %u\n", name, got, want);
        failures++;
    }
}

static void test_in_limit(void)
{
    timebase_t t;
    timebase_init(&t);

    expect_int("equal", timebase_sample(&t, 1000, 1000), 0);
    expect_int("skew0", (int)t.skew_ms, 0);
    expect_u32("streak0", t.streak, 0);

    expect_int("at limit", timebase_sample(&t, 1000 + TIMEBASE_SKEW_LIMIT_MS, 1000), 0);
    expect_u32("limit streak", t.streak, 0);
    expect_int("not latched", t.latched, 0);
}

static void test_needs_three_samples(void)
{
    timebase_t t;
    timebase_init(&t);

    expect_int("bad1", timebase_sample(&t, 1051, 1000), 0);
    expect_u32("streak1", t.streak, 1);
    expect_int("bad2", timebase_sample(&t, 2051, 2000), 0);
    expect_u32("streak2", t.streak, 2);
    expect_int("bad3 latches", timebase_sample(&t, 3051, 3000), 1);
    expect_int("latched", t.latched, 1);
    expect_u32("faults", t.faults, 1);

    expect_int("still bad, already latched", timebase_sample(&t, 4051, 4000), 0);
    expect_u32("faults stay 1", t.faults, 1);
}

static void test_negative_skew(void)
{
    timebase_t t;
    timebase_init(&t);

    expect_int("neg1", timebase_sample(&t, 1000, 1051), 0);
    expect_int("skew", (int)t.skew_ms, -51);
    expect_int("neg2", timebase_sample(&t, 2000, 2051), 0);
    expect_int("neg3", timebase_sample(&t, 3000, 3051), 1);
    expect_int("latched", t.latched, 1);
}

static void test_good_sample_clears_streak(void)
{
    timebase_t t;
    timebase_init(&t);

    timebase_sample(&t, 1051, 1000);
    timebase_sample(&t, 2051, 2000);
    expect_int("recovered", timebase_sample(&t, 3000, 3001), 0);
    expect_u32("streak cleared", t.streak, 0);
    expect_int("not latched", t.latched, 0);
    expect_u32("no faults", t.faults, 0);
}

static void test_clear_keeps_count(void)
{
    timebase_t t;
    uint32_t i;

    timebase_init(&t);
    for (i = 0; i < TIMEBASE_FAULT_STREAK; i++) {
        timebase_sample(&t, 1000U * (i + 1U) + 51U, 1000U * (i + 1U));
    }
    expect_u32("one fault", t.faults, 1);

    timebase_clear(&t);
    expect_int("latch cleared", t.latched, 0);
    expect_u32("streak cleared", t.streak, 0);
    expect_u32("count kept", t.faults, 1);

    for (i = 0; i < TIMEBASE_FAULT_STREAK; i++) {
        timebase_sample(&t, 1000U * (i + 1U) + 51U, 1000U * (i + 1U));
    }
    expect_u32("second fault", t.faults, 2);
    expect_int("latched again", t.latched, 1);
}

static void test_wrap_near(void)
{
    timebase_t t;
    timebase_init(&t);

    /* 26 ms apart across the uint32 boundary. Signed subtract stays in limit. */
    expect_int("wrap", timebase_sample(&t, 0xFFFFFFF0U, 10U), 0);
    expect_int("wrap skew", (int)t.skew_ms, -26);
    expect_u32("wrap streak", t.streak, 0);
}

int main(void)
{
    test_in_limit();
    test_needs_three_samples();
    test_negative_skew();
    test_good_sample_clears_streak();
    test_clear_keeps_count();
    test_wrap_near();

    if (failures != 0) {
        fprintf(stderr, "%d failure(s)\n", failures);
        return EXIT_FAILURE;
    }
    printf("timebase tests ok\n");
    return EXIT_SUCCESS;
}
