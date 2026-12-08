#include <unity.h>
#include "Data.h"

using namespace jdb;

void setUp() {}
void tearDown() {}

void test_datas_conhecidas() {
  TEST_ASSERT_EQUAL_UINT32(946684800u, paraEpoch(DataHora{2000, 1, 1, 0, 0, 0}));
  TEST_ASSERT_EQUAL_UINT32(1704067200u, paraEpoch(DataHora{2024, 1, 1, 0, 0, 0}));
  // 08/12/2026 21:41:08 UTC
  TEST_ASSERT_EQUAL_UINT32(1796766068u, paraEpoch(DataHora{2026, 12, 8, 21, 41, 8}));
  TEST_ASSERT_EQUAL_UINT32(1709164800u, paraEpoch(DataHora{2024, 2, 29, 0, 0, 0}));
}

void test_ida_e_volta() {
  for (uint32_t t = 946684800u; t < 4102444800u; t += 86400u * 37 + 3671) {
    const DataHora d = deEpoch(t);
    TEST_ASSERT_TRUE(dataValida(d));
    TEST_ASSERT_EQUAL_UINT32(t, paraEpoch(d));
  }
}

void test_data_invalida() {
  TEST_ASSERT_FALSE(dataValida(DataHora{2025, 2, 29, 0, 0, 0}));
  TEST_ASSERT_TRUE(dataValida(DataHora{2028, 2, 29, 0, 0, 0}));
  TEST_ASSERT_FALSE(dataValida(DataHora{2026, 13, 1, 0, 0, 0}));
  TEST_ASSERT_FALSE(dataValida(DataHora{1999, 12, 31, 0, 0, 0}));
  TEST_ASSERT_FALSE(dataValida(DataHora{2026, 4, 31, 0, 0, 0}));
}

int main(int, char**) {
  UNITY_BEGIN();
  RUN_TEST(test_datas_conhecidas);
  RUN_TEST(test_ida_e_volta);
  RUN_TEST(test_data_invalida);
  return UNITY_END();
}
