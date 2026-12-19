#include "tjg/color/styled_text.hpp"
#include "tjg/color/bits/strip_ansi-style_text.hpp"
#include "tjg/utf_transcode.hpp"
#include "test-support.h"

#include <stdexcept>
#include <string>
#include <type_traits>
#include <utility>
#include <variant>
#include <vector>

namespace {
template<typename Char>
auto text(const char* value) -> std::basic_string<Char> {
  auto result = std::basic_string<Char>{};
  for (; *value; ++value) result.push_back(static_cast<Char>(*value));
  return result;
}

#define CHECK_NO_MEMBER(name) \
  template<typename T> auto has_##name(int) \
      -> decltype(std::declval<T&>().name(), std::true_type{}); \
  template<typename> auto has_##name(...) -> std::false_type
CHECK_NO_MEMBER(is_branch);
CHECK_NO_MEMBER(as_branch);
CHECK_NO_MEMBER(as_leaf);
CHECK_NO_MEMBER(begin);
#undef CHECK_NO_MEMBER

template<typename T> auto has_get(int)
    -> decltype(std::get<typename T::string_type>(std::declval<T&>()),
                std::true_type{});
template<typename> auto has_get(...) -> std::false_type;
template<typename T> auto has_holds(int)
    -> decltype(std::holds_alternative<typename T::string_type>(
                    std::declval<const T&>()), std::true_type{});
template<typename> auto has_holds(...) -> std::false_type;

template<typename Char>
void check_public_surface() {
  using node = tjg::color::basic_styled_text<Char>;
  using sequence = std::vector<node>;
  static_assert(!std::is_constructible<node, sequence>::value,
                "vector construction must not be public");
  static_assert(!std::is_constructible<node, sequence, tjg::color::text_style>::value,
                "styled vector construction must not be public");
  static_assert(!decltype(has_is_branch<node>(0))::value, "no branch query");
  static_assert(!decltype(has_as_branch<node>(0))::value, "no child access");
  static_assert(!decltype(has_as_leaf<node>(0))::value, "no leaf access");
  static_assert(!decltype(has_begin<node>(0))::value, "no iteration");
  static_assert(!decltype(has_get<node>(0))::value, "no variant get");
  static_assert(!decltype(has_holds<node>(0))::value, "no variant query");
  static_assert(std::is_nothrow_move_constructible<node>::value,
                "move construction remains noexcept");
  static_assert(std::is_nothrow_move_assignable<node>::value,
                "move assignment remains noexcept");
}

template<typename Char>
void check_construction_and_composition() {
  using node = tjg::color::basic_styled_text<Char>;
  const auto empty = node{};
  EXPECT_TRUE(empty.empty());
  EXPECT_TRUE(empty.style().empty());
  const auto a = node(text<Char>("a"), tjg::color::bold());
  const auto b = node(text<Char>("b"), tjg::color::underline());
  const auto c = node(text<Char>("c"));
  auto joined = a + b;
  EXPECT_FALSE(joined.empty());
  EXPECT_TRUE(joined.style().empty());
  EXPECT_NE(joined, b + a);
  EXPECT_NE(joined, node(text<Char>("ab")));
  auto appended = a;
  EXPECT_EQ(&(appended += b), &appended);
  EXPECT_EQ(appended, joined);
  appended += c;
  EXPECT_EQ(appended, a + b + c);
  EXPECT_EQ(appended, a + (b + c));
  auto styled = joined;
  EXPECT_EQ(&styled.style(tjg::color::italic()), &styled);
  EXPECT_EQ(styled.style(), tjg::color::italic());
  EXPECT_NE(styled, joined);
  EXPECT_TRUE(joined.style().empty());
  EXPECT_EQ(empty + a, a);
  EXPECT_EQ(a + empty, a);
  EXPECT_EQ(empty + empty, empty);
  auto styled_empty = node(text<Char>(""), tjg::color::bold());
  styled_empty += a;
  EXPECT_EQ(styled_empty, a);
  auto repeated = joined;
  const auto snapshot = repeated;
  repeated += repeated;
  EXPECT_EQ(repeated, snapshot + snapshot);
  const auto bytes = std::basic_string<Char>(3, Char{});
  EXPECT_FALSE(node(bytes).empty());
  auto binary = node(bytes);
  binary += a;
  EXPECT_EQ(binary, node(bytes) + a);
}

template<typename Char>
void check_copy_move_and_reuse() {
  using node = tjg::color::basic_styled_text<Char>;
  auto input = std::basic_string<Char>(200, static_cast<Char>('x'));
  const auto leaf = node(input, tjg::color::bold());
  input[0] = static_cast<Char>('y');
  EXPECT_EQ(leaf, node(std::basic_string<Char>(200, static_cast<Char>('x')),
                       tjg::color::bold()));
  const auto branch = leaf + text<Char>("tail");
  for (int alternative = 0; alternative != 2; ++alternative) {
    const auto expected = alternative == 0 ? leaf : branch;
    auto source = expected;
    auto moved = node(std::move(source));
    EXPECT_EQ(moved, expected);
    EXPECT_TRUE(source.empty());
    EXPECT_EQ(source, node{});
    source += text<Char>("reused");
    EXPECT_EQ(source, node(text<Char>("reused")));
    // Exercise both target alternatives for both source alternatives.
    for (int target = 0; target != 2; ++target) {
      auto assigned = target == 0 ? leaf : branch;
      auto rhs = expected;
      assigned = std::move(rhs);
      EXPECT_EQ(assigned, expected);
      EXPECT_EQ(rhs, node{});
      rhs += text<Char>("again");
      EXPECT_EQ(rhs, node(text<Char>("again")));
      auto& self = assigned;
      assigned = self;
      EXPECT_EQ(assigned, expected);
      assigned = std::move(self);
      EXPECT_EQ(assigned, expected);
      assigned = node{};
      EXPECT_TRUE(assigned.empty());
      assigned = expected;
      EXPECT_EQ(assigned, expected);
    }
  }
  auto copy = branch;
  copy.style(tjg::color::italic());
  copy += text<Char>("extra");
  EXPECT_EQ(branch, leaf + text<Char>("tail"));
  auto many = node{};
  for (int i = 0; i < 100; ++i) many += leaf;
  const auto snapshot = many;
  auto moved = node(std::move(many));
  EXPECT_EQ(moved, snapshot);
  EXPECT_EQ(many, node{});
  many += leaf;
  EXPECT_EQ(many, leaf);
}
} // namespace

TEST(styled_text_test, narrow_public_surface) { check_public_surface<char>(); }
TEST(styled_text_test, wide_public_surface) { check_public_surface<wchar_t>(); }
TEST(styled_text_test, narrow_composition) { check_construction_and_composition<char>(); }
TEST(styled_text_test, wide_composition) { check_construction_and_composition<wchar_t>(); }
TEST(styled_text_test, narrow_copy_move_reuse) { check_copy_move_and_reuse<char>(); }
TEST(styled_text_test, wide_copy_move_reuse) { check_copy_move_and_reuse<wchar_t>(); }

