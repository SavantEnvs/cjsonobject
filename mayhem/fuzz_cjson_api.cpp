// Parses the input, then walks the tree with the accessor API and mutates/copies/moves it.
// The tree is walked in full for every input; the trailing bytes of the input pick the key used for
// the mutating calls, so the result depends only on the input.
#include <cstddef>
#include <cstdint>
#include <string>
#include <utility>
#include "CJsonObject.hpp"

static void Walk(neb::CJsonObject& o, int depth)
{
    if (depth > 8)
    {
        return;
    }
    if (o.IsArray())
    {
        int n = o.GetArraySize();
        for (int i = 0; i < n && i < 64; ++i)
        {
            int t = o.ValueType(i);
            std::string s; int32 i32; uint32 u32; int64 i64; uint64 u64; bool b; float f; double d;
            o.Get(i, s); o.Get(i, i32); o.Get(i, u32); o.Get(i, i64); o.Get(i, u64); o.Get(i, b);
            o.Get(i, f); o.Get(i, d); o.IsNull(i); (void)o(i);
            if (t == cJSON_Object || t == cJSON_Array)
            {
                neb::CJsonObject sub;
                if (o.Get(i, sub)) { Walk(sub, depth + 1); }
                Walk(o[i], depth + 1);
            }
        }
    }
    else
    {
        std::string key;
        int guard = 0;
        o.ResetTraversing();
        while (guard++ < 256 && o.GetKey(key))
        {
            int t = o.ValueType(key);
            std::string s; int32 i32; uint32 u32; int64 i64; uint64 u64; bool b; float f; double d;
            o.KeyExist(key); o.IsNull(key); (void)o(key);
            o.Get(key, s); o.Get(key, i32); o.Get(key, u32); o.Get(key, i64); o.Get(key, u64);
            o.Get(key, b); o.Get(key, f); o.Get(key, d);
            if (t == cJSON_Object || t == cJSON_Array)
            {
                neb::CJsonObject sub;
                if (o.Get(key, sub)) { Walk(sub, depth + 1); }
                Walk(o[key], depth + 1);
            }
        }
    }
}

extern "C" int LLVMFuzzerTestOneInput(const uint8_t* data, size_t size)
{
    if (size < 2) { return -1; }
    // The last byte picks the length of a key taken from the end of the input; the rest is JSON.
    size_t klen = data[size - 1] % 8;
    if (klen + 1 > size) { return -1; }
    std::string key(reinterpret_cast<const char*>(data + size - 1 - klen), klen);
    std::string json(reinterpret_cast<const char*>(data), size - 1 - klen);

    neb::CJsonObject o;
    if (!o.Parse(json)) { return -1; }
    Walk(o, 0);

    if (o.IsArray())
    {
        o.Add(std::string(key)); o.Add(1); o.AddNull();
        o.Replace(0, key); o.Delete(0);
        o.AddAsFirst(key);
    }
    else
    {
        o.Add(key, 1); o.Replace(key, std::string("x")); o.Add(key + "a", true, false);
        o.AddNull(key + "n"); o.AddEmptySubObject(key + "o"); o.AddEmptySubArray(key + "r");
        o.ReplaceWithNull(key); o.Delete(key);
        o.Delete(key);
    }
    neb::CJsonObject c(o);
    neb::CJsonObject m(std::move(c));
    neb::CJsonObject a;
    a = m;
    neb::CJsonObject b;
    b = std::move(a);
    (void)(b == o);
    (void)b.ToString();
    (void)o.ToFormattedString();
    return 0;
}
