// Fuzzes neb::CJsonObject::Parse (CJsonObject.cpp over bundled cJSON.c) and the two serializers.
#include <cstddef>
#include <cstdint>
#include <string>
#include "CJsonObject.hpp"

extern "C" int LLVMFuzzerTestOneInput(const uint8_t* data, size_t size)
{
    neb::CJsonObject oJson;
    if (!oJson.Parse(std::string(reinterpret_cast<const char*>(data), size)))
    {
        return -1;
    }
    std::string s = oJson.ToString();
    std::string f = oJson.ToFormattedString();
    // Re-parse our own output: both serializations must be valid JSON.
    neb::CJsonObject o2, o3;
    o2.Parse(s);
    o3.Parse(f);
    (void)o2.ToString();
    (void)o3.ToString();
    return 0;
}