namespace {
template<typename Char>
void check_shared_text_lifetime_and_equality() {
  using node = tjg::color::basic_styled_text<Char>;
  const auto large = std::basic_string<Char>(100000, static_cast<Char>('x'));
  auto surviving_leaf = node{};
  auto surviving_branch = node{};
  {
    auto source = node(large, tjg::color::bold());
    surviving_leaf = source;
    surviving_branch = source + text<Char>("tail");
    source.style(tjg::color::underline());
    source += text<Char>("different");
    EXPECT_EQ(surviving_leaf.style(), tjg::color::bold());
  }
  // Independently allocated strings compare by content, not pointer identity.
  const auto separate = node(large, tjg::color::bold());
  EXPECT_EQ(surviving_leaf, separate);
  EXPECT_EQ(surviving_branch, separate + text<Char>("tail"));
  auto different = large;
  different.back() = static_cast<Char>('y');
  EXPECT_NE(surviving_leaf, node(different, tjg::color::bold()));
  auto copy = surviving_branch;
  copy.style(tjg::color::italic());
  copy += text<Char>("more");
  EXPECT_EQ(surviving_branch, separate + text<Char>("tail"));
  const auto empty_string = node(std::basic_string<Char>{});
  EXPECT_EQ(empty_string, node{});
  EXPECT_NE(empty_string, separate);
  EXPECT_NE(separate, empty_string);
  const auto nulls = std::basic_string<Char>(3, Char{});
  EXPECT_EQ(node(nulls), node(nulls));
  EXPECT_FALSE(node(nulls).empty());
}
} // namespace

TEST(styled_text_test, narrow_shared_text_lifetime) {
  check_shared_text_lifetime_and_equality<char>();
}
TEST(styled_text_test, wide_shared_text_lifetime) {
  check_shared_text_lifetime_and_equality<wchar_t>();
}

namespace {
template<typename Char>
void check_plain_text() {
  using node = tjg::color::basic_styled_text<Char>;
  using string_type = typename node::string_type;
  static_assert(std::is_same<decltype(std::declval<const node&>().plain_text()),
                             string_type>::value, "returns an owning string");
  EXPECT_EQ(node{}.plain_text(), string_type{});
  EXPECT_EQ((node{string_type{}, tjg::color::bold()}.plain_text()), string_type{});
  const auto a = node{text<Char>(" a "), tjg::color::bold()};
  auto nested = a + (node{text<Char>("b"), tjg::color::underline()} + text<Char>("\tc\n"));
  nested.style(tjg::color::italic());
  const auto snapshot = nested;
  const auto shared_copy = nested;
  const auto& read_only = nested;
  auto result = read_only.plain_text();
  EXPECT_EQ(result, text<Char>(" a b\tc\n"));
  EXPECT_EQ(nested, snapshot);
  EXPECT_EQ(nested.style(), tjg::color::italic());
  result[0] = static_cast<Char>('z');
  EXPECT_EQ(nested.plain_text(), text<Char>(" a b\tc\n"));
  EXPECT_EQ(shared_copy.plain_text(), text<Char>(" a b\tc\n"));
  const auto nulls = string_type(3, Char{});
  EXPECT_EQ((a + node{nulls} + text<Char>("tail")).plain_text(),
            text<Char>(" a ") + nulls + text<Char>("tail"));
  const auto escapes = text<Char>("\x1b[31mred\x1b[0m");
  EXPECT_EQ((node{escapes, tjg::color::bold()}.plain_text()), escapes);
  const auto large = string_type(100000, static_cast<Char>('x'));
  EXPECT_EQ(node{large}.plain_text(), large);
  auto many = node{};
  for (int i = 0; i < 100; ++i) many += a;
  auto expected = string_type{};
  for (int i = 0; i < 100; ++i) expected.append(text<Char>(" a "));
  EXPECT_EQ(many.plain_text(), expected);
  auto moved = node{std::move(nested)};
  EXPECT_EQ(nested.plain_text(), string_type{});
  EXPECT_EQ(moved.plain_text(), text<Char>(" a b\tc\n"));
  nested = std::move(moved);
  EXPECT_EQ(moved.plain_text(), string_type{});
  EXPECT_EQ(nested.plain_text(), text<Char>(" a b\tc\n"));
  auto survivor = node{};
  {
    const auto source = node{large} + a;
    survivor = source;
  }
  EXPECT_EQ(survivor.plain_text(), large + text<Char>(" a "));
}
} // namespace

namespace {

template<typename Char>
void check_text_view() {
  using namespace tjg::color;
  using node = basic_styled_text<Char>;
  using string = typename node::string_type;
  using view = typename node::view_type;
  const auto left = string{Char{'a'}, Char{}, Char{'b'}};
  const auto right = text<Char>("cd");
  const auto leaf = node{left};
  EXPECT_EQ(leaf.text_view(), view{left});
  EXPECT_TRUE(node{}.text_view().empty());

  auto branch = leaf + node{right};
  const auto cached = branch.text_view();
  EXPECT_EQ(cached, left + right);
  EXPECT_EQ(branch.text_view().data(), cached.data());
  branch.overlay(fg(term_color::red));
  EXPECT_EQ(branch.text_view().data(), cached.data());

  auto extended = leaf + node{right};
  EXPECT_EQ(extended.text_view(), left + right);
  extended += node{text<Char>("ef")};
  EXPECT_EQ(extended.text_view(), left + right + text<Char>("ef"));

  auto copy = branch;
  branch += node{text<Char>("ef")};
  EXPECT_EQ(branch.text_view(), left + right + text<Char>("ef"));
  EXPECT_EQ(copy.text_view().data(), cached.data());
  EXPECT_EQ(copy.plain_text(), left + right);

  auto moved = std::move(copy);
  EXPECT_TRUE(copy.text_view().empty());
  EXPECT_EQ(moved.text_view().data(), cached.data());

  const auto escaped = bold(node{text<Char>("a\x1b[31mb")} + node{right})
                       + node{text<Char>("e")};
  EXPECT_EQ(escaped.text_view(), text<Char>("a\x1b[31mbcde"));
  const auto stripped = strip_ansi(escaped);
  EXPECT_EQ(stripped.text_view(), text<Char>("abcde"));
  EXPECT_EQ(escaped.text_view(), text<Char>("a\x1b[31mbcde"));
}

} // namespace

TEST(styled_text_test, narrow_text_view) { check_text_view<char>(); }
TEST(styled_text_test, wide_text_view) { check_text_view<wchar_t>(); }

