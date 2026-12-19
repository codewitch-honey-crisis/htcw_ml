#include "ml_reader.hpp"
#include <catch2/catch_test_macros.hpp>
#include <cstring>
#include <string>
#include <vector>

using namespace ml;

const char *node_str(ml_node_type node_type) {
  switch (node_type) {
  case ml_node_type::error_eof:
    return "ERROR_EOF";
  case ml_node_type::error_eref:
    return "ERROR_EREF";
  case ml_node_type::error_eclose:
    return "ERROR_ECLOSE";
  case ml_node_type::error_overflow:
    return "ERROR_OVERFLOW";
  case ml_node_type::error_syntax:
    return "ERROR_SYNTAX";
  case ml_node_type::initial:
    return "INITIAL";
  case ml_node_type::element:
    return "ELEMENT";
  case ml_node_type::content:
    return "CONTENT";
  case ml_node_type::element_end:
    return "ELEMENT_END";
  case ml_node_type::attribute:
    return "ATTRIBUTE";
  case ml_node_type::attribute_content:
    return "ATTRIBUTE_CONTENT";
  case ml_node_type::attribute_end:
    return "ATTRIBUTE_END";
  case ml_node_type::comment:
    return "COMMENT";
  case ml_node_type::comment_content:
    return "COMMENT_CONTENT";
  case ml_node_type::comment_end:
    return "COMMENT_END";
  case ml_node_type::pi:
    return "PI";
  case ml_node_type::pi_content:
    return "PI_CONTENT";
  case ml_node_type::pi_end:
    return "PI_END";
  case ml_node_type::notation:
    return "NOTATION";
  case ml_node_type::notation_content:
    return "NOTATION_CONTENT";
  case ml_node_type::notation_end:
    return "NOTATION_END";
  case ml_node_type::eof:
    return "EOF";
  default:
    return "UNKNOWN";
  }
}

struct ParseTestcase {
  ml::ml_node_type expected_node_type;
  const char *expected_node_content;
};

static void
assert_node_sequence(const char *xml,
                     std::initializer_list<ParseTestcase> expected) {
  INFO("TEST INPUT: " << xml);
  io::const_buffer_stream s(reinterpret_cast<const uint8_t*>(xml), strlen(xml));
  ml::ml_reader_ex<64> r;
  r.set(s);

  auto testcase = expected.begin();
  for (; testcase != expected.end(); ++testcase) {
    REQUIRE(r.read());
    auto expected_node_type = node_str(testcase->expected_node_type);
    CAPTURE(expected_node_type);
    auto node_type = node_str(r.node_type());
    CAPTURE(node_type);
    REQUIRE(node_type == expected_node_type);
    if (testcase->expected_node_content) {
      CAPTURE(testcase->expected_node_content);
      REQUIRE(r.value() != nullptr);
      auto node_content = std::string(r.value());
      CAPTURE(node_content);
      REQUIRE(node_content == testcase->expected_node_content);
    }
  }
}

TEST_CASE("comment->element") {
  SECTION("cuddled with element") {
    assert_node_sequence("<!--x--><svg/>",
                         {
                             {ml::ml_node_type::comment, nullptr},
                             {ml::ml_node_type::comment_content, "x"},
                             {ml::ml_node_type::comment_end, nullptr},
                             {ml::ml_node_type::element, "svg"},
                             {ml::ml_node_type::element_end, nullptr},
                         });
  }

  SECTION("space separated") {
    assert_node_sequence("<!--x--> <svg/>",
                         {
                             {ml::ml_node_type::comment, nullptr},
                             {ml::ml_node_type::comment_content, "x"},
                             {ml::ml_node_type::comment_end, nullptr},
                             {ml::ml_node_type::content, " "},
                             {ml::ml_node_type::element, "svg"},
                             {ml::ml_node_type::element_end, nullptr},
                         });
  }

  SECTION("multiple cuddled with element") {
    assert_node_sequence("<!--a--><!--b--><svg/>",
                         {
                             {ml::ml_node_type::comment, nullptr},
                             {ml::ml_node_type::comment_content, "a"},
                             {ml::ml_node_type::comment_end, nullptr},
                             {ml::ml_node_type::comment, nullptr},
                             {ml::ml_node_type::comment_content, "b"},
                             {ml::ml_node_type::comment_end, nullptr},
                             {ml::ml_node_type::element, "svg"},
                             {ml::ml_node_type::element_end, nullptr},
                         });
  }
}

