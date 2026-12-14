#include "../bozo/port/sc3_crc32.h"
#include <cassert>

int main()
{
    using sc3::kCrc32;
    const auto of = [](const char *text) { return kCrc32(0u, reinterpret_cast<const uint8_t *>(text), std::strlen(text)); };
    assert(of("") == 0u);
    assert(of("a") == 0xE8B7BE43u);
    assert(of("123456789") == 0xCBF43926u);
    assert(of("The quick brown fox jumps over the lazy dog") == 0x414FA339u);

    const char *text = "The quick brown fox jumps over the lazy dog";
    for (size_t cut = 0; cut <= std::strlen(text); ++cut)
    {
        const uint32_t first = kCrc32(0u, reinterpret_cast<const uint8_t *>(text), cut);
        assert(kCrc32(first, reinterpret_cast<const uint8_t *>(text) + cut, std::strlen(text) - cut) == 0x414FA339u);
    }
}
