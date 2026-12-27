#pragma once

#include <cstddef>
#include <cstdint>
#include <unordered_map>

namespace sc3::meshes
{
    class MeshTracking
    {
        std::unordered_map<uint64_t, uint32_t> passes;

    public:
        // 15 bits for the pack file, 25 for its EE address, 8 for repeated draws, 16 for the source vertex.
        uint64_t beginPart(uint32_t file, uint32_t address, std::size_t vertices)
        {
            if (file >= (1u << 15) || !address || address >= (1u << 25) || vertices > (1u << 16))
                return 0;
            const uint64_t block = (uint64_t{file} << 25) | address;
            const uint32_t pass = passes[block]++;
            return pass < 256u ? (block << 24) | (uint64_t{pass} << 16) : 0;
        }

        void endFrame() { passes.clear(); }
    };
}