TEST_CASE("PI->element") {
  assert_node_sequence("<?pi x=\"1\"?><svg/>",
                       {
                           {ml::ml_node_type::pi, "pi"},
                           {ml::ml_node_type::pi_content, "x=\"1\""},
                           {ml::ml_node_type::pi_end, nullptr},
                           {ml::ml_node_type::element, "svg"},
                           {ml::ml_node_type::element_end, nullptr},
                       });
}

TEST_CASE("DOCTYPE->element") {
  assert_node_sequence("<!DOCTYPE svg><svg/>",
                       {
                           {ml::ml_node_type::notation, "DOCTYPE"},
                           {ml::ml_node_type::notation_content, "svg"},
                           {ml::ml_node_type::notation_end, nullptr},
                           {ml::ml_node_type::element, "svg"},
                           {ml::ml_node_type::element_end, nullptr},
                       });
}

TEST_CASE("CDATA->element") {
  assert_node_sequence("<![CDATA[x]]><svg/>",
                       {
                           {ml::ml_node_type::content, "x"},
                           {ml::ml_node_type::element, "svg"},
                           {ml::ml_node_type::element_end, nullptr},
                       });
}

TEST_CASE("element->element") {
  assert_node_sequence("<g/><path/>",
                       {
                           {ml::ml_node_type::element, "g"},
                           {ml::ml_node_type::element_end, nullptr},
                           {ml::ml_node_type::element, "path"},
                           {ml::ml_node_type::element_end, nullptr},
                       });
}

TEST_CASE("closing tag->element") {
  assert_node_sequence("</g><path/>",
                       {
                           {ml::ml_node_type::element_end, "g"},
                           {ml::ml_node_type::element, "path"},
                           {ml::ml_node_type::element_end, nullptr},
                       });
}

TEST_CASE("HTML entity->element") {
  assert_node_sequence("&amp;<svg/>",
                       {
                           {ml::ml_node_type::content, "&"},
                           {ml::ml_node_type::element, "svg"},
                           {ml::ml_node_type::element_end, nullptr},
                       });
}

TEST_CASE("tag parsing") {
  SECTION("tag open/close") {
    assert_node_sequence("<svg></svg>",
                         {
                             {ml::ml_node_type::element, "svg"},
                             {ml::ml_node_type::element_end, "svg"},
                         });
  }

  SECTION("element") {
    assert_node_sequence("<svg/>", {
                                       {ml::ml_node_type::element, "svg"},
                                       {ml::ml_node_type::element_end, nullptr},
                                   });
  }
}

TEST_CASE("attrribute parsing") {
  SECTION("single") {
    assert_node_sequence("<svg width=\"24\"/>",
                         {
                             {ml::ml_node_type::element, "svg"},
                             {ml::ml_node_type::attribute, "width"},
                             {ml::ml_node_type::attribute_content, "24"},
                             {ml::ml_node_type::attribute_end, nullptr},
                             {ml::ml_node_type::element_end, nullptr},
                         });
  }

  SECTION("multiple") {
    assert_node_sequence("<svg width=\"24\" height=\"24\"/>",
                         {
                             {ml::ml_node_type::element, "svg"},
                             {ml::ml_node_type::attribute, "width"},
                             {ml::ml_node_type::attribute_content, "24"},
                             {ml::ml_node_type::attribute_end, nullptr},
                             {ml::ml_node_type::attribute, "height"},
                             {ml::ml_node_type::attribute_content, "24"},
                             {ml::ml_node_type::attribute_end, nullptr},
                             {ml::ml_node_type::element_end, nullptr},
                         });
  }
}

// ---- regression tests for bugs fixed alongside the encoding support ----

static std::vector<std::pair<ml_node_type, std::string>> read_all(ml::ml_reader_ex<64>& r, int limit = 1000) {
  std::vector<std::pair<ml_node_type, std::string>> result;
  while (limit-- > 0 && r.read()) {
    result.push_back({r.node_type(), r.value() ? r.value() : ""});
  }
  REQUIRE(limit > 0);  // no runaway loops
  return result;
}