namespace {

template<typename Char>
void check_flat_equality() {
  using namespace tjg::color;
  using node = basic_styled_text<Char>;
  using string = typename node::string_type;
  const auto red = fg(term_color::red);
  const auto blue = fg(term_color::blue);
  const auto a = text<Char>("a");
  const auto b = text<Char>("b");
  const auto c = text<Char>("c");
  const auto ab = a + b;
  const auto abc = ab + c;

  EXPECT_EQ((node{abc, red}), underlay(red, node{ab} + node{c}));
  EXPECT_EQ((node{abc, red}), (node{a, red}) + (node{b + c, red}));
  const auto grouped = node{a, red} + node{b + c, red};
  EXPECT_FALSE(equal_with_outer_style(node{abc, red}, grouped));
  EXPECT_TRUE(equal_with_outer_style(node{abc, red}, underlay(red, grouped)));
  EXPECT_FALSE(equal_with_outer_style(node{ab, red}, underlay(red, grouped)));
  EXPECT_TRUE(strictly_equal(node{abc, red}, node{abc, red}));
  EXPECT_FALSE(strictly_equal(node{abc, red}, underlay(red, grouped)));
  const auto nested_leaf = node{ab, red} + node{c};
  const auto nested_group = underlay(red, node{a} + node{b}) + node{c};
  EXPECT_TRUE(equal_with_outer_style(nested_leaf, nested_group));
  EXPECT_FALSE(strictly_equal(nested_leaf, nested_group));
  EXPECT_TRUE(strictly_equal(nested_group, underlay(red, node{a} + node{b}) + node{c}));
  EXPECT_NE((node{abc, red}), (node{ab, red}) + (node{c, blue}));
  EXPECT_NE((node{abc, red}), (node{ab, red}));
  EXPECT_NE((node{abc, red}), (node{ab + b, red}));

  const auto bold_red = bold(red);
  EXPECT_EQ(underlay(red, node{a} + bold(b)),
            (node{a, red}) + (node{b, bold_red}));
  const auto absolute_text = absolute(node{a} + bold(b));
  const auto protected_text = underlay(blue, absolute_text);
  EXPECT_TRUE(strictly_equal(protected_text, absolute_text));
  EXPECT_EQ(protected_text, (node{a, absolute(tjg::color::text_style{})}) +
                            (node{b, absolute(bold(tjg::color::text_style{}))}));
  EXPECT_NE(protected_text, (node{a, blue}) + (node{b, bold(blue)}));

  EXPECT_NE(node{a}, absolute(a));
  EXPECT_NE(node{a}, (node{a, fg(term_color::black)}));
  EXPECT_NE((node{a, fg(term_color::black)}), (node{a, fg(rgb{0, 0, 0})}));
  EXPECT_NE((node{a, fg(rgb{0, 0, 0})}), (node{a, fg(cube{0, 0, 0})}));
  EXPECT_EQ((node{string{}, red}), node{});

  const auto nul = string(1, Char{});
  EXPECT_EQ((node{a + nul + b, red}), (node{a + nul, red}) + (node{b, red}));
}

} // namespace

TEST(styled_text_test, narrow_flat_equality) { check_flat_equality<char>(); }
TEST(styled_text_test, wide_flat_equality) { check_flat_equality<wchar_t>(); }

TEST(styled_text_test, narrow_plain_text) { check_plain_text<char>(); }
TEST(styled_text_test, wide_plain_text) { check_plain_text<wchar_t>(); }

namespace {
template<typename Char>
void check_string_concatenation() {
  using node = tjg::color::basic_styled_text<Char>;
  using string = typename node::string_type;
  static_assert(std::is_convertible<const string&, node>::value,
                "strings convert directly to owning nodes");
  auto backing = string(200, static_cast<Char>('a'));
  const auto original = backing;
  const auto prefix = text<Char>("prefix ");
  const auto suffix = text<Char>(" suffix");
  node value = backing;
  const auto copy = value;
  const auto paragraph = prefix + value + suffix;
  EXPECT_EQ(paragraph.plain_text(), prefix + original + suffix);
  EXPECT_EQ((value + suffix).plain_text(), original + suffix);
  value += suffix;
  EXPECT_EQ(value.plain_text(), original + suffix);
  backing[0] = static_cast<Char>('z');
  EXPECT_EQ(copy.plain_text(), original);
  EXPECT_EQ(value.plain_text(), original + suffix);
  EXPECT_EQ(paragraph.plain_text(), prefix + original + suffix);
  backing.clear();
  backing.shrink_to_fit();
  EXPECT_EQ(copy.plain_text(), original);
  EXPECT_EQ(value.plain_text(), original + suffix);
  EXPECT_EQ(paragraph.plain_text(), prefix + original + suffix);

  // Temporary string operands can be destroyed before the resulting tree.
  const auto temporary_text = string(200, static_cast<Char>('b'));
  const auto temporary_rhs = node{prefix} + string(200, static_cast<Char>('b'));
  const auto temporary_lhs = string(200, static_cast<Char>('b')) + node{suffix};
  auto temporary_append = node{prefix};
  temporary_append += string(200, static_cast<Char>('b'));
  EXPECT_EQ(temporary_rhs.plain_text(), prefix + temporary_text);
  EXPECT_EQ(temporary_lhs.plain_text(), temporary_text + suffix);
  EXPECT_EQ(temporary_append.plain_text(), prefix + temporary_text);

  EXPECT_EQ(string{} + copy, copy);
  EXPECT_EQ(copy + string{}, copy);
  auto appended_empty = copy;
  appended_empty += string{};
  EXPECT_EQ(appended_empty, copy);
}
} // namespace

TEST(styled_text_test, narrow_string_concatenation) {
  check_string_concatenation<char>();
}
TEST(styled_text_test, wide_string_concatenation) {
  check_string_concatenation<wchar_t>();
}

