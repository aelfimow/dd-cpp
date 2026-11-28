/**
 * @file argv_parser.cpp
 * @brief Implementation of argv_parser.
 */

#include "argv_parser.h"

#include <charconv>
#include <system_error>

/**
 * @brief Constructs the parser from standard `main` arguments.
 *
 * @param argc Number of command-line arguments.
 * @param argv Array of null-terminated argument strings.
 */
argv_parser::argv_parser(int argc, char *argv[])
    : m_argv {}
{
    if (argc > 0 && argv != nullptr)
    {
        m_argv.reserve(static_cast<size_t>(argc));
        for (int i = 0; i < argc; ++i)
        {
            if (argv[i] != nullptr)
            {
                m_argv.emplace_back(argv[i]);
            }
        }
    }
}

/**
 * @brief Default destructor.
 */
argv_parser::~argv_parser() = default;

/**
 * @brief Returns the input file path specified by `if=`.
 *
 * @return Input path view if `if=` is present and non-empty, otherwise `std::nullopt`.
 */
std::optional<std::string_view> argv_parser::if_name() const
{
    return parse("if=");
}

/**
 * @brief Returns the output file path specified by `of=`.
 *
 * @return Output path view if `of=` is present and non-empty, otherwise `std::nullopt`.
 */
std::optional<std::string_view> argv_parser::of_name() const
{
    return parse("of=");
}

/**
 * @brief Returns the block size specified by `bs=`.
 *
 * @return Positive block size if `bs=` is a valid positive integer, otherwise `std::nullopt`.
 */
std::optional<size_t> argv_parser::bs() const
{
    auto const val = parse("bs=");
    if (!val)
    {
        return std::nullopt;
    }
    return parse_positive_size(*val);
}

/**
 * @brief Returns the block count specified by `count=`.
 *
 * @return Positive block count if `count=` is a valid positive integer, otherwise `std::nullopt`.
 */
std::optional<size_t> argv_parser::count() const
{
    auto const val = parse("count=");
    if (!val)
    {
        return std::nullopt;
    }
    return parse_positive_size(*val);
}

/**
 * @brief Searches arguments for a leading keyword and returns its value slice.
 *
 * @param keyword Prefix including `=` (for example `"if="`).
 * @return Value after `keyword` if non-empty, otherwise `std::nullopt`.
 */
std::optional<std::string_view> argv_parser::parse(std::string_view keyword) const
{
    for (auto const &arg : m_argv)
    {
        std::string_view sv { arg };
        if (sv.substr(0, keyword.size()) == keyword)
        {
            auto const value = sv.substr(keyword.size());
            if (!value.empty())
            {
                return value;
            }
            return std::nullopt;
        }
    }

    return std::nullopt;
}

/**
 * @brief Parses a strict positive decimal integer using `std::from_chars`.
 *
 * @param sv String view expected to contain only base-10 digits.
 * @return Parsed positive value if valid and non-zero, otherwise `std::nullopt`.
 */
std::optional<size_t> argv_parser::parse_positive_size(std::string_view sv)
{
    if (sv.empty())
    {
        return std::nullopt;
    }

    size_t value { 0 };
    // Require full consumption of sv and reject 0, overflow, or trailing characters.
    auto const [ptr, ec] = std::from_chars(sv.data(), sv.data() + sv.size(), value);

    if (ec != std::errc{} || ptr != sv.data() + sv.size() || value == 0)
    {
        return std::nullopt;
    }

    return value;
}