TEST_CASE("numeric entities") {
  assert_node_sequence("<a>&#65;&#x42;</a>",
                       {
                           {ml::ml_node_type::element, "a"},
                           {ml::ml_node_type::content, "AB"},
                           {ml::ml_node_type::element_end, "a"},
                       });
}

TEST_CASE("syntax errors are reported, not overwritten") {
  SECTION("slash not followed by >") {
    io::const_buffer_stream s((const uint8_t*)"<a/b>", 5);
    ml::ml_reader_ex<64> r;
    r.set(s);
    REQUIRE(r.read());
    REQUIRE(r.node_type() == ml_node_type::element);
    r.read();
    REQUIRE(r.node_type() == ml_node_type::error_syntax);
  }
  SECTION("bad character after PI target") {
    io::const_buffer_stream s((const uint8_t*)"<?pi!x?>", 8);
    ml::ml_reader_ex<64> r;
    r.set(s);
    r.read();
    REQUIRE(r.node_type() == ml_node_type::error_syntax);
  }
}

TEST_CASE("unterminated constructs end in error_eof") {
  const char* inputs[] = {"<!--abc", "<?pi abc", "<![CDATA[abc", "<!DOCTYPE abc", "<script>abc"};
  for (const char* in : inputs) {
    INFO("TEST INPUT: " << in);
    io::const_buffer_stream s((const uint8_t*)in, strlen(in));
    ml::ml_reader_ex<64> r;
    r.set(s);
    read_all(r);
    REQUIRE(r.node_type() == ml_node_type::error_eof);
  }
}

TEST_CASE("set() resets the reader") {
  ml::ml_reader_ex<64> r;
  io::const_buffer_stream s1((const uint8_t*)"<a/>", 4);
  r.set(s1);
  read_all(r);
  REQUIRE(r.node_type() == ml_node_type::eof);
  io::const_buffer_stream s2((const uint8_t*)"<b/>", 4);
  r.set(s2);
  REQUIRE(r.read());
  REQUIRE(r.node_type() == ml_node_type::element);
  REQUIRE(std::string(r.value()) == "b");
}

static std::vector<std::pair<ml_node_type, std::string>> read_encoded(const void* data, size_t len, const io::text_encoder& enc) {
  io::const_buffer_stream s((const uint8_t*)data, len);
  ml::ml_reader_ex<64> r;
  r.set(s, enc);
  REQUIRE(&r.encoding() == &enc);
  return read_all(r);
}

TEST_CASE("encodings") {
  // <é a="€">ü</é> expressed in several encodings; values always come back as utf8
  const std::vector<std::pair<ml_node_type, std::string>> expected{
      {ml_node_type::element, "\xC3\xA9"},
      {ml_node_type::attribute, "a"},
      {ml_node_type::attribute_content, "\xE2\x82\xAC"},
      {ml_node_type::attribute_end, ""},
      {ml_node_type::content, "\xC3\xBC"},
      {ml_node_type::element_end, "\xC3\xA9"},
      {ml_node_type::eof, ""},
  };
  const char* utf8 = "<\xC3\xA9 a=\"\xE2\x82\xAC\">\xC3\xBC</\xC3\xA9>";
  SECTION("utf8 default") {
    io::const_buffer_stream s((const uint8_t*)utf8, strlen(utf8));
    ml::ml_reader_ex<64> r(&s);
    REQUIRE(&r.encoding() == &io::text_encoding::utf8);
    REQUIRE(read_all(r) == expected);
  }
  SECTION("utf16le and utf16be") {
    uint8_t buf[128];
    size_t in_len = strlen(utf8), out_len = sizeof(buf);
    REQUIRE(io::text_encoding::convert(io::text_encoding::utf8, utf8, &in_len, io::text_encoding::utf16le, buf, &out_len) == io::text_result::success);
    REQUIRE(read_encoded(buf, out_len, io::text_encoding::utf16le) == expected);
    in_len = strlen(utf8);
    out_len = sizeof(buf);
    REQUIRE(io::text_encoding::convert(io::text_encoding::utf8, utf8, &in_len, io::text_encoding::utf16be, buf, &out_len) == io::text_result::success);
    REQUIRE(read_encoded(buf, out_len, io::text_encoding::utf16be) == expected);
  }
  SECTION("latin1") {
    // no euro sign in latin1, so use an entity for it
    const char* latin1 = "<\xE9 a=\"&#x20AC;\">\xFC</\xE9>";
    REQUIRE(read_encoded(latin1, strlen(latin1), io::text_encoding::latin1) == expected);
  }
}