namespace {

template<typename Lhs, typename Rhs>
concept CanConcat = requires(Lhs& lhs, const Rhs& rhs) {
  lhs + rhs;
  lhs += rhs;
  tjg::append(lhs, rhs);
};

static_assert(!CanConcat<tjg::color::styled_text, tjg::color::u8styled_text>);
static_assert(!CanConcat<tjg::color::styled_text, std::u16string>);

template<typename Lhs, typename Rhs>
concept CanAdd = requires(const Lhs& lhs, const Rhs& rhs) { lhs + rhs; };

static_assert(!CanAdd<tjg::color::styled_text, tjg::color::u8styled_text>);
static_assert(!CanAdd<std::string, tjg::color::u8styled_text>);
static_assert(!std::is_constructible_v<tjg::color::styled_text, std::u8string>);
static_assert(!std::is_convertible_v<tjg::color::u8styled_text, tjg::color::styled_text>);
static_assert(!std::is_assignable_v<tjg::color::styled_text&, tjg::color::u8styled_text>);

template<typename Text>
concept CanAddAssign = requires(tjg::color::u8styled_text& lhs,
                                const Text& rhs) {
  lhs += rhs;
};

template<typename Text>
concept CanAppendStyled = requires(tjg::color::u8styled_text& lhs,
                                   const Text& rhs) {
  tjg::append(lhs, rhs);
};

static_assert(!CanAddAssign<std::vector<char16_t>>);
static_assert(!CanAppendStyled<std::vector<char16_t>>);
static_assert(!CanAdd<tjg::color::u8styled_text, std::vector<char16_t>>);

template<tjg::TextCodeUnit To, tjg::TextCodeUnit From>
void check_mixed_concatenation() {
  using namespace tjg::color;
  using Destination = basic_styled_text<To>;
  using Source = basic_styled_text<From>;

  const auto units = tjg::utf_transcode<From>(
    std::u8string_view{u8"\u00e9\0\u6771", 6});
  const auto converted = tjg::utf_transcode<To>(units);
  const auto base = Destination{tjg::utf_transcode<To>("start"), bold()};
  const auto source = underlay(fg(term_color::red),
       Source{units, underline()} + absolute(Source{units, reverse()}));
  const auto original = source;
  const auto cached = source.text_view();
  const auto expected_rhs = underlay(fg(term_color::red),
       Destination{converted, underline()} + absolute(Destination{converted, reverse()}));
  const auto expected = base + expected_rhs;

  static_assert(std::is_convertible_v<Source, Destination>);
  static_assert(std::is_convertible_v<std::basic_string<From>, Destination>);
  static_assert(std::is_convertible_v<std::basic_string_view<From>, Destination>);
  static_assert(std::is_convertible_v<const From*, Destination>);
  static_assert(std::is_assignable_v<Destination&, Source>);
  static_assert(std::is_assignable_v<Destination&, std::basic_string<From>>);
  const Destination constructed{source};
  const Destination copied = source;
  auto assigned = base;
  EXPECT_EQ(&(assigned = source), &assigned);
  EXPECT_TRUE(strictly_equal(constructed, expected_rhs));
  EXPECT_TRUE(strictly_equal(copied, expected_rhs));
  EXPECT_TRUE(strictly_equal(assigned, expected_rhs));
  EXPECT_TRUE(strictly_equal(Destination{units, bold()}, Destination{converted, bold()}));
  const Destination copied_plain = units;
  const Destination copied_view = std::basic_string_view<From>{units};
  const Destination copied_ptr = units.c_str();
  EXPECT_TRUE(strictly_equal(copied_plain, Destination{converted}));
  EXPECT_TRUE(strictly_equal(copied_view, Destination{converted}));
  EXPECT_TRUE(strictly_equal(copied_ptr,
    Destination{tjg::utf_transcode<To>(units.c_str())}));
  EXPECT_EQ(&(assigned = units), &assigned);
  EXPECT_TRUE(strictly_equal(assigned, Destination{converted}));
  assigned = base;
  assigned = std::basic_string_view<From>{units};
  EXPECT_TRUE(strictly_equal(assigned, Destination{converted}));
  assigned = base;
  assigned = units.c_str();
  EXPECT_TRUE(strictly_equal(assigned, copied_ptr));

  static_assert(std::same_as<decltype(base + source), Destination>);
  EXPECT_TRUE(strictly_equal(base + source, expected));
  auto result = base;
  EXPECT_EQ(&(result += source), &result);
  EXPECT_TRUE(strictly_equal(result, expected));
  EXPECT_TRUE(strictly_equal(source, original));
  EXPECT_EQ(source.text_view().data(), cached.data());
  result = base;
  EXPECT_EQ(&tjg::append(result, source), &result);
  EXPECT_TRUE(strictly_equal(result, expected));

  const auto expected_plain = base + Destination{converted};
  EXPECT_TRUE(strictly_equal(base + units, expected_plain));
  EXPECT_TRUE(strictly_equal(base + std::basic_string_view<From>{units}, expected_plain));
  result = base;
  EXPECT_EQ(&tjg::append(result, units), &result);
  EXPECT_TRUE(strictly_equal(result, expected_plain));
  const auto c_string = tjg::utf_transcode<To>(units.c_str());
  EXPECT_TRUE(strictly_equal(base + units.c_str(), base + Destination{c_string}));

  const auto prefix = tjg::utf_transcode<To>("prefix");
  static_assert(std::same_as<decltype(prefix + source), Destination>);
  EXPECT_TRUE(strictly_equal(prefix + source, Destination{prefix} + expected_rhs));
  EXPECT_TRUE(strictly_equal(std::basic_string_view<To>{prefix} + source,
                             Destination{prefix} + expected_rhs));
  EXPECT_TRUE(strictly_equal(prefix.c_str() + source, Destination{prefix} + expected_rhs));
}

} // namespace

TEST(styled_text_test, append_explicit_range_view) {
  using namespace tjg::color;
  const std::vector<char16_t> units{u'A', u'\0', u'\u6771'};
  const auto view = std::u16string_view{units};
  const auto expected = std::u8string{u8"A\0\u6771", 5};
  auto text = u8styled_text{};
  EXPECT_EQ((text + view).plain_text(), expected);
  text += view;
  EXPECT_EQ(text.plain_text(), expected);
  tjg::append(text, view);
  EXPECT_EQ(text.plain_text(), expected + expected);
}

TEST(styled_text_test, mixed_encoding_concatenation) {
  const auto check = []<tjg::TextCodeUnit To> {
    check_mixed_concatenation<To, char>();
    check_mixed_concatenation<To, wchar_t>();
    check_mixed_concatenation<To, char8_t>();
    check_mixed_concatenation<To, char16_t>();
    check_mixed_concatenation<To, char32_t>();
  };
  check.template operator()<wchar_t>();
  check.template operator()<char8_t>();
  check.template operator()<char16_t>();
  check.template operator()<char32_t>();

  using namespace tjg::color;
  auto value = u8styled_text{u8"A", bold()};
  tjg::append(value, u"\u20ac");
  EXPECT_EQ(value.plain_text(), u8"A\u20ac");
  const auto malformed = u8styled_text{std::u8string{char8_t{0xff}}, underline()};
  auto wide = u16styled_text{u"x"};
  wide += malformed;
  EXPECT_TRUE(strictly_equal(wide, u16styled_text{u"x"} + underline(u"\ufffd")));
  const u16styled_text converted = malformed;
  EXPECT_TRUE(strictly_equal(converted, underline(u"\ufffd")));
  wide = malformed;
  EXPECT_TRUE(strictly_equal(wide, converted));
}

