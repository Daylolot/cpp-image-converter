#include "bmp_image.h"
#include "pack_defines.h"

#include <cstddef>
#include <cstdint>
#include <fstream>
#include <limits>
#include <vector>

using namespace std;

namespace img_lib {

constexpr uint16_t BMP_SIGNATURE = 0x4D42;
constexpr uint16_t BITS_PER_PIXEL = 24;
constexpr int BMP_ALIGNMENT = 4;
constexpr int BYTES_PER_PIXEL = BITS_PER_PIXEL / 8;
constexpr uint16_t COLOR_PLANES = 1;
constexpr uint32_t NO_COMPRESSION = 0;

PACKED_STRUCT_BEGIN BitmapFileHeader {
    uint16_t type = BMP_SIGNATURE;
    uint32_t file_size = 0;
    uint32_t reserved = 0;
    uint32_t data_offset = 0;
} PACKED_STRUCT_END

PACKED_STRUCT_BEGIN BitmapInfoHeader {
    uint32_t header_size = sizeof(BitmapInfoHeader);
    int32_t width = 0;
    int32_t height = 0;
    uint16_t planes = COLOR_PLANES;
    uint16_t bits_per_pixel = BITS_PER_PIXEL;
    uint32_t compression = NO_COMPRESSION;
    uint32_t image_size = 0;
    int32_t horizontal_resolution = 11811;
    int32_t vertical_resolution = 11811;
    uint32_t colors_used = 0;
    uint32_t important_colors = 0x1000000;
} PACKED_STRUCT_END

static_assert(sizeof(BitmapFileHeader) == 14);
static_assert(sizeof(BitmapInfoHeader) == 40);

constexpr uint32_t BMP_DATA_OFFSET = sizeof(BitmapFileHeader) + sizeof(BitmapInfoHeader);

static int GetBMPStride(int width) {
    return BMP_ALIGNMENT
        * ((width * BYTES_PER_PIXEL + BMP_ALIGNMENT - 1) / BMP_ALIGNMENT);
}

bool SaveBMP(const Path& file, const Image& image) {
    if (!image) {
        return false;
    }
    ofstream output(file, ios::binary);
    if (!output) {
        return false;
    }

    const int width = image.GetWidth();
    const int height = image.GetHeight();
    const int stride = GetBMPStride(width);
    BitmapFileHeader file_header;
    file_header.data_offset = BMP_DATA_OFFSET;
    BitmapInfoHeader info_header;
    info_header.width = width;
    info_header.height = height;
    info_header.image_size = static_cast<uint32_t>(stride) * height;
    file_header.file_size = file_header.data_offset + info_header.image_size;
    output.write(reinterpret_cast<const char*>(&file_header), sizeof(file_header));
    output.write(reinterpret_cast<const char*>(&info_header), sizeof(info_header));

    vector<char> row(static_cast<size_t>(stride), 0);
    for (int y = height - 1; y >= 0; --y) {
        const Color* line = image.GetLine(y);
        for (int x = 0; x < width; ++x) {
            const size_t offset = static_cast<size_t>(x) * BYTES_PER_PIXEL;
            row[offset] = static_cast<char>(to_integer<unsigned char>(line[x].b));
            row[offset + 1] = static_cast<char>(to_integer<unsigned char>(line[x].g));
            row[offset + 2] = static_cast<char>(to_integer<unsigned char>(line[x].r));
        }
        output.write(row.data(), row.size());
        if (!output) {
            return false;
        }
    }
    return true;
}

Image LoadBMP(const Path& file) {
    ifstream input(file, ios::binary);
    if (!input) {
        return {};
    }
    BitmapFileHeader file_header;
    BitmapInfoHeader info_header;
    input.read(reinterpret_cast<char*>(&file_header), sizeof(file_header));
    input.read(reinterpret_cast<char*>(&info_header), sizeof(info_header));
    if (!input
        || file_header.type != BMP_SIGNATURE
        || file_header.data_offset < BMP_DATA_OFFSET
        || info_header.header_size != sizeof(BitmapInfoHeader)
        || info_header.width <= 0
        || info_header.height <= 0
        || info_header.planes != COLOR_PLANES
        || info_header.bits_per_pixel != BITS_PER_PIXEL
        || info_header.compression != NO_COMPRESSION) {
        return {};
    }

    const int width = info_header.width;
    const int height = info_header.height;
    if (width > (numeric_limits<int>::max() - BMP_ALIGNMENT + 1) / BYTES_PER_PIXEL) {
        return {};
    }
    const int stride = GetBMPStride(width);
    const uint64_t expected_size = static_cast<uint64_t>(stride) * height;
    if (expected_size > UINT32_MAX
        || info_header.image_size != expected_size
        || static_cast<uint64_t>(file_header.file_size)
            < file_header.data_offset + expected_size) {
        return {};
    }
    input.seekg(file_header.data_offset, ios::beg);
    if (!input) {
        return {};
    }

    Image image(width, height, Color::Black());
    vector<unsigned char> row(static_cast<size_t>(stride));
    for (int file_y = 0; file_y < height; ++file_y) {
        input.read(reinterpret_cast<char*>(row.data()), row.size());
        if (!input) {
            return {};
        }
        Color* line = image.GetLine(height - 1 - file_y);
        for (int x = 0; x < width; ++x) {
            const size_t offset = static_cast<size_t>(x) * BYTES_PER_PIXEL;
            line[x] = Color{byte{row[offset + 2]}, byte{row[offset + 1]}, byte{row[offset]}, byte{255}};
        }
    }
    return image;
}

}  // namespace img_lib
