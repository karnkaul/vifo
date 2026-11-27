import vifo.config;
import vifo.title_cache;
import vifo.build_version;
import vifo.video;

import clap;

namespace vifo::cli {
namespace {
[[nodiscard]] auto handle_error(Error const& error) {
	std::println(std::cerr, "{}", error.message);
	return static_cast<int>(error.type);
}

[[nodiscard]] auto run(int const argc, char const* const* argv) -> int {
	auto path = std::string_view{};
	auto spec = clap::spec::Parameters{
		.parameters =
			{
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
		return parse_result.return_code();
	}

	auto config_loader = ConfigLoader{};
	config_loader.try_load();
	auto const get_api_token = [&] {
		return config_loader.config.omdb_api_token;
	};

	auto title_cache = TitleCache{get_api_token};

	auto video_directory = VideoDirectory::from_path(path);

	for (auto const& video_file : video_directory.files) {
		std::println("path\t: {}\n", video_file.path.generic_string());
		std::println("{}", video_file.title.to_table());

		auto omdb_title = title_cache.get_omdb_title(video_file.title);
		if (omdb_title) {
			std::println("omdb:\n{}", omdb_title->to_table());
		}

		std::println("subtitles:");
		for (auto const& subtitle : video_file.subtitles) {
			auto const relative = fs::relative(subtitle.path, path);
			std::println("- {}", relative.generic_string());
		}
		std::println("");
	}

	return 0;
}
} // namespace
} // namespace vifo::cli

int main(int argc, char** argv) {
	try {
		return vifo::cli::run(argc, argv);
	} catch (std::exception const& e) {
		std::println(std::cerr, "PANIC: {}", e.what());
		return 1;
	} catch (...) {
		std::println(std::cerr, "PANIC!");
		return 1;
	}
}
