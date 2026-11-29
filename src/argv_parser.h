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
 * Extracts optional input/output file paths, an optional batch argument file
 * (`args=`), as well as positive integer block size (`bs=`), block count
 * (`count=`), input skip (`skip=`), and output seek (`seek=`) parameters[cite: 2, 6, 7].
 */
class argv_parser
{
public:
    explicit argv_parser(int argc, char *argv[]);
    explicit argv_parser(std::vector<std::string> args);
    ~argv_parser() = default;

    std::optional<std::string_view> if_name() const;
    std::optional<std::string_view> of_name() const;
    std::optional<std::string_view> args_file() const;
    std::optional<size_t> bs() const;
    std::optional<size_t> count() const;
    std::optional<size_t> skip() const;
    std::optional<size_t> seek() const;

private:
    std::vector<std::string> m_argv; ///< Owned copies of command-line arguments[cite: 2, 7].

    std::optional<std::string_view> parse(std::string_view keyword) const;
    static std::optional<size_t> parse_positive_size(std::string_view sv);
};

#endif
