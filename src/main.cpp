/**
 * @file main.cpp
 * @brief Entry point and block-copy loop for dd-cpp.
 */

#include <cstdlib>
#include <fstream>
#include <iostream>
#include <limits>
#include <optional>
#include <sstream>
#include <stdexcept>
#include <string>
#include <utility>
#include <vector>

#include "argv_parser.h"

static constexpr size_t DefaultBlockSize = 512; ///< Default block size in bytes[cite: 6].

/**
 * @brief Splits a configuration line into whitespace-separated tokens.
 *
 * @param line Single line from an `args=` file.
 * @return Vector of parsed argument tokens.
 */
static std::vector<std::string> split_line_tokens(std::string const &line)
{
    std::istringstream iss { line };
    std::vector<std::string> tokens {};
    std::string token {};

    while (iss >> token)
    {
        tokens.push_back(std::move(token));
    }

    return tokens;
}

/**
 * @brief Skips `blocks` of size `bs` from `infile`, falling back to sequential reads.
 *
 * @param infile Input binary stream.
 * @param buffer Scratch buffer used for fallback reads when seeking is unsupported.
 * @param bs Block size in bytes.
 * @param blocks Number of blocks to skip.
 * @return `true` if the requested blocks were skipped, `false` if EOF was hit early.
 */
static bool skip_input_blocks(std::ifstream &infile, std::vector<char> &buffer, size_t bs, size_t blocks)
{
    bool const no_blocks = (blocks == 0);
    if (no_blocks)
    {
        return true;
    }

    bool const numeric_overflow = (bs > (static_cast<size_t>(std::numeric_limits<std::streamoff>::max()) / blocks));
    if (numeric_overflow)
    {
        throw std::runtime_error("Input skip offset exceeds streamoff range");
    }

    auto const total_skip = static_cast<std::streamoff>(bs * blocks);
    infile.seekg(total_skip, std::ios::cur);
    if (infile.good())
    {
        return true;
    }

    // Fallback for non-seekable streams (e.g., pipes).
    infile.clear();
    for (size_t i = 0; i < blocks; ++i)
    {
        infile.read(buffer.data(), static_cast<std::streamsize>(buffer.size()));
        auto const gcount = infile.gcount();

        bool const read_failed = (gcount <= 0);
        if (read_failed)
        {
            return false;
        }

        bool const read_not_enough = (static_cast<size_t>(gcount) != buffer.size());
        if (read_not_enough)
        {
            return false;
        }
    }

    return true;
}

/**
 * @brief Advances `outfile` by `blocks` of size `bs`, padding with zeros if needed.
 *
 * @param outfile Output binary stream.
 * @param bs Block size in bytes.
 * @param blocks Number of blocks to seek past.
 * @param of_name Output path for error reporting.
 */
static void seek_output_blocks(std::ofstream &outfile, size_t bs, size_t blocks, std::string const &of_name)
{
    bool const no_blocks = (blocks == 0);
    if (no_blocks)
    {
        return;
    }

    bool const numeric_overflow = (bs > static_cast<size_t>(std::numeric_limits<std::streamoff>::max()) / blocks);
    if (numeric_overflow)
    {
        throw std::runtime_error("Output seek offset exceeds streamoff range");
    }

    auto const total_seek = static_cast<std::streamoff>(bs * blocks);
    outfile.seekp(total_seek, std::ios::beg);
    if (outfile.good())
    {
        return;
    }

    outfile.clear();
    std::vector<char> zeros(bs, '\0');
    for (size_t i = 0; i < blocks; ++i)
    {
        outfile.write(zeros.data(), static_cast<std::streamsize>(zeros.size()));
        if (not outfile.good())
        {
            throw std::runtime_error("Seek write error on output file: " + of_name);
        }
    }
}

/**
 * @brief Executes a single copy job described by `ap`.
 *
 * @param ap Parsed options for one transfer job.
 */
