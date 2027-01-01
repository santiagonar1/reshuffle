#ifndef TRIVIALLY_COPYABLE_DATA_HPP
#define TRIVIALLY_COPYABLE_DATA_HPP

#include <array>
#include <cstdint>
#include <ostream>

// The same data as MoleculeLJ, but trivially copyable (no virtual functions, no custom serialize), so reshuffle sends
// its bytes as they are instead of serializing it. It has no padding: its 144 bytes are all data
struct TriviallyCopyableParticle {
    std::array<double, 3> r{};
    std::array<double, 3> r_at_rebuild{};
    std::array<double, 3> v{};
    std::array<double, 3> f{};
    std::array<double, 3> old_f{};
    unsigned long id{};
    unsigned long type_id{};
    std::int64_t ownership_state{};

    bool operator==(const TriviallyCopyableParticle &) const = default;
};

inline std::ostream &operator<<(std::ostream &os, const TriviallyCopyableParticle &particle) {
    return os << "TriviallyCopyableParticle{id: " << particle.id << "}";
}

// Trivially copyable, with padding between its members: its bytes (sizeof is 16) differ from its serialized form (9
// bytes), so a test can tell whether it was sent as raw bytes or serialized
struct PaddedData {
    char c{};
    double d{};

    bool operator==(const PaddedData &) const = default;
};

inline std::ostream &operator<<(std::ostream &os, const PaddedData &data) {
    return os << "PaddedData{c: " << data.c << ", d: " << data.d << "}";
}

#endif//TRIVIALLY_COPYABLE_DATA_HPP
