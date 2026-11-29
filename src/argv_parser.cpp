/**
 * @file argv_parser.cpp
 * @brief Implementation of argv_parser.
 */

#include "argv_parser.h"

#include <charconv>
#include <limits>
#include <system_error>
#include <utility>

/**
 * @brief Constructs the parser from standard `main` arguments.
 *
 * @param argc Number of command-line arguments.
 * @param argv Array of null-terminated argument strings.
 */
argv_parser::argv_parser(int argc, char *argv[]):
    m_argv {}
{
    if (argc > 0)
    {
        m_argv.reserve(static_cast<size_t>(argc));
    }

    for (int i = 0; i < argc; ++i)
    {
        if ((argv != nullptr) and (argv[i] != nullptr))
        {
            m_argv.emplace_back(argv[i]);
        }
    }
}

/**
 * @brief Constructs the parser from an existing list of argument tokens.
 *
 * @param args Pre-split argument strings (for example from a single line of an `args=` file).
 */
argv_parser::argv_parser(std::vector<std::string> args):
    m_argv { std::move(args) }
{
}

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
 * @brief Returns the batch argument file path specified by `args=`.
 *
 * @return File path view if `args=` is present and non-empty, otherwise `std::nullopt`.
 */
std::optional<std::string_view> argv_parser::args_file() const
{
    return parse("args=");
}

/**
 * @brief Returns the block size specified by `bs=`.
 *
 * @return Block size in bytes if `bs=` is a valid positive integer with optional
 *         binary suffix (`K`/`k`, `M`/`m`, `G`/`g`), otherwise `std::nullopt`.
 */
std::optional<size_t> argv_parser::bs() const
{
    auto const val = parse("bs=");
    if (not val)
    {
        return std::nullopt;
    }
    return parse_positive_size(*val);
}

/**
 * @brief Returns the block count specified by `count=`.
 *
 * @return Block count if `count=` is a valid positive integer with optional
 *         binary suffix (`K`/`k`, `M`/`m`, `G`/`g`), otherwise `std::nullopt`.
 */
std::optional<size_t> argv_parser::count() const
{
    auto const val = parse("count=");
    if (not val)
    {
        return std::nullopt;
    }
    return parse_positive_size(*val);
}

/**
 * @brief Returns the number of input blocks to skip specified by `skip=`.
 *
 * @return Block count to skip if `skip=` is a valid positive integer with optional
 *         binary suffix (`K`/`k`, `M`/`m`, `G`/`g`), otherwise `std::nullopt`.
 */
std::optional<size_t> argv_parser::skip() const
{
    auto const val = parse("skip=");
    if (not val)
    {
        return std::nullopt;
    }
    return parse_positive_size(*val);
}

/**
 * @brief Returns the number of output blocks to skip specified by `seek=`.
 *
 * @return Block count to seek past if `seek=` is a valid positive integer with optional
 *         binary suffix (`K`/`k`, `M`/`m`, `G`/`g`), otherwise `std::nullopt`.
 */
std::optional<size_t> argv_parser::seek() const
{
    auto const val = parse("seek=");
    if (not val)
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

        bool const keyword_found = (sv.substr(0, keyword.size()) == keyword);
        if (keyword_found)
        {
            auto const value = sv.substr(keyword.size());
            if (not value.empty())
            {
                return value;
            }
            return std::nullopt;
        }
    }

    return std::nullopt;
}

/**
 * @brief Parses a positive size with optional binary suffix (`K`/`k`, `M`/`m`, `G`/`g`).
 *
 * @param sv String view containing a positive integer and optional single-char suffix.
 * @return Total size if valid and within `size_t` bounds, otherwise `std::nullopt`.
 */
std::optional<size_t> argv_parser::parse_positive_size(std::string_view sv)
{
    if (sv.empty())
    {
        return std::nullopt;
    }

    constexpr size_t KiB = 1024ULL;
    constexpr size_t MiB = KiB * 1024ULL;
    constexpr size_t GiB = MiB * 1024ULL;

    size_t multiplier { 1 };
    std::string_view num_part { sv };

    char const last = sv.back();
    if ((last == 'K') or (last == 'k'))
    {
        multiplier = KiB;
        num_part.remove_suffix(1);
    }
    else if ((last == 'M') or (last == 'm'))
    {
        multiplier = MiB;
        num_part.remove_suffix(1);
    }
    else if ((last == 'G') or (last == 'g'))
    {
        multiplier = GiB;
        num_part.remove_suffix(1);
    }

    if (num_part.empty())
    {
        return std::nullopt;
    }

    size_t value { 0 };
    // Require full consumption of num_part and reject 0, overflow, or trailing characters.
    auto const [ptr, ec] = std::from_chars(num_part.data(), num_part.data() + num_part.size(), value);

    if ((ec != std::errc{}) or (ptr != num_part.data() + num_part.size()) or (value == 0))
    {
        return std::nullopt;
    }

    if (value > (std::numeric_limits<size_t>::max() / multiplier))
    {
        return std::nullopt;
    }

    return value * multiplier;
}
