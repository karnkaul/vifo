import vifo.config;
import vifo.build_version;
import vifo.formatter;
import vifo.renamer;
import vifo.util;

import clap;
import klib.log;

namespace vifo::cli {
namespace {
[[nodiscard]] auto handle_error(Error const& error) {
	std::println(std::cerr, "{}", error.message);
	return to_exit_code(error.type);
}

[[nodiscard]] auto run(int const argc, char const* const* argv) -> ExitCode {
	auto path = std::string_view{};
	auto config_path = std::string_view{};
	auto season_scope = bool{};
	auto spec = clap::spec::Parameters{
		.parameters =
			{
				clap::named_option(config_path, "c,config"),
				clap::named_flag(season_scope, "s,season"),
				clap::positional_required(path, "PATH", "MediaInfo source text"),
			},
		.program =
			{
				.name = "vifo",
				.version = build_version_str,
			},
	};
	auto const parse_result = clap::parse_main(std::move(spec), argc, argv);
	if (parse_result.should_early_exit()) {
		return static_cast<ExitCode>(parse_result.return_code());
	}

	auto config_loader = ConfigLoader{};
	config_loader.try_load(config_path);
	auto const get_api_token = [&] {
		return config_loader.config.omdb_api_token;
	};

	auto interpolator = Interpolator::create(config_loader.config.templates);
	if (!interpolator) {
		return handle_error(interpolator.error());
	}

	auto environment = Environment{};
	auto title_cache = TitleCache{get_api_token};

	auto formatter = Formatter{title_cache, *interpolator};
	if (season_scope) {
		formatter.scope = Formatter::Scope::Season;
	}

	auto video_directory = VideoDirectory::from_path(path);
	auto const manifest = formatter.format_directory(video_directory);

	std::println("{}/:", manifest.root_directory.generic_string());
	for (auto const& entry : manifest.entries) {
		std::println("+ {}\n - {}", entry.destination.generic_string(), entry.source.generic_string());
	}
	for (auto const& path : manifest.orphans) {
		std::println("? {}", path.generic_string());
	}

	if (!util::prompt_confirmation("rename?")) {
		return to_exit_code(Error::Type::Aborted);
	}

	auto renamer = Renamer{};
	return renamer.perform_renames(manifest);
}
} // namespace
} // namespace vifo::cli

int main(int argc, char** argv) {
	try {
		return static_cast<int>(vifo::cli::run(argc, argv));
	} catch (std::exception const& e) {
		std::println(std::cerr, "PANIC: {}", e.what());
		return 1;
	} catch (...) {
		std::println(std::cerr, "PANIC!");
		return 1;
	}
}
