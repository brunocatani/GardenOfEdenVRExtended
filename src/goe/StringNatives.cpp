#include "PCH.h"
#include "goe/Bind.h"

// String natives. Out-of-range positions return empty results instead of throwing, which v8.0's
// std::string::substr did on a start past the end.
namespace goevr::goe
{
    namespace
    {
        // IntToHex(Int, Bool addZeroXPrefix = false): the value's 32-bit pattern, so FormIDs from
        // light plugins (0xFE......, negative as a Papyrus Int) convert too.
        std::string intToHex(std::monostate, std::int32_t a_value, bool a_prefix)
        {
            const auto bits = static_cast<std::uint32_t>(a_value);
            return a_prefix ? std::format("0x{:x}", bits) : std::format("{:x}", bits);
        }

        // SubStr(String, aiStartAt = 0, aiLength = -1); -1 means to the end.
        std::string subStr(std::monostate, std::string a_source, std::int32_t a_start, std::int32_t a_length)
        {
            const auto start = static_cast<std::size_t>((std::max)(a_start, 0));
            if (start >= a_source.size()) {
                return {};
            }
            const auto length = a_length < 0 ? std::string::npos : static_cast<std::size_t>(a_length);
            return a_source.substr(start, length);
        }

        std::int32_t strLength(std::monostate, std::string a_source)
        {
            return toInt(a_source.size());
        }

        // StrFind(String, String, aiStartAt = 0, abCaseSensitive = false): non-overlapping
        // occurrences of the search text from aiStartAt on.
        std::int32_t strFind(std::monostate, std::string a_source, std::string a_find, std::int32_t a_start, bool a_caseSensitive)
        {
            if (a_find.empty()) {
                return 0;
            }
            if (!a_caseSensitive) {
                const auto lower = [](std::string& a_text) {
                    std::ranges::transform(a_text, a_text.begin(), [](unsigned char a_char) { return static_cast<char>(std::tolower(a_char)); });
                };
                lower(a_source);
                lower(a_find);
            }
            std::int32_t count = 0;
            for (auto at = a_source.find(a_find, static_cast<std::size_t>((std::max)(a_start, 0)));
                 at != std::string::npos;
                 at = a_source.find(a_find, at + a_find.size())) {
                ++count;
            }
            return count;
        }
    }

    void bindStringNatives(VM& a_vm)
    {
        a_vm.BindNativeMethod(kGardenOfEden, "IntToHex", intToHex, kMainThread);
        a_vm.BindNativeMethod(kGardenOfEden, "SubStr", subStr, kMainThread);
        a_vm.BindNativeMethod(kGardenOfEden, "StrLength", strLength, kMainThread);
        a_vm.BindNativeMethod(kGardenOfEden, "StrFind", strFind, kMainThread);
    }
}