namespace {
template<typename Char>
void check_overlay() {
  using node = tjg::color::basic_styled_text<Char>;
  using string = typename node::string_type;
  static_assert(noexcept(std::declval<node&>().overlay(tjg::color::text_style{})),
                "member overlay does not throw");
  static_assert(std::is_same<decltype(std::declval<node&>().overlay(
                                tjg::color::text_style{})), node&>::value,
                "member overlay returns the same node");
  const auto left = node{text<Char>("left"), tjg::color::italic()};
  const auto right = node{text<Char>("right"), tjg::color::faint()};
  auto source = left + right;
  source.style(tjg::color::fg(tjg::color::rgb::blue).bg(tjg::color::gray{5}).underline());
  const auto snapshot = source;
  const auto overrides = tjg::color::fg(tjg::color::term_color::red).bold();
  auto expected = node{text<Char>("left"),
                       tjg::color::fg(tjg::color::term_color::red).italic().bold()}
      + node{text<Char>("right"), tjg::color::fg(tjg::color::term_color::red).faint().bold()};
  expected.style(tjg::color::fg(tjg::color::term_color::red).bg(tjg::color::gray{5})
                     .underline().bold());
  auto member = source;
  EXPECT_EQ(&member.overlay(overrides), &member);
  EXPECT_EQ(member, expected);
  EXPECT_TRUE(std::holds_alternative<tjg::color::term_color>(member.style().fg()));
  EXPECT_EQ(member.plain_text(), text<Char>("leftright"));
  member.overlay(tjg::color::text_style{}).overlay(overrides);
  EXPECT_EQ(member, expected);
  EXPECT_EQ(tjg::color::overlay(overrides, source), expected);
  EXPECT_EQ(source, snapshot);
  auto argument = source;
  EXPECT_EQ(tjg::color::overlay(overrides, std::move(argument)), expected);
  EXPECT_EQ(argument, node{});

  auto empty = node{};
  empty.overlay(overrides);
  EXPECT_TRUE(empty.empty());
  EXPECT_EQ(empty.style(), overrides);
  EXPECT_EQ(empty, (node{string{}, overrides}));
  EXPECT_EQ(tjg::color::overlay(overrides, string{}), empty);
  auto input = string(200, static_cast<Char>('x'));
  input[1] = Char{};
  const auto original = input;
  const auto owned = tjg::color::overlay(overrides, input);
  input.assign(400, static_cast<Char>('y'));
  EXPECT_EQ(owned.plain_text(), original);
  EXPECT_EQ(owned.style(), overrides);
  const auto temporary = tjg::color::overlay(overrides, string(200, Char{}));
  EXPECT_EQ(temporary.plain_text(), string(200, Char{}));
}

template<typename Char>
void check_emphasis_modifiers() {
  using node = tjg::color::basic_styled_text<Char>;
  using string = typename node::string_type;
  struct modifier {
    tjg::color::emphasis bit;
    node (*on_node)(node&&);
    node (*on_string)(const string&);
    tjg::color::text_style (*factory)(bool);
  };
  const modifier modifiers[] = {
      {tjg::color::emphasis::bold, tjg::color::bold<node>,
       tjg::color::bold<const string&>, tjg::color::bold},
      {tjg::color::emphasis::faint, tjg::color::faint<node>,
       tjg::color::faint<const string&>, tjg::color::faint},
      {tjg::color::emphasis::italic, tjg::color::italic<node>,
       tjg::color::italic<const string&>, tjg::color::italic},
      {tjg::color::emphasis::underline, tjg::color::underline<node>,
       tjg::color::underline<const string&>, tjg::color::underline},
      {tjg::color::emphasis::blink, tjg::color::blink<node>,
       tjg::color::blink<const string&>, tjg::color::blink},
      {tjg::color::emphasis::reverse, tjg::color::reverse<node>,
       tjg::color::reverse<const string&>, tjg::color::reverse},
      {tjg::color::emphasis::conceal, tjg::color::conceal<node>,
       tjg::color::conceal<const string&>, tjg::color::conceal},
      {tjg::color::emphasis::strike, tjg::color::strike<node>,
       tjg::color::strike<const string&>, tjg::color::strike}};
  const auto leaf = node{text<Char>("left"), tjg::color::underline()};
  const auto sibling = node{text<Char>("right"), tjg::color::faint()};
  auto source = leaf + sibling;
  const auto base_style = tjg::color::fg(tjg::color::rgb::blue)
                              .bg(tjg::color::term_color::black).italic();
  source.style(base_style);
  const auto snapshot = source;
  for (const auto& item : modifiers) {
    auto expected = source;
    expected.style(tjg::color::text_style{base_style.fg(), base_style.bg(),
                                  base_style.emph() | item.bit});
    auto argument = source;
    EXPECT_EQ(item.on_node(std::move(argument)), expected);
    EXPECT_EQ(argument, node{});
    EXPECT_EQ(source, snapshot);
    auto input = string(200, static_cast<Char>('x'));
    input[1] = Char{};
    const auto original = input;
    const auto result = item.on_string(input);
    input.assign(400, static_cast<Char>('y'));
    EXPECT_EQ(result.plain_text(), original);
    EXPECT_EQ(result.style(), tjg::color::text_style{item.bit});
    EXPECT_EQ(item.factory(true), tjg::color::text_style{item.bit});
    EXPECT_TRUE(item.factory(false).empty());
  }
}
} // namespace

TEST(styled_text_test, narrow_overlay) { check_overlay<char>(); }
TEST(styled_text_test, wide_overlay) { check_overlay<wchar_t>(); }
TEST(styled_text_test, narrow_emphasis_modifiers) {
  check_emphasis_modifiers<char>();
}
TEST(styled_text_test, wide_emphasis_modifiers) {
  check_emphasis_modifiers<wchar_t>();
}
TEST(styled_text_test, modifier_literals_and_composition) {
  static_assert(std::is_same<decltype(tjg::color::bold()), tjg::color::text_style>::value,
                "the no-argument style factory is unchanged");
  static_assert(std::is_same<decltype(tjg::color::bold(tjg::color::text_style{})),
                             tjg::color::text_style>::value,
                "the style modifier overload is unchanged");
  static_assert(std::is_same<decltype(tjg::color::bold("text")),
                             tjg::color::styled_text>::value,
                "literals select the text modifier");
  static_assert(std::is_same<decltype(tjg::color::bold(L"text")),
                             tjg::color::wstyled_text>::value,
                "wide literals produce wide styled text");
  const auto inner = tjg::color::styled_text{"nested bold", tjg::color::bold()};
  auto expected = tjg::color::styled_text{"red text with "} + inner + " still red";
  expected.style(tjg::color::fg(tjg::color::rgb::red));
  const auto line = tjg::color::underlay(tjg::color::fg(tjg::color::rgb::red),
      "red text with " + tjg::color::bold("nested bold") + " still red");
  EXPECT_EQ(line, expected);
  EXPECT_EQ(line.plain_text(), "red text with nested bold still red");
  EXPECT_EQ(tjg::color::underline(tjg::color::bold("text")),
            (tjg::color::styled_text{"text", tjg::color::bold().underline()}));
  EXPECT_EQ(tjg::color::overlay(tjg::color::italic(), L"wide"),
            (tjg::color::wstyled_text{L"wide", tjg::color::italic()}));
  const auto wide = tjg::color::overlay(tjg::color::bg(tjg::color::gray{12}),
      L"prefix " + tjg::color::bold(L"bold") + L" suffix");
  EXPECT_EQ(wide.plain_text(), L"prefix bold suffix");
  EXPECT_EQ(wide.style(), tjg::color::bg(tjg::color::gray{12}));
  EXPECT_TRUE(tjg::color::bold("").empty());
  EXPECT_EQ(tjg::color::bold("").style(), tjg::color::bold());
}

TEST(styled_text_test, aliases_and_literals) {
  static_assert(std::is_same<tjg::color::styled_text, tjg::color::basic_styled_text<char>>::value,
                "narrow alias");
  static_assert(std::is_same<tjg::color::wstyled_text, tjg::color::basic_styled_text<wchar_t>>::value,
                "wide alias");
  static_assert(!std::is_constructible<tjg::color::styled_text, tjg::color::wstyled_text>::value,
                "no implicit character conversion");
  tjg::color::styled_text narrow = "hello";
  tjg::color::wstyled_text wide = L"\u03b1";
  EXPECT_EQ("a" + narrow, tjg::color::styled_text("a") + narrow);
  EXPECT_EQ(wide + L"\u03b2", wide + std::wstring(L"\u03b2"));
  EXPECT_EQ((wide + L"\u03b2").plain_text(), std::wstring{L"\u03b1\u03b2"});
}

