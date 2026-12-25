#include "shared/json_config.hpp"

#include <gtest/gtest.h>

#include <cstdlib>
#include <system_error>

namespace
{

class JsonConfigFileTest : public testing::Test
{
protected:
    void SetUp() override
    {
        auto pattern { (std::filesystem::temp_directory_path() / "messenger-json-test-XXXXXX").string() };
        const auto* path { ::mkdtemp(pattern.data()) };
        ASSERT_NE(path, nullptr);
        directory_ = path;
    }

    void TearDown() override
    {
        if (directory_.empty()) return;
        std::error_code error;
        std::filesystem::remove_all(directory_, error);
        EXPECT_FALSE(error);
    }

    void write(std::string_view payload) const
    {
        std::ofstream output { directory_ / "config.json" };
        ASSERT_TRUE(output << payload);
    }

    std::filesystem::path directory_;
};

TEST_F(JsonConfigFileTest, ReadsAnObjectAndRejectsMissingFiles)
{
    EXPECT_THROW((void)shd::config::read(directory_ / "missing.json"), std::invalid_argument);
    ASSERT_NO_FATAL_FAILURE(write(R"({"address":"localhost","port":5672})"));
    const auto config(shd::config::read(directory_ / "config.json"));
    EXPECT_EQ(shd::config::text(config, "address", ""), "localhost");
    EXPECT_EQ(shd::config::integer(config, "port", 0, 1, 65535), 5672U);
}

TEST_F(JsonConfigFileTest, RejectsMalformedJsonTrailingDataAndNonObjects)
{
    for (const auto content : {"", "{", "[]", "null", "{} trailing"})
    {
        SCOPED_TRACE(content);
        ASSERT_NO_FATAL_FAILURE(write(content));
        EXPECT_THROW((void)shd::config::read(directory_ / "config.json"), std::invalid_argument);
    }
}

TEST(JsonConfigTest, TextUsesFallbackOnlyForMissingFields)
{
    const auto config(nlohmann::json::parse(R"({"text":"value","empty":"","nul":"a\u0000b","wrong":42})"));
    EXPECT_EQ(shd::config::text(config, "missing", "fallback"), "fallback");
    EXPECT_EQ(shd::config::text(config, "text", "fallback"), "value");
    for (const auto key : {"empty", "nul", "wrong"})
    {
        SCOPED_TRACE(key);
        EXPECT_THROW((void)shd::config::text(config, key, "fallback"), std::invalid_argument);
    }
}

TEST(JsonConfigTest, ValidatesIntegerTypeAndInclusiveBoundsBeforeConversion)
{
    const auto config(nlohmann::json::parse(
        R"({"min":1,"max":65535,"below":0,"above":65536,"negative":-1,"float":1.0,"boolean":true,"text":"1","huge":18446744073709551616})"));
    EXPECT_EQ(shd::config::integer(config, "missing", 42, 1, 65535), 42U);
    EXPECT_EQ(shd::config::integer(config, "min", 0, 1, 65535), 1U);
    EXPECT_EQ(shd::config::integer(config, "max", 0, 1, 65535), 65535U);
    for (const auto key : {"below", "above", "negative", "float", "boolean", "text", "huge"})
    {
        SCOPED_TRACE(key);
        EXPECT_THROW((void)shd::config::integer(config, key, 0, 1, 65535), std::invalid_argument);
    }
}

} // namespace