static void run_copy_job(argv_parser const &ap)
{
    auto const opt_if = ap.if_name();
    if (not opt_if)
    {
        throw std::runtime_error("Missing required input file (if=<path>)");
    }

    auto const opt_of = ap.of_name();
    if (not opt_of)
    {
        throw std::runtime_error("Missing required output file (of=<path>)");
    }

    std::string const if_name { *opt_if };
    std::string const of_name { *opt_of };
    auto const bs = ap.bs().value_or(DefaultBlockSize);
    std::optional<size_t> const count = ap.count();
    auto const skip = ap.skip().value_or(0);
    auto const seek = ap.seek().value_or(0);

    std::ifstream infile { if_name, std::ifstream::binary };
    if (not infile.good())
    {
        throw std::runtime_error("Failed to open input file: " + if_name);
    }

    // Preserve existing contents when seeking into the output file; truncate otherwise.
    auto const out_mode = (seek > 0)
        ? (std::ios::in | std::ios::out | std::ios::binary)
        : (std::ios::out | std::ios::binary | std::ios::trunc);

    std::ofstream outfile { of_name, out_mode };
    if (not outfile.good() and (seek > 0))
    {
        // Create file first if it does not yet exist when seek>0 is requested.
        std::ofstream create_file { of_name, std::ios::out | std::ios::binary };
        create_file.close();
        outfile.open(of_name, out_mode);
    }

    if (not outfile.good())
    {
        throw std::runtime_error("Failed to open output file: " + of_name);
    }

    std::vector<char> buffer(bs);

    bool const do_skip = (skip > 0);
    if (do_skip)
    {
        bool const skipped = skip_input_blocks(infile, buffer, bs, skip);
        if (not skipped)
        {
            throw std::runtime_error("Failed to skip blocks of input file: " + if_name);
        }
    }

    bool const do_seek = (seek > 0);
    if (do_seek)
    {
        seek_output_blocks(outfile, bs, seek, of_name);
    }

    size_t total_bytes { 0 };
    size_t full_blocks_in { 0 };
    size_t partial_blocks_in { 0 };
    size_t full_blocks_out { 0 };
    size_t partial_blocks_out { 0 };

    // Copy until EOF if count is omitted, or until count blocks have been read.
    while (not count.has_value() or ((full_blocks_in + partial_blocks_in) < *count))
    {
        infile.read(buffer.data(), static_cast<std::streamsize>(buffer.size()));

        auto const gcount = infile.gcount();
        bool const read_failed = (gcount <= 0);
        if (read_failed)
        {
            break;
        }

        size_t const bytes_read = static_cast<size_t>(gcount);
        bool const is_partial = (bytes_read != buffer.size());

        partial_blocks_in += is_partial ? 1 : 0;
        full_blocks_in += is_partial ? 0 : 1;

        outfile.write(buffer.data(), static_cast<std::streamsize>(bytes_read));
        if (not outfile.good())
        {
            throw std::runtime_error("Write error on output file: " + of_name);
        }

        partial_blocks_out += is_partial ? 1 : 0;
        full_blocks_out += is_partial ? 0 : 1;

        total_bytes += bytes_read;

        if (is_partial)
        {
            break;
        }
    }

    std::cout << full_blocks_in << "+" << partial_blocks_in << " records in\n";
    std::cout << full_blocks_out << "+" << partial_blocks_out << " records out\n";
    std::cout << total_bytes << " bytes copied\n";
    std::cout << "Block size: " << bs << "\n";
}

/**
 * @brief Runs a single copy job from CLI arguments, or batch jobs from `args=<file>`.
 *
 * When `args=` is present, any other CLI arguments are ignored and each non-empty
 * line of the specified file is executed as a separate copy job.
 *
 * @param argc Argument count passed by the runtime.
 * @param argv Argument vector passed by the runtime.
 * @return `EXIT_SUCCESS` on completion, or `EXIT_FAILURE` on invalid arguments or I/O errors.
 */
int main(int argc, char *argv[])
try
{
    argv_parser cli_ap { argc, argv };
    auto const opt_args_file = cli_ap.args_file();

    if (opt_args_file)
    {
        std::string const args_path { *opt_args_file };
        std::ifstream args_stream { args_path };
        if (not args_stream.good())
        {
            throw std::runtime_error("Failed to open args file: " + args_path);
        }

        std::string line {};
        size_t line_number { 0 };
        while (std::getline(args_stream, line))
        {
            ++line_number;
            if (not line.empty() and (line.back() == '\r'))
            {
                line.pop_back();
            }

            auto tokens = split_line_tokens(line);
            if (tokens.empty())
            {
                continue;
            }

            try
            {
                argv_parser line_ap { std::move(tokens) };
                run_copy_job(line_ap);
            }
            catch (std::exception const &exc)
            {
                throw std::runtime_error("In " + args_path + " line " + std::to_string(line_number) + ": " + exc.what());
            }
        }

        return EXIT_SUCCESS;
    }

    run_copy_job(cli_ap);
    return EXIT_SUCCESS;
}
catch (std::exception const &exc)
{
    std::cerr << "Exception: " << exc.what() << "\n";
    return EXIT_FAILURE;
}
catch (...)
{
    std::cerr << "Error: unknown exception\n";
    return EXIT_FAILURE;
}