TEST(styled_text_test, class_template_deduction) {
  using namespace tjg::color;
  basic_styled_text empty{};
  basic_styled_text narrow = "text";
  basic_styled_text wide{L"text"};
  basic_styled_text utf8{u8"text", bold()};
  basic_styled_text utf16 = u"text";
  basic_styled_text utf32{U"text"};
  static_assert(std::same_as<decltype(empty), styled_text>);
  static_assert(std::same_as<decltype(narrow), styled_text>);
  static_assert(std::same_as<decltype(wide), wstyled_text>);
  static_assert(std::same_as<decltype(utf8), u8styled_text>);
  static_assert(std::same_as<decltype(utf16), u16styled_text>);
  static_assert(std::same_as<decltype(utf32), u32styled_text>);
  EXPECT_TRUE(empty.empty());
  EXPECT_EQ(utf8.style(), bold());

  const auto check = []<tjg::TextCodeUnit Char>() {
    const auto str = tjg::utf_transcode<Char>("text");
    basic_styled_text owned{str};
    basic_styled_text borrowed{std::basic_string_view<Char>{str}};
    basic_styled_text copy = owned;
    static_assert(std::same_as<decltype(owned), basic_styled_text<Char>>);
    static_assert(std::same_as<decltype(borrowed), basic_styled_text<Char>>);
    static_assert(std::same_as<decltype(copy), basic_styled_text<Char>>);
    EXPECT_EQ(owned.plain_text(), str);
    EXPECT_EQ(borrowed, owned);
    EXPECT_EQ(copy, owned);
  };
  check.template operator()<char>();
  check.template operator()<wchar_t>();
  check.template operator()<char8_t>();
  check.template operator()<char16_t>();
  check.template operator()<char32_t>();
}

namespace {
template<typename Char>
void check_absolute_helper() {
  using node = tjg::color::basic_styled_text<Char>;
  using string = typename node::string_type;
  auto source = tjg::color::bold(text<Char>("left")) +
                tjg::color::underline(text<Char>("right"));
  source.style(tjg::color::fg(tjg::color::term_color::red));
  const auto saved = source;
  auto expected = source;
  expected.style(tjg::color::absolute(expected.style()));
  EXPECT_EQ(tjg::color::absolute(source), expected);
  EXPECT_EQ(source, saved);
  EXPECT_EQ(tjg::color::absolute(expected), expected);
  auto movable = source;
  EXPECT_EQ(tjg::color::absolute(std::move(movable)), expected);
  EXPECT_EQ(movable, node{});
  EXPECT_EQ(tjg::color::absolute(text<Char>("owned")),
            (node{text<Char>("owned"), tjg::color::absolute(tjg::color::text_style{})}));
  EXPECT_EQ(tjg::color::absolute(string{}),
            (node{string{}, tjg::color::absolute(tjg::color::text_style{})}));
}
} // namespace

TEST(styled_text_test, narrow_absolute) { check_absolute_helper<char>(); }
TEST(styled_text_test, wide_absolute) { check_absolute_helper<wchar_t>(); }

TEST(styled_text_test, absolute_literal_overloads) {
  EXPECT_EQ(tjg::color::absolute("text"),
            (tjg::color::styled_text{"text", tjg::color::absolute(tjg::color::text_style{})}));
  EXPECT_EQ(tjg::color::absolute(L"text"),
            (tjg::color::wstyled_text{L"text", tjg::color::absolute(tjg::color::text_style{})}));
}

namespace {
template <typename Char> void check_overlay_boundaries_and_underlay() {
  using node = tjg::color::basic_styled_text<Char>;
  using tc = tjg::color::term_color;
  const auto defaults = tjg::color::fg(tc::white).bg(tc::blue).bold();
  const auto red = node{text<Char>("red"), tjg::color::fg(tc::red)};
  const auto plain = node{text<Char>("plain")};
  auto protected_group = node{text<Char>("protected"), tjg::color::fg(tc::green)}
      + node{text<Char>("default")};
  protected_group.style(tjg::color::underline().absolute());
  auto nested = red + plain;
  nested.style(tjg::color::italic());
  auto source = nested + protected_group;
  const auto saved = source;

  auto expected_nested = node{text<Char>("red"), defaults}
      + node{text<Char>("plain"), defaults};
  expected_nested.style(tjg::color::text_style{defaults}.italic());
  auto expected = expected_nested + protected_group;
  expected.style(defaults);
  auto member = source;
  EXPECT_EQ(&member.overlay(defaults), &member);
  EXPECT_EQ(member, expected);
  EXPECT_EQ(tjg::color::overlay(defaults, source), expected);
  EXPECT_EQ(source, saved);
  EXPECT_EQ(tjg::color::overlay(defaults, protected_group), protected_group);
  const auto absolute_leaf = node{text<Char>("absolute"), tjg::color::fg(tc::red).absolute()};
  EXPECT_EQ(tjg::color::overlay(defaults, absolute_leaf), absolute_leaf);

  auto underlaid = source;
  EXPECT_EQ(&underlaid.underlay(defaults), &underlaid);
  auto root_only = source;
  root_only.style(defaults);
  EXPECT_EQ(underlaid, root_only);
  EXPECT_EQ(tjg::color::underlay(defaults, source), root_only);
  const auto colored = node{text<Char>("status"), tjg::color::fg(tc::yellow)};
  EXPECT_EQ(tjg::color::underlay(defaults, colored),
            (node{text<Char>("status"), tjg::color::fg(tc::yellow).bg(tc::blue).bold()}));
  EXPECT_EQ(tjg::color::overlay(defaults, colored), (node{text<Char>("status"), defaults}));
}
}  // namespace

TEST(styled_text_test, narrow_overlay_boundaries_and_underlay) {
  check_overlay_boundaries_and_underlay<char>();
}
TEST(styled_text_test, wide_overlay_boundaries_and_underlay) {
  check_overlay_boundaries_and_underlay<wchar_t>();
}

TEST(styled_text_test, standard_character_deduction) {
  const char* narrow = "text";
  const wchar_t* wide = L"wide";
  EXPECT_EQ(tjg::color::bold(narrow).plain_text(), "text");
  EXPECT_EQ(tjg::color::underline(wide).plain_text(), L"wide");
  EXPECT_EQ(tjg::color::bold(std::string{"owned"}).plain_text(), "owned");
}

