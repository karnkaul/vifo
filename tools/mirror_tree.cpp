import std;

import vifo.build_version;
import clap;

namespace {
namespace fs = std::filesystem;

class App {
  public:
	[[nodiscard]] auto run(int const argc, char const* const* argv) -> int {
		auto const parse_result = parse_args(argc, argv);
		if (parse_result.should_early_exit()) {
			return parse_result.return_code();
		}

		return execute();
	}

  private:
	struct Params {
		std::string_view source{};
		std::string_view destination{"."};
	};

	[[nodiscard]] auto parse_args(int const argc, char const* const* argv) -> clap::Result {
		auto spec = clap::spec::Parameters{
			.parameters =
				{
					clap::positional_required(m_params.source, "SRC"),
					clap::positional_optional(m_params.destination, "DST"),
				},
			.program =
				{
					.name = "mirror-tree",
					.version = vifo::build_version_str,
				},
		};
		return clap::parse_main(std::move(spec), argc, argv);
	}

	[[nodiscard]] auto execute() -> int {
		m_source = m_params.source;
		if (!fs::is_directory(m_source)) {
			std::println(std::cerr, "Not a directory: '{}'", m_params.source);
			return 1;
		}

		m_destination = m_params.destination;
		if (!fs::exists(m_destination)) {
			if (!fs::create_directories(m_destination)) {
				std::println(std::cerr, "Failed to create destination directory: '{}'", m_params.destination);
				return 1;
			}
		} else {
			if (!fs::is_directory(m_destination)) {
				std::println(std::cerr, "Not a directory: '{}'", m_params.destination);
				return 1;
			}
		}

		auto ret = 0;
		for (auto const& it : fs::recursive_directory_iterator{m_source}) {
			if (it.is_directory() || it.is_symlink() || !it.is_regular_file()) {
				continue;
			}

			auto const relative = fs::relative(it.path(), m_source);
			auto const result = mirror_file(relative);
			if (ret == 0) {
				ret = result;
			}
		}
		return ret;
	}

	[[nodiscard]] auto mirror_file(fs::path const& relative) -> int {
		auto const destination = m_destination / relative;
		if (fs::exists(destination)) {
			std::println(std::cerr, "Target exists: '{}'", destination.generic_string());
			return 1;
		}

		if (destination.has_parent_path()) {
			auto const parent = destination.parent_path();
			if (!fs::is_directory(parent) && !fs::create_directories(destination.parent_path())) {
				std::println(std::cerr,
							 "Failed to create destination directory: '{}'",
							 destination.parent_path().generic_string());
				return 1;
			}
		}

		auto file = std::ofstream{destination};
		if (!file) {
			std::println(std::cerr, "Failed to create target file: '{}'", destination.generic_string());
			return 1;
		}

		std::println("- {}", relative.generic_string());
		return 0;
	}

	Params m_params{};

	fs::path m_source{};
	fs::path m_destination{};
};
} // namespace

int main(int argc, char** argv) {
	try {
		return App{}.run(argc, argv);
	} catch (std::exception const& e) {
		std::println(std::cerr, "PANIC: {}", e.what());
		return 1;
	} catch (...) {
		std::println(std::cerr, "PANIC!");
		return 1;
	}
}
