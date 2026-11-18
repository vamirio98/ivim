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
// 保存当前层的完整有效样式。颜色分别覆盖，强调样式使用位掩码叠加；
// 不直接合并 fmt::text_style，以免颜色合并语义影响内层优先规则。
struct style {
    std::optional<fmt::rgb> foreground; // 空值表示使用终端默认前景色。
    std::optional<fmt::rgb> background;
    unsigned emphasis = 0;
};

bool whitespace(char c) {
    return c == ' ' || c == '\t' || c == '\r' || c == '\n';
}

// 同时支持严格的六位十六进制 RGB 和 fmt 12.2.0 的颜色枚举名。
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
    // 颜色表单独存放，便于对照 fmt 的枚举维护；查找区分大小写。
    static constexpr named_color names[] = {
#include "color_names.inc"
    };
    for (const auto &entry : names)
        if (entry.name == name)
            return fmt::rgb(entry.value);
    throw parse_error(offset, "unknown color");
}

// 按值接收外层状态，按书写顺序应用属性，不修改外层栈帧。
// offset 是 '[' 的位置，tag 则是不含方括号的标签内容。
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
        const auto location = offset + 1 + start; // 转换为属性在原始输入中的位置。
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
            // 没有属性前缀的颜色名，是 fg=颜色 的简写。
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
    // 每段独立交给 fmt 输出样式与复位序列，避免样式泄漏到后续文本。
    fmt::text_style value;
    if (current.foreground)
        value |= fmt::fg(*current.foreground);
    if (current.background)
        value |= fmt::bg(*current.background);
    if (current.emphasis)
        value |= static_cast<fmt::emphasis>(current.emphasis);
    output += fmt::format(value, "{}", text); // 文本作为参数，花括号保持原样。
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
    // 栈底始终保留默认样式；每个开始标签保存一份完整状态及其位置。
    // 显式栈避免深层嵌套耗尽函数调用栈。
    std::vector<frame> stack(1);
    std::string output;
    std::string text;
    for (std::size_t pos = 0; pos < input.size();) {
        if (input[pos] != '[') {
            text += input[pos++];
            continue;
        }
        // 必须先识别转义，保证 [[/] 等文本不会被当作闭合标签。
        if (pos + 1 < input.size() && input[pos + 1] == '[') {
            text += '[';
            pos += 2;
            continue;
        }
        // 切换栈顶状态前，先用原状态渲染已经收集的文本。
        append(output, text, stack.back().value, color);
        text.clear();
        const auto end = input.find(']', pos + 1);
        if (end == std::string_view::npos)
            throw parse_error(pos, "unterminated tag");
        const auto tag = input.substr(pos + 1, end - pos - 1);
        if (tag == "/") {
            if (stack.size() == 1)
                throw parse_error(pos, "unexpected closing tag");
            stack.pop_back(); // 闭合一层，恢复外层的颜色与强调样式。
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
    // 先在内存中完成解析，确保语法错误不会留下半段标准输出。
    const auto result = render(input, color);
    // 按字节长度写入，保留输入中的 NUL；无可用 errno 时使用通用 I/O 错误。
    if (std::fwrite(result.data(), 1, result.size(), output) != result.size())
        throw std::system_error(errno ? errno : EIO, std::generic_category(),
                                "write failed");
}

void print(std::string_view input, bool color) { print(stdout, input, color); }
} // namespace color_print