TEST(styled_text_test, transform_preserves_styles_and_updates_cached_text) {
  using namespace tjg::color;
  auto value = styled_text{"ab", bold()} + styled_text{"c", underline()};
  value.style(fg(term_color::red));
  EXPECT_EQ(value.text_view(), "abc");
  const auto original = value;
  auto seen = std::string{};
  auto callback = [&](char c) {
    seen.push_back(c);
    return tjg::to_upper(c);
  };

  EXPECT_EQ(&value.transform(callback), &value);
  auto expected = styled_text{"AB", bold()} + styled_text{"C", underline()};
  expected.style(fg(term_color::red));
  EXPECT_TRUE(strictly_equal(value, expected));
  EXPECT_EQ(value.text_view(), "ABC");
  EXPECT_EQ(original.text_view(), "abc");
  EXPECT_EQ(seen, "abc");
}

TEST(styled_text_test, transform_replaces_utf_graphemes_with_text) {
  using namespace tjg::color;
  auto value = u8styled_text{u8"e\u0301", bold()}
             + u8styled_text{u8"!", underline()};
  auto calls = 0;
  value.transform([&](std::u8string_view cluster) -> std::u8string_view {
    ++calls;
    return cluster == u8"e\u0301" ? u8"echo" : cluster;
  });
  EXPECT_EQ(calls, 2);
  EXPECT_TRUE(strictly_equal(value, u8styled_text{u8"echo", bold()}
                                 + u8styled_text{u8"!", underline()}));

  value.transform([](std::u8string_view) { return std::u8string{}; });
  EXPECT_TRUE(value.empty());
  EXPECT_TRUE(value.text_view().empty());
}

TEST(styled_text_test, transform_keeps_text_when_callback_throws) {
  using namespace tjg::color;
  auto value = styled_text{"a", bold()} + styled_text{"b", underline()};
  const auto original = value;
  const auto old_view = value.text_view();
  EXPECT_THROW(value.transform([](char c) {
    if (c == 'b') throw std::runtime_error{"callback failed"};
    return 'A';
  }), std::runtime_error);
  EXPECT_TRUE(strictly_equal(value, original));
  EXPECT_EQ(value.text_view().data(), old_view.data());
}

TEST(styled_text_test, for_each_visits_const_text_in_order) {
  using namespace tjg::color;
  const auto value = wstyled_text{L"ab", bold()} + wstyled_text{L"c", underline()};
  const auto original = value;
  const auto cached = value.text_view();
  auto seen = std::wstring{};
  value.for_each([&](wchar_t unit) { seen.push_back(unit); });
  EXPECT_EQ(seen, L"abc");
  EXPECT_TRUE(strictly_equal(value, original));
  EXPECT_EQ(value.text_view().data(), cached.data());
}

TEST(styled_text_test, for_each_visits_utf_graphemes_within_spans) {
  using namespace tjg::color;
  const auto value = u8styled_text{u8"e\u0301", bold()}
                   + u8styled_text{u8"x\u0301!", underline()};
  auto seen = std::vector<std::u8string_view>{};
  value.for_each([&](std::u8string_view cluster) { seen.push_back(cluster); });
  EXPECT_EQ(seen, (std::vector<std::u8string_view>{u8"e\u0301", u8"x\u0301",
                                                  u8"!"}));
  u8styled_text{}.for_each([](std::u8string_view) { ADD_FAILURE(); });
}

namespace {

template<typename Char>
void check_span_callbacks() {
  using namespace tjg::color;
  using node = basic_styled_text<Char>;
  using view = std::basic_string_view<Char>;
  const auto first = node{text<Char>("ab"), bold()};
  const auto second = node{text<Char>("cd"), underline()};
  const auto third = node{text<Char>("ef"), italic()};
  auto value = first + absolute(second + third);
  value.style(fg(term_color::red));
  const auto original = value;
  const auto cached = value.text_view();

  auto spans = std::vector<view>{};
  std::as_const(value).for_each_span([&](view span) { spans.push_back(span); });
  ASSERT_EQ(spans.size(), 3u);
  EXPECT_EQ(spans[0], first.text_view());
  EXPECT_EQ(spans[1], second.text_view());
  EXPECT_EQ(spans[2], third.text_view());

  auto styles = std::vector<text_style>{};
  value.for_each_span([&](view, const text_style& style) {
    styles.push_back(style);
  });
  ASSERT_EQ(styles.size(), 3u);
  EXPECT_EQ(styles, (std::vector<text_style>{fg(term_color::red).bold(),
                                   absolute(underline()), absolute(italic())}));

  auto units = std::vector<text_style>{};
  value.for_each([&](auto, const text_style& style = {}) {
    units.push_back(style);
  });
  EXPECT_EQ(units, (std::vector<text_style>{styles[0], styles[0],
                    styles[1], styles[1], styles[2], styles[2]}));
  auto unit_copy = value;
  unit_copy.transform([](auto unit, const text_style& style = {}) -> Char {
    if (style.is_underline()) return Char{'*'};
    if constexpr (std::same_as<decltype(unit), Char>) return unit;
    else return unit.front();
  });
  EXPECT_EQ(unit_copy.text_view(), text<Char>("ab**ef"));
  EXPECT_EQ(value.text_view().data(), cached.data());

  EXPECT_EQ(&value.transform_spans([](view span) { return span; }), &value);
  EXPECT_EQ(value.text_view().data(), cached.data());
  EXPECT_TRUE(strictly_equal(value, original));

  value.transform_spans([](view span, const text_style& style) -> view {
    return style.is_underline() ? span.substr(1) : span;
  });
  auto expected = first + absolute(node{text<Char>("d"), underline()} + third);
  expected.style(fg(term_color::red));
  EXPECT_TRUE(strictly_equal(value, expected));
  EXPECT_EQ(value.text_view(), text<Char>("abdef"));
  auto current = std::vector<view>{};
  value.for_each_span([&](view span) { current.push_back(span); });
  ASSERT_EQ(current.size(), 3u);
  EXPECT_EQ(current[0].data(), spans[0].data());
  EXPECT_EQ(current[2].data(), spans[2].data());
  EXPECT_EQ(original.text_view(), text<Char>("abcdef"));

  value.transform_spans([](view span) { return span.front(); });
  EXPECT_EQ(value.text_view(), text<Char>("ade"));
  value.transform_spans([](view span) {
    return span.front() == Char{'d'} ? std::basic_string<Char>{}
                                   : std::basic_string<Char>{span};
  });
  EXPECT_EQ(value.text_view(), text<Char>("ae"));
  const auto empty = std::basic_string<Char>{};
  value.transform_spans([&](view) { return empty.c_str(); });
  EXPECT_TRUE(value.empty());
  EXPECT_TRUE(value.text_view().empty());
  value.for_each_span([](view) { ADD_FAILURE(); });
  value.transform_spans([](view) { ADD_FAILURE(); return Char{'x'}; });
}

} // namespace

TEST(styled_text_test, span_callbacks_for_all_character_types) {
  check_span_callbacks<char>();
  check_span_callbacks<wchar_t>();
  check_span_callbacks<char8_t>();
  check_span_callbacks<char16_t>();
  check_span_callbacks<char32_t>();
}

