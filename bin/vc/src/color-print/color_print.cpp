#include "color_print.h"

#include <fmt/color.h>

#include <cerrno>
#include <cstdint>
#include <optional>
#include <system_error>
#include <vector>

static_assert(FMT_VERSION == 120200, "fmt 12.2.0 is required");

namespace color_print {
namespace {
struct style {
    std::optional<fmt::rgb> foreground;
    std::optional<fmt::rgb> background;
    unsigned emphasis = 0;
};

bool whitespace(char c) {
    return c == ' ' || c == '\t' || c == '\r' || c == '\n';
}

fmt::rgb parse_color(std::string_view name, std::size_t offset) {
    if (name.size() == 7 && name.front() == '#') {
        std::uint32_t value = 0;
        for (char c : name.substr(1)) {
            unsigned digit;
            if (c >= '0' && c <= '9')
                digit = static_cast<unsigned>(c - '0');
            else if (c >= 'a' && c <= 'f')
                digit = static_cast<unsigned>(c - 'a' + 10);
            else if (c >= 'A' && c <= 'F')
                digit = static_cast<unsigned>(c - 'A' + 10);
            else
                throw parse_error(offset, "invalid hexadecimal color");
            value = value * 16 + digit;
        }
        return fmt::rgb(value);
    }
    struct named_color {
        std::string_view name;
        fmt::color value;
    };
    static constexpr named_color names[] = {
#include "color_names.inc"
    };
    for (const auto &entry : names)
        if (entry.name == name)
            return fmt::rgb(entry.value);
    throw parse_error(offset, "unknown color");
}

style apply_tag(style current, std::string_view tag, std::size_t offset) {
    bool found = false;
    for (std::size_t pos = 0; pos < tag.size();) {
        if (whitespace(tag[pos]) || tag[pos] == ',') {
            ++pos;
            continue;
        }
        const auto start = pos;
        while (pos < tag.size() && !whitespace(tag[pos]) && tag[pos] != ',')
            ++pos;
        const auto token = tag.substr(start, pos - start);
        const auto location = offset + 1 + start;
        found = true;
        if (token == "reset" || token == "normal") {
            current = {};
        } else if (token.substr(0, 3) == "fg=" || token.substr(0, 3) == "bg=") {
            auto &target =
                token.front() == 'f' ? current.foreground : current.background;
            if (token.substr(3) == "default")
                target.reset();
            else
                target = parse_color(token.substr(3), location);
        } else {
            struct named_emphasis {
                std::string_view name;
                fmt::emphasis value;
            };
            static constexpr named_emphasis names[] = {
                {         "bold",          fmt::emphasis::bold},
                {        "faint",         fmt::emphasis::faint},
                {       "italic",        fmt::emphasis::italic},
                {    "underline",     fmt::emphasis::underline},
                {        "blink",         fmt::emphasis::blink},
                {      "reverse",       fmt::emphasis::reverse},
                {      "conceal",       fmt::emphasis::conceal},
                {"strikethrough", fmt::emphasis::strikethrough}
            };
            bool matched = false;
            for (const auto &entry : names) {
                if (entry.name == token) {
                    current.emphasis |= static_cast<unsigned>(entry.value);
                    matched = true;
                    break;
                }
            }
            if (!matched)
                current.foreground = parse_color(token, location);
        }
    }
    if (!found)
        throw parse_error(offset, "empty style tag");
    return current;
}

void append(std::string &output, const std::string &text, const style &current,
            bool color) {
    if (text.empty())
        return;
    if (!color) {
        output += text;
        return;
    }
    fmt::text_style value;
    if (current.foreground)
        value |= fmt::fg(*current.foreground);
    if (current.background)
        value |= fmt::bg(*current.background);
    if (current.emphasis)
        value |= static_cast<fmt::emphasis>(current.emphasis);
    output += fmt::format(value, "{}", text);
}
} // namespace

parse_error::parse_error(std::size_t offset, std::string_view reason)
    : std::runtime_error(fmt::format("{} at byte {}", reason, offset)),
      offset_(offset) {}

std::string render(std::string_view input, bool color) {
    struct frame {
        style value;
        std::size_t offset;
    };
    std::vector<frame> stack(1);
    std::string output;
    std::string text;
    for (std::size_t pos = 0; pos < input.size();) {
        if (input[pos] != '[') {
            text += input[pos++];
            continue;
        }
        if (pos + 1 < input.size() && input[pos + 1] == '[') {
            text += '[';
            pos += 2;
            continue;
        }
        append(output, text, stack.back().value, color);
        text.clear();
        const auto end = input.find(']', pos + 1);
        if (end == std::string_view::npos)
            throw parse_error(pos, "unterminated tag");
        const auto tag = input.substr(pos + 1, end - pos - 1);
        if (tag == "/") {
            if (stack.size() == 1)
                throw parse_error(pos, "unexpected closing tag");
            stack.pop_back();
        } else {
            stack.push_back({apply_tag(stack.back().value, tag, pos), pos});
        }
        pos = end + 1;
    }
    if (stack.size() != 1)
        throw parse_error(stack.back().offset, "unclosed style tag");
    append(output, text, stack.back().value, color);
    return output;
}

void print(std::FILE *output, std::string_view input, bool color) {
    if (!output)
        throw std::invalid_argument("output must not be null");
    const auto result = render(input, color);
    if (std::fwrite(result.data(), 1, result.size(), output) != result.size())
        throw std::system_error(errno ? errno : EIO, std::generic_category(),
                                "write failed");
}

void print(std::string_view input, bool color) { print(stdout, input, color); }
} // namespace color_print
