#pragma once
#include <juce_core/juce_core.h>
#include <cstring>

namespace sst {
// Only the native chooser supplies a path. No filesystem paths cross the
// browser bridge. Schema validation and conflict handling stay in presetStore.
inline constexpr int maxBankBytes=4*1024*1024;
inline juce::Result readBank(const juce::File& file,juce::String& text) {
    juce::FileInputStream stream(file);
    if (!stream.openedOk()) return juce::Result::fail("Cannot open bank.");
    auto size=stream.getTotalLength();
    if (size<=0 || size>maxBankBytes) return juce::Result::fail("Expected a bank of up to 4 MiB.");
    juce::MemoryBlock data;
    if (stream.readIntoMemoryBlock(data,size)!=size) return juce::Result::fail("Cannot read bank.");
    auto* bytes=static_cast<const char*>(data.getData());
    if (std::memchr(bytes,0,size_t(size)) || !juce::CharPointer_UTF8::isValidString(bytes,int(size)))
        return juce::Result::fail("Expected UTF-8 bank data.");
    text=juce::String::fromUTF8(bytes,int(size));
    return juce::Result::ok();
}
inline juce::Result writeBank(const juce::File& file,const juce::String& text) {
    auto bytes=text.getNumBytesAsUTF8();
    if (!bytes || bytes>maxBankBytes) return juce::Result::fail("Expected a bank of up to 4 MiB.");
    if (!file.hasFileExtension("json")) return juce::Result::fail("Choose a .json file.");
    if (!file.replaceWithData(text.toRawUTF8(),bytes)) return juce::Result::fail("Cannot write bank.");
    return juce::Result::ok();
}
}
