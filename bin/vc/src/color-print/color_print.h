#pragma once

#include <cstddef>
#include <cstdio>
#include <stdexcept>
#include <string>
#include <string_view>

namespace color_print {

// 标记语法错误；位置按原始输入的字节计数，而非 Unicode 字符数。
class parse_error : public std::runtime_error {
  public:
    parse_error(std::size_t offset, std::string_view reason);
    // 返回从零开始的错误位置；未闭合标签指向其起始 '['。
    std::size_t offset() const noexcept { return offset_; }

  private:
    std::size_t offset_;
};

// 将 [fg=red bold]text[/] 等嵌套标记转换为 ANSI 彩色文本。
// color=false 时仍验证所有标记，但仅返回去除标记后的文本。
// 使用 [[ 表示字面量 '['；花括号不参与格式化。无效输入抛出 parse_error。
std::string render(std::string_view input, bool color = true);

// 完整解析成功后才写入，不额外添加换行，也不主动刷新流。
// 解析失败不会写入；I/O 失败时可能已经写入部分数据。
// 空 FILE* 抛出 std::invalid_argument，写入失败抛出 std::system_error。
// 调用方负责刷新或关闭流，并检查缓冲数据最终写入时的错误。
void print(std::FILE *output, std::string_view input, bool color = true);
// 写入标准输出，其他行为与指定 FILE* 的重载相同。
void print(std::string_view input, bool color = true);

} // namespace color_print
