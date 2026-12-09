#pragma once
#include <cassert>
#include <cstdint>
#include <cstddef>
#include <map>
#include <vector>

enum Error { OK, FAILED };
struct RID {
    int id = 0;
    bool is_valid() const { return id != 0; }
};
struct Vector3 {
    double x, y, z;
    Vector3(double a = 0, double b = 0, double c = 0) : x(a), y(b), z(c) {}
};
template<class T> class Vector : public std::vector<T> {
public:
    using std::vector<T>::vector;
    const T *ptr() const { return this->data(); }
    void append_array(const Vector &other) { this->insert(this->end(), other.begin(), other.end()); }
};
class RenderingDevice {
public:
    enum { DATA_FORMAT_R8G8B8A8_UNORM, DATA_FORMAT_R8G8B8A8_SRGB,
        DATA_FORMAT_B8G8R8A8_UNORM, DATA_FORMAT_B8G8R8A8_SRGB, TEXTURE_TYPE_2D = 9,
        TEXTURE_SAMPLES_1 = 0, TEXTURE_USAGE_CAN_COPY_FROM_BIT = 1,
        TEXTURE_USAGE_CAN_COPY_TO_BIT = 2, TEXTURE_USAGE_CPU_READ_BIT = 4 };
    struct TextureFormat {
        int format = DATA_FORMAT_R8G8B8A8_UNORM, texture_type = 12, samples = TEXTURE_SAMPLES_1;
        uint32_t width = 4, height = 3, depth = 1, array_layers = 2, mipmaps = 1, usage_bits = TEXTURE_USAGE_CAN_COPY_FROM_BIT;
        bool is_resolve_buffer = false;
    };
    struct TextureView {};
    struct Texture { TextureFormat format; Vector<uint8_t> data; };
    std::map<int, Texture> textures;
    int creates = 0, reads = 0, copies = 0, frees = 0, fail_copy = 0, next = 2;
    bool fail_create = false, short_read = false, queued = false;
    RenderingDevice() {
        TextureFormat format;
        Vector<uint8_t> data(size_t(format.width) * format.height * 8);
        for (size_t i = 0; i < data.size(); ++i) data[i] = uint8_t(i + 17);
        textures.emplace(1, Texture{format, data});
    }
    bool texture_is_valid(RID id) const { return textures.count(id.id) != 0; }
    TextureFormat texture_get_format(RID id) const { return textures.at(id.id).format; }
    RID texture_create(const TextureFormat &format, TextureView) {
        ++creates;
        if (fail_create) return {};
        assert(format.texture_type == TEXTURE_TYPE_2D && format.array_layers == 1);
        assert(!(format.usage_bits & TEXTURE_USAGE_CPU_READ_BIT));
        RID id{next++};
        textures.emplace(id.id, Texture{format, Vector<uint8_t>(size_t(format.width) * format.height * 4)});
        return id;
    }
    Error texture_copy(RID source, RID target, Vector3 from, Vector3 to, Vector3 size,
            uint32_t from_mip, uint32_t to_mip, uint32_t from_layer, uint32_t to_layer) {
        ++copies;
        if (copies == fail_copy) return FAILED;
        assert(from_mip == 0 && to_mip == 0 && to_layer == 0 && from_layer < 2);
        assert(from.x == 0 && from.y == 0 && from.z == 0 && to.x == 0 && to.z == 0 && size.z == 1);
        auto &src = textures.at(source.id); auto &dst = textures.at(target.id);
        assert(size.x == src.format.width && size.y == src.format.height && to.y == from_layer * src.format.height);
        size_t eye = size_t(src.format.width) * src.format.height * 4;
        for (size_t i = 0; i < eye; ++i) dst.data[size_t(to.y) * src.format.width * 4 + i] = src.data[from_layer * eye + i];
        queued = true;
        return OK;
    }
    Vector<uint8_t> texture_get_data(RID id, uint32_t layer) {
        ++reads;
        queued = false; // Actual GPU getter flushes and waits for ALL queued copies.
        if (short_read) return {};
        auto &texture = textures.at(id.id);
        size_t eye = size_t(texture.format.width) * texture.format.height * 4;
        assert(layer < texture.format.array_layers);
        return Vector<uint8_t>(texture.data.begin() + layer * eye, texture.data.begin() + (layer + 1) * eye);
    }
    void free(RID id) { assert(!queued); ++frees; textures.erase(id.id); }
};
