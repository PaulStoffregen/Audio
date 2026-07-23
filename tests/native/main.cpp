#include <unity.h>

#include "test_effect_fade.h"

void setUp() {}
void tearDown() {}

void testEffectFade()
{
    const char *failure = runEffectFadeTest();
    TEST_ASSERT_NULL_MESSAGE(failure, failure);
}

int main(int, char **)
{
    UNITY_BEGIN();
    RUN_TEST(testEffectFade);
    return UNITY_END();
}