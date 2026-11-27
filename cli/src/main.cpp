import vifo.config;
import vifo.title_cache;
import vifo.build_version;
import vifo.video;
import vifo.environment;

import clap;

namespace vifo::cli {
namespace {
[[nodiscard]] auto handle_error(Error const& error) {
	std::println(std::cerr, "{}", error.message);
	return static_cast<int>(error.type);
}

[[nodiscard]] auto run(int const argc, char const* const* argv) -> int {
	auto path = std::string_view{};
	auto config_path = std::string_view{};
	auto spec = clap::spec::Parameters{
		.parameters =
			{
				clap::named_option(config_path, "c,config"),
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

	auto video_directory = VideoDirectory::from_path(path);

	for (auto const& video_file : video_directory.files) {
		std::println("path\t: {}\n", video_file.path.generic_string());
		std::println("{}", video_file.title.to_table());

		auto omdb_title = title_cache.get_omdb_title(video_file.title);
		if (!omdb_title) {
			std::println(std::cerr, "Failed to fetch OMDB data for: '{}'", video_file.title.title);
			continue;
		}

		std::println("omdb:\n{}", omdb_title->to_table());
		environment.set_title(std::move(*omdb_title));

		std::println("movie video: '{}'", interpolator->interpolate_movie_video(environment));
		std::println("movie directory: '{}'", interpolator->interpolate_movie_directory(environment));
		std::println("titled episode: '{}'", interpolator->interpolate_titled_episode(environment));
		std::println("untitled episode: '{}'", interpolator->interpolate_untitled_episode(environment));
		std::println("season directory: '{}'", interpolator->interpolate_season_directory(environment));
		std::println("series directory: '{}'", interpolator->interpolate_series_directory(environment));

		std::println("subtitles:");
		auto subtitle_number = 0;
		for (auto const& subtitle : video_file.subtitles) {
			++subtitle_number;
			environment.set_value(Identifier::SubtitleNumber, std::format("{}", subtitle_number));

			auto const relative = fs::relative(subtitle.path, path);
			std::println("- {}", relative.generic_string());
			std::println("subtitle file: '{}'", interpolator->interpolate_subtitle(environment));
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