TEST(styled_text_test, unit_callbacks_receive_effective_style_per_grapheme) {
  using namespace tjg::color;
  auto value = underlay(bg(term_color::blue),
                      bold(u8"e\u0301!") + absolute(underline(u8"\u754c?")));
  auto seen = std::vector<std::u8string_view>{};
  auto styles = std::vector<text_style>{};
  value.for_each([&](std::u8string_view cluster, const text_style& style) {
    seen.push_back(cluster);
    styles.push_back(style);
  });
  EXPECT_EQ(seen, (std::vector<std::u8string_view>{u8"e\u0301", u8"!",
                                                  u8"\u754c", u8"?"}));
  const auto inherited = bg(term_color::blue).bold();
  const auto isolated = absolute(underline());
  EXPECT_EQ(styles, (std::vector<text_style>{inherited, inherited,
                                            isolated, isolated}));
  value.transform([](std::u8string_view cluster, const text_style& style)
    -> std::u8string_view
  {
    return style.is_bold() && cluster == u8"e\u0301" ? u8"E\u0301" : cluster;
  });
  const auto expected = underlay(bg(term_color::blue),
                     bold(u8"E\u0301!") + absolute(underline(u8"\u754c?")));
  EXPECT_TRUE(strictly_equal(value, expected));
}

TEST(styled_text_test, transform_spans_preserves_text_when_callback_throws) {
  using namespace tjg::color;
  auto value = styled_text{"ab", bold()} + styled_text{"cd", underline()};
  const auto original = value;
  const auto cached = value.text_view();
  EXPECT_THROW(value.transform_spans([](std::string_view,
                                        const text_style& style) {
    if (style.is_underline()) throw std::runtime_error{"callback failed"};
    return "AB";
  }), std::runtime_error);
  EXPECT_TRUE(strictly_equal(value, original));
  EXPECT_EQ(value.text_view().data(), cached.data());
}

TEST(styled_text_test, span_callbacks_prefer_effective_style_and_restore_groups) {
  using namespace tjg::color;
  using enum term_color;
  const auto root_style = fg(red).bg(blue).bold();
  const auto isolated_style = absolute(fg(green).italic());
  auto value = underline("a")
             + underlay(isolated_style, styled_text{"b"} + bold("c"))
             + styled_text{"d", fg(yellow)};
  value.style(root_style);

  auto seen = std::vector<text_style>{};
  value.for_each_span([&](std::string_view, const text_style& style = {}) {
    seen.push_back(style);
  });
  EXPECT_EQ(seen, (std::vector<text_style>{text_style{root_style}.underline(),
                    isolated_style, text_style{isolated_style}.bold(),
                    text_style{root_style}.fg(yellow)}));

  const auto old_view = value.text_view();
  const auto before = value;
  value.transform_spans([](std::string_view span, const text_style& style = {}) {
    return style.is_absolute() ? std::string_view{""} : span;
  });
  EXPECT_EQ(value.text_view(), "ad");
  EXPECT_EQ(before.text_view(), "abcd");
  EXPECT_NE(value.text_view().data(), old_view.data());
  EXPECT_EQ(value.style(), root_style);
}

namespace {

template<typename Char, typename From = Char>
auto transcoding_fixture() -> tjg::color::basic_styled_text<Char> {
  using namespace tjg::color;
  using node = basic_styled_text<Char>;
  // The source encoding may already have substituted unrepresentable text.
  const auto encode = [](std::u32string_view value) {
    return tjg::utf_transcode<Char>(tjg::utf_transcode<From>(value));
  };
  const auto first = node{encode(
              std::u32string_view{U"A\0\u00e9\u754c\U0001f600", 5}), bold()};
  const auto second = node{encode(U"e\u0301"), underline()};
  const auto empty = node{encode(U"\x1b[0m"), italic()};
  const auto group = underlay(bg(term_color::blue),
                             first + absolute(second + empty));
  return strip_ansi(group + node{encode(U"end")});
}

template<typename To, typename From>
void check_styled_transcode() {
  using namespace tjg::color;
  const auto source = transcoding_fixture<From>();
  const auto cached = source.text_view();
  auto converted = tjg::color::utf_transcode<To>(source);
  static_assert(std::same_as<decltype(converted), basic_styled_text<To>>);
  EXPECT_TRUE(strictly_equal(converted, (transcoding_fixture<To, From>())));
  EXPECT_TRUE(strictly_equal(source, transcoding_fixture<From>()));
  EXPECT_EQ(source.text_view().data(), cached.data());

  const auto empty = basic_styled_text<From>{}.style(absolute(bold()));
  EXPECT_TRUE(strictly_equal(tjg::color::utf_transcode<To>(empty),
                          basic_styled_text<To>{}.style(absolute(bold()))));

  // 0xff is valid in Latin-1 and malformed in UTF-8. A lone surrogate is
  // malformed in UTF-16 and UTF-32.
  constexpr auto unit = std::same_as<From, char> || std::same_as<From, char8_t>
                      ? 0xff : 0xd800;
  const auto units = std::basic_string<From>{static_cast<From>(unit),
                                             From{0}, From{'x'}};
  const auto input = basic_styled_text<From>{units, underline()};
  const auto expected = basic_styled_text<To>{tjg::utf_transcode<To>(units),
                                               underline()};
  EXPECT_TRUE(strictly_equal(tjg::color::utf_transcode<To>(input), expected));
}

template<typename From>
void check_styled_transcode_from() {
  check_styled_transcode<char, From>();
  check_styled_transcode<wchar_t, From>();
  check_styled_transcode<char8_t, From>();
  check_styled_transcode<char16_t, From>();
  check_styled_transcode<char32_t, From>();
}

} // namespace

TEST(styled_text_test, utf_transcode_preserves_structure_and_encoding_rules) {
  check_styled_transcode_from<char>();
  check_styled_transcode_from<wchar_t>();
  check_styled_transcode_from<char8_t>();
  check_styled_transcode_from<char16_t>();
  check_styled_transcode_from<char32_t>();
}

TEST(styled_text_test, utf_transcode_keeps_span_boundaries) {
  using namespace tjg::color;
  const auto source = bold(std::u8string{char8_t{0xc2}})
                    + underline(std::u8string{char8_t{0xa2}});
  const auto utf8 = tjg::color::utf_transcode<char8_t>(source);
  EXPECT_TRUE(strictly_equal(utf8, source));
  const auto utf32 = tjg::color::utf_transcode<char32_t>(source);
  EXPECT_TRUE(strictly_equal(utf32, bold(U"\ufffd") + underline(U"\ufffd")));
  EXPECT_TRUE(strictly_equal(tjg::color::utf_transcode<char>(source),
                            bold("?") + underline("?")));
  EXPECT_EQ(source.plain_text(), (std::u8string{char8_t{0xc2}, char8_t{0xa2}}));

  const auto latin1 = bold("\xc2") + underline("\xa2");
  EXPECT_TRUE(strictly_equal(tjg::color::utf_transcode<char8_t>(latin1),
                            bold(u8"\u00c2") + underline(u8"\u00a2")));
  EXPECT_TRUE(strictly_equal(tjg::color::utf_transcode<char32_t>(latin1),
                            bold(U"\u00c2") + underline(U"\u00a2")));
  EXPECT_EQ(latin1.plain_text(), "\xc2\xa2");
}
