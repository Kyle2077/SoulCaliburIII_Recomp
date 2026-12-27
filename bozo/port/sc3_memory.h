#pragma once

#include <cstddef>
#include <cstdint>
#include <cstring>

#ifdef SC3_NATIVE_MEMORY
#include <cstdlib>
#include <memory>
#include <new>
#include <stdexcept>
#endif

namespace sc3::memory
{
#ifdef SC3_NATIVE_MEMORY
    // Selected before the first GuestMemory. Call-log tools and v1 plugins need the flat ABI.
    inline bool enabled = false;
#endif

    struct alignas(16) FrameState
    {
        uint8_t reserved[14];
        uint8_t finished;
        uint8_t unknown[12];
        uint8_t noPackets;
        uint8_t overBudget;
        uint8_t skipped;
        uint8_t remaining[42];
        uint32_t number;
        uint32_t finishCount;
    };

    constexpr uint32_t frameBase = 0x46e5c0;
    static_assert(sizeof(FrameState) == 0x50);

#ifdef SC3_NATIVE_MEMORY
    class Storage
    {
        static constexpr uint32_t program = 0x100000, globals = 0x467100, heap = 0x6556c0;
        static constexpr uint32_t afterFrame = frameBase + sizeof(FrameState);
        static constexpr uint32_t devices = 0x2000000, end = devices + 0x5000;
        static constexpr uint32_t cuts[] = {0, program, globals, frameBase, afterFrame, heap, devices, end};

        struct Free
        {
            void operator()(uint8_t *p) const { std::free(p); }
        };
        std::unique_ptr<uint8_t, Free> blocks_[7];

        static unsigned region(uint32_t offset)
        {
            if (offset >= heap)
                return offset < devices ? 5 : 6;
            if (offset >= frameBase)
                return offset < afterFrame ? 3 : 4;
            return offset >= globals ? 2 : offset >= program ? 1 : 0;
        }

    public:
        Storage()
        {
            for (unsigned i = 0; i < (enabled ? 7u : 1u); ++i)
            {
                const uint32_t bytes = enabled ? cuts[i + 1] - cuts[i] : end;
                blocks_[i].reset(static_cast<uint8_t *>(std::calloc(1, bytes)));
                if (!blocks_[i])
                    throw std::bad_alloc();
            }
            if (enabled)
                ::new (blocks_[region(frameBase)].get()) FrameState{};
        }

        // Bozo's generated function ABI passes one byte pointer through every call.
        uint8_t *handle() { return enabled ? reinterpret_cast<uint8_t *>(this) : blocks_[0].get(); }
        const uint8_t *handle() const { return enabled ? reinterpret_cast<const uint8_t *>(this) : blocks_[0].get(); }

        uint32_t available(uint32_t offset) const
        {
            if (offset >= end)
                return 0;
            return (enabled ? cuts[region(offset) + 1] : end) - offset;
        }

        uint8_t *span(uint32_t offset, uint32_t count) const
        {
            if (offset >= end || count > available(offset))
                return nullptr;
            const unsigned i = enabled ? region(offset) : 0;
            return blocks_[i].get() + (offset - cuts[i]);
        }

        template <class F>
        void visit(uint32_t offset, uint32_t count, F &&fn) const
        {
            if (offset > end || count > end - offset)
                throw std::out_of_range("SC3 memory range");
            if (!count)
                return void(fn(offset == end ? span(end - 1, 1) + 1 : span(offset, 1), 0));
            while (count)
            {
                const uint32_t left = available(offset);
                const uint32_t n = count < left ? count : left;
                fn(span(offset, n), n);
                offset += n;
                count -= n;
            }
        }
    };
#endif

    template <class Byte>
    inline Byte *view(Byte *ram, uint32_t offset, uint32_t count)
    {
#ifdef SC3_NATIVE_MEMORY
        if (enabled)
            return reinterpret_cast<const Storage *>(ram)->span(offset, count);
#endif
        (void)count;
        return ram + offset;
    }

    template <class Byte>
    inline Byte *at(Byte *ram, uint32_t offset, uint32_t count = 1)
    {
        auto *p = view(ram, offset, count);
#ifdef SC3_NATIVE_MEMORY
        if (!p)
            throw std::out_of_range("SC3 non-contiguous memory view");
#endif
        return p;
    }

    inline void read(const uint8_t *ram, uint32_t offset, void *dest, uint32_t count)
    {
        if (!count)
            return;
        if (const auto *p = view(ram, offset, count))
            std::memcpy(dest, p, count);
#ifdef SC3_NATIVE_MEMORY
        else
        {
            auto *out = static_cast<uint8_t *>(dest);
            reinterpret_cast<const Storage *>(ram)->visit(offset, count, [&](uint8_t *p, uint32_t n) {
                std::memcpy(out, p, n);
                out += n;
            });
        }
#endif
    }

    template <class T>
    inline T load(const uint8_t *ram, uint32_t offset)
    {
        T v;
        read(ram, offset, &v, sizeof(v));
        return v;
    }

    inline void write(uint8_t *ram, uint32_t offset, const void *src, uint32_t count)
    {
        if (!count)
            return;
        if (auto *p = view(ram, offset, count))
            std::memcpy(p, src, count);
#ifdef SC3_NATIVE_MEMORY
        else
        {
            auto *from = static_cast<const uint8_t *>(src);
            reinterpret_cast<Storage *>(ram)->visit(offset, count, [&](uint8_t *p, uint32_t n) {
                std::memcpy(p, from, n);
                from += n;
            });
        }
#endif
    }
}
