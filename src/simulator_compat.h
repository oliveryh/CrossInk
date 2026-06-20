#pragma once
// Simulator-only: macOS CommandLineTools libc++ does not ship floating-point
// std::from_chars (_LIBCPP_HAS_FLOAT_TO_CHARS is absent). Provide a strtof-
// backed fallback so existing code compiles without modification.
#if defined(__cplusplus) && defined(SIMULATOR) && defined(__APPLE__) && !defined(_LIBCPP_HAS_FLOAT_TO_CHARS)
#include <cerrno>
#include <charconv>
#include <cstdlib>
#include <cstring>
#include <system_error>

namespace std {
inline from_chars_result from_chars(const char* first, const char* last, float& value,
                                    chars_format /*fmt*/ = chars_format::general) noexcept {
  char buf[64];
  const size_t len = static_cast<size_t>(last - first);
  if (len >= sizeof(buf)) return {last, errc::result_out_of_range};
  memcpy(buf, first, len);
  buf[len] = '\0';
  char* endptr = nullptr;
  errno = 0;
  const float v = strtof(buf, &endptr);
  if (endptr == buf) return {first, errc::invalid_argument};
  if (errno == ERANGE) return {first + (endptr - buf), errc::result_out_of_range};
  value = v;
  return {first + (endptr - buf), errc{}};
}
}  // namespace std
#endif
