#include "game_inputs.hpp"
#include "startup.hpp"

#include <iostream>
#include <stdexcept>
#include <string_view>

namespace {

struct Arguments {
    std::filesystem::path game_directory;
    std::filesystem::path elf_path;
    bool validate_only = false;
    bool show_help = false;
    bool trace_startup = false;
};

Arguments read_arguments(int count, wchar_t* values[]) {
    Arguments arguments;
    for (int index = 1; index < count; ++index) {
        const std::wstring_view option(values[index]);
        if (option == L"--help") {
            arguments.show_help = true;
        } else if (option == L"--validate-only") {
            arguments.validate_only = true;
        } else if (option == L"--trace-startup") {
            arguments.trace_startup = true;
        } else if (option == L"--game-dir" || option == L"--elf") {
            if (index + 1 == count) {
                throw std::runtime_error("Required path argument is missing");
            }
            auto& path = option == L"--game-dir" ? arguments.game_directory : arguments.elf_path;
            if (!path.empty()) {
                throw std::runtime_error("Duplicate path argument");
            }
            path = values[++index];
        } else {
            throw std::runtime_error("Unknown command-line argument");
        }
    }
    return arguments;
}

}  // namespace

int wmain(int count, wchar_t* values[]) {
    try {
        const auto arguments = read_arguments(count, values);
        if (arguments.show_help) {
            std::cout << "Usage: fnr4 --game-dir <PS3_GAME> --elf <EBOOT.elf> [--validate-only | --trace-startup]\n";
            return 0;
        }
        if (arguments.game_directory.empty() || arguments.elf_path.empty()) {
            throw std::runtime_error("Both --game-dir and --elf are required");
        }
        const auto inputs = fnr4::inspect_game_inputs(arguments.game_directory, arguments.elf_path);
        if (arguments.validate_only && arguments.trace_startup) {
            throw std::runtime_error("Validation and startup trace modes are mutually exclusive");
        }
        if (arguments.trace_startup) {
            fnr4::trace_startup(inputs.executable);
        }
        if (!arguments.validate_only) {
            throw std::runtime_error("Native startup execution is not available in this build");
        }
        std::cout << "Game input validated: " << inputs.identity.title_id << ' '
                  << inputs.identity.application_version << "; "
                  << inputs.executable.load_segments.size() << " load segments\n";
        return 0;
    } catch (const std::exception& error) {
        std::cerr << "Error: " << error.what() << '\n';
        return 1;
    }
}
