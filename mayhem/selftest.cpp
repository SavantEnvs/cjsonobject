// Known-answer tests for CJsonObject. Prints "PASS <name>" / "FAIL <name>" per check.
#include <cstdio>
#include <string>
#include "CJsonObject.hpp"

static void check(const char* name, bool ok) { std::printf("%s %s\n", ok ? "PASS" : "FAIL", name); }

int main()
{
    neb::CJsonObject o;
    check("parse_ok", o.Parse("{\"name\":\"bob\",\"age\":42,\"ok\":true,\"pi\":2.5,\"arr\":[1,2,3],\"sub\":{\"k\":\"v\"}}"));
    std::string s; int32 i = 0; bool b = false; double d = 0;
    check("get_string", o.Get("name", s) && s == "bob");
    check("get_int", o.Get("age", i) && i == 42);
    check("get_bool", o.Get("ok", b) && b);
    check("get_double", o.Get("pi", d) && d == 2.5);
    check("key_exist", o.KeyExist("sub") && !o.KeyExist("nope"));
    neb::CJsonObject arr;
    check("get_array", o.Get("arr", arr) && arr.IsArray() && arr.GetArraySize() == 3);
    int32 e = 0;
    check("array_elem", arr.Get(2, e) && e == 3);
    check("subobject", o["sub"].Get("k", s) && s == "v");
    check("add_get", o.Add("extra", 7) && o.Get("extra", i) && i == 7);
    check("replace", o.Replace("age", 43) && o.Get("age", i) && i == 43);
    check("delete", o.Delete("extra") && !o.KeyExist("extra"));
    check("compact_output", o.ToString() == "{\"name\":\"bob\",\"age\":43,\"ok\":true,\"pi\":2.500000000000000,\"arr\":[1,2,3],\"sub\":{\"k\":\"v\"}}");
    neb::CJsonObject again;
    check("roundtrip", again.Parse(o.ToString()) && again == o);
    neb::CJsonObject bad;
    check("reject_invalid", !bad.Parse("{\"a\":"));
    neb::CJsonObject c(o);
    check("copy_equal", c == o && c.ToString() == o.ToString());
    return 0;
}
