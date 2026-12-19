// Assertion, contract, and exception policies for TJG.
#pragma once

#include <source_location>
#include <utility>

#include <cstdio>
#include <cstdlib>

namespace tjg::detail {

// Avoid formatting or allocating while reporting a failure.
[[noreturn]] inline
void assert_fail(const char* message,
                std::source_location location = std::source_location::current())
  noexcept
{
  std::fprintf(stderr, "%s:%u: assertion failed: %s", location.file_name(),
               static_cast<unsigned>(location.line()), message);
  std::fflush(stderr);
  std::abort();
} // assert_fail

template<typename Exception>
[[noreturn]] inline
void Throw(Exception&& exception,
           [[maybe_unused]] std::source_location location
             = std::source_location::current())
{
#if defined(__cpp_exceptions) || defined(_CPPUNWIND)
  throw std::forward<Exception>(exception);
#else
  assert_fail(std::forward<Exception>(exception).what(), location);
#endif
} // Throw

} // tjg::detail

// Define any policy macro before including a TJG header to override it.
// Use the same definitions throughout the program.
#ifndef TJG_ENFORCE
#  define TJG_ENFORCE(condition, message) \
    ((condition) ? (void)0 : ::tjg::detail::assert_fail(message))
#endif

#ifndef TJG_ASSERT
#  ifdef NDEBUG
#    define TJG_ASSERT(condition, message) ((void)0)
#  else
#    define TJG_ASSERT(condition, message) TJG_ENFORCE(condition, message)
#  endif
#endif

// Preconditions and postconditions remain active regardless of NDEBUG.
#ifndef TJG_EXPECTS
#  define TJG_EXPECTS(condition, message) TJG_ENFORCE(condition, message)
#endif

#ifndef TJG_ENSURES
#  define TJG_ENSURES(condition, message) TJG_ENFORCE(condition, message)
#endif

// May be defined as noexcept when allocation failure terminates.
#ifndef TJG_NOEXCEPT_UNLESS_BAD_ALLOC
#  define TJG_NOEXCEPT_UNLESS_BAD_ALLOC
#endif