TEST_CASE("numeric entities: non-standard and malformed forms") {
  // &x41; is not valid XML or HTML, so it passes through as text
  assert_node_sequence("<a>&x41;</a>", {{ml::ml_node_type::element, "a"}, {ml::ml_node_type::content, "&x41;"}});
  assert_node_sequence("<a>&#x1F600;</a>", {{ml::ml_node_type::element, "a"}, {ml::ml_node_type::content, "\xF0\x9F\x98\x80"}});
  assert_node_sequence("<a>&#12x</a>", {{ml::ml_node_type::element, "a"}, {ml::ml_node_type::content, "&#12x"}});
  io::const_buffer_stream s((const uint8_t*)"<a>&#xD800;</a>", 15);
  ml::ml_reader_ex<64> r;
  r.set(s);
  r.read();
  r.read();
  REQUIRE(r.node_type() == ml_node_type::error_eref);
}

TEST_CASE("bad entity in attribute is reported") {
  io::const_buffer_stream s((const uint8_t*)"<a b=\"&#0;\"/>", 13);
  ml::ml_reader_ex<64> r;
  r.set(s);
  read_all(r);
  REQUIRE(r.node_type() == ml_node_type::error_eref);
}

TEST_CASE("named entities") {
  assert_node_sequence("<a>&lt;&gt;&quot;&apos;&amp;&bogus;</a>",
                       {{ml::ml_node_type::element, "a"}, {ml::ml_node_type::content, "<>\"'&&bogus;"}});
  assert_node_sequence("&amp;", {{ml::ml_node_type::content, "&"}, {ml::ml_node_type::eof, nullptr}});
#ifdef HTCW_ML_HTML_ENTITIES
  // includes entities the previous tables were missing (middot, rArr, lang)
  io::const_buffer_stream s((const uint8_t*)"<a>&eacute;&middot;&rArr;&lang;&nbsp;&euro;</a>", 48);
  ml::ml_reader_ex<64, ml_entity_support::all> r;
  r.set(s);
  r.read();
  r.read();
  REQUIRE(std::string(r.value()) == "\xC3\xA9\xC2\xB7\xE2\x87\x92\xE2\x8C\xA9\xC2\xA0\xE2\x82\xAC");
#endif
}

struct located {
  ml_node_type type;
  unsigned long line;
  unsigned long column;
  bool operator==(const located& rhs) const { return type == rhs.type && line == rhs.line && column == rhs.column; }
};
static std::ostream& operator<<(std::ostream& os, const located& n) {
  return os << "{" << node_str(n.type) << "," << n.line << ":" << n.column << "}";
}
template <size_t C>
static std::vector<located> locations(ml::ml_reader_ex<C>& r) {
  std::vector<located> result;
  int limit = 1000;
  while (limit-- > 0 && r.read()) {
    result.push_back({r.node_type(), r.location().line, r.location().column});
  }
  if (result.empty() || !(result.back() == located{r.node_type(), r.location().line, r.location().column})) {
    result.push_back({r.node_type(), r.location().line, r.location().column});
  }
  return result;
}

