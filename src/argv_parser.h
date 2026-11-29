/**
 * @file argv_parser.h
 * @brief Command-line argument parser for dd-like options.
 */

#ifndef ARGV_PARSER_H
#define ARGV_PARSER_H

#include <cstddef>
#include <optional>
#include <string>
#include <string_view>
#include <vector>

/**
 * @brief Parses command-line arguments in `key=value` syntax.
 *
 * Extracts optional input/output file paths as well as positive integer
 * block size (`bs=`) and block count (`count=`) parameters.
 */
class argv_parser
{
public:
    explicit argv_parser(int argc, char *argv[]);
    /** @brief Default destructor. */
    ~argv_parser() = default;

    std::optional<std::string_view> if_name() const;
    std::optional<std::string_view> of_name() const;
    std::optional<size_t> bs() const;
    std::optional<size_t> count() const;
    std::optional<size_t> skip() const;
    std::optional<size_t> seek() const;

private:
    std::vector<std::string> m_argv; ///< Owned copies of command-line arguments.

    std::optional<std::string_view> parse(std::string_view keyword) const;
    static std::optional<size_t> parse_positive_size(std::string_view sv);
};

#endif
