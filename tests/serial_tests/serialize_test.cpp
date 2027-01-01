#include <gmock/gmock.h>
#include <gtest/gtest.h>

#include <reshuffle/serialize.hpp>

#include "aggregate_data.hpp"
#include "fixed_size_data.hpp"
#include "non_aggregate_data.hpp"

using namespace reshuffle::internal;

using ::testing::Eq;

TEST(Serialize, WorksOnAggregateData) {
    const auto aggregates = std::vector{AggregateData{"one", 1}, AggregateData{"two", 2}};

    const auto bytes = serialize(aggregates);
    const auto deserialized_aggregates = deserialize<AggregateData>(bytes);

    EXPECT_THAT(aggregates, Eq(deserialized_aggregates));
}

TEST(Serialize, WorksOnAggregateDataThatHasImplementedSerialize) {
    const auto non_aggregates = std::vector{NonAggregateDataSerializable{"one", 1},
                                            NonAggregateDataSerializable{"two", 2}};

    const auto bytes = serialize(non_aggregates);
    const auto deserialized_non_aggregates = deserialize<NonAggregateDataSerializable>(bytes);

    EXPECT_THAT(non_aggregates, Eq(deserialized_non_aggregates));
}

TEST(Serialize, WorksOnAggregateDataThatHasImplementedSerializeWithLookup) {
    const auto non_aggregates =
            std::vector{NonAggregateDataSerializableWithArgumentLookup{"one", 1},
                        NonAggregateDataSerializableWithArgumentLookup{"two", 2}};

    const auto bytes = serialize(non_aggregates);
    const auto deserialized_non_aggregates =
            deserialize<NonAggregateDataSerializableWithArgumentLookup>(bytes);

    EXPECT_THAT(non_aggregates, Eq(deserialized_non_aggregates));
}

TEST(Serialize, CanBeDoneInPlace) {
    const auto values = std::vector{FixedSizeData{1}, FixedSizeData{2}};
    auto bytes = std::vector<std::byte>(values.size() * sizeof(FixedSizeData));
    serialize(values, bytes);

    const auto deserialized_values = deserialize<FixedSizeData>(bytes);
    EXPECT_THAT(deserialized_values, Eq(values));
}

TEST(Serialize, WorksWithSpans) {
    const auto non_aggregates =
            std::vector{NonAggregateDataSerializableWithArgumentLookup{"one", 1},
                        NonAggregateDataSerializableWithArgumentLookup{"two", 2}};

    const auto bytes = serialize(std::span{non_aggregates});
    const auto deserialized_non_aggregates =
            deserialize<NonAggregateDataSerializableWithArgumentLookup>(bytes);

    EXPECT_THAT(non_aggregates, Eq(deserialized_non_aggregates));
}

TEST(Serialize, CanBeDoneInPlaceWithSpans) {
    const auto values = std::vector{FixedSizeData{1}, FixedSizeData{2}};
    auto bytes = std::vector<std::byte>(values.size() * sizeof(FixedSizeData));
    serialize(std::span{values}, bytes);

    const auto deserialized_values = deserialize<FixedSizeData>(bytes);
    EXPECT_THAT(deserialized_values, Eq(values));
}

TEST(Deserialize, WorksWithSpans) {
    const auto non_aggregates =
            std::vector{NonAggregateDataSerializableWithArgumentLookup{"one", 1},
                        NonAggregateDataSerializableWithArgumentLookup{"two", 2}};

    const auto bytes = serialize(non_aggregates);
    const auto deserialized_non_aggregates =
            deserialize<NonAggregateDataSerializableWithArgumentLookup>(std::span{bytes});

    EXPECT_THAT(non_aggregates, Eq(deserialized_non_aggregates));
}

// Fixed-size values are read into a vector allocated once with room for exactly all of them (appending them one by one
// would leave extra capacity)
TEST(Deserialize, AllocatesExactlyTheValuesForFixedSizeData) {
    auto values = std::vector<FixedSizeData>{};
    for (int i = 0; i < 100; ++i) { values.push_back(FixedSizeData{i}); }
    const auto bytes = serialize(values);

    const auto deserialized_values = deserialize<FixedSizeData>(bytes);

    EXPECT_THAT(deserialized_values, Eq(values));
    EXPECT_THAT(deserialized_values.capacity(), Eq(values.size()));
}

TEST(Deserialize, FailsIfTheBytesAreNotAWholeNumberOfFixedSizeValues) {
    const auto values = std::vector{FixedSizeData{1}, FixedSizeData{2}, FixedSizeData{3}};
    auto bytes = serialize(values);
    bytes.pop_back();

    EXPECT_THROW(const auto _ = deserialize<FixedSizeData>(bytes), std::invalid_argument);
}

TEST(GetSerializedSize, ReturnsTheNumberOfBytesOfOneSerializedValue) {
    EXPECT_THAT(get_serialized_size<FixedSizeData>(), Eq(sizeof(int)));
}

TEST(Serialize, ProducesExactlyTheBytesOfTheValuesForFixedSizeData) {
    const auto values = std::vector{FixedSizeData{1}, FixedSizeData{2}, FixedSizeData{3}};

    const auto bytes = serialize(values);

    EXPECT_THAT(bytes.size(), Eq(values.size() * get_serialized_size<FixedSizeData>()));
    EXPECT_THAT(deserialize<FixedSizeData>(bytes), Eq(values));
}

TEST(Serialize, WorksWithNoValues) {
    const auto values = std::vector<FixedSizeData>{};

    const auto bytes = serialize(values);

    EXPECT_TRUE(bytes.empty());
    EXPECT_TRUE(deserialize<FixedSizeData>(bytes).empty());
}