TEST_CASE("node locations") {
  SECTION("markup") {
    const char* xml =
        "<?xml version=\"1.0\"?>\r\n"
        "<!DOCTYPE x>\n"
        "<x a=\"1\"\tb='22'>\r"
        "\t<!--c-->hi<y/>\n"
        "<![CDATA[z]]></x>";
    io::const_buffer_stream s((const uint8_t*)xml, strlen(xml));
    ml::ml_reader_ex<64> r;
    r.set(s);
    auto v = locations(r);
    std::vector<located> expected{
        {ml_node_type::pi, 1, 1},
        {ml_node_type::pi_content, 1, 7},
        {ml_node_type::pi_end, 1, 20},  // the '?' of ?>
        {ml_node_type::content, 1, 22},  // the \r\n
        {ml_node_type::notation, 2, 1},
        {ml_node_type::notation_content, 2, 11},
        {ml_node_type::notation_end, 2, 12},
        {ml_node_type::content, 2, 13},
        {ml_node_type::element, 3, 1},
        {ml_node_type::attribute, 3, 4},
        {ml_node_type::attribute_content, 3, 7},  // inside the quotes
        {ml_node_type::attribute_end, 3, 8},      // closing quote
        {ml_node_type::attribute, 3, 13},  // the tab at 9 goes to the stop at 13
        {ml_node_type::attribute_content, 3, 16},
        {ml_node_type::attribute_end, 3, 18},
        {ml_node_type::content, 3, 20},  // the lone \r and the tab
        {ml_node_type::comment, 4, 5},
        {ml_node_type::comment_content, 4, 9},
        {ml_node_type::comment_end, 4, 10},  // the first '-' of -->
        {ml_node_type::content, 4, 13},
        {ml_node_type::element, 4, 15},
        {ml_node_type::element_end, 4, 17},  // the '/' of />
        {ml_node_type::content, 4, 19},
        {ml_node_type::content, 5, 1},  // CDATA starts at its '<'
        {ml_node_type::element_end, 5, 14},
        {ml_node_type::eof, 5, 18},
    };
    REQUIRE(v == expected);
  }
  SECTION("content chunks are stamped with the start of each chunk") {
    std::string body(100, 'x');
    std::string xml = "<a>\n" + body + "</a>";
    io::const_buffer_stream s((const uint8_t*)xml.c_str(), xml.size());
    ml::ml_reader_ex<64> r;
    r.set(s);
    r.read();
    REQUIRE(r.read());
    REQUIRE(r.node_type() == ml_node_type::content);
    REQUIRE(r.location().line == 1);
    REQUIRE(r.location().column == 4);  // the \n after <a>
    // the first chunk is the \n plus seen-1 x's, so the next chunk starts at column seen on line 2
    const size_t seen = strlen(r.value());
    REQUIRE(r.read());
    REQUIRE(r.node_type() == ml_node_type::content);
    REQUIRE(r.location().line == 2);
    REQUIRE(r.location().column == seen);
  }
  SECTION("errors report where the reader stopped") {
    const char* xml = "<a>\n  <b/c>";
    io::const_buffer_stream s((const uint8_t*)xml, strlen(xml));
    ml::ml_reader_ex<64> r;
    r.set(s);
    locations(r);
    REQUIRE(r.node_type() == ml_node_type::error_syntax);
    REQUIRE(r.location().line == 2);
  }
  SECTION("tab width") {
    const char* xml = "\t<a/>";
    io::const_buffer_stream s((const uint8_t*)xml, strlen(xml));
    ml::ml_reader_ex<64> r;
    r.tab_width(8);
    r.set(s);
    REQUIRE(r.tab_width() == 8);
    r.read();
    REQUIRE(r.read());
    REQUIRE(r.node_type() == ml_node_type::element);
    REQUIRE(r.location().column == 9);
  }
}

TEST_CASE("unquoted attribute values end at whitespace or >") {
  assert_node_sequence("<a b=c>t</a>",
                       {
                           {ml::ml_node_type::element, "a"},
                           {ml::ml_node_type::attribute, "b"},
                           {ml::ml_node_type::attribute_content, "c"},
                           {ml::ml_node_type::attribute_end, nullptr},
                           {ml::ml_node_type::content, "t"},
                           {ml::ml_node_type::element_end, "a"},
                       });
  assert_node_sequence("<a href=x/y d=e>",
                       {
                           {ml::ml_node_type::element, "a"},
                           {ml::ml_node_type::attribute, "href"},
                           {ml::ml_node_type::attribute_content, "x/y"},
                           {ml::ml_node_type::attribute_end, nullptr},
                           {ml::ml_node_type::attribute, "d"},
                           {ml::ml_node_type::attribute_content, "e"},
                           {ml::ml_node_type::attribute_end, nullptr},
                       });
}
