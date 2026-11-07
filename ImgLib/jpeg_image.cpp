#include "jpeg_image.h"

#include <cstddef>
#include <cstdio>
#include <setjmp.h>
#include <vector>

#include <jpeglib.h>

namespace img_lib {

struct ErrorManager {
    jpeg_error_mgr pub;
    jmp_buf jump_buffer;
};

void ErrorExit(j_common_ptr cinfo) {
    auto* error = reinterpret_cast<ErrorManager*>(cinfo->err);
    longjmp(error->jump_buffer, 1);
}

bool SaveJPEG(const Path& file, const Image& image) {
    FILE* output = nullptr;
#ifdef _MSC_VER
    output = _wfopen(file.wstring().c_str(), L"wb");
#else
    output = fopen(file.string().c_str(), "wb");
#endif
    if (!output) return false;

    jpeg_compress_struct cinfo{};
    ErrorManager error{};
    cinfo.err = jpeg_std_error(&error.pub);
    error.pub.error_exit = ErrorExit;
    if (setjmp(error.jump_buffer)) {
        jpeg_destroy_compress(&cinfo);
        fclose(output);
        return false;
    }
    jpeg_create_compress(&cinfo);
    jpeg_stdio_dest(&cinfo, output);
    cinfo.image_width = image.GetWidth();
    cinfo.image_height = image.GetHeight();
    cinfo.input_components = 3;
    cinfo.in_color_space = JCS_RGB;
    jpeg_set_defaults(&cinfo);
    jpeg_start_compress(&cinfo, TRUE);

    std::vector<JSAMPLE> row(static_cast<size_t>(image.GetWidth()) * 3);
    while (cinfo.next_scanline < cinfo.image_height) {
        const Color* source = image.GetLine(cinfo.next_scanline);
        for (int x = 0; x < image.GetWidth(); ++x) {
            row[x * 3] = std::to_integer<JSAMPLE>(source[x].r);
            row[x * 3 + 1] = std::to_integer<JSAMPLE>(source[x].g);
            row[x * 3 + 2] = std::to_integer<JSAMPLE>(source[x].b);
        }
        JSAMPROW row_pointer = row.data();
        jpeg_write_scanlines(&cinfo, &row_pointer, 1);
    }
    jpeg_finish_compress(&cinfo);
    jpeg_destroy_compress(&cinfo);
    fclose(output);
    return true;
}

Image LoadJPEG(const Path& file) {
    FILE* input = nullptr;
#ifdef _MSC_VER
    input = _wfopen(file.wstring().c_str(), L"rb");
#else
    input = fopen(file.string().c_str(), "rb");
#endif
    if (!input) return {};

    jpeg_decompress_struct cinfo{};
    ErrorManager error{};
    cinfo.err = jpeg_std_error(&error.pub);
    error.pub.error_exit = ErrorExit;
    if (setjmp(error.jump_buffer)) {
        jpeg_destroy_decompress(&cinfo);
        fclose(input);
        return {};
    }
    jpeg_create_decompress(&cinfo);
    jpeg_stdio_src(&cinfo, input);
    jpeg_read_header(&cinfo, TRUE);
    cinfo.out_color_space = JCS_RGB;
    cinfo.output_components = 3;
    jpeg_start_decompress(&cinfo);
    const int stride = cinfo.output_width * cinfo.output_components;
    JSAMPARRAY buffer = (*cinfo.mem->alloc_sarray)
        (reinterpret_cast<j_common_ptr>(&cinfo), JPOOL_IMAGE, stride, 1);
    Image result(cinfo.output_width, cinfo.output_height, Color::Black());
    while (cinfo.output_scanline < cinfo.output_height) {
        const int y = cinfo.output_scanline;
        jpeg_read_scanlines(&cinfo, buffer, 1);
        Color* line = result.GetLine(y);
        for (int x = 0; x < result.GetWidth(); ++x) {
            const JSAMPLE* pixel = buffer[0] + x * 3;
            line[x] = Color{std::byte{pixel[0]}, std::byte{pixel[1]}, std::byte{pixel[2]}, std::byte{255}};
        }
    }
    jpeg_finish_decompress(&cinfo);
    jpeg_destroy_decompress(&cinfo);
    fclose(input);
    return result;
}

}  // namespace img_lib
