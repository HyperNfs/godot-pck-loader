// SPDX-License-Identifier: MIT
#include "../engine/ps4/psvr/stereo_readback.h"
#include <cstdio>

int main()
{
    using RD = RenderingDevice;
    for (int pixel_format = RD::DATA_FORMAT_R8G8B8A8_UNORM; pixel_format <= RD::DATA_FORMAT_B8G8R8A8_SRGB; ++pixel_format) {
        RD rd;
        rd.textures.at(1).format.format = pixel_format;
        PsvrStereoReadback reader;
        bool batched = false;
        auto source = rd.texture_get_format(RID{1});
        auto data = reader.read(&rd, RID{1}, source, batched);
        assert(batched && rd.reads == 1 && rd.copies == 2 && rd.creates == 1);
        assert(data == rd.textures.at(1).data); // Top/left then bottom/right, no row/eye swaps.
        assert(reader.read(&rd, RID{1}, source, batched) == data);
        assert(batched && rd.creates == 1 && rd.reads == 2);
        source.format = source.format == RD::DATA_FORMAT_R8G8B8A8_UNORM ? RD::DATA_FORMAT_B8G8R8A8_UNORM : RD::DATA_FORMAT_R8G8B8A8_UNORM;
        rd.textures.at(1).format = source;
        assert(reader.read(&rd, RID{1}, source, batched) == data);
        assert(batched && rd.creates == 2 && rd.frees == 1);
        reader.clear(&rd);
        reader.clear(&rd);
        assert(rd.textures.size() == 1 && rd.frees == 2);
    }
    for (int failure = 0; failure < 3; ++failure) {
        RD rd;
        rd.fail_create = failure == 0;
        rd.fail_copy = failure;
        PsvrStereoReadback reader;
        bool batched = true;
        auto data = reader.read(&rd, RID{1}, rd.texture_get_format(RID{1}), batched);
        assert(!batched && rd.reads == 2 && data == rd.textures.at(1).data);
        assert(rd.textures.size() == 1 && !rd.queued); // Failed second copy drains before free.
        const int creates = rd.creates, copies = rd.copies;
        assert(reader.read(&rd, RID{1}, rd.texture_get_format(RID{1}), batched) == data);
        assert(!batched && rd.reads == 4 && rd.creates == creates && rd.copies == copies);
        reader.clear(&rd);
        rd.fail_create = false;
        rd.fail_copy = 0;
        assert(reader.read(&rd, RID{1}, rd.texture_get_format(RID{1}), batched) == data);
        assert(batched && rd.reads == 5);
        reader.clear(&rd);
    }
    {
        RD rd;
        rd.short_read = true;
        PsvrStereoReadback reader;
        bool batched = true;
        assert(reader.read(&rd, RID{1}, rd.texture_get_format(RID{1}), batched).empty());
        assert(!batched && rd.reads == 3 && rd.textures.size() == 1);
        assert(reader.read(nullptr, RID{1}, {}, batched).empty());
        assert(reader.read(&rd, RID{}, {}, batched).empty());
        for (int invalid = 0; invalid < 9; ++invalid) {
            auto format = rd.texture_get_format(RID{1});
            switch (invalid) {
                case 0: format.width = 0; break;
                case 1: format.height = 4097; break;
                case 2: format.array_layers = 1; break;
                case 3: format.depth = 2; break;
                case 4: format.mipmaps = 2; break;
                case 5: format.samples = 2; break;
                case 6: format.usage_bits = 0; break;
                case 7: format.format = 999; break;
                case 8: format.width = 4097; break;
            }
            assert(reader.read(&rd, RID{1}, format, batched).empty());
        }
        assert(rd.reads == 3);
        reader.clear(nullptr);
    }
    puts("PASS: real stereo-readback helper: one fenced read, exact eye/row/colour bytes, atlas reuse, format changes, failure drain/fallback, bounds and retryable cleanup");
}
