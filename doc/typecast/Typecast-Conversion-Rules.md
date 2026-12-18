# Typecast Java to C++ Conversion

## Goal
Convert Java classes to C++20 / C++23

## General Rules
- Use plain cstdint types
- Don't use `[[nodiscard]]`
- Don't use `explicit` qualifier for constructor
- Declare default copy-constructor and copy-assignment, `noexcept` only if all fields are primitive types.
- Declare `noexcept` default move-constructor and move-assignment.
- Qualify methods with `noexcept` and `constexpr` if possible
- Don't perform unnecessary type promotion when passing as argument, i.e. `uint16_t` to `uint32_t` via `static_cast`.
- Use `std::string_view` for string literals if possible
- Preserve comments in method body, especially `FIXME` and `TODO`
- Private Member Fields
  - Prefix all with `m_`
  - Use the native datatype as read from stream, e.g. `uint16_t`, `uint32_t`
  - Don't perform redundant initialization if possible, use implicit default-initialization
  - Put all in private section on top of class before public methods
- Member Accessor
  - Drop Java method-name prefix `get` and start lower-case
  - Return the natively read datatype in general
  - Promote unsigned types to wider signed types for geometric/spatial member values to simplify geometric arithmetic, See hhea.hpp.
    - Don't do this for size, count, max or maximum values. See maxp.hpp.
- Use range-based loops with reference, if an indexed-loop is not better.
- To resize or reserve a std::vector, use `jau::resize_noexcept` or `jau::reserve_noexcept` to handle exceptions @ jaulib/include/jau/cpp_lang_util.hpp, see gasp.hpp.
- For toString():
  - Use `void jau_append_string(std::string&, const char* fmt, auto&&... args) noexcept` method. No declaration, follow pattern in hdmx.hpp.
    - It follows printf formatting but doesn't need for for length modifier.
    - Pass `std::string` and `std::string_view` directly for format `%s` (const char*), no `.c_str()`
    - It doesn't need type conversion, e.g. can pass `size_t` w/ `%u` format specifier
    - It's printf formatting replaces `Fmt.pad` as well
  - Use global `jau::reserve_string(sb, jau::cfmt::default_string_capacity + 1);` to reserve initial capacity. No declaration, follow pattern in hdmx.hpp.
- Java to C++ Type Mapping Hint
  - For Java `DataInput` input stream use `jau::io::ByteStream` @ jaulib/include/jau/io/byte_stream.hpp
  - To create a memory-buffered Java `DataInputStream`, use `io::secure_vector<uint8_t>` and `jau::io::ByteStream_SecMemory`, see name.hpp.
  - For Java `LongDateTime` strings use `longDateTimeToISO8601String` @ typetools.hpp
  - For Java `Bits` bit operations, use same-name C++ free-functions in @ misc/typetools.hpp
  - `uint32_t` tags to and from string conversion are available in `fromStringTag`, `toStringTag` @ misc/typetools.hpp
- Doxygen documentation
  - For classes, always use multiline documentation header, try to preserve or add URL references via `@see` tag
  - Preserve whole method API doc, including multiline docs, fix `@see` references to new accessor names.
  - No empty line before tags like `@see` or `@param` at the bottom
  - For one-line member-description, use prefix `///<` after declaration
  - For net one-line method-description, use prefix `///`
  - Use markdown formatting where possible, e.g. replace html new-paragraph `<p>` and `</p>` with a markdown empty-line new-paragraph.

## Additional Rules
- Don't throw exceptions, prefer `noexcept` if possible.
  - Mark all unhandled suppressed exceptions with a FIXME comment
- Classes with constructor which may throw an exception in Java, derive C++ class from `ValidCycle` @ jaulib/include/jau/validity.hpp
  - Issue setValid(), if the constructor or read operation succeeds.
  - Only set `m_valid` to true, if the constructor succeeds.
  - On failures like ByteStream read fails or other cases, call invalidate() and return.
  - Examples: See already mentioned gasp.hpp, hdmx.hpp.
- Read `uint32_t` tags, i.e. `m_tag` via `ByteStream::readU32Raw(m_tag)` to preserve its byte-order.
- Member `m_version` or `m_versionNumber` is `uint32_t` and an unsigned fixed-point value,
  convert it to float in the exposed accessor method only
- Use `uint32_t` misc::npos if 'index not found' sentinel is required, see typetools.hpp
- Convert UTF16 native strings with `utf16ToUtf8`@ misc/typetools.hpp
- Use namespace prefix `jau::font::typecast2` instead of java package `jogamp.graph.font.typecast`

