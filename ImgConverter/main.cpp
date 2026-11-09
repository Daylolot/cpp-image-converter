#include <bmp_image.h>
#include <img_lib.h>
#include <jpeg_image.h>
#include <ppm_image.h>

#include <iostream>
#include <string_view>

using namespace std;

class ImageFormatInterface {
public:
    virtual ~ImageFormatInterface() = default;
    virtual bool SaveImage(const img_lib::Path& file, const img_lib::Image& image) const = 0;
    virtual img_lib::Image LoadImage(const img_lib::Path& file) const = 0;
};

class PpmFormat : public ImageFormatInterface {
public:
    bool SaveImage(const img_lib::Path& file, const img_lib::Image& image) const override {
        return img_lib::SavePPM(file, image);
    }
    img_lib::Image LoadImage(const img_lib::Path& file) const override {
        return img_lib::LoadPPM(file);
    }
};
class JpegFormat : public ImageFormatInterface {
public:
    bool SaveImage(const img_lib::Path& file, const img_lib::Image& image) const override {
        return img_lib::SaveJPEG(file, image);
    }
    img_lib::Image LoadImage(const img_lib::Path& file) const override {
        return img_lib::LoadJPEG(file);
    }
};
class BmpFormat : public ImageFormatInterface {
public:
    bool SaveImage(const img_lib::Path& file, const img_lib::Image& image) const override {
        return img_lib::SaveBMP(file, image);
    }
    img_lib::Image LoadImage(const img_lib::Path& file) const override {
        return img_lib::LoadBMP(file);
    }
};

enum class Format { JPEG, PPM, BMP, UNKNOWN };

Format GetFormatByExtension(const img_lib::Path& file) {
    const string ext = file.extension().string();
    if (ext == ".jpg"sv || ext == ".jpeg"sv) {
        return Format::JPEG;
    }
    if (ext == ".ppm"sv) {
        return Format::PPM;
    }
    if (ext == ".bmp"sv) {
        return Format::BMP;
    }
    return Format::UNKNOWN;
}

ImageFormatInterface* GetFormatInterface(const img_lib::Path& file) {
    static PpmFormat ppm;
    static JpegFormat jpeg;
    static BmpFormat bmp;
    switch (GetFormatByExtension(file)) {
        case Format::PPM:
            return &ppm;
        case Format::JPEG:
            return &jpeg;
        case Format::BMP:
            return &bmp;
        case Format::UNKNOWN:
            return nullptr;
    }
    return nullptr;
}

int main(int argc, const char** argv) {
    if (argc != 3) {
        cerr << "Usage: "sv << argv[0] << " <in_file> <out_file>"sv << endl;
        return 1;
    }
    const img_lib::Path input_path = argv[1];
    const img_lib::Path output_path = argv[2];
    auto* input_format = GetFormatInterface(input_path);
    if (!input_format) {
        cerr << "Unknown format of the input file"sv << endl;
        return 2;
    }
    auto* output_format = GetFormatInterface(output_path);
    if (!output_format) {
        cerr << "Unknown format of the output file"sv << endl;
        return 3;
    }
    img_lib::Image image = input_format->LoadImage(input_path);
    if (!image) {
        cerr << "Loading failed"sv << endl;
        return 4;
    }
    if (!output_format->SaveImage(output_path, image)) {
        cerr << "Saving failed"sv << endl;
        return 5;
    }
    cout << "Successfully converted"sv << endl;
}
