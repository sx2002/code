#include "io.h"
#include <wrl/client.h>
#include <wincodec.h>
#include <msxml6.h>
#include <comdef.h>
using Microsoft::WRL::ComPtr;

namespace {
void check(HRESULT hr) {
    if (FAILED(hr)) throw std::runtime_error("Windows I/O error " + std::to_string(hr));
}

template<class T>
ComPtr<T> create(REFCLSID cls) {
    ComPtr<T> obj;
    check(CoCreateInstance(cls, nullptr, CLSCTX_INPROC_SERVER, IID_PPV_ARGS(&obj)));
    return obj;
}

auto document() {
    auto doc = create<IXMLDOMDocument2>(__uuidof(DOMDocument60));
    check(doc->put_async(VARIANT_FALSE));
    check(doc->put_resolveExternals(VARIANT_FALSE));
    check(doc->setProperty(_bstr_t(L"ProhibitDTD"), _variant_t(true)));
    return doc;
}

auto node(IXMLDOMDocument2* doc, const wchar_t* xpath) {
    ComPtr<IXMLDOMNode> result;
    check(doc->selectSingleNode(_bstr_t(xpath), &result));
    if (!result) throw std::runtime_error("Missing order element");
    return result;
}

constexpr auto inputPath = L"/root/input/imageData/data";
const wchar_t* outputPath(bool encode) {
    return encode ? L"/root/output/binaryData/data" : L"/root/output/image";
}
}

Order readOrder(const fs::path& file, bool encode) {
    auto doc = document();
    VARIANT_BOOL ok;
    check(doc->load(_variant_t(file.c_str()), &ok));
    if (!ok) throw std::runtime_error("Cannot load order XML");
    auto path = [&](const wchar_t* xpath) {
        _bstr_t value;
        check(node(doc.Get(), xpath)->get_text(value.GetAddress()));
        if (!value.length()) throw std::runtime_error("Empty order path");
        return (file.parent_path() / static_cast<const wchar_t*>(value)).lexically_normal();
    };
    return {path(inputPath), path(outputPath(encode))};
}

void writeOrder(const fs::path& file, const Order& order, bool encode) {
    auto doc = document();
    std::wstring xml = L"<root><input><imageData><data/></imageData></input><output>";
    xml += encode ? L"<binaryData><data/></binaryData>" : L"<image/>";
    xml += L"</output></root>";
    VARIANT_BOOL ok;
    check(doc->loadXML(_bstr_t(xml.c_str()), &ok));
    if (!ok) throw std::runtime_error("Cannot create order XML");
    check(node(doc.Get(), inputPath)->put_text(_bstr_t(order.input.c_str())));
    check(node(doc.Get(), outputPath(encode))->put_text(_bstr_t(order.output.c_str())));
    check(doc->save(_variant_t(file.c_str())));
}

Image readImage(const fs::path& file) {
    auto factory = create<IWICImagingFactory>(CLSID_WICImagingFactory);
    ComPtr<IWICBitmapDecoder> decoder;
    check(factory->CreateDecoderFromFilename(file.c_str(), nullptr, GENERIC_READ,
                                            WICDecodeMetadataCacheOnDemand, &decoder));
    ComPtr<IWICBitmapFrameDecode> frame;
    check(decoder->GetFrame(0, &frame));
    Image image{};
    check(frame->GetSize(&image.width, &image.height));
    GUID format;
    check(frame->GetPixelFormat(&format));
    if (format != GUID_WICPixelFormat16bppGray)
        throw std::runtime_error("Expected 16-bit grayscale TIFF");
    size_t count = size_t(image.width) * image.height;
    if (!count || count > UINT_MAX / 2) throw std::runtime_error("Invalid dimensions");
    image.pixels.resize(count);
    check(frame->CopyPixels(nullptr, image.width * 2, UINT(count * 2),
                            reinterpret_cast<BYTE*>(image.pixels.data())));
    return image;
}

void writeImage(const fs::path& file, const Image& image) {
    size_t count = size_t(image.width) * image.height;
    if (!count || count > UINT_MAX / 2 || count != image.pixels.size())
        throw std::runtime_error("Invalid image buffer");
    auto factory = create<IWICImagingFactory>(CLSID_WICImagingFactory);
    ComPtr<IWICStream> stream;
    check(factory->CreateStream(&stream));
    check(stream->InitializeFromFilename(file.c_str(), GENERIC_WRITE));
    ComPtr<IWICBitmapEncoder> encoder;
    check(factory->CreateEncoder(GUID_ContainerFormatTiff, nullptr, &encoder));
    check(encoder->Initialize(stream.Get(), WICBitmapEncoderNoCache));
    ComPtr<IWICBitmapFrameEncode> frame;
    check(encoder->CreateNewFrame(&frame, nullptr));
    check(frame->Initialize(nullptr));
    check(frame->SetSize(image.width, image.height));
    GUID format = GUID_WICPixelFormat16bppGray;
    check(frame->SetPixelFormat(&format));
    if (format != GUID_WICPixelFormat16bppGray) throw std::runtime_error("Unsupported format");
    auto data = reinterpret_cast<const BYTE*>(image.pixels.data());
    check(frame->WritePixels(image.height, image.width * 2, UINT(count * 2),
                             const_cast<BYTE*>(data)));
    check(frame->Commit());
    check(encoder->Commit());
}
