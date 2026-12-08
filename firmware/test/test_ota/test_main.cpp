#include <unity.h>

#include <cstdio>
#include <cstring>

#include "ota_logic.h"

void setUp() {}
void tearDown() {}

static otalogic::Manifest parse(const char* json, uint32_t maxSize = 1310720) {
    return otalogic::parseManifest(json, std::strlen(json), maxSize);
}

void test_compare_versions() {
    TEST_ASSERT_EQUAL(0, otalogic::compareVersions("1.2.3", "1.2.3"));
    TEST_ASSERT_TRUE(otalogic::compareVersions("1.2.3", "1.2.4") < 0);
    TEST_ASSERT_TRUE(otalogic::compareVersions("1.10.0", "1.9.9") > 0);  // numbers, not text
    TEST_ASSERT_TRUE(otalogic::compareVersions("2", "1.9") > 0);
    TEST_ASSERT_EQUAL(0, otalogic::compareVersions("1", "1.0.0"));
    // A local build without version is older than every release.
    TEST_ASSERT_TRUE(otalogic::compareVersions("", "0.0.1") < 0);
    TEST_ASSERT_TRUE(otalogic::compareVersions("dev", "1.0.0") < 0);
    TEST_ASSERT_TRUE(otalogic::compareVersions("1.0.0", "dev") > 0);
    TEST_ASSERT_EQUAL(0, otalogic::compareVersions("dev", ""));
}

void test_valid_versions() {
    TEST_ASSERT_TRUE(otalogic::isValidVersion("1.0.0"));
    TEST_ASSERT_TRUE(otalogic::isValidVersion("12"));
    TEST_ASSERT_FALSE(otalogic::isValidVersion("1.0.0.0"));
    TEST_ASSERT_FALSE(otalogic::isValidVersion("1..0"));
    TEST_ASSERT_FALSE(otalogic::isValidVersion("v1.0"));
    TEST_ASSERT_FALSE(otalogic::isValidVersion("1.0-rc1"));
    TEST_ASSERT_FALSE(otalogic::isValidVersion("1.0."));
    TEST_ASSERT_FALSE(otalogic::isValidVersion(""));
    TEST_ASSERT_FALSE(otalogic::isValidVersion(nullptr));
    TEST_ASSERT_FALSE(otalogic::isValidVersion("1.999999.0"));
}

void test_manifest_ok() {
    const otalogic::Manifest m =
        parse("{\"version\":\"1.2.0\",\"size\":1012345,\"signature\":\"MEUCIQ+/ab==\",\"summary\":\"Neue Effekte\"}");
    TEST_ASSERT_TRUE(m.valid);
    TEST_ASSERT_EQUAL_STRING("1.2.0", m.version);
    TEST_ASSERT_EQUAL_UINT32(1012345, m.size);
    TEST_ASSERT_EQUAL_STRING("MEUCIQ+/ab==", m.signature);
    TEST_ASSERT_EQUAL_STRING("Neue Effekte", m.summary);
    TEST_ASSERT_TRUE(parse("{\"version\":\"1.2.0\",\"size\":5,\"signature\":\"QQ==\"}").valid);  // summary optional
}

void test_manifest_rejected() {
    TEST_ASSERT_FALSE(parse("nicht json").valid);
    TEST_ASSERT_FALSE(parse("{\"size\":5,\"signature\":\"QQ==\"}").valid);
    TEST_ASSERT_FALSE(parse("{\"version\":\"v1\",\"size\":5,\"signature\":\"QQ==\"}").valid);
    TEST_ASSERT_FALSE(parse("{\"version\":\"1.0\",\"signature\":\"QQ==\"}").valid);
    TEST_ASSERT_FALSE(parse("{\"version\":\"1.0\",\"size\":0,\"signature\":\"QQ==\"}").valid);
    TEST_ASSERT_FALSE(parse("{\"version\":\"1.0\",\"size\":-5,\"signature\":\"QQ==\"}").valid);
    TEST_ASSERT_FALSE(parse("{\"version\":\"1.0\",\"size\":\"5\",\"signature\":\"QQ==\"}").valid);
    TEST_ASSERT_FALSE(parse("{\"version\":\"1.0\",\"size\":2000000,\"signature\":\"QQ==\"}").valid);  // too big
    TEST_ASSERT_FALSE(parse("{\"version\":\"1.0\",\"size\":5,\"signature\":\"\"}").valid);
    TEST_ASSERT_FALSE(parse("{\"version\":\"1.0\",\"size\":5,\"signature\":\"QQ==<script>\"}").valid);
    char longSignature[200];
    std::memset(longSignature, 'A', sizeof longSignature);
    longSignature[sizeof longSignature - 1] = '\0';
    char json[300];
    std::snprintf(json, sizeof json, "{\"version\":\"1.0\",\"size\":5,\"signature\":\"%s\"}", longSignature);
    TEST_ASSERT_FALSE(parse(json).valid);
}

void test_manifest_long_summary_is_cut() {
    char summary[400];
    std::memset(summary, 'x', sizeof summary);
    summary[sizeof summary - 1] = '\0';
    char json[600];
    std::snprintf(json, sizeof json, "{\"version\":\"1.0\",\"size\":5,\"signature\":\"QQ==\",\"summary\":\"%s\"}", summary);
    const otalogic::Manifest m = parse(json);
    TEST_ASSERT_TRUE(m.valid);
    TEST_ASSERT_EQUAL_size_t(otalogic::kMaxSummary, std::strlen(m.summary));
}

int main() {
    UNITY_BEGIN();
    RUN_TEST(test_compare_versions);
    RUN_TEST(test_valid_versions);
    RUN_TEST(test_manifest_ok);
    RUN_TEST(test_manifest_rejected);
    RUN_TEST(test_manifest_long_summary_is_cut);
    return UNITY_END();
}
