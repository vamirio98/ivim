#pragma once

#include <cstddef>
#include <cstdio>
#include <stdexcept>
#include <string>
#include <string_view>

namespace color_print {

class parse_error : public std::runtime_error {
  public:
    parse_error(std::size_t offset, std::string_view reason);
    std::size_t offset() const noexcept { return offset_; }

  private:
    std::size_t offset_;
};

// Parse markup and return ANSI output, or plain text when color is false.
// Throws parse_error on invalid input. Offsets count bytes from zero.
std::string render(std::string_view input, bool color = true);

// Validate the entire input before writing. Does not append a newline.
// Throws std::invalid_argument for a null FILE*, std::system_error on I/O
// errors.
void print(std::FILE *output, std::string_view input, bool color = true);
void print(std::string_view input, bool color = true);

} // namespace color_print
